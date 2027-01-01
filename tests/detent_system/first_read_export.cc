// Exports a 5M corpus (DTCORP01) as a managed paged store of 1 or 1,000 namespaces, written with
// the tree's own builder, so one source builds the baseline and the Dense store. The table has one
// entry per namespace, named after it, each its own generation (reader.md D8). The cursor matches
// the agent configuration the first-read gate writes (docs/perf/first-read-gate.md); a namespace's
// scope is its own, as on a delivery frame.
// Usage: first_read_export CORPUS OUTPUT NAMESPACES
#include "change_file.hh"
#include "detent_distribution/frame_input.hh"
#include "detent_distribution/snapshot_encoder.hh"
#include "detent_local/paged_definition.hh"
#include "paged_snapshot_builder.hh"
#include "segment_names.hh"
#include "trusted_records.hh"
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <map>
#include <unistd.h>

namespace d = detent::distribution;
namespace l = detent::local;
namespace p = detent::local::paged;
namespace x = detent::local::detail;

namespace {
void require(bool value, const char *what) {
	if (!value)
		throw std::runtime_error(what);
}
struct Row {
	std::string key;
	std::vector<char> body;
};
using Rows = std::vector<Row>;
std::shared_ptr<Rows> corpus(const std::string &path) {
	std::ifstream file(path, std::ios::binary);
	require(bool(file), "cannot open corpus");
	const std::vector<char> data{std::istreambuf_iterator<char>(file), {}};
	require(data.size() >= 32 && std::string_view(data.data(), 8) == "DTCORP01", "not a DTCORP01 corpus");
	const auto count = l::read_integer(data, 8, 8), keys = l::read_integer(data, 16, 8),
			   bodies = l::read_integer(data, 24, 8);
	const auto key_at = 32 + 4 * (count + 1), body_offsets = key_at + keys, body_at = body_offsets + 4 * (count + 1);
	require(body_at + bodies + count == data.size(), "corpus size");
	auto rows = std::make_shared<Rows>();
	rows->reserve(count);
	for (std::size_t i = 0; i < count; ++i) {
		const auto k0 = l::read_integer(data, 32 + 4 * i, 4), k1 = l::read_integer(data, 36 + 4 * i, 4),
				   b0 = l::read_integer(data, body_offsets + 4 * i, 4),
				   b1 = l::read_integer(data, body_offsets + 4 * i + 4, 4);
		require(k0 <= k1 && k1 <= keys && b0 <= b1 && b1 <= bodies, "corpus offsets");
		rows->push_back({std::string(data.data() + key_at + k0, k1 - k0),
						 std::vector<char>(data.begin() + body_at + b0, data.begin() + body_at + b1)});
	}
	return rows;
}
// The same shape as test_dense_fullbuild's reshape: every record in `primary`, plus 999 side
// namespaces of 100 integer knobs for the 1,000-namespace store.
void reshape(Rows &rows, unsigned namespaces) {
	require(namespaces == 1 || namespaces == 1000, "namespaces must be 1 or 1000");
	std::uint64_t revision = 0;
	for (const auto &row : rows)
		if (row.key.front() == 'W')
			revision = std::max(revision, l::read_integer(row.body, 0, 8));
	std::erase_if(rows, [](const auto &row) { return row.key.front() == 'W'; });
	for (auto &row : rows)
		row.key = std::string("Kprimary\0", 9) + std::string(p::decode_key(row.key).local_name) + '\0';
	for (unsigned i = 0; i < namespaces; ++i) {
		const auto name = i == 0 ? std::string("primary") : "side" + std::to_string(i);
		std::vector<char> watermark(8);
		l::write_integer(watermark, 0, revision, 8);
		rows.push_back({"W" + name + '\0', std::move(watermark)});
		for (unsigned j = 0; i && j < 100; ++j) {
			std::vector<char> body(p::definition_header_bytes);
			p::encode_definition(body, detent::KnobDef{17}, revision);
			rows.push_back({"K" + name + '\0' + "key" + std::to_string(j) + '\0', std::move(body)});
		}
	}
	std::sort(rows.begin(), rows.end(), [](const auto &a, const auto &b) { return a.key < b.key; });
}
d::Identity tagged(char tag) {
	d::Identity id{};
	id[0] = tag;
	return id;
}
class CorpusSource final : public d::SnapshotSource {
  public:
	CorpusSource(std::shared_ptr<Rows> rows, std::shared_ptr<d::StorageLedger> account)
		: rows_(std::move(rows)), account_(std::move(account)) {
		for (const auto &row : *rows_)
			if (row.key.front() == 'W') {
				const auto key = p::decode_key(row.key);
				namespaces_.push_back({key.name_space, l::read_integer(row.body, 0, 8)});
				cursor_.revision = std::max(cursor_.revision, namespaces_.back().revision);
			}
		require(namespaces_.size() == 1, "one namespace per source");
		for (std::size_t i = 0; i < namespaces_.size(); ++i)
			indices_.emplace(namespaces_[i].name, i);
		// managed.json: cluster 63.., group 67.., epoch 65...
		cursor_.cluster = tagged('c');
		cursor_.group = tagged('g');
		cursor_.restore_epoch = tagged('e');
		cursor_.scope = d::frame_cursor(namespaces_[0].name, d::namespace_cursor(cursor_)).scope;
	}
	const d::Cursor &cursor() const noexcept override { return cursor_; }
	std::shared_ptr<d::StorageLedger> storage_account() const noexcept override { return account_; }
	std::uint64_t namespace_count() const noexcept override { return namespaces_.size(); }
	d::NamespaceRevision name_space(std::uint64_t i) const override { return namespaces_.at(i); }
	void reset_records() noexcept override { ordinal_ = 0; }
	d::SnapshotRecordStep next_record() override {
		if (ordinal_ == rows_->size() || (*rows_)[ordinal_].key.front() == 'W')
			return {{}, true};
		const auto &row = (*rows_)[ordinal_++];
		const auto key = p::decode_key(row.key);
		const auto index = indices_.at(key.name_space);
		const auto def = p::validate_definition(row.body, namespaces_[index].revision);
		body_ = row.body;
		override_at_ = p::header_size(def);
		remaining_ = def.overrides;
		name_ = std::string(key.name_space) + ":" + std::string(key.local_name);
		const d::WireDefinition definition{def.default_value, {0, def.overrides}, def.rollout, def.rollout_value};
		return {d::Record{static_cast<std::uint32_t>(index), name_, def.revision, definition}, false};
	}
	std::optional<d::OverrideRow> next_override() override {
		if (!remaining_)
			return {};
		--remaining_;
		const auto value = p::read_override(body_, override_at_);
		return d::OverrideRow{value.key, value.value};
	}

  private:
	std::shared_ptr<Rows> rows_;
	std::shared_ptr<d::StorageLedger> account_;
	d::Cursor cursor_;
	std::vector<d::NamespaceRevision> namespaces_;
	std::map<std::string_view, std::size_t> indices_;
	std::string name_;
	std::span<const char> body_;
	std::size_t ordinal_ = 0, override_at_ = 0;
	std::uint32_t remaining_ = 0;
};
std::shared_ptr<const d::ValidatedSnapshot> admit(const std::shared_ptr<Rows> &rows,
												  const std::shared_ptr<d::StorageLedger> &account) {
	auto source = std::make_shared<CorpusSource>(rows, account);
	std::vector<std::string_view> selection;
	for (std::size_t i = 0; i < source->namespace_count(); ++i)
		selection.push_back(source->name_space(i).name);
	d::Limits limits;
	limits.bytes = 4ull * 1024 * 1024 * 1024;
	limits.string_bytes = limits.bytes;
	limits.records = rows->size();
	limits.namespaces = selection.size();
	limits.storage_account = account;
	limits.storage_bytes = account->limit();
	d::SnapshotDecoder decoder(source->cursor(), d::NamespaceSelection(selection), limits);
	{
		d::SnapshotEncoder encoder(source, limits);
		while (!encoder.done()) {
			d::WorkBudget work{65536, 256};
			encoder.step(work);
			if (encoder.chunk_ready()) {
				const auto chunk = encoder.take_chunk();
				std::span<const char> input(chunk->data(), chunk->size());
				while (!input.empty()) {
					d::WorkBudget decode{65536, 256};
					decoder.feed(input, decode);
				}
			}
		}
	}
	return std::make_shared<const d::ValidatedSnapshot>(decoder.finish());
}
void run(const std::string &path, const std::filesystem::path &output, unsigned namespaces) {
	auto rows = corpus(path);
	reshape(*rows, namespaces);
	std::map<std::string, std::shared_ptr<Rows>> split;
	for (auto &row : *rows) {
		auto &part = split[std::string(p::decode_key(row.key).name_space)];
		if (!part)
			part = std::make_shared<Rows>();
		part->push_back(std::move(row));
	}
	rows.reset();
	require(!std::filesystem::exists(output), "output exists");
	std::filesystem::create_directories(output);
	std::size_t records = 0, segments = 0, index = 0;
	for (auto &[name, part] : split) {
		std::sort(part->begin(), part->end(), [](const auto &a, const auto &b) { return a.key < b.key; });
		auto account = std::make_shared<d::StorageLedger>(8ull * 1024 * 1024 * 1024);
		auto snapshot = admit(part, account);
		p::Limits limits;
		limits.records = std::max<std::uint32_t>(limits.records, snapshot->records().size());
		limits.namespaces = std::max<std::uint32_t>(limits.namespaces, snapshot->namespaces().size());
		limits.pages = std::max<std::uint64_t>(limits.pages, 2 * part->size());
		limits.bytes = 4ull * 1024 * 1024 * 1024;
		l::GenerationId generation{};
		generation.fill('g');
		l::write_integer(std::span<char>(generation), 8, ++index, 8);
		x::PagedSnapshotBuilder builder(snapshot, generation, limits);
		while (!builder.done()) {
			l::ValidationBudget budget{65536, 256};
			builder.step(budget);
		}
		auto image = builder.take();
		// Limits sized to the namespace for the recovery that derives `.read` and `.live`.
		l::ViewLimits view;
		view.records = snapshot->records().size();
		view.bytes = view.strings = 4ull << 30;
		view.pages = view.bytes / p::page_header_bytes;
		trusted_records::install(output, image, view, name);
		records += snapshot->records().size();
		segments += image.segments().size();
		l::ValidationBudget disposal{SIZE_MAX, SIZE_MAX};
		require(image.discard(disposal), "image discard");
		part.reset();
	}
	const int directory = ::open(output.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	require(directory >= 0, "cannot open output");
	{
		x::ChangeWriter change(directory, split.size(), ::getuid(), 0600);
		change.bump_all();
	}
	require(::close(directory) == 0, "close output");
	std::cout << "{\"records\":" << records << ",\"namespaces\":" << split.size() << ",\"segments\":" << segments
			  << "}\n";
}
} // namespace

int main(int argc, char **argv) try {
	require(argc == 4, "usage: first_read_export CORPUS OUTPUT NAMESPACES");
	run(argv[1], argv[2], unsigned(std::stoul(argv[3])));
	return 0;
} catch (const std::exception &e) {
	std::cerr << "first_read_export: " << e.what() << '\n';
	return 1;
}

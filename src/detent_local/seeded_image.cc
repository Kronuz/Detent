#include "detent_local/seeded_image.hh"
#include "change_file.hh"
#include "detent_distribution/frame_input.hh"
#include "detent_distribution/retirement.hh"
#include "detent_distribution/session_frames.hh"
#include "detent_local/derived_ids.hh"
#include "detent_local/disk_store.hh"
#include "detent_local/store_table.hh"
#include "managed_recovery.hh"
#include "names.hh"
#include "detent_local/paged_layout.hh"
#include "paged_plan.hh"
#include "paged_snapshot_plan.hh"
#include "segment_names.hh"
#include <algorithm>
#include <cerrno>
#include <fcntl.h>
#include <fstream>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <sys/stat.h>
#include <system_error>
#include <unistd.h>

namespace detent::local {
namespace d = distribution;
namespace {
[[noreturn]] void refuse(const std::string &message) { throw std::invalid_argument("seeded image: " + message); }
// The body's full-copy frames of the requested namespaces, each a FrameInput as the coordinator's.
class Frames final : public d::FrameSink {
  public:
	Frames(const std::vector<std::string> &wanted, const d::Limits &limits)
		: wanted_(wanted.begin(), wanted.end()), limits_(limits) {}
	std::vector<std::unique_ptr<d::FrameInput>> inputs;
	std::optional<d::DirectoryUpdate> directory_update;
	void directory(const d::DirectoryUpdate &update) override { directory_update = update; }
	void frame(std::string_view name, d::FrameKind kind, std::uint64_t after, const d::NamespaceCursor &to) override {
		current_ = nullptr;
		if (!wanted_.empty() && !wanted_.contains(name))
			return;
		if (kind != d::FrameKind::FullCopy || after != 0)
			refuse("the frame of " + std::string(name) + " is not a full copy");
		current_ = inputs.emplace_back(std::make_unique<d::FrameInput>(name, kind, after, to, d::Profile{}, limits_)).get();
	}
	void piece(d::PieceKind kind, std::uint64_t first, std::uint64_t last) override {
		if (current_)
			current_->piece(kind, first, last);
	}
	void record(std::string_view key, std::uint64_t revision, const KnobDef *value) override {
		if (current_)
			current_->record(key, revision, value);
	}
	void root(const d::RootDigest &root) override {
		if (current_)
			current_->root(root);
	}

  private:
	std::set<std::string, std::less<>> wanted_;
	d::Limits limits_;
	d::FrameInput *current_ = nullptr;
};
void drive(const std::shared_ptr<DiskStore> &store) {
	for (unsigned turns = 0;; ++turns) {
		if (turns > 1'000'000)
			throw std::runtime_error("seeded image: the store made no progress");
		store->advance();
		auto work = store->work();
		if (!work)
			break;
		work->run();
	}
	store->advance();
	if (auto error = store->error())
		std::rethrow_exception(error);
}
std::string slurp(const std::filesystem::path &path) {
	std::ifstream in(path, std::ios::binary);
	if (!in)
		throw std::runtime_error("seeded image: unreadable " + path.string());
	return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
// The names the agent store's layout holds once its host and process state is gone.
bool layout_name(std::string_view name) {
	if (name == "selected" || name == detail::change_name)
		return true;
	if (const auto generation = detail::parse_generation_name(name))
		return generation->kind != detail::GenerationFile::Lease;
	return detail::parse_segment_name(name).has_value();
}
} // namespace

d::Limits SeededImageOptions::default_frame_limits() {
	d::Limits limits;
	limits.bytes = limits.string_bytes = std::numeric_limits<std::uint64_t>::max();
	limits.records = limits.namespaces = std::numeric_limits<std::uint32_t>::max();
	limits.storage_bytes = std::numeric_limits<std::size_t>::max();
	return limits;
}

SeededImage write_seeded_image(const std::filesystem::path &directory, std::span<const char> body,
							   const SeededImageOptions &options) {
	if (options.mode != 0600 && options.mode != 0640 && options.mode != 0644)
		refuse("mode must be 0600, 0640 or 0644");
	if (options.uid != ::geteuid() && ::geteuid() != 0)
		refuse("files owned by uid " + std::to_string(options.uid) + " need root");
	auto heap = std::make_shared<d::StorageLedger>(options.heap_bytes);
	auto limits = options.frames;
	limits.storage_account = heap;
	limits.storage_bytes = std::min<std::size_t>(limits.storage_bytes, options.heap_bytes);
	Frames frames(options.namespaces, limits);
	{
		d::SessionFramesDecoder decoder(frames, limits);
		std::span<const char> input(body);
		while (!input.empty()) {
			std::size_t budget = std::size_t{1} << 20;
			decoder.feed(input, budget);
		}
		decoder.finish();
	}
	for (const auto &name : options.namespaces)
		if (std::none_of(frames.inputs.begin(), frames.inputs.end(), [&](const auto &input) { return input->name() == name; }))
			refuse("no full copy of " + name);
	if (frames.inputs.empty())
		refuse("no full copy to seed");

	// The directory: created, or an empty one; the agent's provisioning modes (0700, 0750, 0755).
	const auto directory_mode = 0700 | ((options.mode & 0040) ? 0050 : 0) | ((options.mode & 0004) ? 0005 : 0);
	std::error_code error;
	if (!std::filesystem::create_directory(directory, error) && error)
		throw std::system_error(error, "seeded image directory");
	if (!std::filesystem::is_empty(directory))
		refuse("the directory is not empty: " + directory.string());
	if (::chmod(directory.c_str(), directory_mode) != 0)
		throw std::system_error(errno, std::generic_category(), "seeded image directory mode");

	// The agent's full-copy build and one publication cycle (coordinator.cc's response), on an empty store.
	auto controls = std::make_shared<d::StorageLedger>(std::uint64_t{16} << 20);
	d::RetirementRuntime runtime(controls, 1);
	auto domain = runtime.domain(heap, 1 << 16);
	DiskStoreOptions store_options;
	store_options.mode = StoreOpenMode::FreshEmpty;
	store_options.artifact_mode = options.mode;
	store_options.limits = {std::uint64_t{1} << 40, 1000000, 1000000};
	store_options.recovery_limits = ViewLimits::prepared();
	store_options.recovery_limits.retirement_domain = &domain;
	store_options.recovery_limits.mapping_account = std::make_shared<d::StorageLedger>(options.mapping_bytes);
	SeededImage image;
	{
		auto store = make_disk_store(domain, directory, std::make_shared<int>(1), store_options);
		drive(store);
		if (store->status() != StoreStatus::Ready)
			throw std::runtime_error("seeded image: the store did not open");
		std::vector<std::unique_ptr<detail::PagedSnapshotPlanBuilder>> builders; // live until the cycle settles
		std::vector<NamespacePublication> cycle;
		for (auto &input : frames.inputs) {
			auto &builder = *builders.emplace_back(std::make_unique<detail::PagedSnapshotPlanBuilder>(
				std::shared_ptr<const d::ValidatedSnapshot>(input->snapshot()), std::nullopt, store->directory_identity(),
				domain.factory(), heap, store_options.recovery_limits));
			while (!builder.done()) {
				ValidationBudget budget;
				builder.step(budget);
			}
			// No base: the build an agent's first full copy of this cursor makes, at build ordinal 0 (T6).
			auto plan = builder.take();
			// D1: a frame that names its sender's root publishes only a build that reaches it.
			if (input->root() != d::RootDigest{}) {
				const auto commitment = paged::state_commitment(plan.root());
				if (!std::equal(commitment.begin(), commitment.end(), input->root().begin()))
					refuse("the build of " + input->name() + " diverges from its frame's root");
			}
			cycle.push_back({input->name(), std::make_unique<detail::PagedPlan>(std::move(plan))});
			input.reset();
		}
		std::optional<d::DirectoryCursor> position;
		if (frames.directory_update)
			position = frames.directory_update->to;
		store->begin(std::move(cycle), {}, position);
		drive(store);
		if (store->publication_status() != DiskPublicationStatus::Published) {
			if (auto failure = store->publication_error())
				std::rethrow_exception(failure);
			throw std::runtime_error("seeded image: the publication was refused");
		}
		// Each entry recovers from the files as the agent's does, then settles.
		for (const auto &name : store->pending())
			store->confirm_recovered(
				name, detail::ManagedRecovery::recover(directory, detail::ManagedRecovery::capture(*store, name)));
		drive(store);
		builders.clear();
		store->close();
		drive(store);
	}
	domain.close().wait();

	// Host and process state goes: the owner lock and every generation's lease (T6's exclusions).
	const auto table = decode_table(slurp(directory / "selected"));
	if (table.sequence != 1)
		throw std::logic_error("seeded image: the table is not at sequence 1");
	std::filesystem::remove(directory / "owner.lock");
	for (const auto &entry : table.entries) {
		std::filesystem::remove(directory / detail::GenerationName(entry.generation, detail::GenerationFile::Lease).view());
		image.namespaces.push_back(entry.name);
	}
	image.sequence = table.sequence;
	for (const auto &entry : std::filesystem::directory_iterator(directory)) {
		const auto name = entry.path().filename().string();
		if (!layout_name(name) || !entry.is_regular_file())
			throw std::logic_error("seeded image: a name outside the store layout: " + name);
		if (options.uid != ::geteuid() && ::lchown(entry.path().c_str(), options.uid, gid_t(-1)) != 0)
			throw std::system_error(errno, std::generic_category(), "seeded image owner: " + name);
	}
	if (options.uid != ::geteuid() && ::lchown(directory.c_str(), options.uid, gid_t(-1)) != 0)
		throw std::system_error(errno, std::generic_category(), "seeded image directory owner");
	return image;
}
} // namespace detent::local

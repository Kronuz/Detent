// A voter's session answer holds each compressed fragment at its own size: a directory answer of
// several fragments, compressed, admits the bytes it sends; raw, its full fragments keep their buffers.
// A namespace of 100,000 knobs, its body above the delivery ledger, answers in full: the ledger holds
// a chunk at a time, and the streamed body is the counted body, byte for byte.
#include "frames_export.hh"
#include "namespace_history.hh"
#include <cstdio>
#include <iostream>
#include <source_location>

namespace a = detent::authority;
namespace d = detent::distribution;
namespace {
void check(bool value, std::source_location where = std::source_location::current()) {
	if (!value)
		throw std::runtime_error("frames export buffer invariant at line " + std::to_string(where.line()));
}
std::vector<std::shared_ptr<const d::OwnedBuffer>> answer(bool compress, std::shared_ptr<d::StorageLedger> account,
														   std::uint64_t &encoded) {
	constexpr std::uint64_t names = 20000;
	d::DirectoryUpdate directory;
	directory.to.cluster.fill('c');
	directory.to.position = names;
	for (std::uint64_t i = 0; i < names; ++i) {
		char name[24];
		std::snprintf(name, sizeof name, "app.n%06llu", static_cast<unsigned long long>(i));
		directory.entries.push_back({name, {}, true});
		directory.entries.back().incarnation.fill('i');
	}
	d::Identity update;
	update.fill('u');
	a::FramesExport exporter({}, directory, update, compress, account, std::size_t{1} << 26);
	std::vector<std::shared_ptr<const d::OwnedBuffer>> frames;
	for (unsigned turns = 0; !exporter.done(); check(++turns < 1000000)) {
		d::WorkBudget budget{65536, 16};
		exporter.step(budget);
		if (exporter.frame_ready())
			frames.push_back(exporter.take_frame());
	}
	encoded = exporter.encoded_length();
	return frames;
}
a::ValidatedCommand validated(const a::Command &command) {
	auto bytes = a::encode(command);
	a::CommandDecoder decoder(bytes);
	while (!decoder.done()) {
		a::CommandWorkBudget budget;
		decoder.step(budget);
	}
	return decoder.take();
}
struct NoFiles final : a::history::Files {
	std::string read(std::string_view) override { throw std::runtime_error("no history files"); }
};
struct Records final : d::FrameSink {
	std::uint64_t records = 0;
	void frame(std::string_view, d::FrameKind, std::uint64_t, const d::NamespaceCursor &) override {}
	void piece(d::PieceKind, std::uint64_t, std::uint64_t) override {}
	void record(std::string_view, std::uint64_t, const detent::KnobDef *) override { ++records; }
};
// `knobs` knobs in namespace "app", every one in the ring above a seal that predates it, answered
// to a store that has none through a delivery ledger of `ledger_bytes`.
void large_namespace(std::uint64_t knobs, std::size_t ledger_bytes) {
	a::Context context;
	context.cluster.fill('c');
	context.group.fill('g');
	context.epoch.fill('e');
	a::State state(context);
	std::uint64_t index = 0;
	a::Command command;
	command.context = context;
	command.producer = "writer";
	command.kind = a::Kind::Open;
	command.nonce.fill('n');
	check(state.apply(++index, command).generation == 1);
	a::AdministrativeCommand enable{context, a::AdministrativeKind::EnablePositions, {}, {}, {}, {}};
	enable.nonce.fill('s');
	check(state.administer(++index, enable).status == a::Status::Applied);
	const a::State sealed = state;
	a::history::Table table;
	table.index = sealed.applied_index();
	auto ring = std::make_shared<a::ChangeHistory>(std::make_shared<d::StorageLedger>(std::size_t{1} << 28),
												   a::HistoryOptions{8192, std::size_t{1} << 27, 256 * 1024});
	ring->reset(context, state.revision());
	command.kind = a::Kind::Transaction;
	command.nonce = {};
	command.generation = 1;
	command.name_space = "app";
	for (std::uint64_t k = 0; k < knobs;) {
		++command.sequence;
		command.mutations.clear();
		for (unsigned m = 0; m < 128 && k < knobs; ++m, ++k) {
			char key[24];
			std::snprintf(key, sizeof key, "app:k%07llu", static_cast<unsigned long long>(k));
			command.mutations.push_back({key, detent::KnobDef{static_cast<std::int64_t>(k)}, {}, {}});
		}
		const auto before = state.revision();
		ring->begin_batch(context, ++index, before);
		a::BatchApplication batch(state, index, 1, 1, ring);
		batch.start(validated(command));
		for (unsigned turns = 0; !batch.done(); check(++turns < 100000)) {
			a::CommandWorkBudget budget;
			batch.step(budget);
		}
		auto result = batch.finish();
		check(result.results.front().status == a::Status::Applied);
		state = std::move(result.state);
		ring->publish(context, index, state.revision());
	}
	NoFiles files;
	auto frozen = a::AuthorityHistory::freeze("app", context.cluster, state, sealed, table, files, *ring);
	check(frozen && frozen->head().position == state.namespace_entry("app")->position);
	const d::NamespaceRequest one{"app", frozen.get(), std::nullopt, std::nullopt};
	const auto expected = d::encode_session_frames(std::nullopt, {&one, 1});
	check(expected.size() > 2 * ledger_bytes);

	auto delivery = std::make_shared<d::StorageLedger>(ledger_bytes);
	std::vector<a::FramesRequest> requests;
	requests.push_back({"app", std::move(frozen), std::nullopt, std::nullopt, false});
	d::Identity update;
	update.fill('u');
	a::FramesExport exporter(std::move(requests), std::nullopt, update, false, delivery, std::size_t{1} << 26);
	d::FragmentDecoder decoder(d::UpdateKind::Frames, std::uint64_t{1} << 26);
	std::string body;
	bool final = false;
	for (unsigned turns = 0; !exporter.done(); check(++turns < 1000000)) {
		d::WorkBudget budget{256 * 1024, 16};
		exporter.step(budget);
		if (!exporter.frame_ready())
			continue;
		const auto frame = exporter.take_frame();
		std::span<const char> input(frame->view().data(), frame->size());
		while (!input.empty()) {
			d::WorkBudget feed{std::size_t{1} << 20, 1024};
			decoder.feed(input, feed);
			while (auto fragment = decoder.take()) {
				check(!final && fragment->offset == body.size() && fragment->total == exporter.encoded_length());
				body.append(fragment->bytes());
				final = fragment->final;
			}
		}
	}
	decoder.finish();
	check(final && exporter.encoded_length() == body.size() && body == expected);
	Records sink;
	d::SessionFramesDecoder frames(sink);
	std::span<const char> input(body.data(), body.size());
	std::size_t budget = body.size();
	frames.feed(input, budget);
	frames.finish();
	check(sink.records == knobs);
	const auto peak = delivery->peak();
	check(peak < 3 * d::fragment_bytes); // the chunk being filled and the fragment in flight
	std::cout << "frames export: " << knobs << " knobs, " << body.size() << " body bytes through a " << ledger_bytes
			  << "-byte ledger, peak " << peak << '\n';
}
} // namespace
int main() {
	try {
		large_namespace(100000, std::size_t{1} << 20);
		auto account = std::make_shared<d::StorageLedger>(std::size_t{1} << 28);
		const auto page = d::make_owned_buffer(account, 1)->storage_capacity() - 1;
		std::uint64_t raw = 0, encoded = 0;
		const auto plain = answer(false, account, raw);
		check(plain.size() > 2);
		for (std::size_t i = 0; i + 1 < plain.size(); ++i)
			check(plain[i]->storage_capacity() == d::OwnedFragmentEncoder::maximum_wire_bytes() + page);
		const auto packed = answer(true, account, encoded);
		check(encoded == raw && packed.size() == plain.size());
		std::size_t sent = 0, held = 0;
		for (const auto &frame : packed) {
			check(frame->storage_capacity() == frame->size() + page);
			sent += frame->size();
			held += frame->storage_capacity();
		}
		std::cout << "frames export: " << raw << " raw bytes in " << packed.size() << " fragments, compressed to "
				  << sent << " sent and " << held << " held\n";
		return 0;
	} catch (const std::exception &error) {
		std::cerr << "frames export buffers: " << error.what() << '\n';
		return 1;
	}
}

// hunt-relay-drop: what an agent behind a relay is told of a namespace dropped at the authority.
// An authority group (three voters) and one relay over it, with the chain test's fixtures
// (test_relay_chain.cc, included, its main renamed). The agent follows "c" with a store at the
// relay's head; "c" is dropped for good and the authority seals; the relay syncs. The authority
// answers a session that follows a dropped namespace with a Dropped frame (test_namespace_history,
// A3); this asks the relay's answer to the same next.
//
//   test_relay_drop SCRATCH            fails unless the relay answers the dropped name with a Dropped frame
//   test_relay_drop SCRATCH --probe    prints what the relay answers, by value, and exits 0
#define main test_relay_chain_main
#include "test_relay_chain.cc"
#undef main

namespace {
// The frames of one W6 body, by value.
struct Seen final : d::FrameSink {
	struct Frame {
		std::string name;
		d::FrameKind kind;
		d::NamespaceCursor to;
	};
	std::vector<Frame> frames;
	void frame(std::string_view name, d::FrameKind kind, std::uint64_t, const d::NamespaceCursor &to) override {
		frames.push_back({std::string(name), kind, to});
	}
	void piece(d::PieceKind, std::uint64_t, std::uint64_t) override {}
	void record(std::string_view, std::uint64_t, const detent::KnobDef *) override {}
};
Seen decode(const std::string &body) {
	Seen seen;
	d::SessionFramesDecoder decoder(seen);
	std::span<const char> input(body.data(), body.size());
	std::size_t budget = body.size();
	decoder.feed(input, budget);
	decoder.finish();
	return seen;
}
const char *kind_name(d::FrameKind kind) {
	switch (kind) {
	case d::FrameKind::Entries: return "Entries";
	case d::FrameKind::Blocks: return "Blocks";
	case d::FrameKind::FullCopy: return "FullCopy";
	case d::FrameKind::Dropped: return "Dropped";
	case d::FrameKind::Pages: return "Pages";
	}
	return "?";
}
std::string show(const Seen &seen) {
	std::string out = std::to_string(seen.frames.size()) + " frames";
	for (const auto &frame : seen.frames)
		out += " [" + frame.name + " " + kind_name(frame.kind) + " at " + std::to_string(frame.to.position) + "]";
	return out;
}
} // namespace

int main(int argc, char **argv) {
	try {
		CHECK(argc == 2 || argc == 3);
		const std::filesystem::path scratch = argv[1];
		const bool probe = argc == 3 && std::string_view(argv[2]) == "--probe";
		LayoutPolicy policy;
		policy.seal_transactions = 6;
		policy.period = 4;
		policy.carry_bytes = 64;
		policy.carry_count = 2;
		policy.alpha_num = 1;
		policy.alpha_den = 2;
		testing::history_policy = policy;
		testing::memory_storage = true;
		Cluster group;
		group.until([&] { return group.nodes[0]->worker().role() == Role::Leader; });
		Command open;
		open.context = group.context;
		open.kind = Kind::Open;
		open.producer = "writer";
		open.nonce[0] = 'n';
		group.request(0, 1, open);
		group.link(0, 1, true);
		group.link(1, 2, true);
		churn(group, 12, 0);
		AdministrativeCommand enable{group.context, AdministrativeKind::EnablePositions, {}, {}, {}, {}};
		enable.nonce[0] = 's';
		CHECK(group.administer(0, 2, enable).results[0].status == Status::Applied);
		for (const auto &name : names) {
			const auto &state = group.nodes[0]->state();
			state.for_each([&](const std::string &key, const Record &record) {
				if (key.starts_with(name + ":"))
					writes[name].push_back({state.namespace_entry(name)->incarnation, record.revision, key, *record.value});
			});
		}
		churn(group, 7, 1);
		settle(group);

		Voter voter(group);
		r::NamespaceRelay relay(io_at(prepare(scratch / "relay")), group.context.cluster, voter);
		relay.sync(names);

		// The agent follows "c" with its store at the relay's head.
		const auto store = relay.head("c");
		CHECK(store);
		const std::vector<r::Position> next{{"c", store}};
		const auto before = decode(relay.frames(next));
		CHECK(before.frames.empty() && !relay.changes(next)); // current: no frame, the session waits

		// "c" is dropped for good; the next seal carries the drop to the layout, and the relay syncs.
		const auto *entry = group.nodes[0]->state().namespace_entry("c");
		const auto incarnation = entry->incarnation;
		AdministrativeCommand drop{group.context, AdministrativeKind::DropNamespace, {}, "c", incarnation, {}};
		CHECK(group.administer(0, 4, drop).results[0].status == Status::Applied);
		retired.insert("c");
		for (unsigned salt = 1; voter.table().find("c"); ++salt) {
			churn(group, 7, salt);
			settle(group);
			CHECK(salt < 100);
		}
		voter.index = 0;
		relay.sync(names);
		const auto gone = group.nodes[0]->state().namespace_entry("c");
		CHECK(gone && !gone->live && gone->incarnation == incarnation);
		CHECK(!relay.mirror().table().find("c") && !relay.head("c"));

		// What the authority tells this session: a Dropped frame at the drop (A3 of test_namespace_history).
		const d::NamespaceCursor at_drop{group.context.cluster, incarnation, gone->position};
		d::NamespaceRequest told{"c", nullptr, store, at_drop};
		const auto authority = decode(d::encode_session_frames(std::nullopt, {&told, 1}));
		CHECK(authority.frames.size() == 1 && authority.frames[0].kind == d::FrameKind::Dropped);

		// What the relay tells it: its W6 body, and the next the service parks or answers.
		const auto body = relay.frames(next);
		const auto relayed = decode(body);
		const auto changed = relay.changes(next);
		if (probe) {
			std::cout << "store of c: incarnation " << int(store->incarnation[0]) << " at " << store->position
					  << "; dropped at " << gone->position << "\n"
					  << "authority answer to the next: " << show(authority) << "\n"
					  << "relay answer to the next:     " << show(relayed) << " (body " << body.size() << " bytes)\n"
					  << "relay changes(): " << (changed ? "an answer of " + std::to_string(changed->size()) + " bytes"
														  : std::string("nothing: the next parks to its 204"))
					  << "\n"
					  << "relay table holds c: " << (relay.mirror().table().find("c") ? "yes" : "no") << ", head: "
					  << (relay.head("c") ? "yes" : "none") << "\n";
			return 0;
		}
		if (relayed.frames.size() != 1 || relayed.frames[0].name != "c" || relayed.frames[0].kind != d::FrameKind::Dropped)
			throw std::runtime_error("the relay does not tell an agent following the dropped namespace c that it is dropped: " +
									 show(relayed));
		if (!changed)
			throw std::runtime_error("the relay's next for the dropped namespace c parks: changes() has no answer");
		std::cout << "a relay tells an agent that follows a dropped namespace: " << show(relayed) << "\n";
	} catch (const std::exception &error) {
		std::cerr << "test_relay_drop: " << error.what() << "\n";
		return 1;
	}
	return 0;
}

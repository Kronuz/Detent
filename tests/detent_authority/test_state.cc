#include "deferred_values.hh"
#include "history_format.hh"
#include "prepared.hh"
#include "state.hh"
#include <cassert>
#include <iostream>
#include <limits>
#include <map>
#include <random>
#include <sha256.h>
#include <thread>
#include <tuple>

using namespace detent;
using namespace detent::authority;
namespace {
Context context() {
	Context c;
	c.cluster[0] = 'c';
	c.group[0] = 'g';
	c.epoch[0] = 'e';
	return c;
}
Command open(std::uint64_t expected = 0, char nonce = 'a') {
	Command c;
	c.context = context();
	c.kind = Kind::Open;
	c.producer = "writer";
	c.generation = expected;
	c.nonce[0] = nonce;
	return c;
}
Command transaction(std::uint64_t sequence, std::vector<Mutation> operations, std::uint64_t generation = 1) {
	Command c;
	c.context = context();
	c.producer = "writer";
	c.generation = generation;
	c.sequence = sequence;
	c.name_space = "ns";
	c.mutations = std::move(operations);
	return c;
}
template <class F> bool throws(F &&f) {
	try {
		f();
	} catch (const std::exception &) {
		return true;
	}
	return false;
}
void bounded_applications() {
	State legacy(context()), bounded(context());
	std::uint64_t index = 0;
	auto apply = [&](const Command &command) {
		auto before = bounded.checkpoint();
		auto bytes = encode(command);
		CommandDecoder decoder(bytes);
		while (!decoder.done()) {
			CommandWorkBudget b;
			decoder.step(b);
		}
		CommandApplication application(bounded, ++index, 1, decoder.take());
		unsigned turns = 0;
		while (!application.done()) {
			CommandWorkBudget budget;
			application.step(budget);
			assert(budget.bytes <= 8192 && budget.records <= 16 && budget.updates <= 8 &&
				   budget.receipts <= 32);
			assert(bounded.checkpoint() == before);
			assert(++turns < 10000);
		}
		auto result = application.finish();
		auto expected = legacy.apply(index, command);
		assert(result.results.size() == 1 && result.results.front() == expected);
		bounded = std::move(result.state);
		assert(bounded.checkpoint() == legacy.checkpoint());
		while (bounded.reclamation_pending()) {
			CommandWorkBudget b;
			bounded.collect(b);
		}
		return turns;
	};
	apply(open());
	KnobDef large;
	large.rollout_pct = 45;
	large.rollout_value = 1;
	for (unsigned i = 0; i < 256; ++i)
		large.overrides.emplace("group" + std::to_string(i), GroupRollout{33});
	auto first = transaction(1, {{"ns:a", large, {}, {}}});
	apply(first);
	assert(apply(transaction(2, {{"ns:a", large, {}, {}}})) > 16);
	apply(first); // Retained duplicate returns its original result.
	auto mismatch = first; // another request at the same sequence: identity_conflict
	mismatch.mutations[0].expected = 1;
	mismatch.request[0] = 1;
	apply(mismatch);
	apply(transaction(4, {{"ns:a", KnobDef{9}, {}, {}}})); // Sequence gap.
	apply(transaction(3, {{"ns:a", KnobDef{9}, 99, {}}})); // Conflict consumes sequence.
	for (unsigned i = 4; i <= 265; ++i)
		apply(transaction(i, {{"ns:n", KnobDef{i}, {}, {}}}));
	apply(first); // Original receipt has been evicted.
	auto close = open();
	close.kind = Kind::Close;
	close.generation = 1;
	close.nonce = {};
	assert(apply(close) > 8);								// Full receipt window must yield while copying.
	apply(transaction(266, {{"ns:n", KnobDef{1}, {}, {}}})); // Inactive session.
	apply(open(1, 'b'));
	apply(transaction(1, {{"ns:a", {}, {}, {}}, {"ns:n", KnobDef{2}, {}, {}}}, 2));
	auto unknown = transaction(1, {{"ns:z", large, {}, {}}});
	unknown.producer = "unknown";
	assert(apply(unknown) > 8); // Rejected definitions are disposed incrementally too.
	// Abandon a candidate after it starts writing: the public source stays exact.
	auto command = transaction(2, {{"ns:z", large, {}, {}}}, 2);
	auto bytes = encode(command);
	CommandDecoder decoder(bytes);
	while (!decoder.done()) {
		CommandWorkBudget b;
		decoder.step(b);
	}
	auto before = bounded.checkpoint();
	CommandApplication cancelled(bounded, index + 1, 1, decoder.take());
	CommandWorkBudget one;
	one.updates = 1;
	cancelled.step(one);
	unsigned turns = 0;
	for (;;) {
		CommandWorkBudget b;
		b.receipts = 1;
		bool drained = cancelled.discard(b);
		assert(bounded.checkpoint() == before);
		assert(++turns < 10000);
		if (drained)
			break;
	}
	assert(turns > 256);
	CommandDecoder reusable(bytes);
	while (!reusable.done()) {
		CommandWorkBudget budget;
		reusable.step(budget);
	}
	auto capability = reusable.take();
	auto owner = std::move(capability);
	assert(throws([&] { CommandApplication invalid(bounded, index + 1, 1, std::move(capability)); }));
	assert(bounded.checkpoint() == before);
	CommandApplication valid(bounded, index + 1, 1, std::move(owner));
	while (!valid.done()) {
		CommandWorkBudget budget;
		valid.step(budget);
	}
	assert(valid.finish().results.front().status == Status::Applied);
	auto foreign = command;
	foreign.context.epoch[0] = 'f';
	auto foreign_bytes = encode(foreign);
	CommandDecoder foreign_decoder(foreign_bytes, {}, context());
	CommandWorkBudget budget;
	assert(throws([&] { foreign_decoder.step(budget); }));
	// Context rejection happens before override rows are decoded.
	budget = {};
	budget.receipts = 1;
	assert(foreign_decoder.discard(budget));
}

void deferred_values() {
	struct Value {
		std::deque<std::string> rows;
		unsigned *destroyed = nullptr;
		~Value() {
			if (destroyed)
				++*destroyed;
		}
	};
	using Arena = detent::authority::detail::DeferredValues<Value>;
	unsigned destroyed = 0;
	auto arena = std::make_shared<Arena>();
	auto value = arena->create(1024);
	value->destroyed = &destroyed;
	for (unsigned i = 0; i < 256; ++i)
		value->rows.emplace_back(128, 'x');
	std::weak_ptr<Value> observer = value;
	auto alias = value;
	value.reset();
	assert(!observer.expired() && arena->count() == 0);
	std::thread releaser([alias = std::move(alias)]() mutable { alias.reset(); });
	releaser.join();
	assert(observer.expired() && !observer.lock());
	assert(arena->count() == 1 && arena->encoded_bytes() == 1024 && destroyed == 0);
	for (unsigned i = 0; i < 256; ++i) {
		assert(arena->collect_one([](Value &dead) {
			dead.rows.pop_front();
			return false;
		}) == 0);
		assert(arena->count() == 1 && arena->encoded_bytes() == 1024);
	}
	assert(arena->collect_one([](Value &dead) { return dead.rows.empty(); }) == 1);
	assert(!arena->pending() && arena->count() == 0 && arena->encoded_bytes() == 0 && destroyed == 1);
	observer.reset();
	// Last-arena destruction must drain both its partially consumed owner
	// list and newer incoming originals. No client can lock either value.
	auto first = arena->create(17);
	first->destroyed = &destroyed;
	first->rows.emplace_back("partial");
	first.reset();
	assert(arena->collect_one([](Value &) { return false; }) == 0);
	auto second = arena->create(23);
	second->destroyed = &destroyed;
	second.reset();
	assert(arena->count() == 2 && arena->encoded_bytes() == 40);
	arena.reset();
	assert(destroyed == 3);
}
void prepared_proposals() {
	auto encoded = [](const Command &command, Limits limits = {}) {
		CommandEncoder encoder(command, limits);
		while (!encoder.done()) {
			CommandWorkBudget b;
			encoder.step(b);
		}
		return encoder.take_encoded();
	};
	auto finish = [](ProposalBuilder &builder) {
		builder.seal();
		unsigned turns = 0;
		while (!builder.done()) {
			CommandWorkBudget b;
			builder.step(b);
			assert(b.bytes <= 8192 && b.records <= 16 && b.updates == 8 && b.receipts == 32);
			assert(++turns < 10000);
		}
		return builder.take();
	};
	auto append = [](ProposalBuilder &builder, EncodedCommand &command) {
		bool accepted = builder.append(command);
		while (builder.command_pending()) {
			CommandWorkBudget b;
			builder.step(b);
		}
		return accepted;
	};
	std::vector<Command> commands{open(),
								  transaction(1, {{"ns:z", KnobDef{}, {}, {}}, {"ns:a", KnobDef{-99}, 0, 0}})};
	auto expected = encode_batch(commands);
	ProposalBuilder builder(context(), {}, expected.size());
	for (const auto &c : commands) {
		auto command = encoded(c);
		assert(append(builder, command));
		assert(throws([&] { builder.append(command); })); // Accepted append consumed its capability.
	}
	auto prepared = finish(builder);
	assert(prepared.bytes() == expected && prepared.valid());
	SHA256 independent;
	independent.add(expected.data(), expected.size());
	Digest hash{};
	independent.getHash(hash.data());
	assert(prepared.digest() == hash);
	auto moved = std::move(prepared);
	assert(!prepared.valid() && moved.valid());
	assert(throws([&] { builder.take(); }));
	ProposalBuilder short_batch(context(), {}, expected.size() - 1);
	auto first = encoded(commands.front());
	assert(append(short_batch, first));
	auto carry = encoded(commands.back());
	const auto size = carry.size();
	for (unsigned retry = 0; retry < 4; ++retry) {
		assert(!short_batch.append(carry));
		assert(carry.size() == size && short_batch.count() == 1);
	}
	assert(finish(short_batch).bytes() == encode_batch({commands.front()}));
	ProposalBuilder next(context(), {}, batch_framing_bytes() + 8 + size);
	assert(append(next, carry));
	assert(finish(next).bytes() == encode_batch({commands.back()}));
	ProposalBuilder maximum(context());
	for (unsigned i = 0; i < 64; ++i) {
		auto command = encoded(commands.front());
		assert(append(maximum, command));
	}
	auto sixty_fifth = encoded(commands.front());
	assert(!maximum.append(sixty_fifth));
	auto full = finish(maximum);
	assert(decode_batch(full.bytes()).size() == 64);
	ProposalBuilder mismatch(context());
	auto foreign = commands.front();
	foreign.context.epoch[0] = 'f';
	auto foreign_encoded = encoded(foreign);
	assert(throws([&] { mismatch.append(foreign_encoded); }));
	assert(mismatch.count() == 0);
	Limits other;
	other.mutations = 127;
	auto changed_profile = encoded(commands.front(), other);
	assert(throws([&] { mismatch.append(changed_profile); }));
	auto good = encoded(commands.front());
	assert(append(mismatch, good));
	mismatch.discard();
	assert(!mismatch.done());
}

void command_encoding() {
	auto encode_in_turns = [](const Command &command, Limits limits = {}) {
		CommandEncoder encoder(command, limits);
		unsigned turns = 0;
		while (!encoder.done()) {
			CommandWorkBudget budget;
			encoder.step(budget);
			assert(budget.bytes <= 8192 && budget.records <= 16 && budget.updates == 8 &&
				   budget.receipts <= 32);
			assert(++turns < 10000);
		}
		auto bytes = encoder.take();
		assert(!encoder.done() && throws([&] { encoder.take(); }));
		return bytes;
	};
	auto close = open();
	close.kind = Kind::Close;
	close.generation = 1;
	close.nonce = {};
	assert(encode_in_turns(open()) == encode(open()));
	assert(encode_in_turns(close) == encode(close));
	KnobDef definition;
	definition.rollout_pct = 51;
	definition.rollout_value = 1;
	definition.overrides.emplace(std::string("\0group", 6), std::int64_t{1});
	definition.overrides.emplace("unicode-\xc3\xa9", GroupRollout{42});
	for (unsigned i = 0; i < 254; ++i)
		definition.overrides.emplace("group" + std::to_string(i), GroupRollout{35});
	auto command =
		transaction(1, {{"ns:z", definition, {}, {}}, {"ns:b", KnobDef{-99}, {}, {}}, {"ns:a", {}, 0, 0}});
	auto canonical = encode(command);
	assert(encode_in_turns(command) == canonical);
	std::reverse(command.mutations.begin(), command.mutations.end());
	assert(encode_in_turns(command) == canonical);
	std::vector<Command> invalid;
	auto add = [&](auto change) {
		invalid.push_back(command);
		change(invalid.back());
	};
	add([](auto &c) { c.context.epoch = {}; });
	add([](auto &c) { c.kind = static_cast<Kind>(99); });
	add([](auto &c) { c.producer = std::string(129, 'x'); });
	add([](auto &c) { c.producer = "\xff"; });
	add([](auto &c) { c.generation = 0; });
	add([](auto &c) { c.sequence = 0; });
	add([](auto &c) { c.name_space = "other"; });
	add([](auto &c) { c.mutations.push_back(c.mutations.front()); });
	add([](auto &c) { c.mutations.front().absence_revision = {}; });
	add([](auto &c) { c.mutations.back().value->rollout_pct = 101; });
	add([](auto &c) { c.mutations.back().value->overrides.emplace("extra", std::int64_t{1}); });
	add([](auto &c) {
		auto &d = *c.mutations.back().value;
		d.overrides.erase(d.overrides.begin());
		d.overrides.emplace(std::string(129, 'x'), std::int64_t{1});
	});
	add([](auto &c) {
		auto &d = *c.mutations.back().value;
		d.overrides.begin()->second = GroupRollout{101};
	});
	// Invalid shapes: a rollout value without any percentage, a percentage without a rollout value.
	add([](auto &c) {
		auto &d = *c.mutations.back().value;
		d.rollout_pct.reset();
		d.overrides.clear();
	});
	add([](auto &c) { c.mutations.back().value->rollout_value.reset(); });
	add([](auto &c) {
		KnobDef group_only;
		group_only.overrides.emplace("g", GroupRollout{5});
		c.mutations.back().value = group_only;
	});
	for (const auto &bad : invalid) {
		assert(throws([&] { encode(bad); }));
		CommandEncoder encoder(bad);
		assert(throws([&] {
			while (!encoder.done()) {
				CommandWorkBudget b;
				encoder.step(b);
			}
		}));
		assert(throws([&] {
			CommandWorkBudget b;
			encoder.step(b);
		}));
		unsigned turns = 0;
		for (;;) {
			CommandWorkBudget b;
			b.receipts = 1;
			if (encoder.discard(b))
				break;
			assert(++turns < 4096);
		}
	}
	std::vector<Mutation> operations;
	for (unsigned i = 0; i < 128; ++i)
		operations.push_back({"ns:key" + std::to_string(i), KnobDef{1}, {}, {}});
	auto many = transaction(1, std::move(operations));
	CommandEncoder abandoned(many);
	CommandWorkBudget budget;
	abandoned.step(budget);
	unsigned turns = 0;
	for (;;) {
		CommandWorkBudget b;
		b.receipts = 1;
		if (abandoned.discard(b))
			break;
		assert(++turns < 4096);
	}
	assert(turns > 1);
	assert(encode_in_turns(many) == encode(many));
}

// Integers ramp and target groups: the definition round-trips exactly through the authority
// encoding, and a value without a percentage is refused by the decoder, not only the encoder.
void integer_targeting() {
	KnobDef integer;
	integer.default_value = 25;
	integer.rollout_pct = 10;
	integer.rollout_value = 50;
	integer.overrides.emplace("beta", std::int64_t{7});
	integer.overrides.emplace("canary", GroupRollout{50});
	auto command = transaction(1, {{"ns:limit", integer, {}, {}}});
	auto bytes = encode(command);
	auto decoded = decode(bytes);
	assert(decoded.mutations.size() == 1 && decoded.mutations[0].value == integer);
	assert(encode(decoded) == bytes);
	State state(context(), {});
	assert(state.apply(1, open()).generation == 1);
	assert(state.apply(2, command).status == Status::Applied);
	assert(*state.find("ns:limit")->value == integer);
	// Default 25, then presence (percentage, value, overrides) and the 10% percentage byte.
	std::string head(8, '\0');
	head[0] = 25;
	head += std::string("\x07\x0a", 2);
	auto at = bytes.rfind(head);
	assert(at != std::string::npos);
	auto corrupt = bytes;
	corrupt[at + 8] = 0x06; // value and overrides, no percentage: the group percentage still ramps
	corrupt.erase(at + 9, 1);
	assert(!throws([&] { decode(corrupt); }));
	KnobDef forced_only = integer;
	forced_only.rollout_pct.reset();
	forced_only.overrides.erase("canary");
	assert(throws([&] { encode(transaction(1, {{"ns:limit", forced_only, {}, {}}})); }));
	auto unramped = encode(transaction(1, {{"ns:limit", KnobDef{25}, {}, {}}}));
	std::string plain(8, '\0');
	plain[0] = 25;
	plain += '\0';
	at = unramped.rfind(plain);
	assert(at != std::string::npos);
	auto value_only = unramped;
	value_only[at + 8] = 0x02;
	value_only.insert(at + 9, std::string("\x32\0\0\0\0\0\0\0", 8));
	assert(throws([&] { decode(value_only); }));
	auto percentage_only = unramped;
	percentage_only[at + 8] = 0x01;
	percentage_only.insert(at + 9, std::string("\x0a", 1));
	assert(throws([&] { decode(percentage_only); }));
	auto over = percentage_only;
	over[at + 8] = 0x03;
	over[at + 9] = 101;
	over.insert(at + 10, std::string("\x32\0\0\0\0\0\0\0", 8));
	assert(throws([&] { decode(over); }));
	auto fixed = over;
	fixed[at + 9] = 10;
	assert(decode(fixed).mutations[0].value == (KnobDef{25, {}, 10, 50}));
}
void command_continuations() {
	auto drive = [](CommandDecoder &decoder) {
		std::size_t turns = 0;
		while (!decoder.done()) {
			CommandWorkBudget budget;
			decoder.step(budget);
			assert(budget.bytes <= 8192 && budget.records <= 16 && budget.updates == 8 &&
				   budget.receipts == 32);
			assert(++turns < 10000);
		}
		return turns;
	};
	KnobDef definition;
	definition.rollout_pct = 17;
	definition.rollout_value = 1;
	definition.overrides[std::string("\0group", 6)] = std::int64_t{1};
	definition.overrides["unicode-\xc3\xa9"] = GroupRollout{42};
	for (unsigned i = 0; i < 254; ++i)
		definition.overrides["g" + std::to_string(i)] = GroupRollout{25};
	Limits limits;
	auto command =
		transaction(1, {{"ns:a", definition, 0, 0}, {"ns:b", KnobDef{3}, {}, {}}, {"ns:c", {}, {}, {}}});
	auto bytes = encode(command, limits);
	CommandDecoder decoder(bytes, limits);
	CommandWorkBudget insufficient{2047, 1, 8, 32};
	decoder.step(insufficient);
	assert(insufficient.bytes == 2047 && insufficient.records == 1 && !decoder.done());
	assert(drive(decoder) > 16);
	auto validated = decoder.take();
	assert(!decoder.done() && throws([&] { decoder.take(); }));
	assert(encode(validated.command(), limits) == bytes);
	assert(validated.canonical_digest() == digest(command, limits));
	assert(validated.limits() == limits);
	std::size_t expected_bytes = 26; // default, presence, percentage, rollout value, override count
	for (const auto &[key, value] : definition.overrides)
		expected_bytes += 8 + key.size() + 1 + (std::holds_alternative<std::int64_t>(value) ? 8 : 1);
	assert(validated.definition_bytes(0) == expected_bytes);
	assert(validated.definition_bytes(1) == 9 && validated.definition_bytes(2) == 0);
	auto close = open();
	close.kind = Kind::Close;
	close.nonce = {};
	close.generation = 1;
	for (auto small : {open(), close, transaction(1, {{"ns:a", KnobDef{}, {}, {}}})}) {
		auto canonical = encode(small);
		// Independent old decoder is the oracle. Every accepted corruption
		// must round-trip exactly, including scalar flags and framing.
		for (std::size_t offset = 0; offset < canonical.size(); ++offset) {
			auto corrupt = canonical;
			corrupt[offset] ^= 0x80;
			bool old_accepts = !throws([&] { decode(corrupt); });
			CommandDecoder cursor(corrupt);
			bool accepts = !throws([&] { drive(cursor); });
			assert(accepts == old_accepts);
			if (accepts) {
				auto value = cursor.take();
				assert(encode(value.command()) == corrupt);
				assert(value.canonical_digest() == digest(decode(corrupt)));
			} else {
				assert(throws([&] { cursor.step(insufficient); }));
				bool drained = false;
				for (unsigned turn = 0; !drained; ++turn) {
					CommandWorkBudget budget{2048, 1, 8, 32};
					drained = cursor.discard(budget);
					assert(turn < 1000);
				}
			}
		}
	}
	for (auto malformed : {bytes + "trailing", bytes.substr(0, bytes.size() - 1)}) {
		CommandDecoder cursor(malformed, limits);
		assert(throws([&] { drive(cursor); }));
		unsigned turns = 0;
		for (;;) {
			CommandWorkBudget budget{2048, 1, 8, 32};
			if (cursor.discard(budget))
				break;
			assert(++turns < 1000);
		}
		assert(turns >= 256);
	}
	CommandDecoder pending(bytes, limits);
	CommandWorkBudget first{8192, 2, 8, 32};
	pending.step(first); // Header and mutation, before its first override.
	auto moved = std::move(pending);
	assert(!pending.done() && pending.discard(first));
	assert(drive(moved) > 16);
	assert(moved.take().canonical_digest() == digest(command, limits));
	for (auto [mutations, overrides, padding] : {std::tuple{128u, 31u, 47u}, std::tuple{1u, 256u, 46u}}) {
		KnobDef large;
		large.rollout_value = 1;
		for (unsigned i = 0; i < overrides; ++i)
			large.overrides["group" + std::to_string(i) + std::string(padding, 'x')] = GroupRollout{25};
		std::vector<Mutation> operations;
		for (unsigned i = 0; i < mutations; ++i)
			operations.push_back({"ns:feature_" + std::to_string(i), large, {}, {}});
		auto maximum = transaction(1, std::move(operations));
		auto canonical = encode(maximum);
		CommandDecoder cursor(canonical);
		assert(drive(cursor) > 16);
		auto completed = cursor.take();
		assert(completed.canonical_digest() == digest(maximum));
		assert(encode(completed.command()) == canonical);
		if (mutations == 128)
			assert(canonical.size() > Limits{}.request_bytes * 98 / 100);
		else
			assert(completed.definition_bytes(0) > Limits{}.definition_bytes * 98 / 100);
	}
}
void trees() {
	detent::authority::detail::PersistentMap<int, int> tree;
	std::map<int, int> expected;
	std::mt19937 random(37);
	for (int turn = 0; turn < 20000; ++turn) {
		auto key = static_cast<int>(random() % 4096);
		auto before = tree;
		if (random() & 1) {
			tree = tree.set(key, turn);
			expected[key] = turn;
		} else {
			tree = tree.erase(key);
			expected.erase(key);
		}
		assert(tree.size() == expected.size());
		assert(tree.height() < 24);
		auto found = expected.find(key);
		auto actual = tree.find(key);
		assert((found == expected.end()) == !actual);
		if (actual) {
			assert(*actual == found->second);
		}
		tree.collect(128);
		if (turn % 100 == 0) {
			auto cursor = expected.begin();
			tree.for_each([&](int k, int v) {
				assert(cursor != expected.end() && cursor->first == k && cursor->second == v);
				++cursor;
			});
			assert(cursor == expected.end());
			for (auto lower : {-1, key, 5000}) {
				auto range = tree.cursor_from(lower);
				auto reference = expected.lower_bound(lower);
				auto changed = tree.set(-2, turn);
				changed.collect(128);
				while (auto row = range.next()) {
					assert(reference != expected.end());
					assert(*row->first == reference->first && *row->second == reference->second);
					++reference;
				}
				assert(reference == expected.end());
			}
		}
		if (auto old = before.find(key)) {
			auto value = *old;
			auto another = tree.set(key, -1);
			assert(*before.find(key) == value && *another.find(key) == -1);
		}
	}
}
// One command decoded and applied incrementally, the node's path; `state` takes the candidate.
Result applied(State &state, std::uint64_t index, const Command &command) {
	auto bytes = encode(command);
	CommandDecoder decoder(bytes);
	while (!decoder.done()) {
		CommandWorkBudget budget;
		decoder.step(budget);
	}
	CommandApplication application(state, index, 1, decoder.take());
	while (!application.done()) {
		CommandWorkBudget budget;
		application.step(budget);
	}
	auto finished = application.finish();
	state = std::move(finished.state);
	return finished.results.front();
}
// A receipt answers only for its own request, named by its digest, on every path that reads it.
void request_identities() {
	Digest mine{}, theirs{};
	mine[0] = 1;
	theirs[0] = 2;
	auto first = transaction(1, {{"ns:a", KnobDef{1}, {}, {}}});
	first.request = mine;
	auto stranger = first;
	stranger.request = theirs;
	// The log carries the digest, whole and incrementally; an open or close carries none.
	auto bytes = encode(first);
	assert(decode(bytes).request == mine);
	CommandDecoder decoder(bytes);
	while (!decoder.done()) {
		CommandWorkBudget budget;
		decoder.step(budget);
	}
	assert(decoder.take().command().request == mine);
	auto stray = open();
	stray.request = mine;
	assert(throws([&] { encode(stray); }));
	State whole(context()), bounded(context());
	std::uint64_t index = 0;
	whole.apply(++index, open());
	auto result = whole.apply(++index, first);
	applied(bounded, 1, open());
	assert(applied(bounded, 2, first) == result);
	for (const State *state : {&whole, &bounded}) {
		auto restored = State::restore(state->checkpoint(), context());
		for (const State *reader : {state, static_cast<const State *>(&restored)}) {
			assert(reader->lookup("writer", 1, 1, mine) == result);
			auto other = reader->lookup("writer", 1, 1, theirs);
			assert(other.status == Status::IdentityConflict && other.sequence == 1 && other.revision == 1);
			assert(reader->lookup("writer", 1, 2, mine).status == Status::SequenceGap);
		}
	}
	assert(whole.apply(++index, stranger).status == Status::IdentityConflict);
	assert(whole.apply(++index, first) == result);
	assert(applied(bounded, 3, stranger).status == Status::IdentityConflict);
	assert(applied(bounded, 4, first) == result);
}
void semantics() {
	Limits limits;
	limits.results = 3;
	limits.keys = 2;
	State state(context(), limits);
	std::uint64_t index = 0;
	auto apply = [&](const Command &c) {
		auto encoded = encode(c, limits);
		auto decoded = decode(encoded, limits);
		assert(encode(decoded, limits) == encoded);
		return state.apply(++index, decoded);
	};
	assert(apply(open()).generation == 1);
	assert(apply(open()).generation == 1);
	auto first = transaction(1, {{"ns:a", KnobDef{1}, 0, 0}, {"ns:b", KnobDef{}, 0, 0}});
	auto result = apply(first);
	assert(result.status == Status::Applied && result.revision == 1 && state.size() == 2);
	auto capture = state;
	auto reordered = first;
	std::reverse(reordered.mutations.begin(), reordered.mutations.end());
	assert(digest(reordered, limits) == digest(first, limits));
	assert(apply(reordered) == result && state.revision() == 1);
	auto conflict_identity = first;
	conflict_identity.mutations[0].value = KnobDef{9};
	conflict_identity.request[0] = 1;
	assert(apply(conflict_identity).status == Status::IdentityConflict);
	auto conflict = transaction(2, {{"ns:a", KnobDef{3}, 99, {}}, {"ns:b", std::nullopt, 1, {}}});
	assert(apply(conflict).status == Status::Conflict && state.size() == 2 && state.revision() == 1);
	assert(apply(transaction(3, {{"ns:c", KnobDef{3}, {}, {}}})).status == Status::Capacity &&
		   !state.find("ns:c"));
	assert(apply(transaction(4, {{"ns:a", KnobDef{1}, {}, {}}})).status == Status::NoChange &&
		   state.revision() == 1);
	assert(apply(first).status == Status::ResultUnavailable && state.revision() == 1);
	assert(apply(transaction(6, {{"ns:a", KnobDef{6}, {}, {}}})).status == Status::SequenceGap);
	auto replacement = transaction(5, {{"ns:a", std::nullopt, 1, {}}, {"ns:c", KnobDef{8}, 0, 1}});
	assert(apply(replacement).status == Status::Applied && state.size() == 2 && !state.find("ns:a"));
	assert(capture.find("ns:a") && capture.size() == 2 && capture.revision() == 1);
	auto absent_old = transaction(6, {{"ns:a", KnobDef{1}, 0, 1}});
	assert(apply(absent_old).status == Status::Conflict);
	auto recreate = transaction(7, {{"ns:c", std::nullopt, 2, {}}, {"ns:a", KnobDef{1}, 0, 2}});
	assert(apply(recreate).status == Status::Applied && state.find("ns:a")->revision == 3);
	assert(apply(transaction(8, {{"ns:a", std::nullopt, 1, {}}})).status == Status::Conflict);
	auto bytes = state.checkpoint();
	auto recovered = State::restore(bytes, context(), limits);
	assert(recovered.checkpoint() == bytes &&
		   recovered.lookup("writer", 1, 7, {}) == state.lookup("writer", 1, 7, {}));
	for (std::size_t n = 0; n < bytes.size(); ++n) {
		assert(throws([&] { State::restore(std::string_view(bytes).substr(0, n), context(), limits); }));
	}
	Command close = open();
	close.kind = Kind::Close;
	close.generation = 1;
	close.nonce = {};
	assert(apply(close).status == Status::Applied);
	assert(apply(first).status == Status::FencedSession);
	assert(apply(open()).status == Status::FencedSession);
	assert(apply(open(1, 'b')).generation == 2);
	assert(apply(open()).status == Status::FencedSession);
	assert(apply(first).status == Status::FencedSession);
	auto reset = transaction(1, {{"ns:a", KnobDef{99}, {}, {}}}, 2);
	assert(apply(reset).status == Status::Applied);
	auto foreign = context();
	foreign.epoch[0] = 'x';
	assert(throws([&] { State::restore(bytes, foreign, limits); }));
	auto wrong_limits = limits;
	++wrong_limits.results;
	assert(throws([&] { State::restore(bytes, context(), wrong_limits); }));
	auto grouped = std::vector<Command>{transaction(2, {{"ns:a", KnobDef{100}, {}, {}}}, 2),
										transaction(3, {{"ns:a", KnobDef{101}, {}, {}}}, 2)};
	auto batch = encode_batch(grouped, limits);
	auto mismatched = limits;
	++mismatched.results;
	assert(throws([&] { decode_batch(batch, mismatched); }));
	auto outcomes = state.apply_batch(++index, decode_batch(batch, limits));
	assert(outcomes.size() == 2 && outcomes[0].revision + 1 == outcomes[1].revision &&
		   state.applied_index() == index);
	for (std::size_t n = 0; n < batch.size(); ++n) {
		assert(throws([&] { decode_batch(std::string_view(batch).substr(0, n), limits); }));
	}
	auto malformed = first;
	malformed.mutations.push_back(malformed.mutations.front());
	assert(throws([&] { encode(malformed, limits); }));
	malformed = first;
	malformed.mutations[0].absence_revision.reset();
	assert(throws([&] { encode(malformed, limits); }));
	malformed = first;
	malformed.mutations[0].key = "other:key";
	assert(throws([&] { encode(malformed, limits); }));
	KnobDef opaque;
	opaque.rollout_value = 1;
	opaque.overrides[std::string("a\0b", 3)] = GroupRollout{17};
	auto opaque_command = transaction(4, {{"ns:a", opaque, {}, {}}}, 2);
	auto decoded = decode(encode(opaque_command, limits), limits);
	assert(decoded.mutations[0].value == opaque_command.mutations[0].value);
	assert(state.apply(++index, opaque_command).status == Status::Applied);
	assert(*State::restore(state.checkpoint(), context(), limits).find("ns:a")->value == opaque);
	assert(sizeof(Receipt) <= 128);
}
void incremental_batches() {
	Limits limits;
	limits.keys = 2;
	State original(context(), limits);
	const auto before = original.checkpoint();
	std::vector<Command> commands{open(),
								  transaction(1, {{"ns:a", KnobDef{1}, 0, 0}}),
								  transaction(1, {{"ns:a", KnobDef{1}, 0, 0}}),
								  transaction(2, {{"ns:a", KnobDef{2}, 99, {}}}),
								  transaction(3, {{"ns:b", KnobDef{3}, 0, 1}}),
								  transaction(4, {{"ns:c", KnobDef{4}, 0, 2}})};
	auto expected = original;
	auto results = expected.apply_batch(1, commands, 2);
	assert(results[3].status == Status::Conflict && results[5].status == Status::Capacity);
	auto bytes = encode_batch(commands, limits);
	std::size_t exact_size = batch_framing_bytes(limits);
	for (const auto &command : commands)
		exact_size += 8 + encode(command, limits).size();
	assert(bytes.size() == exact_size && batch_framing_bytes(limits) == 96);
	assert(encode_batch(commands, limits, exact_size) == bytes);
	assert(throws([&] { encode_batch(commands, limits, exact_size - 1); }));
	BatchDecoder decoder(bytes, limits);
	BatchApplication candidate(original, 1, 2, decoder.count());
	while (!decoder.done()) {
		auto work = decoder.next_work();
		assert(work.bytes > 8 && work.mutations <= 1);
		assert(throws([&] { candidate.finish(); }));
		candidate.advance(decoder.next());
		assert(original.checkpoint() == before);
	}
	BatchApplication moved(std::move(candidate));
	assert(throws([&] { candidate.finish(); }));
	auto outcome = moved.finish();
	assert(outcome.results == results && outcome.state.checkpoint() == expected.checkpoint());
	assert(throws([&] { moved.finish(); }));
	BatchDecoder slices(bytes, limits);
	BatchApplication resumable(original, 1, 2, slices.count());
	while (!resumable.done()) {
		if (!resumable.command_pending()) {
			CommandDecoder command(slices.next_bytes(), limits);
			while (!command.done()) {
				CommandWorkBudget budget;
				command.step(budget);
				assert(original.checkpoint() == before);
			}
			resumable.start(command.take());
		}
		CommandWorkBudget budget;
		budget.updates = 1;
		budget.receipts = 1;
		resumable.step(budget);
		assert(original.checkpoint() == before);
	}
	assert(slices.done());
	auto resumed = resumable.finish();
	assert(resumed.results == results && resumed.state.checkpoint() == expected.checkpoint());
	for (const auto &invalid : {bytes.substr(0, bytes.size() - 1), bytes + "trailing"}) {
		BatchDecoder broken(invalid, limits);
		BatchApplication unpublished(original, 1, 2, broken.count());
		assert(throws([&] {
			while (!broken.done())
				unpublished.advance(broken.next());
		}));
		assert(!broken.done() && !unpublished.done());
		assert(throws([&] { broken.next(); }));
		assert(original.checkpoint() == before);
	}
	BatchApplication poisoned(original, 1, 2, 2);
	poisoned.advance(open());
	auto bad = commands[1];
	bad.mutations.push_back(bad.mutations.front());
	assert(throws([&] { poisoned.advance(bad); }));
	assert(throws([&] { poisoned.advance(commands[1]); }));
	assert(throws([&] { poisoned.finish(); }));
	assert(original.checkpoint() == before);
}
void streaming_images() {
	State state(context());
	std::uint64_t index = 1, sequence = 0;
	state.apply(index, open());
	for (int batch = 0; batch < 40; ++batch) {
		std::vector<Mutation> mutations;
		for (int key = 0; key < 128; ++key)
			mutations.push_back({"ns:key" + std::to_string(batch * 128 + key), KnobDef{key}, {}, {}});
		assert(state.apply(++index, transaction(++sequence, std::move(mutations))).status == Status::Applied);
	}
	auto bytes = state.checkpoint();
	for (std::size_t rows : {std::size_t{1}, std::size_t{128}}) {
		for (std::size_t fragment : {std::size_t{1}, std::size_t{73}, std::size_t{65536}}) {
			ImageDecoder decoder(context());
			std::size_t offset = 0;
			while (!decoder.finished()) {
				if (decoder.needs_input()) {
					auto count = std::min(fragment, bytes.size() - offset);
					decoder.feed(std::string_view(bytes).substr(offset, count), offset + count == bytes.size());
					offset += count;
				}
				decoder.step(rows);
			}
			auto recovered = decoder.take();
			assert(decoder.finished() && !decoder.needs_input());
			decoder.step(1);
			assert(!recovered.reclamation_pending());
			assert(recovered.checkpoint() == bytes);
			assert(recovered.retained_nodes() < recovered.size() + 1024);
		}
	}
	assert(throws([&] { State::restore(bytes + "trailing", context()); }));
	ImageDecoder invalid(context());
	std::size_t offset = 0;
	assert(throws([&] {
		while (!invalid.finished()) {
			if (invalid.needs_input()) {
				auto count = std::min<std::size_t>(65536, bytes.size() - 1 - offset);
				invalid.feed(std::string_view(bytes).substr(offset, count),
							 offset + count == bytes.size() - 1);
				offset += count;
			}
			invalid.step();
		}
	}));
	auto retired = invalid.discard();
	assert(!invalid.needs_input() && !invalid.finished());
	assert(throws([&] { invalid.step(); }));
	assert(throws([&] { invalid.feed({}); }));
	assert(retired.retained_nodes() >= state.size());
	while (retired.reclamation_pending()) {
		auto before = retired.retained_nodes();
		retired.collect(1);
		assert(before - retired.retained_nodes() <= 3);
	}
	assert(retired.retained_nodes() == 0);

	// The image header stores revision after the context, limits, index and term.
	auto exhausted = bytes;
	for (std::size_t i = 152; i < 160; ++i)
		exhausted[i] = static_cast<char>(255);
	auto recovered = State::restore(exhausted, context());
	auto outcome = recovered.apply(++index, transaction(++sequence, {{"ns:key0", KnobDef{-1}, {}, {}}}));
	assert(outcome.status == Status::Exhausted);
	assert(recovered.find("ns:key0")->revision == state.find("ns:key0")->revision);
	assert(recovered.lookup("writer", 1, sequence, {}) == outcome);
	assert(State::restore(recovered.checkpoint(), context()).lookup("writer", 1, sequence, {}) == outcome);
}

void registry_and_generation_limits() {
	Limits limits;
	limits.producers = 1;
	limits.namespaces = 1;
	State state(context(), limits);
	assert(state.apply(1, open()).status == Status::Applied);
	auto other = open();
	other.producer = "other";
	assert(state.apply(2, other).status == Status::Capacity);
	assert(state.apply(3, transaction(1, {{"ns:key", KnobDef{1}, {}, {}}})).status == Status::Applied);
	auto next = transaction(2, {{"other:key", KnobDef{2}, {}, {}}});
	next.name_space = "other";
	assert(state.apply(4, next).status == Status::Capacity);
	assert(state.apply(5, transaction(3, {{"ns:key", std::nullopt, {}, {}}})).status == Status::Applied);
	next.sequence = 4;
	assert(state.apply(6, next).status == Status::Capacity); // Empty namespace retains its slot.
	State session(context(), limits);
	session.apply(1, open());
	auto image = session.checkpoint();
	auto position = image.find("writer");
	assert(position != std::string::npos);
	auto generation = position + 6;
	for (std::size_t i = 0; i < 8; ++i)
		image[generation + i] = static_cast<char>(255);
	auto restored = State::restore(image, context(), limits);
	auto rotate = open(std::numeric_limits<std::uint64_t>::max(), 'b');
	assert(restored.apply(2, rotate).status == Status::Exhausted);
	assert(restored.producer("writer")->generation == std::numeric_limits<std::uint64_t>::max());
	image = session.checkpoint();
	image[152] = 1; // Nonzero revision with an empty root is legal.
	auto decoder = ImageDecoder(context(), limits);
	decoder.feed(image, true);
	decoder.step(1);
	auto retired = decoder.discard();
	while (retired.reclamation_pending())
		retired.collect(1);
}

void concurrent_cas() {
	State state(context());
	auto first = open();
	auto second = open();
	second.producer = "second";
	state.apply(1, first);
	state.apply(2, second);
	auto a = transaction(1, {{"ns:a", KnobDef{1}, {}, {}}, {"ns:b", KnobDef{2}, {}, {}}});
	assert(state.apply(3, a).revision == 1);
	auto b = transaction(1, {{"ns:a", KnobDef{1}, 1, {}}, {"ns:b", KnobDef{3}, 1, {}}});
	b.producer = "second";
	assert(state.apply(4, b).revision == 2);
	assert(state.find("ns:a")->revision == 1 && state.find("ns:b")->revision == 2);
	auto stale = transaction(2, {{"ns:a", KnobDef{4}, 1, {}}, {"ns:b", KnobDef{5}, 1, {}}});
	assert(state.apply(5, stale).status == Status::Conflict);
	assert(state.find("ns:a")->revision == 1 && state.revision() == 2);
	auto before = state.checkpoint();
	assert(throws([&] { state.apply(std::numeric_limits<std::uint64_t>::max(), a); }));
	assert(state.checkpoint() == before);
}

template <class F> std::string refusal(F &&f) {
	try {
		f();
	} catch (const std::exception &error) {
		return error.what();
	}
	return {};
}
// Replays one group as a node does: each command decodes and applies under the group's limits.
BatchResult replay(const State &state, std::uint64_t index, std::string_view group) {
	BatchDecoder decoder(group, state.limits());
	BatchApplication application(state, index, 1, decoder.count());
	while (!application.done()) {
		if (!application.command_pending()) {
			CommandDecoder command(decoder.next_bytes(), decoder.limits(), state.context());
			while (!command.done()) {
				CommandWorkBudget budget;
				command.step(budget);
			}
			application.start(command.take());
		}
		CommandWorkBudget budget;
		application.step(budget);
	}
	return application.finish();
}
BatchResult administer(const State &state, std::uint64_t index, std::string_view entry) {
	AdministrativeApplication application(state, index, 1, decode_administrative(entry, state.limits()),
										  recorded_limits(entry, state.limits()));
	while (!application.done()) {
		CommandWorkBudget budget;
		application.step(budget);
	}
	return application.finish();
}
// D141: a raise at a restart keeps every recorded entry's outcome; lowering refuses, naming the field.
void restart_raise() {
	Limits old;
	old.keys = 2;
	auto raised = old;
	raised.keys = 4;
	raised.state_bytes = 192 * 1024 * 1024;
	raised.image_bytes = 512 * 1024 * 1024;
	const auto full = transaction(2, {{"ns:c", KnobDef{3}, {}, {}}});
	const std::vector<std::string> log{
		encode_batch({open()}, old), encode_batch({transaction(1, {{"ns:a", KnobDef{1}, {}, {}}, {"ns:b", KnobDef{2}, {}, {}}})}, old),
		encode_batch({full}, old)};
	auto run = [&](State state, const std::vector<std::string> &groups) {
		std::vector<Result> results;
		std::uint64_t index = 0;
		for (const auto &group : groups) {
			auto outcome = replay(state, ++index, group);
			state = std::move(outcome.state);
			results.push_back(outcome.results.front());
		}
		return std::pair{std::move(state), std::move(results)};
	};
	auto [recorded, expected] = run(State(context(), old), log);
	assert(expected[2].status == Status::Capacity && recorded.size() == 2);
	// A1: replayed under the raised configuration, the group that failed at the old ceiling fails again.
	auto [replayed, results] = run(State(context(), raised), log);
	assert(results == expected && replayed.size() == 2 && replayed.limits() == raised);
	assert(replayed.lookup("writer", 1, 2, {}).status == Status::Capacity);
	// A1: a group that failed Capacity on state_bytes replays with the same result once it rises.
	Limits small;
	small.request_bytes = 512;
	small.definition_bytes = 256;
	small.state_bytes = 512;
	auto roomier = small;
	roomier.state_bytes = 4096;
	auto wide = [](std::uint64_t sequence, char fill) {
		return transaction(sequence, {{"ns:" + std::string(197, fill), KnobDef{1}, {}, {}}});
	};
	const std::vector<std::string> sized{encode_batch({open()}, small), encode_batch({wide(1, 'a')}, small),
										 encode_batch({wide(2, 'b')}, small), encode_batch({wide(3, 'c')}, small)};
	auto [bounded, bounded_results] = run(State(context(), small), sized);
	assert(bounded_results[3].status == Status::Capacity && bounded.size() == 2);
	auto [roomy, roomy_results] = run(State(context(), roomier), sized);
	assert(roomy_results == bounded_results && roomy.size() == 2);
	auto fitted = replay(roomy, 5, encode_batch({wide(4, 'c')}, roomier));
	assert(fitted.results.front().status == Status::Applied && fitted.state.size() == 3);
	// A3: a retry of the pre-raise sequence, now proposed under the raised limits, returns its receipt.
	assert(digest(full, old) == digest(full, raised));
	auto retried = replay(replayed, 4, encode_batch({full}, raised));
	assert(retried.results.front() == expected[2] && retried.state.size() == 2);
	// New groups carry the raised limits and grow past the old ceiling.
	auto grown = replay(retried.state, 5, encode_batch({transaction(3, {{"ns:c", KnobDef{3}, {}, {}}})}, raised));
	assert(grown.results.front().status == Status::Applied && grown.state.size() == 3);

	// A2: an image recorded under the old limits recovers under the raised ones, which it then records.
	const auto image = recorded.checkpoint();
	auto restored = State::restore(image, context(), raised);
	assert(restored.limits() == raised && restored.size() == 2);
	assert(State::restore(restored.checkpoint(), context(), raised).checkpoint() == restored.checkpoint());
	assert(replay(restored, 4, encode_batch({full}, raised)).results.front() == expected[2]);
	// Lowered or changed limits refuse every recorded image, group and administrative entry, naming the field.
	auto lowered = old;
	lowered.keys = 1;
	assert(refusal([&] { State::restore(image, context(), lowered); }) ==
		   "authority application_limits.keys 1 is below the recorded 2; limits only rise");
	assert(refusal([&] { State::restore(restored.checkpoint(), context(), old); }) ==
		   "authority application_limits.keys 2 is below the recorded 4; limits only rise");
	auto narrower = raised;
	narrower.image_bytes = old.image_bytes;
	assert(refusal([&] { State::restore(restored.checkpoint(), context(), narrower); }) ==
		   "authority application_limits.image_bytes 268435456 is below the recorded 536870912; limits only rise");
	auto changed = raised;
	++changed.mutations;
	assert(refusal([&] { State::restore(image, context(), changed); }) ==
		   "authority application_limits.mutations 129 differs from the recorded 128; only keys, state_bytes and "
		   "image_bytes rise at a restart");
	lowered = raised;
	lowered.state_bytes = old.state_bytes - 1;
	assert(refusal([&] { (void)BatchDecoder(log[1], lowered); }).starts_with("authority application_limits.state_bytes"));
	assert(recorded_limits(log[1], raised) == old);
	for (auto field : {&Limits::keys, &Limits::state_bytes, &Limits::image_bytes}) {
		auto raised_one = old;
		raised_one.*field *= 2;
		admit_limits(old, raised_one);
		assert(throws([&] { admit_limits(raised_one, old); }));
	}

	// A2: an administrative entry decides under the limits it carries. Each policy alone writes
	// files a fetch carries, but files written across the change outgrow the old image bound.
	LayoutPolicy previous, next;
	previous.alpha_num = 4;
	previous.alpha_den = 1;
	next.seal_bytes = 200 * 1024 * 1024;
	assert(history::file_bytes(old, previous) <= history::fetch_bytes(old) &&
		   history::file_bytes(old, next) <= history::fetch_bytes(old) &&
		   history::file_bytes(old, next, previous) > history::fetch_bytes(old) &&
		   history::file_bytes(raised, next, previous) <= history::fetch_bytes(raised));
	AdministrativeCommand enable{context(), AdministrativeKind::EnablePositions, {}, {}, {}, previous};
	enable.nonce[0] = 'n';
	AdministrativeCommand layout{context(), AdministrativeKind::SetLayout, {}, {}, {}, next};
	State positioned(context(), old);
	assert(positioned.administer(1, enable).status == Status::Applied);
	const auto recorded_layout = encode(layout, old);
	assert(recorded_limits(recorded_layout, raised) == old && decode_administrative(recorded_layout, raised) == layout);
	const auto at_old = administer(positioned, 2, recorded_layout).results.front();
	assert(at_old.status == Status::Conflict);
	auto upgraded = State::restore(positioned.checkpoint(), context(), raised);
	assert(administer(upgraded, 2, recorded_layout).results.front() == at_old);
	auto relayout = administer(upgraded, 2, encode(layout, raised));
	assert(relayout.results.front().status == Status::Applied && relayout.state.pending_policy() == next);
	assert(refusal([&] { decode_administrative(encode(layout, raised), old); })
			   .starts_with("authority application_limits.keys 2 is below the recorded 4"));
}
// D262: an open issues the generation after every one issued to any producer, on both application
// paths, so no state file of one producer addresses another's session; the counter and each session's
// fenced generation survive an image, and an image of the earlier format (DTAIMG03) is refused.
void unique_generations() {
	State whole(context()), bounded(context());
	std::uint64_t index = 0;
	auto both = [&](const Command &command) {
		++index;
		auto result = whole.apply(index, command);
		assert(applied(bounded, index, command) == result && bounded.checkpoint() == whole.checkpoint());
		return result;
	};
	auto named = [](const char *producer, std::uint64_t expected, char nonce) {
		auto c = open(expected, nonce);
		c.producer = producer;
		return c;
	};
	auto first = both(open());
	assert(first.status == Status::Applied && first.generation == 1 && whole.last_generation() == 1);
	auto renamed = both(named("renamed", 0, 'r'));
	assert(renamed.status == Status::Applied && renamed.generation == 2 && whole.last_generation() == 2);
	auto replay = both(named("renamed", 0, 'r'));
	assert(replay.status == Status::Applied && replay.generation == 2 && whole.last_generation() == 2);
	auto other_fence = both(named("renamed", 1, 'r')); // the nonce, but not the generation it fenced
	assert(other_fence.status == Status::FencedSession && whole.producer("renamed")->generation == 2);
	auto old_body = transaction(1, {{"ns:a", KnobDef{1}, {}, {}}}, 1); // the writer's session's body
	old_body.producer = "renamed";
	assert(both(old_body).status == Status::FencedSession && whole.revision() == 0 && !whole.find("ns:a"));
	auto own = transaction(1, {{"ns:a", KnobDef{1}, {}, {}}}, 2);
	own.producer = "renamed";
	assert(both(own).status == Status::Applied && whole.revision() == 1);
	Command close = open();
	close.kind = Kind::Close;
	close.generation = 1;
	close.nonce = {};
	assert(both(close).status == Status::Applied);
	auto reopened = both(open(1, 'b'));
	assert(reopened.status == Status::Applied && reopened.generation == 3 &&
		   whole.producer("writer")->previous == 1);
	assert(both(transaction(1, {{"ns:b", KnobDef{2}, {}, {}}}, 1)).status == Status::FencedSession);
	auto bytes = whole.checkpoint();
	assert(bytes.starts_with("DTAIMG04"));
	auto restored = State::restore(bytes, context());
	assert(restored.last_generation() == 3 && restored.checkpoint() == bytes);
	auto reopen_again = open(1, 'b');
	assert(restored.apply(index + 1, reopen_again).generation == 3); // the replay, by the image's `previous`
	auto third = named("third", 0, 't');
	assert(restored.apply(index + 2, third).generation == 4);
	// The counter is the eight bytes before the producer count and the first producer's name.
	auto counter = bytes.find("renamed") - 24;
	auto patched = [&](std::uint64_t value) {
		auto image = bytes;
		for (unsigned i = 0; i < 8; ++i)
			image[counter + i] = static_cast<char>(value >> (i * 8));
		return image;
	};
	assert(refusal([&] { State::restore(patched(2), context()); }) == "invalid producer generation");
	auto spent = State::restore(patched(std::numeric_limits<std::uint64_t>::max()), context());
	auto spent_bounded = spent;
	assert(spent.apply(index + 1, third).status == Status::Exhausted && !spent.producer("third"));
	assert(applied(spent_bounded, index + 1, third).status == Status::Exhausted &&
		   !spent_bounded.producer("third"));
	auto earlier = bytes;
	earlier.replace(0, 8, "DTAIMG03");
	assert(refusal([&] { State::restore(earlier, context()); }) == "foreign application image");
	// Two producers opening in one entry: the counter carries between its commands on every path.
	const std::vector<Command> pair{open(), named("second", 0, 's')};
	auto issued = [](const std::vector<Result> &results) {
		return results.size() == 2 && results[0].status == Status::Applied && results[0].generation == 1 &&
			   results[1].status == Status::Applied && results[1].generation == 2;
	};
	State batched(context());
	assert(issued(batched.apply_batch(1, pair)) && batched.last_generation() == 2);
	BatchApplication advanced(State(context()), 1, 1, pair.size());
	for (const auto &command : pair)
		advanced.advance(command);
	auto advanced_outcome = advanced.finish();
	assert(issued(advanced_outcome.results) && advanced_outcome.state.checkpoint() == batched.checkpoint());
	BatchApplication stepped(State(context()), 1, 1, pair.size());
	for (const auto &command : pair) {
		auto encoded = encode(command);
		CommandDecoder decoder(encoded);
		while (!decoder.done()) {
			CommandWorkBudget budget;
			decoder.step(budget);
		}
		stepped.start(decoder.take());
		while (stepped.command_pending()) {
			CommandWorkBudget budget;
			stepped.step(budget);
		}
	}
	auto stepped_outcome = stepped.finish();
	assert(issued(stepped_outcome.results) && stepped_outcome.state.checkpoint() == batched.checkpoint());
}
} // namespace
int main() {
	restart_raise();
	trees();
	deferred_values();
	integer_targeting();
	command_continuations();
	command_encoding();
	prepared_proposals();
	bounded_applications();
	incremental_batches();
	streaming_images();
	semantics();
	request_identities();
	unique_generations();
	std::cout << "authority state histories passed\n";
}

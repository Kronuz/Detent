#include "history_format.hh"
#include "node.hh"
#include "prepared.hh"
#include <cassert>
#include <completion/posix.h>
#include <filesystem>
#include <iostream>
#include <limits>
#include <map>
#include <sys/stat.h>
#include <type_traits>
#include <unistd.h>

using namespace detent::authority;
using namespace kronuz::consensus;
namespace {
bool completion_storage = false;
Context context() {
	Context c;
	c.cluster[0] = 'c';
	c.group[0] = 'g';
	c.epoch[0] = 'e';
	return c;
}
NodeOptions options() {
	NodeOptions o;
	o.scheduling.async_storage = completion_storage;
	o.context = context();
	o.configuration.cluster = o.context.cluster;
	o.configuration.configuration[0] = 'v';
	o.configuration.local = 1;
	o.configuration.voters = {1};
	o.consensus.log_bytes = 4 * 1024 * 1024;
	o.consensus.log_entries = 128;
	o.application.producers = 16;
	o.application.namespaces = 64;
	o.application.image_bytes = 4 * 1024 * 1024;
	o.application.state_bytes = 2 * 1024 * 1024;
	return o;
}
Command open() {
	Command c;
	c.context = context();
	c.kind = Kind::Open;
	c.producer = "p";
	c.nonce[0] = 'n';
	return c;
}
Command transaction(std::uint64_t sequence, int value) {
	Command c;
	c.context = context();
	c.producer = "p";
	c.generation = 1;
	c.sequence = sequence;
	c.name_space = "ns";
	c.mutations.push_back({"ns:key", detent::KnobDef{value}, {}, {}});
	return c;
}
std::vector<Completion> pump(Node &node, unsigned limit = 200) {
	std::vector<Completion> completed;
	static std::uint64_t clock = 0;
	for (unsigned i = 0; i < limit; ++i) {
		node.service({clock += 10, Timing{}.election_min});
		if (auto job = node.worker().take_io_operation()) {
			kronuz::journal::drive_synchronously(*job);
		}
		auto actions = node.take_network_actions();
		for (const auto &action : actions) {
			assert(!std::holds_alternative<Fenced>(action) && !std::holds_alternative<Send>(action));
		}
		auto results = node.take_completions();
		for (auto &result : results) {
			completed.push_back(std::move(result));
		}
		assert(!node.worker().fenced());
	}
	return completed;
}
template <class C> void submit(Node &node, std::uint64_t request, const C &c) {
	for (unsigned i = 0; i < 200; ++i) {
		SubmitResult result;
		if constexpr (std::is_same_v<C, AdministrativeCommand>)
			result = node.propose_administrative(request, c);
		else
			result = node.propose(request, {c});
		if (result == SubmitResult::Accepted) {
			return;
		}
		assert(result == SubmitResult::Busy || result == SubmitResult::Pressure);
		pump(node, 1);
	}
	assert(false);
}
std::string refusal(const NodeOptions &profile) {
	try { validate_node_options(profile); }
	catch (const std::invalid_argument &error) { return error.what(); }
	return {};
}
std::uint64_t funding_requirement(const NodeOptions &profile) {
	const auto &policy = profile.scheduling.retained;
	return profile.application.image_bytes + checkpoint_detail::encoded_bound({policy.log_entries, policy.log_bytes}) + 4096;
}
void retained_envelope_defaults() {
	const kronuz::consensus::Limits defaults;
	const auto policy = NodeOptions{}.scheduling.retained;
	assert(policy.command_bytes == defaults.command_bytes && policy.log_bytes == defaults.log_bytes &&
		   policy.log_entries == defaults.log_entries && policy.batch_bytes == defaults.rpc_bytes &&
		   policy.batch_entries == defaults.rpc_entries);
	// The test profile lowers the operating log bound; the envelope stays at the defaults.
	const auto profile = options();
	assert(profile.consensus.log_bytes < policy.log_bytes && profile.scheduling.retained == policy);
	assert(funding_requirement(NodeOptions{}) == 336931316);
	assert(refusal(profile).empty());
}
void retained_funding(const std::filesystem::path &directory) {
	std::filesystem::create_directories(directory);
	assert(::chmod(directory.c_str(), 0700) == 0);
	auto profile = options();
	const auto required = funding_requirement(profile);
	const auto suffix = required - profile.application.image_bytes - 4096;
	assert(suffix == 68491764 && required == 72690164);
	// The boundary: the pool that funds the image, the envelope's suffix and 4096 bytes starts, one byte less does not.
	profile.storage.replacement_pool.logical_bytes = required;
	assert(refusal(profile).empty());
	{ Node node(std::make_unique<kronuz::journal::PosixIO>(directory, kronuz::journal::PosixIOOptions{kronuz::journal::FlushMode::full}), profile); }
	profile.storage.replacement_pool.logical_bytes = required - 1;
	assert(refusal(profile) ==
		   "authority runtime cannot fund configured limits: the replacement pool holds 72690163 bytes but "
		   "the application image (4194304) + the encoded retained suffix (68491764) + the publication "
		   "allowance (4096) need 72690164, short by 1 byte; raise journal_limits.replacement_bytes, or lower "
		   "application_limits.image_bytes or retained_state.log_bytes and log_entries");
	std::filesystem::remove_all(directory);
	std::filesystem::create_directories(directory);
	assert(::chmod(directory.c_str(), 0700) == 0);
	bool refused = false;
	try { Node node(std::make_unique<kronuz::journal::PosixIO>(directory, kronuz::journal::PosixIOOptions{kronuz::journal::FlushMode::full}), profile); }
	catch (const std::invalid_argument &) { refused = true; }
	assert(refused && std::filesystem::is_empty(directory));
	// A larger envelope raises the requirement by its extra suffix bytes and entries.
	profile = options();
	profile.scheduling.retained.log_bytes *= 2;
	profile.scheduling.retained.log_entries *= 2;
	profile.storage.replacement_pool.logical_bytes = funding_requirement(profile);
	assert(refusal(profile).empty() && funding_requirement(profile) - required == 67108864 + 65536 * 21);
	--profile.storage.replacement_pool.logical_bytes;
	assert(refusal(profile).find("short by 1 byte;") != std::string::npos);
	// A pool that fits the operating suffix alone is refused.
	profile = options();
	profile.storage.replacement_pool.logical_bytes = profile.application.image_bytes +
		checkpoint_detail::maximum_size(profile.consensus) + 4096;
	assert(profile.storage.replacement_pool.logical_bytes < required && !refusal(profile).empty());
	// Sums past 64 bits are refused with a lower bound.
	profile = options();
	profile.storage.replacement_pool.logical_bytes = UINT64_MAX;
	profile.application.image_bytes = std::numeric_limits<std::size_t>::max() - 2048;
	assert(refusal(profile).find("need more than 18446744073709551615, short by more than 0 bytes;") !=
		   std::string::npos);
	std::filesystem::remove_all(directory);
}
void retained_validation() {
	auto reduce = [](auto field, std::size_t value) {
		auto profile = options();
		profile.scheduling.retained.*field = value;
		return refusal(profile);
	};
	using Policy = kronuz::consensus::RetainedStatePolicy;
	const auto profile = options();
	// Each bound is accepted at its operating limit and refused one below, at zero and above its ceiling.
	struct Case { const char *name; std::size_t Policy::*field; std::size_t operating, ceiling; };
	for (const auto &bound : {Case{"command_bytes", &Policy::command_bytes, profile.consensus.command_bytes, ceilings.command_bytes},
							  Case{"log_bytes", &Policy::log_bytes, profile.consensus.log_bytes, ceilings.log_bytes},
							  Case{"log_entries", &Policy::log_entries, profile.consensus.log_entries, ceilings.log_entries},
							  Case{"batch_bytes", &Policy::batch_bytes, profile.consensus.rpc_bytes, ceilings.rpc_bytes},
							  Case{"batch_entries", &Policy::batch_entries, profile.consensus.rpc_entries, ceilings.rpc_entries}}) {
		const std::string field = std::string("retained_state.") + bound.name;
		assert(reduce(bound.field, bound.operating).empty());
		assert(reduce(bound.field, bound.operating - 1) == "authority " + field + " " +
			   std::to_string(bound.operating - 1) + " is below the operating limit " +
			   std::to_string(bound.operating) + "; raise " + field);
		assert(reduce(bound.field, 0) == "authority " + field + " 0 is outside 1 to " + std::to_string(bound.ceiling));
		assert(reduce(bound.field, bound.ceiling + 1) == "authority " + field + " " +
			   std::to_string(bound.ceiling + 1) + " is outside 1 to " + std::to_string(bound.ceiling));
	}
}
void retained_application_range(const std::filesystem::path &directory, bool invalid_middle,
								bool grouped = false, bool backlog = false, unsigned lowered = 0) {
	struct Cleanup {
		std::filesystem::path directory;
		~Cleanup() { std::filesystem::remove_all(directory); }
	} cleanup{directory};
	std::filesystem::create_directories(directory);
	assert(::chmod(directory.c_str(), 0700) == 0);
	auto profile = options();
	if (lowered == 1) {
		profile.application.request_bytes = 1024;
		profile.application.definition_bytes = 1024;
	}
	if (backlog) {
		profile.consensus.log_entries = 64;
		profile.consensus.rpc_entries = 4;
	}
	const std::uint64_t through = invalid_middle ? 5 : (grouped ? 3 : 32);
	{
		kronuz::journal::PosixIO io(directory, kronuz::journal::PosixIOOptions{kronuz::journal::FlushMode::full});
		kronuz::journal::Journal journal(io, 4 * 1024 * 1024);
		kronuz::journal::Identity identity{};
		identity[0] = 'r';
		journal.create(identity);
		journal.append_batch(encode_initialization(profile.configuration));
		std::vector<Entry> entries{{1, 1, EntryKind::NoOp, {}}};
		entries.push_back({2, 1, EntryKind::Command,
						   encode_batch({open()}, profile.application, profile.consensus.command_bytes)});
		for (std::uint64_t index = 3; index <= through; ++index) {
			auto bytes = invalid_middle && index == 4
							 ? std::string("invalid application entry")
							 : encode_batch({transaction(index - 2, static_cast<int>(index))},
											profile.application, profile.consensus.command_bytes);
			if (grouped) {
				std::vector<Command> commands;
				for (unsigned sequence = 1; sequence <= 32; ++sequence)
					commands.push_back(transaction(sequence, static_cast<int>(sequence)));
				bytes = encode_batch(commands, profile.application, profile.consensus.command_bytes);
				if (lowered == 1)
					assert(bytes.size() > 2048);
			}
			entries.push_back({index, 1, EntryKind::Command, std::move(bytes)});
		}
		if (backlog) {
			journal.append_batch(encode_storage_batch({HardState{1, 1, 0}, {}}));
			for (std::size_t offset = 0; offset < entries.size(); offset += profile.consensus.rpc_entries) {
				auto end = std::min(entries.size(), offset + profile.consensus.rpc_entries);
				std::vector<Entry> chunk(entries.begin() + offset, entries.begin() + end);
				journal.append_batch(
					encode_storage_batch({{}, LogMutation{chunk.front().index, std::move(chunk)}}));
			}
			journal.append_batch(encode_storage_batch({HardState{1, 1, through}, {}}));
		} else {
			journal.append_batch(
				encode_storage_batch({HardState{1, 1, through}, LogMutation{1, std::move(entries)}}));
		}
	}
	// Historical groups written under a larger command limit stay readable after the limit drops.
	if (lowered == 1)
		profile.consensus.command_bytes = 2048;
	// Fewer operating entries than the stored log hold: the envelope still recovers it.
	if (lowered >= 4) {
		profile.consensus.log_entries = 4;
		profile.consensus.control_entries = 1;
		profile.consensus.rpc_entries = 4;
	}
	if (lowered == 5) {
		// An explicit envelope below the stored history refuses recovery and leaves the store untouched.
		profile.scheduling.retained.log_entries = 4;
		profile.scheduling.retained.batch_entries = 4;
		auto sizes = [&] {
			std::map<std::string, std::uintmax_t> result;
			for (const auto &entry : std::filesystem::recursive_directory_iterator(directory))
				if (entry.is_regular_file()) result[entry.path().string()] = entry.file_size();
			return result;
		};
		const auto before = sizes();
		bool refused = false;
		{
			Node node(std::make_unique<kronuz::journal::PosixIO>(directory, kronuz::journal::PosixIOOptions{kronuz::journal::FlushMode::full}), profile);
			try { node.recover(); }
			catch (const std::exception &error) { refused = true; std::cerr << "recover: " << error.what() << "\n"; }
		}
		assert(refused && sizes() == before);
		return;
	}
	Node node(std::make_unique<kronuz::journal::PosixIO>(directory, kronuz::journal::PosixIOOptions{kronuz::journal::FlushMode::full}), profile);
	node.recover();
	while (!node.worker().ready()) {
		node.service({0, Timing{}.election_min});
		if (auto job = node.worker().take_io_operation())
			kronuz::journal::drive_synchronously(*job);
		node.take_network_actions();
	}
	node.start();
	assert(node.state().applied_index() == 0);
	unsigned unpublished_turns = 0;
	bool early_capture = false;
	for (unsigned turn = 0; turn < 128 && !node.worker().fenced(); ++turn) {
		auto before = node.state().applied_index();
		// read() calls drain(), but cannot advance the application slot.
		(void)node.read(1000 + turn);
		assert(node.state().applied_index() == before);
		node.service({invalid_middle || backlog ? 0u : Timing{}.election_min, Timing{}.election_min});
		if (auto job = node.worker().take_io_operation())
			kronuz::journal::drive_synchronously(*job);
		assert(node.state().applied_index() <= before + 1);
		early_capture |= node.checkpoint_busy() && node.state().applied_index() < through;
		if (grouped && before == 2 && node.state().applied_index() == 2) {
			++unpublished_turns;
			assert(node.state().revision() == 0 && !node.state().find("ns:key"));
			assert(node.state().lookup("p", 1, 1, {}).status == Status::SequenceGap);
		}

		// Retain host output for ownership tests; backlog must permit new ranges.
		if (backlog || lowered >= 4)
			node.take_network_actions();
		if (node.state().applied_index() >= through)
			break;
	}
	if (invalid_middle) {
		assert(node.worker().fenced());
		assert(node.state().applied_index() == 3 && node.state().revision() == 1);
	} else {
		assert(!node.worker().fenced() && node.state().applied_index() == through);
		assert(node.state().revision() == (grouped ? 32 : through - 2));
		if (grouped)
			assert(unpublished_turns >= 3);
		node.take_network_actions();
		if (backlog) {
			assert(early_capture);
			assert(node.checkpoint_policy().captured_boundary > 0 &&
				   node.checkpoint_policy().captured_boundary < through);
			pump(node, 300);
			assert(node.worker().base_index() > 0 && node.checkpoint_policy().published_boundary > 0);
		} else
			pump(node, 20);
		assert(node.worker().applied_index() >= through);
	}
}
// D141: voters restarted with raised limits replay every entry under the limits it carries.
void restart_raise(const std::filesystem::path &directory) {
	struct Cleanup {
		std::filesystem::path directory;
		~Cleanup() { std::filesystem::remove_all(directory); }
	} cleanup{directory};
	std::filesystem::create_directories(directory);
	assert(::chmod(directory.c_str(), 0700) == 0);
	auto old = options();
	old.application.keys = 2;
	auto raised = old;
	raised.application.keys = 4;
	raised.application.state_bytes = 3 * 1024 * 1024;
	auto keyed = [](std::uint64_t sequence, const char *key) {
		auto command = transaction(sequence, static_cast<int>(sequence));
		command.mutations.front().key = key;
		return command;
	};
	{
		Node node(std::make_unique<kronuz::journal::PosixIO>(directory, kronuz::journal::PosixIOOptions{kronuz::journal::FlushMode::full}), old);
		Identity id{};
		id[0] = 'k';
		node.create(id);
		pump(node);
		node.start();
		pump(node);
		submit(node, 1, open());
		pump(node);
		submit(node, 2, keyed(1, "ns:a"));
		pump(node);
		submit(node, 3, keyed(2, "ns:b"));
		pump(node);
		// The image records the old limits; the group that fails stays in the log tail.
		assert(node.checkpoint());
		pump(node);
		assert(!node.checkpoint_busy() && node.worker().base_index() == node.state().applied_index());
		submit(node, 4, keyed(3, "ns:c"));
		auto full = pump(node);
		assert(full.size() == 1 && full[0].results[0].status == Status::Capacity && node.state().size() == 2);
	}
	{
		Node node(std::make_unique<kronuz::journal::PosixIO>(directory, kronuz::journal::PosixIOOptions{kronuz::journal::FlushMode::full}), raised);
		node.recover();
		pump(node);
		node.start();
		pump(node);
		assert(node.worker().role() == Role::Leader);
		assert(node.state().limits() == raised.application);
		// A1: the group that failed at the old ceiling replays with the same result.
		assert(node.state().size() == 2 && !node.state().find("ns:c") &&
			   node.state().lookup("p", 1, 3, {}).status == Status::Capacity);
		// A3: its retry returns the original receipt; a new sequence grows past the old ceiling.
		submit(node, 5, keyed(3, "ns:c"));
		auto retried = pump(node);
		assert(retried.size() == 1 && retried[0].results[0].status == Status::Capacity && node.state().size() == 2);
		submit(node, 6, keyed(4, "ns:c"));
		pump(node);
		submit(node, 7, keyed(5, "ns:d"));
		auto grown = pump(node);
		assert(grown.size() == 1 && grown[0].results[0].status == Status::Applied && node.state().size() == 4);
		assert(node.checkpoint());
		pump(node);
		assert(!node.checkpoint_busy() && node.worker().base_index() == node.state().applied_index());
	}
	// A2: a voter restarted below the recorded limits refuses to start and names the field.
	auto lowered = raised;
	lowered.application.keys = 3;
	Node node(std::make_unique<kronuz::journal::PosixIO>(directory, kronuz::journal::PosixIOOptions{kronuz::journal::FlushMode::full}), lowered);
	std::string reason;
	try {
		node.recover();
	} catch (const std::invalid_argument &error) {
		reason = error.what();
	}
	assert(reason == "authority application_limits.keys 3 is below the recorded 4; limits only rise");
}
// D141: an administrative entry replays under the limits it carries; a raise under which the
// group's layout policy writes history files above a peer fetch refuses to start, naming image_bytes.
void restart_raise_layout(const std::filesystem::path &directory) {
	struct Cleanup {
		std::filesystem::path directory;
		~Cleanup() { std::filesystem::remove_all(directory); }
	} cleanup{directory};
	std::filesystem::create_directories(directory);
	assert(::chmod(directory.c_str(), 0700) == 0);
	// Each policy alone writes files a fetch carries; files written across the change outgrow the
	// old fetch and fit the raised one.
	LayoutPolicy previous, next;
	previous.seal_bytes = 1;
	previous.alpha_num = 4;
	previous.alpha_den = 1;
	auto old = options();
	old.application.layout = previous;
	auto raised = old;
	raised.application.image_bytes = 32 * 1024 * 1024;
	raised.storage.replacement_pool.logical_bytes = funding_requirement(raised);
	assert(history::file_bytes(old.application, previous) <= history::fetch_bytes(old.application) &&
		   history::file_bytes(old.application, next) <= history::fetch_bytes(old.application) &&
		   history::file_bytes(old.application, next, previous) > history::fetch_bytes(old.application) &&
		   history::file_bytes(raised.application, next, previous) <= history::fetch_bytes(raised.application));
	AdministrativeCommand enable{context(), AdministrativeKind::EnablePositions, {}, {}};
	enable.nonce[0] = 'n';
	const AdministrativeCommand layout{context(), AdministrativeKind::SetLayout, {}, {}, {}, next};
	LayoutPolicy enabled;
	{
		Node node(std::make_unique<kronuz::journal::PosixIO>(directory, kronuz::journal::PosixIOOptions{kronuz::journal::FlushMode::full}), old);
		Identity id{};
		id[0] = 'l';
		node.create(id);
		pump(node);
		node.start();
		pump(node);
		submit(node, 1, enable);
		auto on = pump(node);
		assert(on.size() == 1 && on[0].results[0].status == Status::Applied && node.state().positions_enabled());
		enabled = node.state().policy();
		// The image records the old limits; the SetLayout that fails stays in the log tail.
		assert(node.checkpoint());
		pump(node);
		assert(!node.checkpoint_busy() && node.worker().base_index() > 0);
		submit(node, 2, layout);
		auto refused = pump(node);
		assert(refused.size() == 1 && refused[0].results[0].status == Status::Conflict &&
			   !node.state().pending_policy());
	}
	{
		Node node(std::make_unique<kronuz::journal::PosixIO>(directory, kronuz::journal::PosixIOOptions{kronuz::journal::FlushMode::full}), raised);
		node.recover();
		pump(node);
		node.start();
		pump(node);
		assert(node.worker().role() == Role::Leader && node.state().limits() == raised.application);
		// A2: the SetLayout replays from the log tail with the result it had under the old limits.
		assert(node.state().policy() == enabled && !node.state().pending_policy());
		// The same entry proposed under the raised limits applies.
		submit(node, 3, layout);
		auto applied = pump(node);
		assert(applied.size() == 1 && applied[0].results[0].status == Status::Applied &&
			   node.state().pending_policy());
	}
	// Raising state_bytes without image_bytes would let block files outgrow a peer fetch. The
	// configured layout seeds only an enabling entry, so the default passes construction.
	auto beyond = raised;
	beyond.application.state_bytes = 24 * 1024 * 1024;
	beyond.application.layout = {};
	Node node(std::make_unique<kronuz::journal::PosixIO>(directory, kronuz::journal::PosixIOOptions{kronuz::journal::FlushMode::full}), beyond);
	std::string reason;
	try {
		node.recover();
	} catch (const std::runtime_error &error) {
		reason = error.what();
	}
	assert(reason == "authority application_limits.image_bytes 33554432 is below the 42074367-byte history "
					 "files the group's layout policy writes; raise it with state_bytes");
}
} // namespace
void terminal_state_retirement(const std::filesystem::path &path) {
	struct Cleanup {
		std::filesystem::path path;
		~Cleanup() { std::filesystem::remove_all(path); }
	} cleanup{path};
	std::filesystem::create_directories(path);
	chmod(path.c_str(), 0700);
	Node node(std::make_unique<kronuz::journal::PosixIO>(path, kronuz::journal::PosixIOOptions{kronuz::journal::FlushMode::full}), options());
	Identity id{};
	id[0] = 'T';
	node.create(id);
	pump(node);
	node.start();
	pump(node);
	submit(node, 1, open());
	pump(node);
	auto command = transaction(1, 42);
	command.mutations.clear();
	for (unsigned key = 0; key < 128; ++key) {
		detent::KnobDef value;
		for (unsigned group = 0; group < 31; ++group)
			value.overrides.emplace("group" + std::to_string(group), std::int64_t{1});
		command.mutations.push_back({"ns:k" + std::to_string(key), std::move(value), {}, {}});
	}
	submit(node, 2, command);
	auto results = pump(node, 5000);
	assert(results.size() == 1 && results[0].results[0].status == Status::Applied &&
		   node.state().size() == 128);
	auto revision = node.state().revision();
	node.close();
	node.close();
	assert(node.read(3) == SubmitResult::Busy && node.propose(3, {command}) == SubmitResult::Busy);
	unsigned turns = 0;
	while (!node.drained()) {
		CommandWorkBudget budget;
		budget.bytes = 2048;
		budget.receipts = 1;
		node.retirement_step(budget);
		if (auto original = node.worker().take_io_operation())
			kronuz::journal::drive_synchronously(*original);
		assert(node.state().revision() == revision && ++turns < 50000);
	}
	assert(turns > 128 && node.state().size() == 0 && node.state().retained_nodes() == 0 &&
		   node.state().retired_values() == 0 && node.worker().retired_log_entries() == 0);
	CommandWorkBudget budget;
	node.retirement_step(budget);
	assert(node.drained());
}

void rejected_read_kind(const std::filesystem::path &path) {
	struct Cleanup {
		const std::filesystem::path &path;
		~Cleanup() { std::filesystem::remove_all(path); }
	} cleanup{path};
	std::filesystem::create_directories(path);
	chmod(path.c_str(), 0700);
	auto profile = options();
	profile.configuration.voters = {1, 2, 3};
	Node node(std::make_unique<kronuz::journal::PosixIO>(path, kronuz::journal::PosixIOOptions{kronuz::journal::FlushMode::full}), profile);
	Identity id{};
	id[0] = 'R';
	node.create(id);
	while (!node.worker().ready()) {
		node.service({0, Timing{}.election_min});
		if (auto original = node.worker().take_io_operation())
			kronuz::journal::drive_synchronously(*original);
		node.take_network_actions();
	}
	node.start();
	std::vector<Completion> completed;
	for (unsigned turn = 0; turn != 200; ++turn) {
		node.service({0, Timing{}.election_min});
		if (auto original = node.worker().take_io_operation())
			kronuz::journal::drive_synchronously(*original);
		node.take_network_actions();
	}
	assert(node.read(1) == SubmitResult::Accepted);
	for (unsigned turn = 0; turn != 200 && completed.empty(); ++turn) {
		node.service({0, Timing{}.election_min});
		if (auto original = node.worker().take_io_operation())
			kronuz::journal::drive_synchronously(*original);
		node.take_network_actions();
		completed = node.take_completions();
	}
	assert(completed.size() == 1 && completed[0].read && completed[0].rejection == RejectReason::NotLeader);
	node.close();
	while (!node.drained()) {
		CommandWorkBudget budget;
		node.retirement_step(budget);
		if (auto original = node.worker().take_io_operation())
			kronuz::journal::drive_synchronously(*original);
	}
}

int main(int argc, char **argv) {
	for (unsigned mode : {0u, 1u, 2u}) {
		auto invalid = options();
		if (mode == 0)
			invalid.consensus.command_bytes = 103;
		else if (mode == 1)
			invalid.application.request_bytes = std::numeric_limits<std::size_t>::max();
		else {
			invalid.storage.replacement_pool.logical_bytes = UINT64_MAX;
			invalid.application.image_bytes = std::numeric_limits<std::size_t>::max() - 2048;
		}
		bool refused = false;
		try { validate_node_options(invalid); }
		catch (const std::invalid_argument &) { refused = true; }
		assert(refused);
	}

	completion_storage = argc == 2 && std::string_view(argv[1]) == "--completion-storage";
	auto path = std::filesystem::current_path() / ".scratch" / ("authority-node-" + std::to_string(getpid()));
	std::filesystem::create_directories(path);
	chmod(path.c_str(), 0700);
	retained_envelope_defaults();
	retained_validation();
	retained_funding(path / "retained-funding");
	rejected_read_kind(path / "rejected-read");
	terminal_state_retirement(path / "terminal-state");
	retained_application_range(path / "retained-application", false);
	retained_application_range(path / "failed-application", true);
	retained_application_range(path / "grouped-application", false, true);
	retained_application_range(path / "lowered-grouped-application", false, true, false, 1);
	retained_application_range(path / "lowered-count-application", false, false, false, 4);
	retained_application_range(path / "lowered-envelope-application", false, false, false, 5);
	retained_application_range(path / "backlogged-application", false, false, true);
	restart_raise(path / "restart-raise");
	restart_raise_layout(path / "restart-raise-layout");
	auto prepare = [](const Command &command) {
		CommandEncoder encoder(command, options().application);
		while (!encoder.done()) {
			CommandWorkBudget b;
			encoder.step(b);
		}
		auto encoded = encoder.take_encoded();
		ProposalBuilder builder(command.context, options().application);
		assert(builder.append(encoded));
		while (builder.command_pending()) {
			CommandWorkBudget b;
			builder.step(b);
		}
		builder.seal();
		while (!builder.done()) {
			CommandWorkBudget b;
			builder.step(b);
		}
		return builder.take();
	};
	auto submit_prepared = [](Node &node, std::uint64_t request, PreparedProposal &proposal) {
		const auto bytes = proposal.bytes();
		const auto digest = proposal.digest();
		for (unsigned attempt = 0; attempt < 200; ++attempt) {
			auto result = node.propose_prepared(request, proposal);
			if (result == SubmitResult::Accepted)
				return;
			assert(result == SubmitResult::Busy || result == SubmitResult::Pressure);
			assert(proposal.valid() && proposal.bytes() == bytes && proposal.digest() == digest);
			pump(node, 1);
		}
		assert(false);
	};
	std::uint64_t revision, checkpoint_index;
	{
		auto profile = options();
		profile.waiters = 1;
		Node node(std::make_unique<kronuz::journal::PosixIO>(path, kronuz::journal::PosixIOOptions{kronuz::journal::FlushMode::full}), profile);
		Identity id{};
		id[0] = 's';
		node.create(id);
		for (unsigned retry = 0; retry < 8; ++retry)
			assert(node.read(999) == SubmitResult::Busy);
		auto prepared_open = prepare(open());
		auto original_bytes = prepared_open.bytes();
		auto original_digest = prepared_open.digest();
		for (unsigned retry = 0; retry < 8; ++retry) {
			assert(node.propose_prepared(1, prepared_open) == SubmitResult::Busy);
			assert(prepared_open.valid() && prepared_open.bytes() == original_bytes &&
				   prepared_open.digest() == original_digest);
		}
		pump(node);
		node.start();
		pump(node);
		assert(node.worker().role() == Role::Leader);
		submit_prepared(node, 1, prepared_open);
		assert(!prepared_open.valid());
		auto prepared_change = prepare(transaction(1, 10));
		original_bytes = prepared_change.bytes();
		original_digest = prepared_change.digest();
		for (unsigned retry = 0; retry < 8; ++retry) {
			assert(node.propose_prepared(2, prepared_change) == SubmitResult::Pressure);
			assert(prepared_change.valid() && prepared_change.bytes() == original_bytes &&
				   prepared_change.digest() == original_digest);
		}
		auto opened = pump(node);
		assert(opened.size() == 1 && opened[0].results[0].generation == 1);
		submit_prepared(node, 2, prepared_change);
		assert(!prepared_change.valid());
		auto changed = pump(node);
		assert(changed.size() == 1 && changed[0].results[0].status == Status::Applied);
		revision = node.state().revision();
		assert(node.checkpoint());
		pump(node);
		assert(!node.checkpoint_busy());
		checkpoint_index = node.worker().base_index();
		assert(checkpoint_index == node.state().applied_index());
		submit(node, 3, transaction(2, 20));
		auto tail = pump(node);
		assert(tail.size() == 1 && node.state().revision() == revision + 1);
	}
	{
		Node node(std::make_unique<kronuz::journal::PosixIO>(path, kronuz::journal::PosixIOOptions{kronuz::journal::FlushMode::full}), options());
		node.recover();
		pump(node);
		node.start();
		pump(node);
		assert(node.state().revision() == revision + 1 && node.worker().base_index() == checkpoint_index);
		assert((*node.state().find("ns:key")->value).default_value == 20);
		submit(node, 4, transaction(1, 10));
		auto retried = pump(node);
		assert(retried.size() == 1 && retried[0].results[0].revision == revision &&
			   node.state().revision() == revision + 1);
		assert(node.read(5) == SubmitResult::Accepted);
		auto read = pump(node);
		assert(read.size() == 1 && read[0].read && read[0].index <= node.state().applied_index());
	}
	auto plain = path.parent_path() / ("authority-profile-" + std::to_string(getpid()));
	std::filesystem::create_directories(plain);
	chmod(plain.c_str(), 0700);
	{
		Node node(std::make_unique<kronuz::journal::PosixIO>(plain, kronuz::journal::PosixIOOptions{kronuz::journal::FlushMode::full}), options());
		Identity id{};
		id[0] = 'p';
		node.create(id);
		pump(node);
		node.start();
		pump(node);
		submit(node, 1, open());
		pump(node);
		auto command = transaction(1, 1);
		command.mutations.push_back({"ns:second", detent::KnobDef{2}, {}, {}});
		submit(node, 2, command);
		auto result = pump(node);
		assert(result.size() == 1 && result[0].results[0].status == Status::Applied &&
			   node.worker().base_index() == 0);
	}
	for (bool change_keys : {false, true}) {
		auto profile = options();
		if (change_keys)
			profile.application.keys = 1;
		else
			profile.application.results = 1;
		Node node(std::make_unique<kronuz::journal::PosixIO>(plain, kronuz::journal::PosixIOOptions{kronuz::journal::FlushMode::full}), profile);
		node.recover();
		std::uint64_t node_clock = 0;
		std::string reason;
		for (unsigned i = 0; i < 1000 && !node.worker().ready(); ++i) {
			node.service({node_clock++, Timing{}.election_min});
			if (auto job = node.worker().take_io_operation()) {
				kronuz::journal::drive_synchronously(*job);
			}
			node.take_network_actions();
		}
		assert(node.worker().ready());
		node.start();
		// The Fenced action reaches the host on the turn after the worker fences.
		for (unsigned i = 0; i < 1000 && reason.empty(); ++i) {
			node.service({node_clock++, Timing{}.election_min});
			if (auto job = node.worker().take_io_operation()) {
				kronuz::journal::drive_synchronously(*job);
			}
			for (auto &action : node.take_network_actions())
				if (auto *fenced = std::get_if<Fenced>(&action))
					reason = fenced->reason;
		}
		assert(node.worker().fenced() && node.state().size() == 0);
		assert(reason == (change_keys ? "authority application_limits.keys 1 is below the recorded 500000; limits only rise"
									  : "authority application_limits.results 1 differs from the recorded 256; only keys, "
										"state_bytes and image_bytes rise at a restart"));
	}
	std::filesystem::remove_all(plain);
	std::filesystem::remove_all(path);
	std::cout << "owned authority checkpoint/replay passed\n";
}

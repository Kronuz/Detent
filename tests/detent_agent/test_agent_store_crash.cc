// T7 on the agent store (namespace-delivery D8, D11): the disk is modelled by faultlab's faultfs through
// tests/support/power_cut.hh, which records what each fsync and device flush made durable. A power cut
// after every primitive of a publication, a repair, a collection (each removal) and a startup keeps only
// that; a process kill keeps every name and byte, whose restart then publishes again and is cut at every
// step. `change` is never synced, so a cut keeps it
// empty or at its size. Each recovered store must open, reach only files that exist and verify, never
// revert a table it served, and publish again (no wedge).
#include "agent_store_fixture.hh"
#include "power_cut.hh"
#include <chrono>
#include <cstdio>
#include <map>
#include <set>
#include <sys/resource.h>

using namespace fixture;
namespace c = kronuz::io::completion;
namespace {
const d::Profile profile{};

namespace pc = power_cut;
namespace fl = kronuz::faultlab;
using Files = pc::Files;
using pc::Data;

std::shared_ptr<c::PosixIO> unrecorded(const std::filesystem::path &root) {
	auto io = std::make_shared<c::PosixIO>(root, c::PosixIOOptions{c::FlushMode::full}, 0644);
	pc::attach(*io); // no recording is alive: no syncs
	return io;
}

// One publication input: a cycle of generations, and its repair at the next ordinals.
struct Cycle {
	std::string label;
	std::vector<l::PreparedGeneration> generations;
	std::vector<l::PreparedGeneration> repair; // the same namespaces, ordinal + 1
	std::vector<std::shared_ptr<Bytes>> bytes;  // what the prepared generations view
};
struct Lineage {
	std::vector<l::StoreTable> tables; // every table published so far
	bool known(const l::StoreTable &table) const {
		return table.entries.empty() || std::find(tables.begin(), tables.end(), table) != tables.end();
	}
};
struct Counts {
	std::size_t cases = 0, distinct = 0, republished = 0, repaired = 0;
} counts;
pc::Spent recovering, recording; // a recovery's open, checks and republication; a recorded run (its scans too)

// Publishes `cycle`, falling back to its repair when a reached name holds other bytes (D10), then collects
// what the new table no longer reaches.
void publish(l::AgentStore &store, const Cycle &cycle, Lineage &lineage) {
	try {
		store.publish({identity('c'), 1}, cycle.generations);
	} catch (const l::ReachedNameMismatch &) {
		++counts.repaired;
		store.publish({identity('c'), 1}, cycle.repair);
	}
	lineage.tables.push_back(store.table());
	store.collect();
}
// Opens a recovered directory and checks T7's invariant, then (optionally) publishes `cycle` again.
std::string fingerprint(const std::map<std::string, std::string> &files) {
	std::string out;
	for (const auto &[name, bytes] : files) {
		if (name.starts_with(".tmp-"))
			continue;
		const std::uint64_t sizes[] = {name.size(), bytes.size()};
		out.append(reinterpret_cast<const char *>(sizes), sizeof sizes).append(name).append(bytes);
	}
	return out;
}

// `corrupt` names the namespaces a run starts with failed (D10), until it republishes them.
std::set<std::string> g_corrupt;
// Every `.image` a cycle builds: a root and its own metadata, 512 bytes.
std::set<std::string> g_records;
// Each entry's `.image` is one built record whole: its root and metadata come from one write of one inode,
// never one generation's root beside another's (or a corrupt) metadata.
bool one_record(const std::filesystem::path &root, const l::StoreTable &table) {
	return std::all_of(table.entries.begin(), table.entries.end(), [&](const l::TableEntry &entry) {
		return g_records.contains(slurp(root / generation_file(entry.generation, ".image")));
	});
}
// What a recovery of the same files (and the same republication) yields: the table it opened. Cuts
// of different runs that leave the same files recover the same way, so each is opened once.
std::map<std::string, l::StoreTable> g_outcomes;
// A power cut left `files` (whose fingerprint is `print`): the store opens, reaches only files that exist
// and verify, has not reverted the table it served (`served`), and, given `cycle`, publishes it again.
void recovered(const std::filesystem::path &root, const std::map<std::string, std::string> &files,
			   const std::string &print, std::uint64_t served, const Cycle *cycle, const Lineage &lineage,
			   const std::string &where) {
	++counts.cases;
	try {
		const auto key = print + (cycle ? "|" + cycle->label : "");
		auto found = g_outcomes.find(key);
		if (found == g_outcomes.end()) {
			++counts.distinct;
			pc::restore(root, files);
			const pc::Timed timed(recovering);
			l::AgentStore store(unrecorded(root), {profile});
			const auto opened = store.table();
			auto trusted = opened;
			std::erase_if(trusted.entries, [&](const l::TableEntry &entry) {
				return std::find(store.failed().begin(), store.failed().end(), entry.name) != store.failed().end();
			});
			for (const auto &name : store.failed())
				check(g_corrupt.contains(name));
			check(table_verifies(root, trusted) && one_record(root, trusted));
			for (const auto &name : listing(root))
				check(!name.starts_with(".tmp-"));
			if (cycle) {
				auto after = lineage;
				publish(store, *cycle, after);
				++counts.republished;
				check(store.failed().empty() && table_verifies(root, store.table()) && one_record(root, store.table()) &&
					  store.table().sequence == opened.sequence + 1);
			}
			found = g_outcomes.emplace(key, opened).first;
		}
		check(found->second.sequence >= served && lineage.known(found->second));
	} catch (const std::exception &error) {
		throw std::runtime_error(where + ": " + error.what());
	}
}

struct Run {
	std::vector<pc::Event> events;
	Lineage lineage;
};
// Records a store opening `root` (whose files `start` models) and publishing `cycles` in order.
Run record_run(const std::filesystem::path &root, fl::filesystem start, std::span<const Cycle> cycles,
			   Lineage lineage) {
	const pc::Timed timed(recording);
	l::AgentStoreTesting::install(&pc::hook, nullptr);
	struct Uninstall {
		~Uninstall() { l::AgentStoreTesting::install(nullptr, nullptr); }
	} uninstall;
	// `change` words never decide a recovery; the model keeps its length alone.
	pc::Recording recording(root, std::move(start), {"change"});
	{
		auto io = std::make_shared<c::PosixIO>(root, c::PosixIOOptions{c::FlushMode::full}, 0644);
		pc::attach(*io);
		l::AgentStore store(io, {profile});
		recording.served = store.table().sequence;
		lineage.tables.push_back(store.table());
		for (const auto &cycle : cycles) {
			publish(store, cycle, lineage);
			recording.served = store.table().sequence;
		}
	}
	recording.note("end");
	return {std::move(recording.events), std::move(lineage)};
}
// A model's state up to `.tmp-` names, which startup removes unread: what a kill leaves, and what a power
// cut leaves of it at the extremes (`cuts`: the fingerprints of every after_power_cut, entries then data).
std::string state_key(const fl::filesystem &state, const std::vector<std::string> &cuts) {
	auto key = "kill#" + fingerprint(pc::files(state));
	for (const auto &cut : cuts)
		key += "#" + cut;
	return key;
}
// Power cuts after every event of `run`; for each distinct cut, optionally a recovery that publishes
// `again`, recorded and cut in turn.
void matrix(const std::filesystem::path &scratch, const Run &run, const Cycle &again, bool nested,
			const std::string &name) {
	std::set<std::string> seen;
	// A kill between `change`'s creation and its sizing leaves every name, `change` empty (D59, F1).
	if (auto files = pc::files(run.events.front().state); !files.contains("change")) {
		files["change"] = "";
		recovered(scratch / "cut", files, fingerprint(files), run.events.front().served, &again, run.lineage,
				  name + " kill before sizing change");
	}
	for (std::size_t i = 0; i < run.events.size(); ++i) {
		const auto &event = run.events[i];
		std::vector<std::string> cuts;
		cuts.reserve(std::size(pc::all_entries) * 2);
		for (auto entries : pc::all_entries)
			for (auto data : {Data::Truncate, Data::Zeros}) {
				const auto files = pc::after_power_cut(event.state, entries, data);
				const auto &print = cuts.emplace_back(fingerprint(files));
				const bool first = seen.insert(print).second;
				const auto where = name + " power cut after event " + std::to_string(i) + " (" + event.label + ")";
				const auto root = scratch / "cut";
				recovered(root, files, print, event.served, &again, run.lineage, where);
				if (!nested || !first)
					continue;
				// Restart then republish over the reused names, cut at every step.
				const auto inner = record_run(root, pc::durable(root, files), std::span(&again, 1), run.lineage);
				for (std::size_t j = 0; j < inner.events.size(); ++j)
					for (auto inner_entries : pc::all_entries) {
						const auto cut = pc::after_power_cut(inner.events[j].state, inner_entries, Data::Zeros);
						recovered(scratch / "inner", cut, fingerprint(cut), inner.events[j].served, nullptr, inner.lineage,
								  where + ", restart, power cut after event " + std::to_string(j) + " (" +
									  inner.events[j].label + ")");
					}
			}
		if (!nested || !seen.insert(state_key(event.state, cuts)).second)
			continue;
		// A process kill here, then a restart that publishes `again`, cut at every step (D11's startup
		// barrier syncs no file: an unsynced table renamed before the kill would surface here, N6).
		const auto root = scratch / "killed";
		pc::killed(root, event.state);
		const auto inner = record_run(root, event.state.snapshot(), std::span(&again, 1), run.lineage);
		for (std::size_t j = 0; j < inner.events.size(); ++j)
			for (auto entries : pc::all_entries) {
				const auto cut = pc::after_power_cut(inner.events[j].state, entries, Data::Zeros);
				recovered(scratch / "inner", cut, fingerprint(cut), inner.events[j].served, nullptr, inner.lineage,
						  name + " kill after event " + std::to_string(i) + " (" + event.label +
							  "), restart, power cut after event " + std::to_string(j) + " (" +
							  inner.events[j].label + ")");
			}
	}
}

Cycle cycle_of(std::string label, std::vector<Generation> generations, std::vector<Generation> repair) {
	Cycle cycle{std::move(label), {}, {}, {}};
	for (auto &g : generations) {
		g_records.insert(g.bytes->image);
		cycle.generations.push_back(std::move(g.prepared));
		cycle.bytes.push_back(g.bytes);
	}
	for (auto &g : repair) {
		g_records.insert(g.bytes->image);
		cycle.repair.push_back(std::move(g.prepared));
		cycle.bytes.push_back(g.bytes);
	}
	return cycle;
}
} // namespace

int main(int argc, char **argv) {
	check(argc == 2);
	const std::filesystem::path scratch = argv[1];
	std::filesystem::remove_all(scratch);
	std::filesystem::create_directories(scratch);
	try {
		// The first publication: two namespaces from full copies.
		const auto alpha = generation(profile, "alpha", cursor('a', 4), {}, 0, {}, 2, 'a');
		const auto beta = generation(profile, "beta", cursor('b', 9), {}, 0, {}, 1, 'b');
		const auto first = cycle_of("first", {alpha, beta},
									{generation(profile, "alpha", cursor('a', 4), {}, 1, {}, 2, 'a'),
									 generation(profile, "beta", cursor('b', 9), {}, 1, {}, 1, 'b')});
		// A second build of the same input with other bytes under the same derived names (a stale
		// `.live` from the first build binds another `.image`): unlinked and relinked, or repaired.
		const auto other = cycle_of("first, rebuilt", {generation(profile, "alpha", cursor('a', 4), {}, 0, {}, 2, 'A'),
													   generation(profile, "beta", cursor('b', 9), {}, 0, {}, 1, 'B')},
									{generation(profile, "alpha", cursor('a', 4), {}, 1, {}, 2, 'A'),
									 generation(profile, "beta", cursor('b', 9), {}, 1, {}, 1, 'B')});
		// The next cycle: alpha catches up on its base (one base segment kept), gamma appears.
		const auto next = cycle_of("catch-up",
								   {generation(profile, "alpha", cursor('a', 7), alpha.id, 0, std::span(alpha.segments).first(1), 1, 'n'),
									generation(profile, "gamma", cursor('g', 2), {}, 0, {}, 1, 'g')},
								   {generation(profile, "alpha", cursor('a', 7), {}, 1, {}, 2, 'N'),
									generation(profile, "gamma", cursor('g', 2), {}, 1, {}, 1, 'g')});
		const auto root = scratch / "run";

		// 1. The first publication into a new store, then republishing the same and a rebuilt input.
		const Files empty{{"owner.lock", ""}};
		const auto run1 = record_run(root, pc::durable(root, empty), std::span(&first, 1), {});
		const auto started = std::chrono::steady_clock::now();
		// Each phase's wall and CPU time, its context switches (voluntary: a blocked call; involuntary: a
		// preemption), and its share in restores, scans, modelled cuts, recoveries and recorded runs.
		struct Mark {
			std::chrono::steady_clock::time_point wall;
			struct rusage usage;
			pc::Spent restoring, scanning, cutting, recovering, recording, reads, unlinks, creates, rewrites;
		};
		auto mark = [] {
			Mark now{std::chrono::steady_clock::now(), {}, pc::restoring, pc::scanning, pc::cutting, recovering, recording,
					  pc::restore_reads, pc::restore_unlinks, pc::restore_creates, pc::restore_rewrites};
			::getrusage(RUSAGE_SELF, &now.usage);
			return now;
		};
		auto last = mark();
		auto progress = [&](const char *what, std::size_t events) {
			const auto now = mark();
			std::fprintf(stderr, "%s: %zu events, %zu cases, %zu distinct, %.1f s\n", what, events, counts.cases,
						 counts.distinct, std::chrono::duration<double>(now.wall - started).count());
			auto seconds = [](const timeval &t) { return double(t.tv_sec) + double(t.tv_usec) * 1e-6; };
			auto spent = [](const char *name, const pc::Spent &s) {
				std::fprintf(stderr, " %s %.1f/%.1f s x%llu", name, s.wall, s.cpu, (unsigned long long)s.calls);
			};
			std::fprintf(stderr, "spent %s: wall %.1f s, user %.1f s, sys %.1f s, %ld voluntary, %ld involuntary switches;",
						 what, std::chrono::duration<double>(now.wall - last.wall).count(),
						 seconds(now.usage.ru_utime) - seconds(last.usage.ru_utime),
						 seconds(now.usage.ru_stime) - seconds(last.usage.ru_stime), now.usage.ru_nvcsw - last.usage.ru_nvcsw,
						 now.usage.ru_nivcsw - last.usage.ru_nivcsw);
			spent("restore", now.restoring - last.restoring);
			spent("scan", now.scanning - last.scanning);
			spent("cut", now.cutting - last.cutting);
			spent("recover", now.recovering - last.recovering);
			spent("record", now.recording - last.recording);
			std::fprintf(stderr, " (wall/cpu); restores:");
			spent("read", now.reads - last.reads);
			spent("unlink", now.unlinks - last.unlinks);
			spent("create", now.creates - last.creates);
			spent("rewrite", now.rewrites - last.rewrites);
			std::fprintf(stderr, "\n");
			last = now;
		};
		matrix(scratch, run1, first, true, "first");
		progress("first", run1.events.size());
		matrix(scratch, run1, other, true, "first, rebuilt");
		progress("first, rebuilt", run1.events.size());

		// 2. A catch-up cycle on a published store.
		const auto base = record_run(root, pc::durable(root, empty), std::span(&first, 1), {});
		const auto published = pc::files(base.events.back().state);
		const auto run2 = record_run(root, pc::durable(root, published), std::span(&next, 1), base.lineage);
		matrix(scratch, run2, next, true, "catch-up");
		progress("catch-up", run2.events.size());

		// 3. A repair: alpha's reached `.image` holds its root and a corrupt metadata half, so the store
		// fails alpha and the cycle, whose reuse check reads the whole record, republishes it at the next
		// ordinal.
		auto corrupt = published;
		const auto alpha_image = generation_file(alpha.id, ".image");
		corrupt[alpha_image] = corrupt.at(alpha_image).substr(0, 320) + std::string(192, 'z');
		const auto repair = cycle_of("repair", {generation(profile, "alpha", cursor('a', 4), {}, 0, {}, 2, 'a')},
									 {generation(profile, "alpha", cursor('a', 4), {}, 1, {}, 2, 'a')});
		pc::restore(root, corrupt);
		{
			l::AgentStore probe(unrecorded(root), {profile});
			check(probe.failed().size() == 1);
		}
		const auto run3 = record_run(root, pc::durable(root, corrupt), std::span(&repair, 1), base.lineage);
		check(counts.repaired > 0);
		g_corrupt = {"alpha"};
		matrix(scratch, run3, repair, true, "repair");
		g_corrupt.clear();
		progress("repair", run3.events.size());
	} catch (const std::exception &error) {
		std::fprintf(stderr, "test_agent_store_crash: %s\n", error.what());
		return 1;
	}
	std::vector<std::pair<std::string, pc::Spent>> by_wall(pc::primitives.begin(), pc::primitives.end());
	std::sort(by_wall.begin(), by_wall.end(), [](const auto &a, const auto &b) { return a.second.wall > b.second.wall; });
	std::fprintf(stderr, "primitives (recorded store work before each label, wall/cpu):");
	for (const auto &[label, spent] : by_wall)
		std::fprintf(stderr, " %s %.1f/%.1f s x%llu;", label.c_str(), spent.wall, spent.cpu, (unsigned long long)spent.calls);
	std::fprintf(stderr, "\n");
	std::fprintf(stderr, "T7: %zu cases (%zu distinct cuts), %zu republished, %zu repairs, 0 violations\n",
				 counts.cases, counts.distinct, counts.republished, counts.repaired);
	std::filesystem::remove_all(scratch);
	return 0;
}

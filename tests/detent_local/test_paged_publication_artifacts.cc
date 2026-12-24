// DTPAGE03 publication artifacts, and their publication through DiskStore: the grouped sync order
// (D11), sync counters that match completion's sync seam, and T7's power cuts over Dense generations.
#include "applied_delta_fixture.hh"
#include "live_record.hh"
#include "managed_recovery.hh"
#include "paged_delta_plan.hh"
#include "paged_disk_fixture.hh"
#include "paged_publication_artifacts.hh"
#include "power_cut.hh"
#include "reader_metadata.hh"
#include "store_core.hh"
#include <chrono>
#include <completion/posix.h>
#include <fcntl.h>
#include <iterator>
#include <map>
#include <set>
#include <thread>
template <class Error, class Call> void rejects(Call call) {
	try {
		call();
	} catch (const Error &) {
		return;
	}
	throw std::runtime_error("invalid paged artifact operation accepted");
}
template <class Test> void eventually(Test test) {
	const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
	while (!test()) {
		require(std::chrono::steady_clock::now() < deadline);
		std::this_thread::yield();
	}
}

// T7 over DTPAGE03 (namespace-delivery D8, D11): the disk is modelled by faultlab's faultfs through
// tests/support/power_cut.hh, as in tests/detent_agent/test_agent_store_crash.cc. A power cut or a kill after
// every primitive of a store's startup, a Dense publication and its collection must leave a store that
// opens Ready, selects the base or the published generation (the published one once served), reads its
// exact state, and publishes again; each restart's publication over a cut's or a kill's leftovers is itself
// cut at every step, and a cut after a kill drops whatever the kill left unsynced.
namespace t7 {
namespace c = kronuz::io::completion;
namespace x = l::detail;
namespace fl = kronuz::faultlab;
namespace pc = power_cut;
using pc::Data;
using pc::Entries;
using pc::Seam;
// The counters the seam implies: on macOS a device flush is its own call, elsewhere every fsync flushes.
void matches(const l::SyncCounters &counters, const Seam &seam, std::uint64_t groups) {
#ifdef __APPLE__
	const auto flushes = seam.flushes;
#else
	const auto flushes = seam.files + seam.directories;
#endif
	require(counters.files == seam.files && counters.directory_syncs == seam.directories &&
			counters.device_flushes == flushes && counters.groups == groups);
}

std::string fingerprint(const std::map<std::string, std::string> &files) {
	std::string out;
	for (const auto &[name, bytes] : files) {
		if (name.starts_with(".tmp-"))
			continue;
		const auto sum = trusted_records::sha(bytes);
		out.append(name).push_back('\0');
		out.append(sum.data(), sum.size());
	}
	return out;
}
// A model's state up to `.tmp-` names, which startup removes unread: what a kill leaves, and what a power
// cut leaves of it at the extremes.
std::string state_key(const fl::filesystem &state) {
	auto key = fingerprint(pc::files(state));
	for (auto entries : pc::all_entries)
		for (auto data : {Data::Truncate, Data::Zeros})
			key += "#" + fingerprint(pc::after_power_cut(state, entries, data));
	return key;
}

// One store's world: its account, retirement runtime and options; settled empty when it ends.
struct World {
	std::shared_ptr<d::StorageLedger> account = std::make_shared<d::StorageLedger>(64 * l::paged::segment_bytes);
	std::shared_ptr<d::StorageLedger> baseline = std::make_shared<d::StorageLedger>(l::paged::segment_bytes);
	d::RetirementRuntime runtime{baseline, 1};
	d::RetirementDomain domain = runtime.domain(account, 64);
	std::uint64_t initial = account->used();
	l::DiskStoreOptions options;
	World() {
		options.limits = {64 * l::paged::segment_bytes, 100, 10};
		options.recovery_limits.retirement_domain = &domain;
		options.recovery_limits.mapping_account = std::make_shared<d::StorageLedger>(16 * l::paged::segment_bytes);
	}
	void settle() {
		domain.close().wait();
		require(account->used() == initial);
	}
};
void drive(const std::shared_ptr<l::DiskStore> &store) {
	for (unsigned turns = 0;; ++turns) {
		require(turns < 100000);
		store->advance();
		auto work = store->work();
		if (!work)
			break;
		work->run();
	}
}
std::shared_ptr<l::DiskStore> open(World &world, const std::filesystem::path &root) {
	auto store = l::make_disk_store(world.domain, root, std::make_shared<int>(1), world.options);
	drive(store);
	return store;
}
void close(std::shared_ptr<l::DiskStore> &store) {
	store->close();
	drive(store);
	require(store->drained());
	store.reset();
}
// The next generation over what the open store selects, planned on its own recovery as the agent plans:
// a delta, or a progress plan reusing a base segment.
struct Planned {
	std::optional<l::RecoveredGeneration> base;
	std::optional<x::PagedPlan> plan;
};
void plan(Planned &out, World &world, const std::filesystem::path &root, const l::DiskStore &store, bool progress) {
	out.base.emplace(x::ManagedRecovery::recover(root, x::ManagedRecovery::capture(store)));
	if (progress) {
		auto delta = std::make_shared<const d::ValidatedDelta>(parse_delta(true, 2, "app", world.account));
		x::PagedPlanBuilder builder(*out.base, delta, world.domain);
		while (!builder.done()) {
			l::ValidationBudget budget;
			builder.step(budget);
		}
		out.plan.emplace(builder.take());
	} else {
		x::PagedDeltaPlanBuilder builder(*out.base, parse_delta(false, 2, "app", world.account), world.domain);
		while (!builder.done()) {
			l::ValidationBudget budget;
			builder.step(budget);
		}
		out.plan.emplace(builder.take());
	}
}
// The two generations a cut may leave selected, and the state each must read.
struct Lineage {
	l::Descriptor base, wanted;
	l::paged::Digest base_state, wanted_state;
	bool progress = false;
};
// D11's order from "begin" to "published": the owner records and the lease, one group; the payloads,
// one group; the table, synced alone; its rename; the directory; `change`. On macOS each sync is one
// device flush.
void grouped(const std::vector<std::string> &trace, const std::set<std::string> &owners,
			 const std::set<std::string> &payloads) {
	static constexpr std::string_view ends[] = {"sync owner records", "sync payloads", "sync table",
												"rename table",       "sync directory", "change"};
	std::vector<std::set<std::string>> files(6);
	std::vector<unsigned> directories(6), flushes(6);
	auto at = std::find(trace.begin(), trace.end(), "begin");
	require(at != trace.end());
	std::size_t stage = 0;
	for (++at; at != trace.end() && *at != "published"; ++at) {
		if (stage < 6 && *at == ends[stage]) {
			++stage;
			continue;
		}
		require(stage < 6);
		if (at->starts_with("file "))
			require(files[stage].insert(at->substr(5)).second);
		directories[stage] += *at == "fsync directory";
		flushes[stage] += *at == "device flush";
	}
	require(stage == 6);
	require(files[0] == owners && files[1] == payloads && files[2].size() == 1 &&
			files[2].begin()->starts_with(".tmp-") && files[3].empty() && files[4].empty() && files[5].empty());
	require(directories == std::vector<unsigned>{1, 1, 0, 0, 1, 0});
#ifdef __APPLE__
	require(flushes == std::vector<unsigned>{1, 1, 1, 0, 1, 0});
#endif
}

struct Counted {
	l::SyncCounters counters;
	Seam seam;
	std::uint64_t groups = 0;
};
struct Run {
	std::vector<pc::Event> events;
	std::vector<std::string> trace;
	std::set<std::string> owners, payloads; // the publication's two groups
	Lineage lineage;
	std::vector<Counted> synced; // startup's and the publication's counters, and the seam's
	l::SyncCounters total;
	Seam seam;
	// The counters and the order, checked after the run's cuts so a durability defect meets T7 first.
	void check() const {
		for (const auto &each : synced)
			matches(each.counters, each.seam, each.groups);
		require(total.files == seam.files && total.directory_syncs == seam.directories);
		grouped(trace, owners, payloads);
	}
};
// Records a store opening `root` (whose files `start` models), publishing the next generation and
// collecting its base, with the counters `Run::check` compares against the seam.
Run record(const std::filesystem::path &root, fl::filesystem start, bool progress) {
	l::AgentStoreTesting::install(&pc::hook, nullptr);
	struct Uninstall {
		~Uninstall() { l::AgentStoreTesting::install(nullptr, nullptr); }
	} uninstall;
	// `change` words never decide a recovery; the model keeps its length alone.
	pc::Recording recorder(root, std::move(start), {"change"});
	Run run;
	World world;
	{
		auto before = recorder.seam;
		auto store = open(world, root);
		require(store->status() == l::StoreStatus::Ready);
		run.synced.push_back({store->sync_stats().startup, recorder.seam - before, 0});
		Planned planned;
		plan(planned, world, root, *store, progress);
		run.lineage = {planned.base->descriptor(), planned.plan->descriptor(), {}, {}, progress};
		run.lineage.base_state = x::PreparedReader::open(root, ::getuid(), world.options.recovery_limits).state_commitment;
		run.lineage.wanted_state = l::paged::state_commitment(planned.plan->root());
		require(store->selection().descriptor == run.lineage.base);
		const auto id = run.lineage.wanted.generation;
		auto name = [&](x::GenerationFile kind) { return std::string(x::GenerationName(id, kind).view()); };
		run.owners = {name(x::GenerationFile::Lease)};
		run.payloads = {name(x::GenerationFile::Image), name(x::GenerationFile::Live)};
		for (const auto &segment : planned.plan->segments()) {
			const x::SegmentNames names(segment.ownership.segment);
			run.owners.emplace(names.owner_name());
			run.payloads.emplace(names.payload_name());
		}
		before = recorder.seam;
		recorder.trace.emplace_back("begin");
		store->begin(std::move(*planned.plan));
		drive(store);
		require(store->publication_status() == l::DiskPublicationStatus::Published &&
				store->selection().descriptor == run.lineage.wanted);
		run.synced.push_back({store->sync_stats().publication, recorder.seam - before, 2});
		recorder.served = 1;
		recorder.note("published");
		// Confirmed, the store collects what the new table no longer reaches.
		auto recovered = x::ManagedRecovery::recover(root, x::ManagedRecovery::capture(*store));
		store->confirm_recovered(recovered);
		drive(store);
		require(store->status() == l::StoreStatus::Ready);
		run.total = store->sync_stats().total;
		close(store);
		recorder.note("closed");
		run.seam = recorder.seam;
	}
	world.settle();
	run.events = std::move(recorder.events);
	run.trace = std::move(recorder.trace);
	return run;
}

// What a cut leaves of the selected generation, read from the files themselves (opening a store trusts
// its `.live` record; ManagedRecovery::recover then reads each owner record): every segment its rows name
// has the owner record and the pack the row binds, so a segment whose bytes never reached the disk fails here.
void intact(const std::filesystem::path &root, const l::Descriptor &selected) {
	const auto name = std::string(x::GenerationName(selected.generation, x::GenerationFile::Live).view());
	const auto live = x::decode_live_record(pc::slurp(root / name), 1024);
	require(live.generation == selected.generation);
	for (const auto &row : live.rows) {
		const x::SegmentNames names(row.segment);
		const auto owner = l::encode_segment_ownership({row.segment, row.length, row.checksum});
		require(pc::slurp(root / names.owner_name()) == std::string(owner.data(), owner.size()));
		const auto pack = pc::slurp(root / names.payload_name());
		require(pack.size() == row.length && trusted_records::sha(pack) == row.checksum);
	}
}

struct Counts {
	std::size_t cases = 0, distinct = 0, republished = 0, nested = 0, killed = 0;
} counts;
std::map<std::string, bool> seen; // each distinct case, and whether it selected the base
struct Outcome {
	bool fresh = false, base = false;
};
// A cut left `files`: the store opens Ready on the base or the published generation (the published one
// once `served`) and reads its state; on the base, it publishes the next generation again. Returns
// whether the case was new and whether it selected the base.
Outcome recovered(const std::filesystem::path &root, const pc::Files &files, bool served,
				  const Lineage &lineage, bool republish, const std::string &where) {
	++counts.cases;
	const auto [at, fresh] =
		seen.try_emplace(fingerprint(files) + (lineage.progress ? "|p" : "|d") + (republish ? "|r" : ""), false);
	if (!fresh)
		return {false, at->second};
	++counts.distinct;
	try {
		pc::restore(root, files);
		bool base = false;
		{
			World world;
			auto store = open(world, root);
			require(store->status() == l::StoreStatus::Ready);
			const auto selected = store->selection().descriptor;
			require(selected == lineage.wanted || (!served && selected == lineage.base));
			base = selected == lineage.base;
			intact(root, *selected);
			{
				const auto prepared = x::PreparedReader::open(root, ::getuid(), world.options.recovery_limits);
				require(prepared.descriptor == *selected &&
						prepared.state_commitment == (base ? lineage.base_state : lineage.wanted_state));
			}
			close(store);
			world.settle();
		}
		if (republish && base) {
			World world;
			{
				auto store = open(world, root);
				Planned planned;
				plan(planned, world, root, *store, lineage.progress);
				require(planned.plan->descriptor() == lineage.wanted);
				store->begin(std::move(*planned.plan));
				drive(store);
				require(store->publication_status() == l::DiskPublicationStatus::Published &&
						store->selection().descriptor == lineage.wanted);
				const auto prepared = x::PreparedReader::open(root, ::getuid(), world.options.recovery_limits);
				require(prepared.state_commitment == lineage.wanted_state);
				close(store);
			}
			world.settle();
			++counts.republished;
		}
		at->second = base;
		return {true, base};
	} catch (const std::exception &error) {
		throw std::runtime_error(where + ": " + error.what());
	}
}
// A restart over a cut's or a kill's leftovers (`start` models them, `root` holds them) republishes the same
// generation; that run is cut at every step.
void restart(const std::filesystem::path &scratch, const Run &run, fl::filesystem start, const std::string &where) {
	Run inner;
	try {
		inner = record(scratch / "restart", std::move(start), run.lineage.progress);
	} catch (const std::exception &error) {
		throw std::runtime_error(where + ", restart: " + error.what());
	}
	require(inner.lineage.base == run.lineage.base && inner.lineage.wanted == run.lineage.wanted);
	for (std::size_t j = 0; j < inner.events.size(); ++j)
		for (auto entries : pc::all_entries)
			recovered(scratch / "cut", pc::after_power_cut(inner.events[j].state, entries, Data::Zeros),
					  inner.events[j].served != 0, inner.lineage, false,
					  where + ", restart, power cut after event " + std::to_string(j) + " (" + inner.events[j].label + ")");
	inner.check();
}
// Cuts and kills after every event of `run`; a new cut or kill on the base restarts and republishes.
void matrix(const std::filesystem::path &scratch, const Run &run, const std::string &name) {
	std::set<std::string> kills;
	for (std::size_t i = 0; i < run.events.size(); ++i) {
		const auto &event = run.events[i];
		const auto where = name + " after event " + std::to_string(i) + " (" + event.label + ")";
		const auto killed = pc::files(event.state);
		const auto kill = recovered(scratch / "cut", killed, event.served != 0, run.lineage, true, where + ", kill");
		// A kill whose bytes are all durable restarts as the cuts below do; any other carries its unsynced
		// bytes into the restart, and the restart's cuts drop them.
		const bool unsynced =
			fingerprint(killed) != fingerprint(pc::after_power_cut(event.state, Entries::Durable, Data::Truncate));
		if (kill.base && unsynced && kills.insert(state_key(event.state)).second) {
			++counts.killed;
			pc::killed(scratch / "restart", event.state);
			restart(scratch, run, event.state.snapshot(), where + ", kill");
		}
		for (auto entries : pc::all_entries)
			for (auto data : {Data::Truncate, Data::Zeros}) {
				const auto files = pc::after_power_cut(event.state, entries, data);
				const auto cut = recovered(scratch / "cut", files, event.served != 0, run.lineage, true, where + ", power cut");
				if (!cut.fresh || !cut.base)
					continue;
				++counts.nested;
				restart(scratch, run, pc::durable(scratch / "restart", files), where + ", power cut");
			}
	}
}
void run(const std::filesystem::path &scratch, const x::PagedImage &image) {
	x::DiskStoreTesting::install(&pc::attach);
	struct Uninstall {
		~Uninstall() { x::DiskStoreTesting::install(nullptr); }
	} uninstall;
	const auto started = std::chrono::steady_clock::now();
	for (bool progress : {false, true}) {
		const auto root = scratch / "run";
		std::filesystem::remove_all(root);
		install(root, image);
		const auto recorded = record(root, fl::load(root), progress);
		matrix(scratch, recorded, progress ? "progress" : "delta");
		recorded.check();
	}
	std::fprintf(stderr,
				 "T7 over DTPAGE03: %zu cases, %zu distinct, %zu republished, %zu nested runs after cuts, %zu after "
				 "kills, %.1f s\n",
				 counts.cases, counts.distinct, counts.republished, counts.nested, counts.killed,
				 std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count());
	require(counts.republished > 0 && counts.nested > 0 && counts.killed > 0);
}
} // namespace t7

int main() {
	const auto directory =
		std::filesystem::current_path() / ".scratch" / ("paged-artifacts-" + std::to_string(::getpid()));
	struct Cleanup {
		std::filesystem::path path;
		~Cleanup() {
			std::error_code error;
			std::filesystem::remove_all(path, error);
		}
	} cleanup{directory};
	auto source = std::make_shared<const d::ValidatedSnapshot>(decode(fixture()));
	l::GenerationId generation{}, next{};
	generation.fill('g');
	next.fill('n');
	l::detail::PagedSnapshotBuilder builder(source, generation);
	while (!builder.done()) {
		l::ValidationBudget budget;
		builder.step(budget);
	}
	auto image = builder.take();
	install(directory, image);
	auto recovered = l::recover_generation(directory);
	for (bool progress : {false, true}) {
		for (bool pressure : {false, true}) {
			auto account = std::make_shared<d::StorageLedger>(16 * l::paged::segment_bytes);
			auto baseline = std::make_shared<d::StorageLedger>(l::paged::segment_bytes);
			d::RetirementRuntime runtime(baseline, 1);
			auto domain = runtime.domain(account, 8);
			const auto initial = account->used();
			{
				std::optional<l::detail::PagedPlan> plan;
				if (progress) {
					auto delta =
						std::make_shared<const d::ValidatedDelta>(parse_delta(true, 2, "app", account));
					l::detail::PagedPlanBuilder construction(recovered, delta, domain);
					while (!construction.done()) {
						l::ValidationBudget budget;
						construction.step(budget);
					}
					plan.emplace(construction.take());
				} else {
					l::detail::PagedDeltaPlanBuilder construction(recovered, parse_delta(false, 2, "app", account), domain);
					while (!construction.done()) {
						l::ValidationBudget budget;
						construction.step(budget);
					}
					plan.emplace(construction.take());
				}
				// The builder's work and input owners retire on the runtime thread; the plan is left.
				eventually([&] { return domain.residents() == 1; });
				next = l::next_generation(recovered.descriptor(), plan->descriptor().cursor, plan->descriptor().profile,
										  false)
						   .id;
				auto artifacts = domain.factory().make<l::detail::PagedPublicationArtifacts>(account);
				if (pressure) {
					auto admission = account->admit(account->limit() - account->used());
					rejects<d::StoragePressure>([&] { artifacts->populate(*plan); });
					rejects<std::logic_error>([&] { artifacts->artifacts(); });
					require(plan->descriptor().generation == next);
				} else {
					artifacts->populate(*plan);
					const auto rows = artifacts->artifacts();
					require(artifacts->reused().size() == (progress ? 1 : 0));
					// Owner records, packs, then the image (root and metadata) and `.live`: the agent store's files.
					const auto segments = (rows.size() - 2) / 2;
					require(plan->segments().size() == segments && rows.size() == 2 * segments + 2);
					for (std::size_t i = 0; i < segments; ++i) {
						require(rows[i].filename().ends_with(".owner"));
						require(rows[segments + i].filename().ends_with(".pack"));
					}
					const auto &image_row = rows[2 * segments], &live_row = rows.back();
					require(image_row.filename().ends_with(".image") && live_row.filename().ends_with(".live"));
					require(artifacts->usage().entries == rows.size() && artifacts->usage().generations == 1);
					// The record: the plan's root byte for byte, then the metadata.
					const auto record = image_row.bytes();
					require(record.size() == l::image_record_bytes &&
							record.substr(0, l::paged::root_bytes) == plan->bytes()->view());
					const auto tail = record.substr(l::paged::root_bytes);
					const auto metadata = l::detail::decode_reader_metadata({tail.data(), tail.size()});
					require(metadata.generation == next &&
					        metadata.root_checksum == plan->descriptor().checksum &&
					        metadata.counts.records == plan->counts().records &&
					        metadata.physical_bytes == artifacts->target_physical_bytes());
					// `.live` binds the generation, its root and the whole metadata, and rows every segment it reaches.
					const auto live = l::detail::decode_live_record({live_row.bytes().data(), live_row.bytes().size()}, 1024);
					require(live.generation == next && live.root_checksum == plan->descriptor().checksum &&
							live.read_digest == l::detail::reader_metadata_digest({tail.data(), tail.size()}) &&
							live.rows.size() == segments + artifacts->reused().size());
					artifacts->attach(std::move(*plan));
					rejects<std::logic_error>([&] { plan->root(); });
				}
			}
			domain.close().wait();
			require(account->used() == initial);
		}
	}
	t7::run(directory / "power-cut", image);
}

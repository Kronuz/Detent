#include "detent_local/disk_store.hh"
#include "managed_recovery.hh"
#include "paged_disk_fixture.hh"
#include "paged_progress_fixture.hh"
#include "paged_reuse.hh"
#include "paged_snapshot_plan.hh"
#include "store_core.hh"
#include <completion/native_completion.h>
#include <iostream>
#include <source_location>
#include <thread>
void check(bool value, std::source_location location = std::source_location::current()) {
	if (value)
		return;
	const auto what = "snapshot plan invariant at " + std::to_string(location.line());
	std::cout << "FAIL " << what << std::endl;
	throw std::runtime_error(what);
}
void drive(const std::shared_ptr<l::DiskStore> &store) {
	// The store's work runs here, as the coordinator's worker runs it; advance() settles it.
	for (unsigned turns = 0;; ++turns) {
		check(turns < 100000);
		store->advance();
		auto work = store->work();
		if (!work)
			break;
		work->run();
	}
}
std::shared_ptr<const d::ValidatedSnapshot> input(std::shared_ptr<d::StorageLedger> heap,
												  std::uint64_t revision, bool reset = false,
												  unsigned percentage = 25, std::string_view group = "beta") {
	auto wire = fixture(1, 24, percentage, revision);
	const auto at = wire.find("beta");
	check(at != std::string::npos && group.size() == 4);
	wire.replace(at, 4, group);
	auto configured = cursor();
	if (reset) {
		const std::string old(configured.restore_epoch.data(), configured.restore_epoch.size());
		const auto offset = wire.find(old);
		check(offset != std::string::npos);
		configured.restore_epoch.fill('z');
		wire.replace(offset, old.size(),
					 std::string(configured.restore_epoch.data(), configured.restore_epoch.size()));
	}
	d::Limits limits;
	limits.storage_account = std::move(heap);
	d::SnapshotDecoder decoder(configured, {"app"}, limits);
	auto bytes = std::span<const char>(wire);
	while (!bytes.empty()) {
		d::WorkBudget budget;
		decoder.feed(bytes, budget);
	}
	return std::make_shared<const d::ValidatedSnapshot>(decoder.finish());
}
// Bytes the paged layer hashed to compose pages and packs of its own (a build).
std::uint64_t built_bytes() {
	const auto counts = l::paged::built_hash_counts();
	return counts.page_bytes + counts.pack_bytes;
}
void finish(l::detail::PagedSnapshotPlanBuilder &builder) {
	for (unsigned turns = 0; !builder.done(); ++turns) {
		check(turns < 2000000);
		l::ValidationBudget budget{1, 1};
		builder.step(budget);
	}
}
int main() {
	const auto directory =
		std::filesystem::current_path() / ".scratch" / ("snapshot-plan-" + std::to_string(::getpid()));
	struct Cleanup {
		std::filesystem::path path;
		~Cleanup() { std::filesystem::remove_all(path); }
	} cleanup{directory};
	std::filesystem::create_directories(directory);
	check(::chmod(directory.c_str(), 0700) == 0);
	auto heap = std::make_shared<d::StorageLedger>(64 * 1024 * 1024);
	auto mappings = std::make_shared<d::StorageLedger>(32 * 1024 * 1024);
	auto controls = std::make_shared<d::StorageLedger>(1024 * 1024);
	d::RetirementRuntime runtime(controls, 2);
	auto domain = runtime.domain(heap, 512);
	{
		l::DiskStoreOptions options;
		options.mode = l::StoreOpenMode::FreshEmpty;
		options.limits = {64 * l::paged::segment_bytes, 1000, 20};
		options.recovery_limits.retirement_domain = &domain;
		options.recovery_limits.mapping_account = mappings;
		auto store = l::make_disk_store(domain, directory, std::make_shared<int>(1), options);
		drive(store);
		check(store->selection().knowledge == l::SelectionKnowledge::Absent);
		const auto context = l::detail::ManagedRecovery::capture(*store);
		l::GenerationId generation{};
		generation.fill('a');
		{
			auto directory_binding = context.directory;
			++directory_binding.inode;
			l::detail::PagedSnapshotPlanBuilder wrong(input(heap, 42), {}, directory_binding, domain.factory(), heap,
													  options.recovery_limits);
			finish(wrong);
			auto candidate = wrong.take();
			const auto wanted = candidate.descriptor();
			bool rejected = false;
			try {
				store->begin(std::move(candidate));
			} catch (const std::invalid_argument &) {
				rejected = true;
			}
			check(rejected && candidate.descriptor() == wanted);
			check(store->selection().knowledge == l::SelectionKnowledge::Absent &&
				  store->stats().reserved == l::DiskUsage{});
		}

		l::detail::PagedSnapshotPlanBuilder fresh(input(heap, 42), {}, context.directory, domain.factory(), heap,
												  options.recovery_limits);
		finish(fresh);
		auto plan = fresh.take();
		check(plan.intent() == l::detail::PagedPlanIntent::Fresh && !plan.selected_base() &&
			  !plan.registry());

		{
			auto pressure = mappings->admit(mappings->limit() - mappings->used());
			const auto wanted = plan.descriptor();
			bool rejected = false;
			try {
				store->begin(std::move(plan));
			} catch (const d::StoragePressure &) {
				rejected = true;
			}
			check(rejected && plan.descriptor() == wanted && store->publication_ready());
			check(store->selection().knowledge == l::SelectionKnowledge::Absent &&
				  store->stats().reserved == l::DiskUsage{});
		}
		store->begin(std::move(plan));
		drive(store);
		check(store->publication_status() == l::DiskPublicationStatus::Published);
		// Each publication encodes and writes one `selected` table, counted with its bytes (B8).
		const auto published = store->sync_stats();
		check(published.publication.tables == 1 &&
			  published.publication.table_bytes == std::filesystem::file_size(directory / "selected") &&
			  published.total.tables == published.startup.tables + 1);
		auto base =
			l::detail::ManagedRecovery::recover(directory, l::detail::ManagedRecovery::capture(*store));
		store->confirm_recovered(base);
		check(base.view().get("app", "count").value() == INT64_MIN);
		generation.fill('b');
		// A copy at the base's own cursor is compared with the base, not built (D9): it hashes nothing to build.
		auto built = built_bytes();
		l::detail::PagedSnapshotPlanBuilder unchanged(input(heap, 42), base, context.directory, domain.factory(), heap,
													  options.recovery_limits);
		finish(unchanged);
		check(unchanged.unchanged() && built_bytes() == built);
		auto proof = unchanged.take_unchanged_proof();
		check(store->selection().descriptor == base.descriptor());
		bool rejected = false;
		try {
			l::detail::PagedSnapshotPlanBuilder conflict(input(heap, 42, false, 26), base, context.directory, domain.factory(), heap,
														 options.recovery_limits);
			finish(conflict);
		} catch (const std::invalid_argument &) {
			rejected = true;
		}
		check(rejected && store->selection().descriptor == base.descriptor());
		// An override that differs only in its group's name differs too.
		auto renamed = input(heap, 42, false, 25, "betz");
		rejected = false;
		try {
			l::detail::PagedSnapshotPlanBuilder conflict(std::move(renamed), base, context.directory, domain.factory(),
														 heap, options.recovery_limits);
			finish(conflict);
		} catch (const std::invalid_argument &) {
			rejected = true;
		}
		check(rejected && store->selection().descriptor == base.descriptor());
		// A repair at the base's own cursor is not "unchanged": it keeps the Repair intent and skips the equality
		// check, so it also builds when the incoming state differs from the base (the base is not read).
		for (const auto conflicting : {false, true}) {
			generation.fill('r');
			l::detail::PagedSnapshotPlanBuilder repair(input(heap, 42, false, conflicting ? 26 : 25), base,
													   context.directory,
													   domain.factory(), heap, options.recovery_limits, true);
			built = built_bytes();
			finish(repair);
			check(!repair.unchanged() && built_bytes() > built);
			auto plan = repair.take();
			check(plan.intent() == l::detail::PagedPlanIntent::Repair && plan.selected_base() == base.descriptor() &&
				  plan.descriptor().cursor == base.descriptor().cursor &&
				  plan.descriptor().generation != base.descriptor().generation && !plan.registry());
		}
		l::detail::PagedSnapshotPlanBuilder forward(input(heap, 43), base, context.directory, domain.factory(), heap,
													options.recovery_limits);
		built = built_bytes();
		finish(forward);
		check(built_bytes() > built);
		auto next = forward.take();
		const auto wanted = next.descriptor();
		check(next.intent() == l::detail::PagedPlanIntent::Forward &&
			  next.selected_base() == base.descriptor());
		const auto tables = store->sync_stats().total.tables;
		store->begin(std::move(next));
		drive(store);
		check(store->sync_stats().total.tables == tables + 1);
		auto newer =
			l::detail::ManagedRecovery::recover(directory, l::detail::ManagedRecovery::capture(*store));
		store->confirm_recovered(newer);
		check(newer.descriptor() == wanted);
		generation.fill('d');
		rejected = false;
		try {
			l::detail::PagedSnapshotPlanBuilder backwards(input(heap, 42), newer, context.directory, domain.factory(), heap,
														  options.recovery_limits);
			finish(backwards);
		} catch (const std::invalid_argument &) {
			rejected = true;
		}
		check(rejected && store->selection().descriptor == wanted);
		// A repair never goes back either: its target is the base's cursor or later.
		rejected = false;
		try {
			l::detail::PagedSnapshotPlanBuilder backwards(input(heap, 42), newer, context.directory, domain.factory(), heap,
														  options.recovery_limits, true);
			finish(backwards);
		} catch (const std::invalid_argument &) {
			rejected = true;
		}
		check(rejected && store->selection().descriptor == wanted);
		generation.fill('f');
		l::detail::PagedSnapshotPlanBuilder stale(input(heap, 44), base, context.directory, domain.factory(), heap,
												  options.recovery_limits);
		finish(stale);
		auto stale_plan = stale.take();
		const auto stale_descriptor = stale_plan.descriptor();
		rejected = false;
		try {
			store->begin(std::move(stale_plan));
		} catch (const std::invalid_argument &) {
			rejected = true;
		}
		check(rejected && stale_plan.descriptor() == stale_descriptor &&
			  store->selection().descriptor == wanted && store->stats().reserved == l::DiskUsage{});
		generation.fill('c');
		l::detail::PagedSnapshotPlanBuilder reset(input(heap, 42, true), newer, context.directory, domain.factory(), heap,
												  options.recovery_limits);
		finish(reset);
		auto reset_plan = reset.take();
		const auto reset_target = reset_plan.descriptor();
		check(reset_plan.intent() == l::detail::PagedPlanIntent::TrustedReset);
		rejected = false;
		try {
			store->begin(std::move(reset_plan));
		} catch (const std::invalid_argument &) {
			rejected = true;
		}
		check(rejected && reset_plan.descriptor() == reset_target && store->selection().descriptor == wanted);
		auto configured = reset_target.cursor;
		configured.incarnation.fill('q');
		rejected = false;
		try {
			store->begin_reset(std::move(reset_plan), {wanted, configured, reset_target.profile});
		} catch (const std::invalid_argument &) {
			rejected = true;
		}
		check(rejected && reset_plan.descriptor() == reset_target &&
			  store->stats().reserved == l::DiskUsage{});
		auto wrong_profile = reset_target.profile;
		wrong_profile.required_capabilities ^= 1;
		rejected = false;
		try {
			store->begin_reset(std::move(reset_plan), {wanted, reset_target.cursor, wrong_profile});
		} catch (const std::invalid_argument &) {
			rejected = true;
		}
		check(rejected && reset_plan.descriptor() == reset_target &&
			  store->selection().descriptor == wanted && store->stats().reserved == l::DiskUsage{});
		store->begin_reset(std::move(reset_plan), {wanted, reset_target.cursor, reset_target.profile});
		drive(store);
		auto restored =
			l::detail::ManagedRecovery::recover(directory, l::detail::ManagedRecovery::capture(*store));
		store->confirm_recovered(restored);
		check(restored.descriptor() == reset_target &&
			  restored.descriptor().cursor.position < newer.descriptor().cursor.position);
		check(base.view().get("app", "count").value() == INT64_MIN &&
			  newer.view().get("app", "count").value() == INT64_MIN);
		store->close();
		drive(store);
		check(store->drained());
	}
	domain.close().wait();
	check(mappings->used() == 0);
}

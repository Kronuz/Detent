// DiskStore over the agent store (docs/status/namespace-s7.md "Wiring"): startup modes, publication
// settled against the store's census, cancellation, admission, collection around a reader's lease, a
// close while work runs, and the release of a settled publication's image.
#include "detent_local/disk_store.hh"
#include "detent_local/reader.hh"
#include "detent_local/store_table.hh"
#include "generation_file_access.hh"
#include "live_record.hh"
#include "managed_recovery.hh"
#include "paged_snapshot_plan.hh"
#include "segment_names.hh"
#include "snapshot_fixture.hh"
#include "trusted_records.hh"
#include <algorithm>
#include <array>
#include <chrono>
#include <memory>
#include <optional>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <source_location>
#include <sys/file.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
namespace l = detent::local;
namespace d = detent::distribution;
namespace {
void check(bool value, std::source_location where = std::source_location::current()) {
	if (!value)
		throw std::runtime_error("disk store invariant at line " + std::to_string(where.line()));
}
void check_released(const std::shared_ptr<d::StorageLedger> &account) {
	// The runtime may still hold its charged domain control until its current registry pass finishes.
	const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
	while (account->used() && std::chrono::steady_clock::now() < deadline)
		std::this_thread::yield();
	check(!account->used());
}
// The store's work runs here, as the coordinator's worker runs it; advance() settles it.
void drive(const std::shared_ptr<l::DiskStore> &store) {
	for (unsigned turns = 0;; ++turns) {
		check(turns < 100000);
		store->advance();
		auto work = store->work();
		if (!work)
			break;
		work->run();
	}
}
std::shared_ptr<const d::ValidatedSnapshot> snapshot(std::shared_ptr<d::StorageLedger> account,
													 std::uint64_t revision, std::uint32_t key_padding = 0) {
	auto expected = cursor();
	expected.revision = revision;
	d::Limits limits;
	limits.storage_account = std::move(account);
	d::SnapshotDecoder decoder(expected, {"app"}, limits);
	auto encoded = fixture(1, 24 + key_padding, 25, revision);
	if (key_padding) {
		check(key_padding <= 23);
		const auto offset = encoded.find("app:flag");
		check(offset != encoded.npos && offset > 0);
		encoded[offset - 1] = static_cast<char>(0xa8 + key_padding);
		encoded.insert(offset + 8, key_padding, 'x');
	}
	auto input = std::span<const char>(encoded.data(), encoded.size());
	while (!input.empty()) {
		d::WorkBudget budget;
		decoder.feed(input, budget);
	}
	return std::make_shared<const d::ValidatedSnapshot>(decoder.finish());
}
// The census the agent store keeps: every name, one generation per `.lease`.
l::DiskUsage census(const std::filesystem::path &directory) {
	l::DiskUsage usage;
	for (const auto &entry : std::filesystem::directory_iterator(directory)) {
		++usage.entries;
		struct stat info{};
		check(::lstat(entry.path().c_str(), &info) == 0 && info.st_size >= 0);
		usage.bytes += static_cast<std::uint64_t>(info.st_size);
		if (entry.path().extension() == ".lease")
			++usage.generations;
	}
	return usage;
}
std::filesystem::path fresh(const std::filesystem::path &root, std::string_view name) {
	const auto path = root / name;
	std::filesystem::create_directories(path);
	std::filesystem::permissions(path, std::filesystem::perms::owner_all);
	return path;
}
struct Store {
	std::filesystem::path directory;
	d::RetirementDomain domain;
	std::shared_ptr<l::DiskStore> store;
	Store(d::RetirementRuntime &runtime, const std::shared_ptr<d::StorageLedger> &account,
		  const std::filesystem::path &path, l::StoreOpenMode mode, l::DiskLimits limits = {16 << 20, 100, 10},
		  bool residency = false)
		: directory(path), domain(runtime.domain(account, 64)) {
		l::DiskStoreOptions options;
		options.mode = mode;
		options.limits = limits;
		options.residency = residency;
		try {
			store = l::make_disk_store(domain, directory, std::make_shared<int>(1), options);
		} catch (...) {
			domain.close().wait();
			throw;
		}
	}
	~Store() {
		store->close();
		drive(store);
		check(store->drained());
		store.reset();
		domain.close().wait();
	}
	l::RecoveredGeneration recover() {
		return l::detail::ManagedRecovery::recover(directory, l::detail::ManagedRecovery::capture(*store));
	}
	// A full copy at `revision` over the selected generation.
	l::detail::PagedPlan build(std::uint64_t revision) {
		std::optional<l::RecoveredGeneration> actual;
		if (store->selection().descriptor)
			actual.emplace(recover());
		l::detail::PagedSnapshotPlanBuilder builder(snapshot(domain.storage_account(), revision), actual,
													store->directory_identity(), domain.factory(),
													domain.storage_account(), {});
		while (!builder.done()) {
			l::ValidationBudget budget;
			builder.step(budget);
		}
		return builder.take();
	}
	// Publishes `plan` and confirms its recovery, as the coordinator does.
	void publish(l::detail::PagedPlan plan) {
		const auto descriptor = plan.descriptor();
		store->begin(std::move(plan));
		drive(store);
		check(store->publication_status() == l::DiskPublicationStatus::Published);
		check(store->selection().descriptor == descriptor);
		store->confirm_recovered(recover());
		drive(store);
	}
};
void startup_modes(d::RetirementRuntime &runtime, const std::shared_ptr<d::StorageLedger> &account,
				   const std::filesystem::path &root) {
	const auto empty = fresh(root, "modes");
	// An existing store needs its `owner.lock`; a fresh one needs an empty directory.
	bool refused = false;
	try {
		Store missing(runtime, account, empty, l::StoreOpenMode::ExistingManaged);
	} catch (const std::exception &) {
		refused = true;
	}
	check(refused && std::filesystem::is_empty(empty));
	{
		Store created(runtime, account, empty, l::StoreOpenMode::FreshEmpty);
		check(created.store->status() == l::StoreStatus::Ready && !created.store->error());
		check(created.store->selection().knowledge == l::SelectionKnowledge::Absent);
		check(std::filesystem::exists(empty / "owner.lock") && std::filesystem::exists(empty / "change"));
		check(created.store->stats().used == census(empty) && created.store->stats().reserved == l::DiskUsage{});
	}
	refused = false;
	try {
		Store again(runtime, account, empty, l::StoreOpenMode::FreshEmpty);
	} catch (const std::exception &) {
		refused = true;
	}
	check(refused);
	Store reopened(runtime, account, empty, l::StoreOpenMode::ExistingManaged);
	check(reopened.store->status() == l::StoreStatus::Ready &&
		  reopened.store->selection().knowledge == l::SelectionKnowledge::Absent);
}
void publication_and_collection(d::RetirementRuntime &runtime, const std::shared_ptr<d::StorageLedger> &account,
								const std::filesystem::path &root) {
	const auto directory = fresh(root, "publish");
	std::optional<l::Descriptor> last;
	{
		Store s(runtime, account, directory, l::StoreOpenMode::FreshEmpty);
		auto first = s.build(42);
		const auto first_descriptor = first.descriptor();
		s.publish(std::move(first));
		check(s.store->stats().used == census(directory) && s.store->stats().reserved == l::DiskUsage{});
		check(l::read_generation_selection(directory).descriptor == first_descriptor);
		check(s.store->stats().used.generations == 1);
		// A reader holds the first generation while the second is published.
		const auto name = l::generation_name(first_descriptor.generation) + ".lease";
		const int lease = ::open((directory / name).c_str(), O_RDONLY | O_CLOEXEC);
		check(lease >= 0 && ::flock(lease, LOCK_SH | LOCK_NB) == 0);
		std::optional<l::RecoveredGeneration> held(s.recover());
		auto second = s.build(43);
		last = second.descriptor();
		s.publish(std::move(second));
		check(std::filesystem::exists(directory / name) && s.store->stats().used.generations == 2);
		check(s.store->stats().used == census(directory) && !s.store->collection_error());
		check(::close(lease) == 0);
		s.store->request_collection();
		drive(s.store);
		// The recovered first generation holds its lease: the pass defers and announces a retry.
		check(std::filesystem::exists(directory / name) && !s.store->collection_error() &&
			  s.store->collection_retry_at() != std::chrono::steady_clock::time_point::max());
		held.reset();
		// The retirement worker closes a released mapping's lease on its own schedule: collection retries.
		const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
		while (std::filesystem::exists(directory / name) && std::chrono::steady_clock::now() < deadline) {
			s.store->request_collection();
			drive(s.store);
			std::this_thread::yield();
		}
		check(!std::filesystem::exists(directory / name) && s.store->stats().used.generations == 1);
		check(s.store->stats().used == census(directory) && !s.store->collection_error());
		const auto peak = s.store->stats().peak;
		check(peak.generations == 2 && peak.bytes >= s.store->stats().used.bytes);
	}
	Store reopened(runtime, account, directory, l::StoreOpenMode::ExistingManaged);
	check(reopened.store->status() == l::StoreStatus::Ready);
	check(reopened.store->selection().knowledge == l::SelectionKnowledge::Known &&
		  reopened.store->selection().descriptor == last);
	check(reopened.store->stats().used == census(directory));
	// A plan built over a generation that is no longer selected is refused.
	auto stale = reopened.build(44);
	reopened.publish(reopened.build(44));
	bool refused = false;
	try {
		reopened.store->begin(std::move(stale));
	} catch (const std::invalid_argument &) {
		refused = true;
	}
	check(refused && reopened.store->publication_ready());
}
void cancellation_and_admission(d::RetirementRuntime &runtime, const std::shared_ptr<d::StorageLedger> &account,
								const std::filesystem::path &root) {
	const auto directory = fresh(root, "cancel");
	{
		Store s(runtime, account, directory, l::StoreOpenMode::FreshEmpty);
		const auto before = census(directory);
		s.store->begin(s.build(42));
		check(!s.store->publication_ready() && s.store->stats().reserved != l::DiskUsage{});
		s.store->cancel_publication();
		check(s.store->publication_status() == l::DiskPublicationStatus::Cancelled);
		check(s.store->stats().reserved == l::DiskUsage{} && s.store->publication_ready());
		drive(s.store);
		check(census(directory) == before && s.store->selection().knowledge == l::SelectionKnowledge::Absent);
		// Taken work is not cancelled: it runs and settles.
		s.store->begin(s.build(42));
		auto work = s.store->work();
		check(work && !s.store->work());
		s.store->cancel_publication();
		work->run();
		s.store->advance();
		check(s.store->publication_status() == l::DiskPublicationStatus::Published);
	}
	const auto tight = fresh(root, "tight");
	Store s(runtime, account, tight, l::StoreOpenMode::FreshEmpty, {64, 100, 10});
	auto first = s.build(42);
	bool pressure = false;
	try {
		s.store->begin(std::move(first));
	} catch (const l::DiskPressure &) {
		pressure = true;
	}
	check(pressure && s.store->publication_ready() && s.store->stats().reserved == l::DiskUsage{});
	check(!s.store->work());
}
// A cycle reserves the table it writes (review L4): the same new namespace published beside a selected
// one reserves exactly one table entry's bound more than into an empty store.
void table_reserved(d::RetirementRuntime &runtime, const std::shared_ptr<d::StorageLedger> &account,
					const std::filesystem::path &root) {
	std::array<std::uint64_t, 2> reserved{};
	for (const bool beside : {false, true}) {
		Store s(runtime, account, fresh(root, beside ? "reserved beside" : "reserved alone"),
				l::StoreOpenMode::FreshEmpty);
		if (beside)
			s.publish(s.build(41));
		l::detail::PagedSnapshotPlanBuilder builder(snapshot(s.domain.storage_account(), 42), std::nullopt,
													s.store->directory_identity(), s.domain.factory(),
													s.domain.storage_account(), {});
		while (!builder.done()) {
			l::ValidationBudget budget;
			builder.step(budget);
		}
		std::vector<l::NamespacePublication> cycle;
		cycle.push_back({"other", std::make_unique<l::detail::PagedPlan>(builder.take())});
		s.store->begin(std::move(cycle), {}, std::nullopt);
		reserved[beside] = s.store->stats().reserved.bytes;
		check(reserved[beside] != 0);
		s.store->cancel_publication();
		check(s.store->stats().reserved == l::DiskUsage{});
		drive(s.store);
	}
	check(reserved[1] - reserved[0] == l::table_bytes(2) - l::table_bytes(1));
}
void close_while_running(d::RetirementRuntime &runtime, const std::shared_ptr<d::StorageLedger> &account,
						 const std::filesystem::path &root) {
	const auto directory = fresh(root, "close");
	auto domain = runtime.domain(account, 64);
	l::DiskStoreOptions options;
	options.mode = l::StoreOpenMode::FreshEmpty;
	options.limits = {16 << 20, 100, 10};
	auto store = l::make_disk_store(domain, directory, std::make_shared<int>(1), options);
	l::detail::PagedSnapshotPlanBuilder builder(snapshot(domain.storage_account(), 42), std::nullopt,
												store->directory_identity(), domain.factory(),
												domain.storage_account(), {});
	while (!builder.done()) {
		l::ValidationBudget budget;
		builder.step(budget);
	}
	auto plan = builder.take();
	std::weak_ptr<const d::OwnedBuffer> image = plan.bytes();
	store->begin(std::move(plan));
	auto work = store->work();
	check(work && !image.expired());
	store->close();
	check(store->status() == l::StoreStatus::Closing && !store->drained());
	std::thread worker([&] { work->run(); });
	worker.join();
	store->advance();
	check(store->publication_status() == l::DiskPublicationStatus::Published && store->drained());
	// The settled store keeps nothing of the publication, though the taken work is still held: the plan
	// retires on the retirement worker.
	const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
	while (!image.expired() && std::chrono::steady_clock::now() < deadline)
		std::this_thread::yield();
	check(image.expired());
	work.reset();
	store.reset();
	domain.close().wait();
	check(l::read_generation_selection(directory).descriptor.cursor.position == 42);
}
// D43: a store of another layout, older or newer, synthesized from current bytes, is refused once and
// opens empty for a full copy, which the next open keeps; damage still fences. A store as layout 3 wrote
// it (a 320-byte `.image` and the metadata in `.read`) is refused the same way, and collection leaves
// none of its files, `.read` included. Each at one namespace and at S1000's 1,000, and a table past this
// layout's size bound (sparse): the layout decides first. Before the agent's open, every reader reports
// LayoutRefused and leaves the store as it was (the step 3 design's "Where the layout is decided").
void other_layouts(d::RetirementRuntime &runtime, const std::shared_ptr<d::StorageLedger> &account,
				   const std::filesystem::path &root) {
	auto replace = [](const std::filesystem::path &path, std::span<const char> bytes) {
		std::filesystem::remove(path);
		trusted_records::put(path, bytes);
	};
	auto table_of = [](const std::filesystem::path &directory) {
		return l::decode_table(trusted_records::slurp(directory / "selected"));
	};
	// The published table with `extra` more entries: copies of its one entry under other names.
	auto widen = [&](const std::filesystem::path &directory, l::StoreTable table, std::uint32_t extra) {
		for (std::uint32_t i = 0; i < extra; ++i) {
			auto copy = table.entries.front();
			copy.name = "wide" + std::to_string(10000 + i);
			copy.slot = 1 + i;
			table.entries.push_back(std::move(copy));
		}
		std::sort(table.entries.begin(), table.entries.end(),
				  [](const auto &a, const auto &b) { return a.name < b.name; });
		replace(directory / "selected", l::encode_table(table));
		return table;
	};
	const std::vector<std::pair<std::string_view, std::uint32_t>> cases{
		{"table layout", 1},   {"layout 3", 1},       {"root format", 1},  {"root damage", 1},
		{"newer table", 1},    {"table layout", 1000}, {"layout 3", 1000},  {"root format", 1000},
		{"root damage", 1000}, {"newer table", 1000},  {"huge older", 1},   {"huge newer", 1}};
	for (const auto &[change, width] : cases) {
		const auto directory = fresh(root, std::string(change) + " " + std::to_string(width));
		{
			Store s(runtime, account, directory, l::StoreOpenMode::FreshEmpty);
			s.publish(s.build(42));
		}
		auto table = width > 1 ? widen(directory, table_of(directory), width - 1) : table_of(directory);
		check(table.entries.size() == width);
		const auto name = table.entries.front().name;
		const auto image = directory / (l::generation_name(table.entries.front().generation) + ".image");
		const auto read = directory / (l::generation_name(table.entries.front().generation) + ".read");
		const bool newer = change == "newer table" || change == "huge newer";
		if (change.starts_with("huge")) {
			// Only the header's layout field, in a table past `table_bytes` of this layout's maximum.
			auto bytes = trusted_records::slurp(directory / "selected");
			l::write_integer(bytes, 8, newer ? l::agent_store_layout + 1 : l::agent_store_layout - 1, 4);
			replace(directory / "selected", bytes);
			std::filesystem::resize_file(directory / "selected", l::table_bytes(1u << 20) + 1);
		} else if (change == "layout 3") {
			// Layout 3's files: its table's field 3, the root alone in `.image`, the metadata in `.read`.
			auto bytes = trusted_records::slurp(directory / "selected");
			l::write_integer(bytes, 8, 3, 4);
			replace(directory / "selected", bytes);
			const auto record = trusted_records::slurp(image);
			check(record.size() == l::image_record_bytes);
			replace(image, std::span(record).first(l::paged::root_bytes));
			replace(read, std::span(record).subspan(l::paged::root_bytes));
		} else if (change == "table layout" || newer) {
			// An older layout, or a newer one: the current table with only its layout field rewritten, as a
			// table of the previous layout is to this one.
			auto bytes = trusted_records::slurp(directory / "selected");
			l::write_integer(bytes, 8, newer ? l::agent_store_layout + 1 : l::agent_store_layout - 1, 4);
			replace(directory / "selected", bytes);
		} else {
			// Format 3: the current root with its magic and format rewritten, its entry naming its digest.
			// Damage: the same root with the entry's digest left as it was.
			auto bytes = trusted_records::slurp(image);
			bytes[7] = '3';
			l::write_integer(bytes, 8, l::paged::format_version - 1, 4);
			replace(image, bytes);
			if (change == "root format") {
				for (auto &entry : table.entries)
					entry.root = trusted_records::sha(std::span(bytes).first(l::paged::root_bytes));
				replace(directory / "selected", l::encode_table(table));
			}
		}
		// Readers before the agent's open: LayoutRefused, whatever the table's size; nothing removed.
		if (change != "root damage") {
			const auto before = change.starts_with("huge") ? std::vector<char>{} : trusted_records::slurp(directory / "selected");
			const auto size = std::filesystem::file_size(directory / "selected");
			const auto refused = [](auto &&read) {
				try {
					read();
				} catch (const l::LayoutRefused &) {
					return true;
				} catch (const std::exception &) {
				}
				return false;
			};
			// An unnamed read asks for a one-entry table: of 1,000 entries a root's format is not reached.
			if (change != "root format" || width == 1)
				check(refused([&] { l::read_generation_selection(directory); }));
			check(refused([&] { l::read_generation_selection(directory, name); }));
			check(refused([&] { l::read_generation_selections(directory); }));
			if (change != "root format") {
				const int dir = ::open(directory.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
				check(dir >= 0);
				check(refused([&] { l::detail::read_store_table(dir, ::geteuid()); }));
				::close(dir);
			}
			check(std::filesystem::file_size(directory / "selected") == size &&
				  (change.starts_with("huge") || trusted_records::slurp(directory / "selected") == before));
		}
		std::optional<Store> reopening;
		reopening.emplace(runtime, account, directory, l::StoreOpenMode::ExistingManaged);
		auto &reopened = *reopening;
		// Damage fences and keeps every file.
		if (change == "root damage") {
			check(reopened.store->status() == l::StoreStatus::Fenced && !reopened.store->refusal());
			check(std::filesystem::exists(directory / "selected") && std::filesystem::exists(image));
			continue;
		}
		check(reopened.store->status() == l::StoreStatus::Ready && reopened.store->refusal() &&
			  reopened.store->selection().knowledge == l::SelectionKnowledge::Absent);
		reopened.publish(reopened.build(43));
		reopened.store->request_collection();
		drive(reopened.store);
		check(!std::filesystem::exists(image) && !std::filesystem::exists(read) &&
			  reopened.store->stats().used == census(directory));
		for (const auto &entry : std::filesystem::directory_iterator(directory))
			check(entry.path().extension() != ".read");
		check(table_of(directory).entries.front().cursor.position == 43);
		// Refused once: the refetched store opens as itself and recovers its generation.
		const auto refetched = reopened.store->selection().descriptor;
		reopening.reset();
		Store again(runtime, account, directory, l::StoreOpenMode::ExistingManaged);
		check(again.store->status() == l::StoreStatus::Ready && !again.store->refusal() &&
			  again.store->selection().descriptor == refetched);
		check(again.recover().descriptor() == *refetched);
	}
}
// A second open over a running agent takes no part of the store: the owner lock refuses it before it
// reads the table, so a table of another layout stays for the lock's holder (L3).
void refused_under_lock(d::RetirementRuntime &runtime, const std::shared_ptr<d::StorageLedger> &account,
						const std::filesystem::path &root) {
	const auto directory = fresh(root, "refused under lock");
	{
		Store s(runtime, account, directory, l::StoreOpenMode::FreshEmpty);
		s.publish(s.build(42));
	}
	auto bytes = trusted_records::slurp(directory / "selected");
	l::write_integer(bytes, 8, l::agent_store_layout + 1, 4);
	std::filesystem::remove(directory / "selected");
	trusted_records::put(directory / "selected", bytes);
	const int lock = ::open((directory / "owner.lock").c_str(), O_RDONLY | O_CLOEXEC);
	check(lock >= 0 && ::flock(lock, LOCK_EX | LOCK_NB) == 0);
	bool rejected = false;
	try {
		Store second(runtime, account, directory, l::StoreOpenMode::ExistingManaged);
	} catch (const std::exception &) {
		rejected = true;
	}
	check(rejected && trusted_records::slurp(directory / "selected") == bytes);
	::close(lock);
	Store owner(runtime, account, directory, l::StoreOpenMode::ExistingManaged);
	check(owner.store->status() == l::StoreStatus::Ready && owner.store->refusal() &&
		  !std::filesystem::exists(directory / "selected"));
}
// The store reports what it keeps wired (store-residency.md): disabled unless asked; asked, at open and
// after each settled publication, the selected table's reader files, summed here from the directory.
void residency_reported(d::RetirementRuntime &runtime, const std::shared_ptr<d::StorageLedger> &account,
						const std::filesystem::path &root) {
	const auto directory = fresh(root, "residency");
	struct rlimit limit{};
	check(::getrlimit(RLIMIT_MEMLOCK, &limit) == 0);
	limit.rlim_cur = limit.rlim_max; // a store of a few pages fits any default hard limit
	check(::setrlimit(RLIMIT_MEMLOCK, &limit) == 0);
	{
		Store plain(runtime, account, directory, l::StoreOpenMode::FreshEmpty);
		check(plain.store->residency_stats() == l::ResidencyStats{});
	}
	Store s(runtime, account, directory, l::StoreOpenMode::ExistingManaged, {16 << 20, 100, 10}, true);
	const auto change = std::filesystem::file_size(directory / "change");
	auto r = s.store->residency_stats();
	check(r.state == l::ResidencyState::On && r.wanted_files == 1 && r.wired_files == 1 &&
		  r.wanted_bytes == change && r.wired_bytes == change && r.refusals == 0);
	for (const std::uint64_t revision : {42, 43}) {
		s.publish(s.build(revision));
		std::uint64_t files = 0, bytes = 0;
		const auto add = [&](const std::string &name) {
			++files;
			bytes += std::filesystem::file_size(directory / name);
		};
		std::ifstream in(directory / "selected", std::ios::binary);
		const std::string table_bytes{std::istreambuf_iterator<char>(in), {}};
		add("selected");
		add("change");
		for (const auto &entry : l::decode_table(table_bytes).entries) {
			const auto generation = l::generation_name(entry.generation);
			add(generation + ".image");
			std::ifstream live_in(directory / (generation + ".live"), std::ios::binary);
			const std::string live{std::istreambuf_iterator<char>(live_in), {}};
			for (const auto &row : l::detail::decode_live_record(live, 1u << 20).rows)
				add(std::string(l::detail::SegmentNames(row.segment).payload_name()));
		}
		r = s.store->residency_stats();
		check(r.state == l::ResidencyState::On && r.wanted_files == files && r.wired_files == files &&
			  r.wanted_bytes == bytes && r.wired_bytes == bytes && r.refusals == 0);
	}
}
} // namespace
int main() {
	try {
		const auto root =
			std::filesystem::current_path() / ".scratch" / ("disk-store-" + std::to_string(::getpid()));
		std::filesystem::create_directories(root);
		std::filesystem::permissions(root, std::filesystem::perms::owner_all);
		auto baseline = std::make_shared<d::StorageLedger>(1024 * 1024);
		auto account = std::make_shared<d::StorageLedger>(256ull << 20);
		d::RetirementRuntime runtime(baseline, 2);
		startup_modes(runtime, account, root);
		check_released(account);
		publication_and_collection(runtime, account, root);
		check_released(account);
		cancellation_and_admission(runtime, account, root);
		check_released(account);
		table_reserved(runtime, account, root);
		check_released(account);
		close_while_running(runtime, account, root);
		check_released(account);
		other_layouts(runtime, account, root);
		refused_under_lock(runtime, account, root);
		check_released(account);
		residency_reported(runtime, account, root);
		check_released(account);
		std::filesystem::remove_all(root);
		runtime.shutdown();
		std::cout << "startup modes, census settlement, cancellation, admission, the reserved table, collection around a lease and "
					 "close while running, older and newer layouts refused once and refetched, and residency reported passed\n";
	} catch (const std::exception &error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}

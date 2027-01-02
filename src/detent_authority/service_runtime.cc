// The service's owner loop (Service::run): the one coroutine that admits, orders, applies, exports and settles every task.
#include "service.hh"
#include "service_internal.hh"
#include "frames_export.hh"
#include "history_format.hh"
#include "layout_export.hh"
#include "peer_history.hh"
#include "detent/assert_off_loop.hh"
#include "detent/json_schema.hh"
#include "detent/json_schema_internal.hh"
#include "detent/scope.hh"
#include "detent/validation.hh"
#include "detent_distribution/memory_resource.hh"
#include "detent_transport/await_io.hh"
#include "detent_distribution_http/reply_pump.hh"
#include "prepared.hh"
#include "read_reply.hh"
#include <algorithm>
#include <array>
#include <asio.hpp>
#include <cctype>
#include <cerrno>
#include <fcntl.h>
#include <http_owned_stream.h>
#include <logger.h>
#include <time.h>
#if defined(__APPLE__) || defined(__FreeBSD__) || defined(__linux__)
#include <completion/asio_completion.h>
#include <completion/native_completion.h>
#include <journal/mutation.h>
#endif
#include <completion/posix.h>
#include <fstream>
#include <limits>
#include <mutex>
#include <metrics.hh>
#include <random>
#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>
#include <sha256.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

namespace detent::authority {
namespace {
std::optional<std::uint64_t> owner_cpu_ns() noexcept {
#ifdef CLOCK_THREAD_CPUTIME_ID
	timespec value{};
	if (::clock_gettime(CLOCK_THREAD_CPUTIME_ID, &value) || value.tv_sec < 0 || value.tv_nsec < 0 ||
		value.tv_nsec >= 1000000000)
		return std::nullopt;
	auto seconds = static_cast<std::uint64_t>(value.tv_sec);
	auto nanoseconds = static_cast<std::uint64_t>(value.tv_nsec);
	if (seconds > (std::numeric_limits<std::uint64_t>::max() - nanoseconds) / 1000000000)
		return std::nullopt;
	return seconds * 1000000000 + nanoseconds;
#else
	return std::nullopt;
#endif
}
std::string duration_json(const kronuz::metrics::DurationSnapshot &sample) {
	std::string result = "{\"count\":" + std::to_string(sample.count) +
						 ",\"sum_ns\":" + std::to_string(sample.sum_ns) +
						 ",\"maximum_ns\":" + std::to_string(sample.maximum_ns) + ",\"buckets\":[";
	for (std::size_t i = 0; i < sample.buckets.size(); ++i) {
		if (i) {
			result += ',';
		}
		result += std::to_string(sample.buckets[i]);
	}
	return result + "]}";
}
std::optional<std::string> fenced_reason(kronuz::consensus::Actions &actions) {
	for (auto &action : actions)
		if (auto fenced = std::get_if<kronuz::consensus::Fenced>(&action))
			return std::move(fenced->reason);
	return std::nullopt;
}
// `what` and the reason a fenced worker reports once, after its other actions. A store that an IO
// failure fenced has no reason until the worker's next turn reports it, so that turn runs here.
// `drained` are actions the caller already took from the node, which may hold the Fenced.
std::string fence_reason(Node &node, std::string what, kronuz::consensus::Actions drained = {}) {
	auto actions = node.take_network_actions();
	auto reason = fenced_reason(drained);
	if (!reason)
		reason = fenced_reason(actions);
	if (!reason)
		node.worker().run_one({0, 0});
	for (unsigned turn = 0; !reason && turn < 3; ++turn) {
		actions = node.worker().take_actions();
		reason = fenced_reason(actions);
	}
	return reason ? what + ": " + *reason : what;
}
// The storage format this build reads and writes. A change to a stored or replicated byte takes D5's
// two releases: K reads both formats and stamps the old, K+1 stamps the new; a format K does not read
// is refused here, before the journal opens (docs/mechanisms/format-refusal.md).
constexpr unsigned storage_format = 2;
constexpr const char *format_file = "format";
std::string format_stamp(unsigned format) { return "detent authority storage format " + std::to_string(format) + "\n"; }
// A directory of a format this build does not read is refused at startup, naming both formats and the
// release that reads it; `unchanged` when the refusal ran before anything opened the directory.
[[noreturn]] void refuse_format(const std::filesystem::path &directory, const std::string &found,
								const std::optional<unsigned> &format, bool unchanged) {
	throw std::runtime_error("authority storage format error: " + directory.string() + " " + found +
							 "; this build reads storage format " + std::to_string(storage_format) +
							 (format ? "; run a Detent release that reads format " + std::to_string(*format) : "") +
							 (unchanged ? " (the directory is unchanged)" : ""));
}
// The time the owner waits on storage: blocked in its own syncs, or asleep while a sync it awaits runs
// on a storage worker (the journal's always, history's once the stop awaits it). A sleep counts in slices,
// each to its due time plus `slack`: an owner that resumes later ran something else meanwhile (a handler,
// a blocking call), which is its own time, as is its work and a sleep with no awaited sync running (a
// job's writes, and the workers' and the owner's scheduling between a job's steps). Workers report their
// syncs from their threads, so the state is kept under a mutex.
struct StorageWait {
	static constexpr auto slice = std::chrono::milliseconds(10), slack = std::chrono::milliseconds(2);
	enum Queue : unsigned { journal, history };
	std::mutex mutex;
	bool syncing = false, asleep = false, history_awaited = false;
	unsigned syncs[2] = {}; // the workers' syncs in progress, by queue
	Clock::time_point since{}, due{};
	std::uint64_t total_ns = 0;
	std::uint64_t open_ns(Clock::time_point now) const noexcept {
		if (syncing)
			return elapsed_ns(since, now);
		if (!asleep || !(syncs[journal] || (history_awaited && syncs[history])))
			return 0;
		const auto end = std::min(now, due + slack);
		return end > since ? elapsed_ns(since, end) : 0;
	}
	template <class Change> void change(Change change) noexcept {
		std::lock_guard lock(mutex);
		const auto now = Clock::now();
		total_ns += open_ns(now);
		change();
		since = now;
	}
	void sync(bool on) noexcept { change([&] { syncing = on; }); }
	void job_sync(Queue queue, bool on) noexcept { change([&] { on ? ++syncs[queue] : --syncs[queue]; }); }
	void sleep(Clock::time_point until) noexcept {
		change([&] {
			asleep = true;
			due = until;
		});
	}
	void wake() noexcept { change([&] { asleep = false; }); }
	void await_history() noexcept { change([&] { history_awaited = true; }); }
	std::uint64_t ns() noexcept {
		std::lock_guard lock(mutex);
		return total_ns + open_ns(Clock::now());
	}
};
// Set on the owner's thread while its runtime runs: the syncs that thread issues are the owner's own.
thread_local StorageWait *owner_storage = nullptr;
// The service's sync calls: each times itself into `wait` (the owner's own sync on the owner's thread, a
// job's on a worker), then makes the call the default seam names (the system's, unless a test replaced it).
const kronuz::journal::detail::SyncSeam &default_seam() noexcept { return kronuz::journal::detail::sync_seams.entries[0]; }
template <class Call> int time_sync(StorageWait *wait, StorageWait::Queue queue, Call call) noexcept {
	const bool owner = wait && wait == owner_storage;
	if (wait)
		owner ? wait->sync(true) : wait->job_sync(queue, true);
	const int result = call();
	const int error = errno;
	if (wait)
		owner ? wait->sync(false) : wait->job_sync(queue, false);
	errno = error;
	return result;
}
// The owner's own sync of a file outside the journal's and history's IO (the parent, the format stamp).
int timed_fsync(int fd) noexcept {
	return time_sync(owner_storage, StorageWait::journal, [&] { return default_seam().fsync_call(fd); });
}
// The wait each slot's sync calls report to: a runtime holds one slot, and its journal's and history's
// files sync through that slot's calls, so a sync on a storage worker reaches the owner awaiting it.
constexpr std::size_t sync_slots = 64;
// The read lease's drift bound, parts per million (voter-read-freshness.md, "Clocks"): 1%.
constexpr std::uint64_t lease_drift = 10000;
// The Core's clock (voter-read-freshness.md, "Clocks"): Ticks, frames' `Receive::at` and the lease
// check read it, in ms since `origin_`. It is monotonic and counts system suspend, which
// `steady_clock` does not on Linux or macOS. Ticks and frames round down, the check rounds up.
class LeaseClock {
  public:
	std::uint64_t floor() const noexcept { return (read() - origin_) / 1000000; }
	std::uint64_t ceil() const noexcept { return (read() - origin_ + 999999) / 1000000; }
	// The owner's sleep deadline for Core time `at`.
	Clock::time_point steady(std::uint64_t at) const noexcept {
		const auto now = floor();
		return Clock::now() + std::chrono::milliseconds(at > now ? at - now : 0);
	}

  private:
	static std::uint64_t read() noexcept {
		timespec at{};
#if defined(__linux__)
		::clock_gettime(CLOCK_BOOTTIME, &at);
#elif defined(__APPLE__)
		::clock_gettime(CLOCK_MONOTONIC_RAW, &at);
#else
		::clock_gettime(CLOCK_MONOTONIC, &at);
#endif
		return std::uint64_t(at.tv_sec) * 1000000000 + std::uint64_t(at.tv_nsec);
	}
	std::uint64_t origin_ = read();
};
std::array<std::atomic<StorageWait *>, sync_slots> sync_sinks{};
// A slot's timer, told each sync's start and end by completion on every backend: the owner's own
// blocking call on its thread, or a job's (a worker's call, a native queued sync) while the owner sleeps.
template <std::size_t Slot, StorageWait::Queue Queue> void slot_timer(kronuz::journal::SyncRun run, bool started) noexcept {
	StorageWait *wait = sync_sinks[Slot].load(std::memory_order_acquire);
	if (!wait)
		return;
	if (run == kronuz::journal::SyncRun::call && wait == owner_storage)
		wait->sync(started);
	else
		wait->job_sync(Queue, started);
	if (const auto next = default_seam().timer) // the default seam's timer, a test's probe
		next(run, started);
}
template <std::size_t Slot, StorageWait::Queue Queue> void slot_syncs(kronuz::journal::PosixIO &io) {
	io.time_syncs(&slot_timer<Slot, Queue>);
}
template <StorageWait::Queue Queue, std::size_t... Slots>
constexpr std::array<void (*)(kronuz::journal::PosixIO &), sizeof...(Slots)> slot_tables(std::index_sequence<Slots...>) {
	return {&slot_syncs<Slots, Queue>...};
}
constexpr std::array<std::array<void (*)(kronuz::journal::PosixIO &), sync_slots>, 2> slot_calls{
	slot_tables<StorageWait::journal>(std::make_index_sequence<sync_slots>{}),
	slot_tables<StorageWait::history>(std::make_index_sequence<sync_slots>{})};
// A runtime's slot, held from its construction until its queues' workers are gone.
struct SyncSlot {
	std::size_t index = 0;
	explicit SyncSlot(StorageWait &wait) {
		for (; index < sync_slots; ++index)
			if (StorageWait *free = nullptr; sync_sinks[index].compare_exchange_strong(free, &wait))
				return;
		throw std::runtime_error("authority storage timing: more than " + std::to_string(sync_slots) +
								 " services in one process");
	}
	SyncSlot(const SyncSlot &) = delete;
	SyncSlot &operator=(const SyncSlot &) = delete;
	~SyncSlot() { sync_sinks[index].store(nullptr, std::memory_order_release); }
	// `io`, its files syncing through this slot's calls for `queue`; before it opens any file.
	template <class Pointer> Pointer timed(Pointer io, StorageWait::Queue queue) const {
		slot_calls[queue][index](*io);
		return io;
	}
};
// Writes the stamp durably: a temporary file, synced, renamed, and the directory synced.
void write_format_stamp(const std::filesystem::path &history) {
	auto path = history / format_file;
	auto temporary = path;
	temporary += ".tmp";
	int fd = ::open(temporary.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC | O_NOFOLLOW, 0600);
	check(fd >= 0, "authority format stamp");
	auto bytes = format_stamp(storage_format);
	bool written = ::write(fd, bytes.data(), bytes.size()) == static_cast<ssize_t>(bytes.size()) && timed_fsync(fd) == 0;
	::close(fd);
	check(written && ::rename(temporary.c_str(), path.c_str()) == 0, "authority format stamp");
	int directory = ::open(history.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
	check(directory >= 0, "authority format stamp");
	bool synced = timed_fsync(directory) == 0;
	::close(directory);
	check(synced, "authority format stamp");
}
// Checks the stamp beside the history files before the journal opens. Another stamp (format 1 or a
// newer one) or an unreadable one is refused. A directory with a journal and no stamp is unknown:
// it returns true and the caller decides by replay. A new directory is stamped.
bool check_storage_format(const std::filesystem::path &journal, const std::filesystem::path &history) {
	std::ifstream file(history / format_file, std::ios::binary);
	if (file) {
		std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		for (unsigned format = 0; format < 100; ++format)
			if (text == format_stamp(format)) {
				if (format != storage_format)
					refuse_format(journal, "is in storage format " + std::to_string(format), format, true);
				return false;
			}
		refuse_format(journal, "has an unreadable format stamp", std::nullopt, true);
	}
	if (std::filesystem::exists(journal / "manifest"))
		return true;
	write_format_stamp(history);
	return false;
}
std::string result_json(Result r) {
	constexpr const char *names[] = {
		"invalid",			 "applied",		   "no_change",	   "conflict",
		"unknown_session",	 "session_fenced", "out_of_order", "result_unavailable",
		"identity_conflict", "capacity",	   "exhausted"};
	return "{\"status\":\"" + std::string(names[static_cast<unsigned>(r.status)]) +
		   "\",\"revision\":" + std::to_string(r.revision) +
		   ",\"namespace_revision\":" + std::to_string(r.namespace_revision) +
		   ",\"generation\":" + std::to_string(r.generation) + ",\"sequence\":" + std::to_string(r.sequence) +
		   "}";
}
const char *read_failure(const Completion &completion, bool fenced) noexcept {
	if (completion.read && !fenced) {
		if (completion.rejection == kronuz::consensus::RejectReason::NotLeader)
			return "{\"error\":\"source_not_leader\"}";
		if (completion.rejection == kronuz::consensus::RejectReason::Busy)
			return "{\"error\":\"admission_full\"}";
	}
	return "{\"error\":\"outcome_unknown\"}";
}
int result_status(Result r) {
	switch (r.status) {
	case Status::Applied:
	case Status::NoChange:
		return 200;
	case Status::Capacity:
		return 429;
	default:
		return 409;
	}
}
} // namespace
struct Service::Runtime {
	asio::io_context &io;
	task::asio_scheduler &scheduler;
	detent::OwnerWake wake; // storage and history completions end the owner's sleep
	bool active = false;
	std::exception_ptr failure;
	kronuz::metrics::DurationHistogram<> owner_turn, owner_cpu, wake_lateness, job_settlement,
		fenced_job_observed;
	kronuz::metrics::Counter cpu_clock_errors;
	struct Flight {
		std::shared_ptr<kronuz::journal::IOOperation> operation;
		Clock::time_point admitted;
	};
	std::optional<Flight> storage_flight;
#ifdef DETENT_ROUND_TRACE
	// A trace build's per-round events, written beside the journal directory at stop
	// (docs/perf/ingestion-calibration.md, "Round attribution").
	struct TraceEvent {
		std::int64_t t;
		std::uint32_t kind, detail;
		std::uint64_t a, b;
	};
	enum TraceKind : std::uint32_t { trace_job_admitted = 1, trace_job_ended_kind, trace_send, trace_commit, trace_receipt, trace_turn,
								 trace_admitted, trace_proposed, trace_taken };
	std::vector<TraceEvent> trace = [] {
		std::vector<TraceEvent> events;
		events.reserve(std::size_t{1} << 20);
		return events;
	}();
	Clock::time_point trace_job_ended{};
	std::uint64_t trace_committed = 0;
	static std::int64_t trace_ns(Clock::time_point at) noexcept {
		return std::chrono::duration_cast<std::chrono::nanoseconds>(at.time_since_epoch()).count();
	}
	void record(Clock::time_point at, TraceKind kind, std::uint32_t detail, std::uint64_t a, std::uint64_t b) {
		trace.push_back({trace_ns(at), kind, detail, a, b});
	}
	void write_trace(std::filesystem::path path) const {
		path += ".round-trace";
		std::ofstream out(path, std::ios::binary | std::ios::trunc);
		const std::uint32_t version = 1, size = sizeof(TraceEvent);
		const std::uint64_t count = trace.size();
		out.write("DETENTRT", 8);
		out.write(reinterpret_cast<const char *>(&version), sizeof version);
		out.write(reinterpret_cast<const char *>(&size), sizeof size);
		out.write(reinterpret_cast<const char *>(&count), sizeof count);
		out.write(reinterpret_cast<const char *>(trace.data()), static_cast<std::streamsize>(count * size));
		check(static_cast<bool>(out.flush()), "round trace write");
	}
#endif
	// History's writes (D6) run on their own queue, beside the journal's storage jobs.
	bool history_active = false;
	// The owner's storage wait: the syncs it awaits are the journal's always, history's once it stops (its
	// drain waits for them; a start or a serving pass does not). The slot outlives the queues' workers.
	StorageWait storage;
	SyncSlot sync_slot{storage};
	void await_history() { storage.await_history(); }
	// A job the owner awaits is in flight: its sleeps go in slices.
	bool awaiting() const noexcept { return active || (storage.history_awaited && history_active); }
#if defined(__APPLE__) || defined(__FreeBSD__) || defined(__linux__)
	using Driver = kronuz::journal::AsioCompletionDriver<kronuz::journal::NativeCompletionQueue>;
	std::shared_ptr<kronuz::journal::NativeCompletionQueue> queue, history_queue;
	std::shared_ptr<Driver> driver, history_driver;
	Runtime(const ServiceOptions &options, detent::OwnerLoop &owner)
		: io(owner.io()), scheduler(owner.scheduler()), wake(owner.wake()) {
		using Policy = kronuz::journal::CompletionPolicy;
		const auto policy = options.storage_backend == "native"	  ? Policy::RequireNative
							: options.storage_backend == "fallback" ? Policy::Fallback
																	: Policy::Automatic;
		for (auto *each : {&queue, &history_queue})
			*each = std::make_shared<kronuz::journal::NativeCompletionQueue>(policy);
		driver = std::make_shared<Driver>(scheduler, queue, true);
		history_driver = std::make_shared<Driver>(scheduler, history_queue, true);
	}

#else
	Runtime(const ServiceOptions &, detent::OwnerLoop &owner)
		: io(owner.io()), scheduler(owner.scheduler()), wake(owner.wake()) {}
#endif
	void dispatch(const std::shared_ptr<Node> &owner) {
		auto &node = *owner;
		if (storage_flight && !active && storage_flight->operation->done() &&
			(!node.worker().owns_io_operation(storage_flight->operation) || node.worker().fenced())) {
			auto &histogram = node.worker().fenced() ? fenced_job_observed : job_settlement;
			histogram.observe(elapsed_ns(storage_flight->admitted));
#ifdef DETENT_ROUND_TRACE
			record(trace_job_ended, trace_job_ended_kind, 0, static_cast<std::uint64_t>(trace_ns(Clock::now())),
				   node.worker().fenced());
#endif
			storage_flight.reset();
		}
#if defined(__APPLE__) || defined(__FreeBSD__) || defined(__linux__)
		if (auto operation = node.worker().take_io_operation()) {
			if (active) {
				throw std::logic_error("authority dispatched overlapping storage jobs");
			}
			if (storage_flight) {
				throw std::logic_error("authority overlapped unsettled storage observations");
			}
			storage_flight.emplace(Flight{operation, Clock::now()});
#ifdef DETENT_ROUND_TRACE
			record(storage_flight->admitted, trace_job_admitted,
				   operation->done() ? ~std::uint32_t{0} : static_cast<std::uint32_t>(operation->request().kind), 0, 0);
#endif
			active = true;
			try {
				task::spawn(task::scheduler_ref::of(scheduler), driver->run(operation),
							[this, owner, operation](std::exception_ptr error) {
								if (error) {
									// A dead driver cannot gracefully reap an original
									// still owned by its backend. Follow its fail-stop
									// policy rather than refunding or waiting forever.
									if (operation->in_flight())
										std::terminate();
									failure = error;
									owner->worker().storage_operation_failed(
										operation, "authority completion driver failed");
								}
#ifdef DETENT_ROUND_TRACE
								trace_job_ended = Clock::now();
#endif
								active = false;
								wake.raise();
							});
			} catch (...) {
				active = false;
				if (operation->in_flight())
					std::terminate();
				node.worker().storage_operation_failed(operation, "authority completion dispatch failed");
				throw;
			}
		}
		if (auto operation = history_active ? nullptr : node.take_history_operation()) {
			history_active = true;
			try {
				task::spawn(task::scheduler_ref::of(scheduler), history_driver->run(operation),
							[this, operation](std::exception_ptr error) {
								// A dead driver leaves the write unsettled: fail-stop, as storage does.
								if (error) {
									if (operation->in_flight())
										std::terminate();
									failure = error;
								}
								history_active = false;
								wake.raise();
							});
			} catch (...) {
				history_active = false;
				if (operation->in_flight())
					std::terminate();
				throw;
			}
		}
#else
		if (auto operation = node.take_history_operation())
			kronuz::journal::drive_synchronously(*operation);
#endif
	}
	task::task<void> run(Service &service, std::promise<void> &ready);
	// Sleeps on `timer` until `until`, or until a wake cancels the wait. While a job it awaits is in flight
	// it sleeps in slices, so a slice's lateness bounds what the storage wait counts.
	task::task<void> sleep(asio::steady_timer &timer, Clock::time_point until) {
		for (;;) {
			const auto due = awaiting() ? std::min(until, Clock::now() + StorageWait::slice) : until;
			wake.arm(timer, due);
			const bool raised = timer.expiry() != due; // a raise since the turn began: it expires at once
			struct Asleep {
				StorageWait &wait;
				Asleep(StorageWait &w, Clock::time_point due) : wait(w) { wait.sleep(due); }
				~Asleep() { wait.wake(); }
			} asleep{storage, due};
			const auto error = co_await task::await_asio<void(asio::error_code)>(
				[&](auto handler) { timer.async_wait(std::move(handler)); });
			if (error && error != asio::error::operation_aborted)
				throw asio::system_error(error);
			if (error || raised || due == until)
				co_return;
		}
	}
};
// The runtime's frame lives on the owner; a failure after admission fences the service.
task::task<void> Service::run(std::promise<void> ready) {
	try {
		Runtime runtime(options_, owner_);
		try {
			co_await runtime.run(*this, ready);
		} catch (...) {
			// A failure before admission settles the constructor; later ones find it settled.
			try {
				ready.set_exception(std::current_exception());
			} catch (const std::future_error &) {
			}
			std::lock_guard lock(mutex_);
			stopping_ = true;
			health_stamp_ = Clock::now();
			health_ = std::string("{\"mode\":\"") +
					  (options_.peers ? "durable_fixed_voters" : "durable_single_voter") +
					  "\",\"fenced\":true}";
		}
	} catch (...) {
		// A backend/runtime failure before admission must settle the constructor.
		try {
			ready.set_exception(std::current_exception());
		} catch (const std::future_error &) {
		}
	}
}
task::task<void> Service::Runtime::run(Service &service, std::promise<void> &ready) {
	auto &options_ = service.options_;
	auto &mutex_ = service.mutex_;
	auto &stopping_ = service.stopping_;
	auto &queue_ = service.queue_;
	auto &busy_producers_ = service.busy_producers_;
	auto &health_ = service.health_;
	auto accounting_ = service.accounting_;
	asio::steady_timer timer(io);
	struct ReleaseWake { // the wake forgets `timer` before it is destroyed, however run() ends
		detent::OwnerWake &wake;
		~ReleaseWake() { wake.release(); }
	} release_wake{wake};
	struct OwnStorage { // this thread's syncs are the owner's storage wait while run() runs
		explicit OwnStorage(StorageWait &wait) { owner_storage = &wait; }
		~OwnStorage() { owner_storage = nullptr; }
	} own_storage{storage};
	std::shared_ptr<Node> owned_node;
	std::shared_ptr<AuthorityPeers> peers;
	// A start or stop step visits the node again at once: each visit advances budgeted work that no wake
	// announces. Only while storage or history I/O or a peer history fetch is in flight does it sleep,
	// until that completion's wake (250 ms bounds one missed).
	constexpr auto storage_wait = std::chrono::milliseconds(250);
	std::size_t fetching = 0; // peer history fetches not yet answered
	auto in_flight = [&] { return active || history_active || fetching; };
	// Turns that ended with a peer input retained, by Peers or held by the Worker, waiting on the Worker's
	// persistence in flight, and the 1 ms polls among them.
	kronuz::metrics::Counter retained_io_turns, retained_io_polls;
	// A start step's visit that left `budget` did no work (none spent, nothing to reclaim, nothing runnable in
	// the worker) and has I/O in flight: only then is a sleep waiting, not work left undone.
	auto idle = [&](const CommandWorkBudget &budget) {
		const CommandWorkBudget full;
		return in_flight() && budget.bytes == full.bytes && budget.records == full.records &&
			   budget.updates == full.updates && budget.receipts == full.receipts &&
			   !owned_node->worker().runnable() && !owned_node->state().reclamation_pending();
	};
	std::shared_ptr<PeerHistory> peer_history;

	std::map<std::uint64_t, std::vector<std::shared_ptr<Task>>> pending;
	std::uint64_t next = 0;
	bool started = false;
	std::uint64_t last_tick = 0;
	auto election_delay = [&] {
		std::uint32_t entropy = 0;
		check(RAND_bytes(reinterpret_cast<unsigned char *>(&entropy), sizeof(entropy)) == 1,
			  "election entropy");
		const auto &timing = options_.node.timing;
		return timing.election_min + entropy % (timing.election_max - timing.election_min + 1);
	};
	using Tasks = std::vector<std::shared_ptr<Task>>;
	using PendingTasks = std::map<std::uint64_t, Tasks>;
	struct Preparation {
		Tasks tasks;
		std::shared_ptr<Task> current;
		std::optional<CommandEncoder> encoder;
		std::optional<EncodedCommand> encoded;
		std::optional<ProposalBuilder> builder;
		std::optional<PreparedProposal> proposal;
		PendingTasks::node_type waiter;
		std::uint64_t request = 0;
		bool sealed = false, cancelling = false;
		std::size_t cancelled = 0;
		Preparation() { tasks.reserve(64); }
	};
	struct ReadyRead {
		std::shared_ptr<Task> task;
		std::uint64_t boundary = 0;
	};
	std::vector<ReadyRead> ready_reads(options_.requests);
	std::size_t read_head = 0, read_tail = 0, read_count = 0;
	struct ReadSlot {
		std::shared_ptr<Task> task;
		State capture;
		std::optional<ReadReplyEncoder> encoder;
		std::shared_ptr<ReplyAdmission> reservation;
		bool retiring = false, quota_blocked = false;
		ReadSlot(std::shared_ptr<Task> t, const State &state) : task(std::move(t)), capture(state) {}
	};
	std::optional<ReadSlot> reading;
	std::shared_ptr<ChangeHistory> history;
	// W5/W6 sessions: their table, the requests on the owner, and the one answer in flight.
	std::optional<NamespaceSessions> frames_sessions;
	LayoutExport layout_export;
	std::optional<HeldFile> held_file;
	std::vector<std::shared_ptr<Task>> frames_tasks;
	struct FramesSlot {
		std::shared_ptr<Task> task;
		std::optional<FramesExport> exporter;
		std::shared_ptr<const distribution::OwnedBuffer> pending;
		bool retiring = false;
	};
	std::optional<FramesSlot> framing;
	Clock::time_point enabling_at{};
	std::uint64_t unsealed_after = 0; // The seal index unsealed changes follow, and since when.
	std::optional<Clock::time_point> unsealed_since;
	Clock::time_point sealing_at{};
	kronuz::metrics::Counter frames_answers, frames_idle, frames_held_back, frames_errors;
	// Voter read freshness (docs/design/voter-read-freshness.md, "Lease"): a v2 Open or Next and the history
	// routes answer only while this member's read lease covers its applied state, checked against the
	// clock read after the answer is composed. `lease_left` is the lease left at each answer.
	const LeaseClock lease_clock;
	kronuz::metrics::Counter lease_refusals;
	kronuz::metrics::DurationHistogram<> lease_left;
	auto lease_until = [&] { return owned_node->worker().lease_until(owned_node->state().applied_index()); };
	// The lease left at the applied state, in ms; 0 for none.
	auto lease_ms = [&] {
		const auto until = lease_until(), now = lease_clock.ceil();
		return until > now ? until - now : 0;
	};
	// The end of this member's lease at any index, as Core time; 0 for none. A member whose apply trails
	// its lease's index (a write committed, not yet applied) still holds it.
	auto lease_held_until = [&] {
		return owned_node->worker().lease_until(std::numeric_limits<kronuz::consensus::Index>::max());
	};
	// Whether an answer composed before this call may leave ("Answer gate"): Leased counts its lease left,
	// Trailing (the lease held past the applied index) a wait for the application, Ended a refusal.
	enum class Gate { Leased, Trailing, Ended };
	kronuz::metrics::Counter lease_waits;
	auto lease_gate = [&] {
		if (const auto left = lease_ms()) {
			lease_left.observe(left * 1000000);
			return Gate::Leased;
		}
		if (lease_held_until() > lease_clock.ceil()) {
			lease_waits.add();
			return Gate::Trailing;
		}
		lease_refusals.add();
		return Gate::Ended;
	};
	// Layouts and files waiting for their member's application (Gate::Trailing).
	std::vector<std::shared_ptr<Task>> history_trailing;
	kronuz::metrics::Counter export_expired, export_disconnected, export_limits;
	std::vector<Completion> held_completions;
	std::size_t completion_cursor = 0, completion_task = 0;
	std::uint64_t expiry_request = 0;
	std::size_t expiry_task = 0;
	bool read_first = false;
	std::optional<Preparation> preparing;
	std::shared_ptr<Task> carry_task;
	std::optional<EncodedCommand> carry;
	std::vector<std::shared_ptr<Task>> retired_tasks(options_.requests);
	std::size_t retired_head = 0, retired_tail = 0, retired_count = 0, retired_task_bytes = 0;
	auto collect_tasks = [&](CommandWorkBudget &parent) {
		CommandWorkBudget budget;
		budget.bytes = parent.bytes / 2;
		budget.receipts = parent.receipts / 2;
		const auto reserved_bytes = budget.bytes, reserved_receipts = budget.receipts;
		while (retired_count) {
			auto &task = retired_tasks[retired_head];
			if (!dispose_command(task->command, budget))
				break;
			while (!task->keys.empty() && budget.receipts) {
				--budget.receipts;
				task->keys.pop_back();
			}
			if (!task->keys.empty())
				break;
			if (!budget.receipts || budget.bytes < 256)
				break;
			--budget.receipts;
			budget.bytes -= 256;
			retired_task_bytes -= task->admission->bytes;
			task.reset();
			retired_head = (retired_head + 1) % retired_tasks.size();
			--retired_count;
		}
		parent.bytes -= reserved_bytes - budget.bytes;
		parent.receipts -= reserved_receipts - budget.receipts;
	};
	auto complete = [&](const std::shared_ptr<Task> &task, Reply reply) {
		if (task->settled)
			return;
		if (!task->retiring && (!task->command.mutations.empty() || !task->keys.empty())) {
			check(retired_count < retired_tasks.size(), "publisher retirement capacity exhausted");
			task->retiring = true;
			retired_tasks[retired_tail] = task;
			retired_tail = (retired_tail + 1) % retired_tasks.size();
			++retired_count;
			retired_task_bytes += task->admission->bytes;
		}
		task->settled = true;
		auto callback = std::move(task->complete);
		if (callback) {
			accounting_->publisher_ready.observe(elapsed_ns(task->admission->admitted));
		}
		if (task->kind == Task::Kind::Command) {
			std::lock_guard lock(mutex_);
			busy_producers_.erase(task->command.producer);
		}
		if (callback) {
			callback(std::move(reply));
		}
	};
	// A gated task's refusal: an Open `source_not_leader`, a Next, layouts and a file `not_ready`.
	auto unleased = [](const Task &task) -> Reply {
		return {503, task.kind == Task::Kind::SessionOpen ? "{\"error\":\"source_not_leader\"}"
														  : "{\"error\":\"not_ready\"}"};
	};
	// Whether a task with an answer composed waits or refuses instead: Trailing waits past the applied
	// index until the lease's end read now (`Task::trailing`), Ended refuses.
	auto held_back = [&](const std::shared_ptr<Task> &task) {
		const auto gate = lease_gate();
		if (gate == Gate::Trailing)
			task->trailing = Task::Trailing{owned_node->state().applied_index(), lease_held_until()};
		else if (gate == Gate::Ended)
			complete(task, unleased(*task));
		return gate != Gate::Leased;
	};
	// A waiting task's turn: it waits while its applied index stands, refuses at the lease's end read
	// when it began to wait, and answers again once the application moves; true while it waits or refused.
	auto still_trailing = [&](const std::shared_ptr<Task> &task) {
		if (task->trailing->applied != owned_node->state().applied_index()) {
			task->trailing.reset();
			return false;
		}
		if (task->trailing->until <= lease_clock.ceil()) {
			lease_refusals.add();
			complete(task, unleased(*task));
		}
		return true;
	};
	auto last_health = Clock::time_point{};
	// The start's length and the storage it waited on; the last snapshot before the start completes fixes both.
	std::uint64_t start_storage_ns = 0, start_ns = 0;
	const auto run_began = Clock::now();
	// A leader is known: this node leads, or follows one. Health reports it before has_leader() does.
	bool leader_known = false;
	std::optional<std::string> worker_fence; // the reason the worker reported when it fenced
	// Last proof a follower's leader is alive: a RoleChanged naming it, or our reply to its append.
	auto leader_contact = Clock::time_point{};
	// A voter back from an absence of election_min or more (stopped, starved) reads the frames
	// that waited in its sockets meanwhile: none proves a live leader, so no proof counts until
	// election_max after its return.
	auto returned = Clock::time_point{};
	auto trusting = [&] {
		return Clock::now() - returned >= std::chrono::milliseconds(options_.node.timing.election_max);
	};
	// A follower is ready only while that proof is within election_max, CheckQuorum's window on the
	// leader side (D41); pre-vote keeps the leader known after it falls silent.
	auto leader_alive = [&] {
		return leader_known && trusting() &&
			   (owned_node->worker().role() == kronuz::consensus::Role::Leader ||
				Clock::now() - leader_contact <= std::chrono::milliseconds(options_.node.timing.election_max));
	};
	// `/health` `ready`; the history routes answer only while it holds (W8).
	auto serving = [&] { return owned_node->worker().ready() && leader_alive(); };
	auto publish_health = [&] {
		auto &node = *owned_node;
		auto captured_at = Clock::now();
		const auto storage_ns = storage.ns();
		if (!started) {
			start_storage_ns = storage_ns;
			start_ns = elapsed_ns(run_began, captured_at);
		}
		std::shared_ptr<const reactor::ConnectionAdmission> observer;
		{
			std::lock_guard lock(mutex_);
			observer = service.connections_;
		}
		auto connections = observer ? observer->stats() : reactor::ConnectionStats{};
		auto peer_occupancy = peers ? peers->occupancy() : kronuz::consensus::transport::PeerOccupancy{};
		std::size_t requests, body_bytes, reply_bytes;
		{
			std::lock_guard lock(accounting_->mutex);
			requests = accounting_->requests;
			body_bytes = accounting_->body_bytes;
			reply_bytes = accounting_->reply_bytes;
		}
#if defined(__APPLE__) || defined(__FreeBSD__) || defined(__linux__)
		auto io_stats = queue->stats();
		auto driver_stats = driver->stats();
		auto primitive_durations = [](const auto &values) {
			std::string encoded = "[";
			for (const auto &value : values) {
				if (encoded.size() > 1) {
					encoded += ',';
				}
				encoded += duration_json(value);
			}
			return encoded + "]";
		};
		std::string storage_health =
			",\"storage_async\":true,\"io_native_submitted\":" +
			std::to_string(io_stats.native_submitted) +
			",\"io_fallback_submitted\":" + std::to_string(io_stats.fallback_submitted);
		storage_health += ",\"io_native_completed\":" + std::to_string(io_stats.native_completed) +
						  ",\"io_fallback_completed\":" + std::to_string(io_stats.fallback_completed) +
						  ",\"io_read_bytes\":" + std::to_string(io_stats.file_read_bytes) +
						  ",\"io_write_bytes\":" + std::to_string(io_stats.file_write_bytes) +
						  ",\"io_notification_errors\":" + std::to_string(io_stats.notification_errors) +
						  ",\"io_maximum_outstanding\":" + std::to_string(io_stats.maximum_outstanding);
		auto primitive_counts = [](const auto &counts) {
			std::string value = "[";
			for (auto count : counts) {
				if (value.size() > 1)
					value += ',';
				value += std::to_string(count);
			}
			return value + "]";
		};
		storage_health +=
			",\"io_native_by_primitive\":" + primitive_counts(io_stats.native_by_primitive) +
			",\"io_fallback_by_primitive\":" + primitive_counts(io_stats.fallback_by_primitive);
		const auto &policy = node.checkpoint_policy();
		const auto policy_age =
			policy.due && last_tick >= policy.due_since ? last_tick - policy.due_since : 0;
		storage_health +=
			",\"checkpoint_due\":" + std::string(policy.due ? "true" : "false") +
			",\"checkpoint_due_age_ms\":" + std::to_string(policy_age) +
			",\"checkpoint_attempts\":" + std::to_string(policy.attempts.get()) +
			",\"checkpoint_reservation_unavailable\":" +
			std::to_string(policy.reservation_unavailable.get()) +
			",\"checkpoint_captured_boundary\":" + std::to_string(policy.captured_boundary) +
			",\"checkpoint_published_boundary\":" + std::to_string(policy.published_boundary);
		const auto append = peers ? peers->stats().append : kronuz::consensus::transport::AppendTimings{};
		storage_health +=
			",\"append_emit_attempts\":" + std::to_string(append.attempts.get()) +
			",\"append_observations\":" + std::to_string(append.observations.get()) +
			",\"append_duplicate_attempts\":" + std::to_string(append.duplicate_attempts.get()) +
			",\"append_unmatched_responses\":" + std::to_string(append.unmatched.get()) +
			",\"append_successful_responses\":" + std::to_string(append.successful.get()) +
			",\"append_rejected_responses\":" + std::to_string(append.rejected.get()) +
			",\"append_emit_to_response_ns\":" + duration_json(append.response.snapshot()) +
			",\"append_emit_to_higher_term_response_ns\":" +
			duration_json(append.higher_term_response.snapshot()) +
			",\"append_observation_timeout_ns\":" + duration_json(append.timeout.snapshot()) +
			",\"append_observation_superseded_ns\":" + duration_json(append.superseded.snapshot()) +
			",\"append_write_failure_ns\":" + duration_json(append.write_failure.snapshot()) +
			",\"append_disconnect_ns\":" + duration_json(append.disconnected.snapshot());
		storage_health +=
			",\"io_submitted_to_reaped_ns\":" + primitive_durations(driver_stats.submitted_to_reaped) +
			",\"io_failed_submitted_to_reaped_ns\":" +
			primitive_durations(driver_stats.failed_submitted_to_reaped) +
			",\"io_original_drive_ns\":" + duration_json(driver_stats.original_drive) +
			",\"io_history_drive_ns\":" + duration_json(history_driver->stats().original_drive);

		storage_health +=
			",\"io_native_available\":" + std::string(queue->native_available() ? "true" : "false") +
			",\"io_setup_error\":" + std::to_string(queue->setup_error());
#ifdef __linux__
		storage_health += ",\"io_ring_errors\":" + std::to_string(io_stats.ring_errors);
#endif
#else
		const std::string storage_health = ",\"storage_async\":false";
#endif
		std::string encoded =
			std::string("{\"mode\":\"") +
			(options_.peers ? "durable_fixed_voters" : "durable_single_voter") +
			"\",\"connections_active\":" + std::to_string(connections.active) +
			",\"connections_high_water\":" + std::to_string(connections.high_water) +
			",\"connections_accepted\":" + std::to_string(connections.accepted) +
			",\"connections_rejected\":" + std::to_string(connections.rejected) +
			",\"duration_bucket_upper_bounds_ns\":" +
			[] {
				std::string bounds = "[";
				for (auto bound : kronuz::metrics::duration_bounds_ns) {
					if (bounds.size() > 1)
						bounds += ',';
					bounds += std::to_string(bound);
				}
				return bounds + "]";
			}() +
			",\"ready\":" + std::string(serving() ? "true" : "false") +
			",\"role\":" + std::to_string(static_cast<unsigned>(owned_node->worker().role())) +
			",\"committed\":" + std::to_string(owned_node->worker().committed()) +
			",\"term\":" + std::to_string(owned_node->worker().term()) +
			",\"applied\":" + std::to_string(owned_node->worker().applied_index()) +
			",\"revision\":" + std::to_string(node.state().revision()) +
			",\"knobs\":" + std::to_string(node.state().size()) +
			",\"requests\":" + std::to_string(requests) +
			",\"reserved_body_bytes\":" + std::to_string(body_bytes) +
			",\"reserved_reply_bytes\":" + std::to_string(reply_bytes) +
			",\"retired_log_bytes\":" + std::to_string(owned_node->worker().retired_log_bytes()) +
			",\"retired_log_entries\":" + std::to_string(owned_node->worker().retired_log_entries()) +
			",\"retired_state_values\":" + std::to_string(node.state().retired_values()) +
			",\"retired_state_value_bytes\":" + std::to_string(node.state().retired_value_bytes()) +
			",\"read_quota_blocked\":" +
			std::string(reading && reading->quota_blocked ? "true" : "false") +
			",\"read_ready_tasks\":" + std::to_string(read_count) +
			",\"read_captures\":" + std::to_string(reading ? 1 : 0) + ",\"read_capture_logical_bytes\":" +
			std::to_string(reading ? reading->capture.logical_bytes() : 0) +
			",\"read_buffer_reserved_bytes\":" +
			std::to_string(reading && reading->reservation && reading->reservation->active
							   ? reading->reservation->bytes
							   : 0) +
			",\"retired_publisher_tasks\":" + std::to_string(retired_count) +
			",\"retired_publisher_bytes\":" + std::to_string(retired_task_bytes) +
			",\"distribution_export_expired\":" + std::to_string(export_expired.get()) +
			",\"distribution_export_disconnected\":" + std::to_string(export_disconnected.get()) +
			",\"distribution_export_limits\":" + std::to_string(export_limits.get()) +
			",\"frames_sessions\":" + std::to_string(frames_sessions->size()) +
			",\"frames_answers\":" + std::to_string(frames_answers.get()) +
			",\"frames_idle\":" + std::to_string(frames_idle.get()) +
			",\"frames_held_back\":" + std::to_string(frames_held_back.get()) +
			",\"frames_errors\":" + std::to_string(frames_errors.get()) +
			",\"lease_ms\":" + std::to_string(lease_ms()) +
			",\"lease_refusals\":" + std::to_string(lease_refusals.get()) +
			",\"lease_waits\":" + std::to_string(lease_waits.get()) +
			",\"lease_left_ns\":" + duration_json(lease_left.snapshot()) +
			",\"owner_turn_ns\":" + duration_json(owner_turn.snapshot()) +
			",\"owner_turn_cpu_ns\":" + duration_json(owner_cpu.snapshot()) +
			",\"owner_cpu_clock_errors\":" + std::to_string(cpu_clock_errors.get()) +
			",\"publisher_admitted_to_ready_ns\":" +
			duration_json(accounting_->publisher_ready.snapshot()) +
			",\"reply_ready_to_retired_ns\":" + duration_json(accounting_->reply_retired.snapshot()) +
			",\"wake_lateness_ns\":" + duration_json(wake_lateness.snapshot()) +
			",\"io_job_settlement_ns\":" + duration_json(job_settlement.snapshot()) +
			",\"io_job_fence_observed_ns\":" + duration_json(fenced_job_observed.snapshot()) +
			",\"storage_wait_ns\":" + std::to_string(storage_ns) + ",\"start_ns\":" + std::to_string(start_ns) +
			",\"start_storage_wait_ns\":" + std::to_string(start_storage_ns) + storage_health + ",\"peer_incoming_bytes\":" + std::to_string(peer_occupancy.incoming_bytes) +
			",\"peer_outgoing_bytes\":" + std::to_string(peer_occupancy.outgoing_bytes) +
			",\"peer_incoming_high_water\":" + std::to_string(peer_occupancy.incoming_high_water) +
			",\"peer_outgoing_high_water\":" + std::to_string(peer_occupancy.outgoing_high_water) +
			",\"peer_connections\":" + std::to_string(peer_occupancy.connections) +
			",\"peer_handshakes\":" + std::to_string(peer_occupancy.handshakes) +
			",\"peer_queued_control\":" + std::to_string(peer_occupancy.queued_control) +
			",\"peer_retained_inputs\":" + std::to_string(peer_occupancy.retained_inputs) +
			",\"peer_retained_io_turns\":" + std::to_string(retained_io_turns.get()) +
			",\"peer_retained_io_polls\":" + std::to_string(retained_io_polls.get()) +
			",\"peer_decoded_to_admitted_ns\":" +
			duration_json(peers ? peers->stats().decoded_to_admitted.snapshot()
								: kronuz::metrics::DurationSnapshot{}) +
			",\"peer_admitted\":" + std::to_string(peers ? peers->stats().admitted : 0) +
			",\"peer_dropped\":" + std::to_string(peers ? peers->stats().dropped : 0) +
			",\"checkpoint_busy\":" + (node.checkpoint_busy() ? "true" : "false") +
			",\"fenced\":" + (owned_node->worker().fenced() ? "true" : "false") + "}";
		{
			std::lock_guard lock(mutex_);
			health_ = std::move(encoded);
			service.health_stamp_ = captured_at;
		}
		last_health = captured_at;
	};
	try {
		// Provision the parent directory explicitly; newly created final directory
		// receives a durable parent namespace barrier before Journal creation. History
		// (D6) lives beside the journal, so the journal's inventory never meets it.
		auto history_directory = options_.directory;
		history_directory += ".history";
		bool created = false;
		for (const auto &directory : {options_.directory, history_directory})
			if (std::filesystem::create_directory(directory)) {
				check(::chmod(directory.c_str(), 0700) == 0, "authority directory permissions");
				created = true;
			}
		if (created) {
			auto parent = options_.directory.parent_path();
			if (parent.empty()) {
				parent = ".";
			}
			int fd = ::open(parent.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
			if (fd < 0) {
				throw std::runtime_error("authority parent directory");
			}
			auto synced = timed_fsync(fd);
			::close(fd);
			if (synced) {
				throw std::runtime_error("authority directory durability");
			}
		}
		const bool unstamped = check_storage_format(options_.directory, history_directory);
		auto node_options = options_.node;
		// The member serves v2 reads under a read lease (voter-read-freshness.md, "Lease").
		node_options.timing.lease_drift = lease_drift;
#if defined(__APPLE__) || defined(__FreeBSD__) || defined(__linux__)
		node_options.scheduling.async_storage = true;
#else
		check(!node_options.scheduling.async_storage && !node_options.scheduling.async_appends,
			  "native completion storage is unavailable on this platform");
#endif
		constexpr kronuz::journal::PosixIOOptions full_flush{kronuz::journal::FlushMode::full};
		owned_node = std::make_shared<Node>(
			sync_slot.timed(std::make_unique<kronuz::journal::PosixIO>(options_.directory, full_flush), StorageWait::journal),
			node_options);
		auto &node = *owned_node;
		// With peers, history fetches what it lacks from them and serves them its files (D91).
		std::optional<kronuz::consensus::transport::PeerOptions> peer_options = options_.peers;
		if (peer_options) {
			std::vector<kronuz::consensus::NodeId> others;
			for (auto voter : node_options.configuration.voters)
				if (voter != node_options.configuration.local)
					others.push_back(voter);
			peer_history = std::make_shared<PeerHistory>(io.get_executor(), std::move(others), peer_options->fetches,
														 std::chrono::milliseconds(200));
			peer_options->reader = history_reader(sync_slot.timed(std::make_shared<kronuz::journal::PosixIO>(history_directory, full_flush), StorageWait::history),
												  peer_options->fetch_bytes);
			// Frames and events Peers leaves the owner wake it, as do answered history fetches (D124).
			peer_options->wake = [wake = wake] { wake.raise(); };
			// Each frame is stepped at its receipt on the Core's clock, not at the owner's next Tick.
			peer_options->clock = [lease_clock] { return lease_clock.floor(); };
			history::Fetch fetch = [&fetching, wake = wake, fetch = peer_history->fetch()](
									   const std::string &name, history::Check good, history::Fetched done) {
				++fetching;
				fetch(name, std::move(good), [&fetching, wake, done = std::move(done)](history::Reply reply) {
					--fetching;
					done(std::move(reply));
					wake.raise();
				});
			};
			node.attach_history(sync_slot.timed(std::make_shared<kronuz::journal::PosixIO>(history_directory, full_flush), StorageWait::history),
								std::move(fetch));
		} else {
			node.attach_history(sync_slot.timed(std::make_shared<kronuz::journal::PosixIO>(history_directory, full_flush), StorageWait::history));
		}
		history = std::allocate_shared<ChangeHistory>(
			distribution::StorageAllocator<ChangeHistory>(accounting_->delivery_account),
			accounting_->delivery_account);
		frames_sessions.emplace(accounting_->delivery_account,
								SessionLimits{options_.subscriptions.sessions, options_.subscriptions.per_principal,
											  options_.subscriptions.idle_lifetime,
											  options_.subscriptions.maximum_lifetime});
		frames_tasks.reserve(options_.subscription_requests.opens + options_.subscription_requests.polls +
							 options_.subscription_requests.closes);
		leader_contact = Clock::now();
		// The ring is attached before replay, which refills it above the checkpoint (D6).
		node.attach_change_recorder(history);
		// Peers run before recovery: a history restore fetches from them before replay ends.
		// Consensus frames wait for admit(), which starts with the service loop.
		if (peer_options) {
			peers = std::make_shared<AuthorityPeers>(io.get_executor(), owned_node, peer_configuration(node_options),
													 std::move(*peer_options));
			peer_history->attach(peers);
			peers->start();
		}
		// A directory with a journal and no stamp is read by replay: one that does not read as this
		// format is format 1; one that does is stamped.
		try {
			if (std::filesystem::exists(options_.directory / "manifest")) {
				node.recover();
			} else {
				Identity id{};
				std::random_device random;
				for (char &byte : id) {
					byte = static_cast<char>(random());
				}
				if (id == Identity{}) {
					id[0] = 1;
				}
				node.create(id);
			}
			while (!node.worker().ready()) {
				wake.begin_turn();
				CommandWorkBudget budget;
				node.service({0, election_delay()}, budget);
				dispatch(owned_node);
				auto drained = node.take_network_actions();
				if (node.worker().fenced()) {
					throw std::runtime_error(
						fence_reason(node, "authority storage initialization fenced", std::move(drained)));
				}
				// Once ready, the I/O in flight is not this step's to wait on.
				if (!node.worker().ready() && idle(budget))
					co_await sleep(timer, Clock::now() + storage_wait);
				else
					co_await task::yield();
			}
			// Seed the first deadline before Start. Later Tick samples affect future
			// resets and cannot randomize a deadline that is already in force. The Tick
			// before Start is now: the vote guard runs from it (read-lease.md, "Clock").
			const auto started_at = lease_clock.floor();
			node.service({started_at, election_delay()});
			node.start();
			// Storage readiness precedes incremental committed application replay.
			// Finish that replay before admitting live requests.
			auto replaying = [&] {
				return node.state().applied_index() < node.worker().committed() || node.application_work_pending();
			};
			while (replaying()) {
				wake.begin_turn();
				const auto applied = node.state().applied_index();
				CommandWorkBudget budget;
				node.service({started_at, election_delay()}, budget);
				dispatch(owned_node);
				if (node.worker().fenced())
					throw std::invalid_argument(fence_reason(node, "authority recovery application fenced"));
				// An application step spends budget without moving the applied index; a finished replay waits on nothing.
				if (replaying() && node.state().applied_index() == applied && idle(budget)) {
					co_await sleep(timer, Clock::now() + storage_wait);
				} else {
					co_await task::yield();
				}
			}
			// The election's append (due at once for a lone voter) may fail while replay ends.
			if (node.worker().fenced())
				throw std::invalid_argument(fence_reason(node, "authority recovery application fenced"));
		} catch (const std::exception &error) {
			if (unstamped)
				refuse_format(options_.directory,
							  "is in storage format 1 (no format stamp, and it does not read as format " +
								  std::to_string(storage_format) + ": " + error.what() + ")",
							  1, false);
			throw;
		}
		if (unstamped)
			write_format_stamp(history_directory);
		publish_health();
		ready.set_value();
		started = true;
		auto scheduled_wakeup = Clock::now();
		auto last_pass = Clock::now();
		// The owner sleeps between wakes once nothing can run: every queue and collection is empty but for
		// parked nexts (waiting for a change, their wait deadline or their client).
		// The sleep that ended the pass before, from its start to its planned deadline; min when it ended in none.
		auto slept_from = Clock::time_point::min(), slept_until = Clock::time_point::min();
		auto applied_seen = node.state().applied_index();
		bool rescan = true;
		for (;;) {
			auto owner_started = Clock::now();
			// W5 nexts this pass leaves with work (busy), and the deadlines of those parked for a change.
			bool frames_busy = false;
			auto frames_until = Clock::time_point::max();
			wake.begin_turn();
			rescan = false;
			if (slept_from == Clock::time_point::min())
				slept_from = slept_until = owner_started;
			// The pass before and any lateness past its planned sleep count as an absence; the sleep does not.
			if (detent::owner_absence(last_pass, slept_from, slept_until, owner_started) >=
				std::chrono::milliseconds(options_.node.timing.election_min))
				returned = owner_started;
			slept_from = slept_until = Clock::time_point::min();
			last_pass = owner_started;
			auto cpu_started = owner_cpu_ns();
			wake_lateness.observe(elapsed_ns(scheduled_wakeup, owner_started));
			{
				std::lock_guard lock(mutex_);
				if (stopping_) {
					break;
				}
			}
			auto now = Clock::now();
			auto tick = lease_clock.floor();
			// Fresh independent entropy avoids repeated split votes after partitions.
			last_tick = tick;
			if (peers)
				peers->admit();
			CommandWorkBudget node_budget, publisher_budget;
			node_budget.bytes = publisher_budget.bytes = 4096;
			node_budget.records = publisher_budget.records = 8;
			node_budget.updates = publisher_budget.updates = 4;
			node_budget.receipts = publisher_budget.receipts = 16;
			node.service({tick, election_delay()}, node_budget);
#ifdef DETENT_ROUND_TRACE
			if (const auto committed = node.worker().committed(); committed != trace_committed) {
				trace_committed = committed;
				record(Clock::now(), trace_commit, 0, committed, node.state().applied_index());
			}
#endif
			// Node always runs first. Reuse only its unspent allocation so idle
			// application work does not turn frontend progress into extra wakes.
			publisher_budget.bytes += node_budget.bytes;
			publisher_budget.records += node_budget.records;
			publisher_budget.updates += node_budget.updates;
			publisher_budget.receipts += node_budget.receipts;
			dispatch(owned_node);
			if (failure) {
				std::rethrow_exception(failure);
			}
			for (auto &action : node.take_network_actions()) {
#ifdef DETENT_ROUND_TRACE
				if (auto *sent = std::get_if<kronuz::consensus::Send>(&action)) {
					if (auto *append = std::get_if<kronuz::consensus::AppendRequest>(&sent->message))
						record(Clock::now(), trace_send, 0, sent->peer, append->previous + append->entries.size());
					else if (auto *response = std::get_if<kronuz::consensus::AppendResponse>(&sent->message))
						record(Clock::now(), trace_send, 1, sent->peer, response->matched);
				}
#endif
				if (std::holds_alternative<kronuz::consensus::Send>(action)) {
					if (std::holds_alternative<kronuz::consensus::AppendResponse>(
							std::get<kronuz::consensus::Send>(action).message) &&
						trusting())
						leader_contact = Clock::now();
					if (!peers)
						throw std::logic_error("single-voter authority cannot send");
					peers->send(std::move(std::get<kronuz::consensus::Send>(action)));
				} else if (auto role = std::get_if<kronuz::consensus::RoleChanged>(&action)) {
					leader_known = role->leader != 0;
					if (trusting())
						leader_contact = Clock::now();
					publish_health();
					service.leader_known_.store(leader_known, std::memory_order_release);
				} else if (auto fenced = std::get_if<kronuz::consensus::Fenced>(&action)) {
					worker_fence = std::move(fenced->reason);
				}
			}
			if (peers)
				peers->pump();
			if (completion_cursor == held_completions.size()) {
				held_completions = node.take_completions();
				completion_cursor = completion_task = 0;
			}
			for (unsigned callbacks = 0; completion_cursor < held_completions.size() && callbacks < 8;) {
				auto &completion = held_completions[completion_cursor];
				auto found = pending.find(completion.request);
				if (found == pending.end()) {
					++completion_cursor;
					completion_task = 0;
					++callbacks;
					continue;
				}
				if (completion_task == found->second.size()) {
					pending.erase(found);
					++completion_cursor;
					completion_task = 0;
					continue;
				}
				const auto i = completion_task++;
				auto &task = found->second[i];
				++callbacks;
				if (completion.rejection || node.worker().fenced())
					complete(task, {503, read_failure(completion, node.worker().fenced())});
				else if (task->kind == Task::Kind::Command) {
					auto r = completion.results.at(i);
#ifdef DETENT_ROUND_TRACE
					record(Clock::now(), trace_receipt, 0, completion.index, completion.request);
#endif
					complete(task, {result_status(r), result_json(r)});
				} else if (task->kind == Task::Kind::Result) {
					auto r = node.state().lookup(task->admission->credential->producer, task->generation,
												 task->sequence, task->digest);
					complete(task, {result_status(r), result_json(r)});
				} else {
					check(read_count < ready_reads.size(), "read ready capacity exhausted");
					ready_reads[read_tail] = {task, completion.index};
					read_tail = (read_tail + 1) % ready_reads.size();
					++read_count;
				}
			}

			// Keep a stable request/task cursor; completion delivery may erase map
			// nodes between turns. Expiration never cancels accepted Core or IO work.
			for (unsigned checked = 0; checked < 8 && !pending.empty(); ++checked) {
				auto it = pending.lower_bound(expiry_request);
				if (it == pending.end()) {
					expiry_request = 0;
					expiry_task = 0;
					break;
				}
				if (it->first != expiry_request) {
					expiry_request = it->first;
					expiry_task = 0;
				}
				auto &tasks = it->second;
				if (expiry_task < tasks.size()) {
					auto &task = tasks[expiry_task++];
					if (!task->settled && (node.worker().fenced() || now >= task->deadline))
						complete(task, {503, "{\"error\":\"outcome_unknown\"}"});
				}
				if (expiry_task == tasks.size()) {
					const auto id = it->first;
					if (std::all_of(tasks.begin(), tasks.end(), [](auto &task) { return task->settled; })) {
						node.forget(id);
						pending.erase(it);
					}
					expiry_request = id + 1;
					expiry_task = 0;
				}
			}

			if (node.worker().fenced()) {
				throw std::runtime_error(worker_fence ? "authority worker fenced: " + *worker_fence
													  : fence_reason(node, "authority worker fenced"));
			}
			std::deque<std::shared_ptr<Task>> expired;
			{
				std::lock_guard lock(mutex_);
				while (!queue_.empty() && now >= queue_.front()->deadline && expired.size() < 8) {
					expired.push_back(queue_.front());
					queue_.pop_front();
				}
			}
			for (auto &task : expired) {
				complete(task, {503, "{\"error\":\"outcome_unknown\"}"});
			}
			CommandWorkBudget read_budget{0, 0, 0, 0};
			if (reading || read_count) {
				bool publisher_runnable = preparing.has_value() || carry_task || retired_count;
				{
					std::lock_guard lock(mutex_);
					publisher_runnable = publisher_runnable || !queue_.empty();
				}
				read_first = !read_first;
				if (!publisher_runnable || read_first) {
					read_budget = publisher_budget;
					publisher_budget = {0, 0, 0, 0};
				}
			}
			if (!reading && read_count && read_budget.records) {
				auto &ready_read = ready_reads[read_head];
				if (now >= ready_read.task->deadline) {
					complete(ready_read.task, {503, "{\"error\":\"outcome_unknown\"}"});
				} else {
					check(node.state().applied_index() >= ready_read.boundary, "read boundary not published");
					reading.emplace(ready_read.task, node.state());
				}
				ready_read = {};
				read_head = (read_head + 1) % ready_reads.size();
				--read_count;
			}
			// W5/W6 sessions: every next answers from history (D6), or waits for a change.
			{
				const auto capacity = options_.subscription_requests.opens + options_.subscription_requests.polls +
									  options_.subscription_requests.closes;
				{
					std::lock_guard lock(mutex_);
					while (!service.frames_queue_.empty() && frames_tasks.size() < capacity) {
						frames_tasks.push_back(std::move(service.frames_queue_.front()));
						service.frames_queue_.pop_front();
					}
				}
				auto session_reply = [](SessionResult result) -> Reply {
					switch (result) {
					case SessionResult::Expired:
						return {410, "{\"error\":\"session_expired\"}"};
					case SessionResult::Forbidden:
						return {403, "{\"error\":\"scope_forbidden\"}"};
					case SessionResult::IdentityChanged:
						return {409, "{\"error\":\"identity_changed\"}"};
					case SessionResult::Busy:
						return {409, "{\"error\":\"session_busy\"}"};
					default:
						return {503, "{\"error\":\"admission_full\"}"};
					}
				};
				// The answer for a next: every followed namespace and, with `all`, the directory's
				// changes and the namespaces they bring; none while nothing changed for it.
				auto answer = [&](Task &task, std::optional<FramesExport> &out) {
					const auto &state = node.state();
					if (!state.positions_enabled())
						return;
					auto *files = node.history_files();
					if (!files || !node.history()->ready() || !node.sealed()) {
						task.looked = UINT64_MAX; // Looks again once history is ready.
						return;
					}
					const auto &cluster = options_.node.context.cluster;
					const auto &table = node.history()->layout().table();
					auto plan = plan_frames(task.follows, task.all, task.admission->credential->grants, state, cluster,
											*node.sealed(), table, *files, *history);
					auto &requests = plan.requests;
					auto &directory = plan.directory;
					for (const auto &request : requests)
						if (request.history && request.history->held_back())
							frames_held_back.add();
					distribution::Identity update{};
					check(RAND_bytes(reinterpret_cast<unsigned char *>(update.data()), update.size()) == 1,
						  "distribution update entropy");
					out.emplace(std::move(requests), std::move(directory), update, task.compressed,
								accounting_->delivery_account, options_.delivery.bytes);
					if (out->empty())
						out.reset();
				};
				// The seal each next's stamp is compared with, and every 204 carries (relay-mirror-wait.md).
				const auto seal_at = node.sealed() ? node.sealed()->applied_index() : 0;
				const auto idle = [&] {
					Reply reply{204, {}};
					reply.headers.emplace_back(distribution_http::seal_header, std::to_string(seal_at));
					return reply;
				};
				for (std::size_t i = 0; i < frames_tasks.size();) {
					auto held = frames_tasks[i];
					auto &task = *held;
					auto &delivery = *task.delivery;
					if (!task.settled && !task.exporting && (now >= task.deadline || delivery.settled.load()))
						complete(held, {503, "{\"error\":\"outcome_unknown\"}"});
					if (task.settled) {
						delivery.pump_control();
						if (!task.exporting && delivery.settled.load()) {
							if (task.bound)
								frames_sessions->end(task.session, now);
							frames_tasks[i] = std::move(frames_tasks.back());
							frames_tasks.pop_back();
							continue;
						}
						++i;
						continue;
					}
					++i;
					if (task.exporting)
						continue;
					try {
						if (task.refused) {
							complete(held, *task.refused);
							continue;
						}
						if (task.kind == Task::Kind::SessionClose) {
							const auto result = frames_sessions->close(task.session, task.frames_principal);
							complete(held, result == SessionResult::Accepted ? Reply{204, {}} : session_reply(result));
							continue;
						}
						// An Open or a Next answers only under a read lease (voter-read-freshness.md, "Answer gate"):
						// a member whose apply trails its lease waits for the application, and one without a
						// lease refuses, so an agent rotates and a reader moves on.
						if (task.trailing && still_trailing(held))
							continue;
						if (task.kind == Task::Kind::SessionOpen) {
							if (held_back(held))
								continue;
							const auto result =
								frames_sessions->open(task.session, task.frames_principal, task.compressed, now);
							if (result != SessionResult::Accepted)
								complete(held, session_reply(result));
							else
								complete(held, {200, "{\"session\":\"" + hex(task.session) +
														 "\",\"wait_ms\":" +
														 std::to_string(options_.subscription_wait.count()) + "}"});
							continue;
						}
						if (!task.bound) {
							const auto result =
								frames_sessions->begin(task.session, task.frames_principal, now, task.compressed);
							if (result != SessionResult::Accepted) {
								complete(held, session_reply(result));
								continue;
							}
							task.bound = true;
						}
						// A seal that moves no head has no frame: a next whose stamp is below this voter's
						// seal, parked or new, answers 204 now, and a relay syncs its layouts.
						const bool sealed = seal_at > task.seal;
						// Every applied entry may change an answer: a write, a seal, the enabling entry.
						if (!framing && task.looked != node.state().applied_index()) {
							task.looked = node.state().applied_index();
							framing.emplace();
							try {
								answer(task, framing->exporter);
							} catch (...) {
								framing.reset();
								throw;
							}
							if (framing->exporter) {
								if (held_back(held)) {
									framing.reset();
									continue;
								}
								framing->task = held;
								task.exporting = true;
								continue;
							}
							framing.reset();
						}
						if (now >= task.poll_deadline || sealed) {
							// Another answer is streaming: this next is looked at once it ends, never idled unseen.
							if (framing && task.looked != node.state().applied_index())
								continue;
							if (held_back(held))
								continue;
							frames_idle.add();
							complete(held, idle());
						} else if (lease_held_until() <= lease_clock.ceil()) {
							// A parked Next refuses at its member's lease end, and a new one at once.
							lease_refusals.add();
							complete(held, unleased(task));
						}
					} catch (const std::exception &error) {
						frames_errors.add();
						const auto failure = frames_failure(error);
						complete(held, {static_cast<int>(failure.status), std::string(failure.body)});
					}
				}
				// A next looked at this applied index waits for the next one (a publish wakes the owner), its
				// deadlines or its member's lease end, and a trailing task for the application, its deadline or
				// the lease end; any other is visited again at once. An export is `framing`'s.
				const auto lease_end = lease_clock.steady(lease_held_until());
				const auto applied = node.state().applied_index();
				for (const auto &held : frames_tasks) {
					const auto &task = *held;
					if (task.exporting)
						continue;
					if (task.settled || (task.trailing ? task.trailing->applied : task.looked) != applied)
						frames_busy = true;
					else if (task.trailing)
						frames_until = std::min({frames_until, task.deadline, lease_clock.steady(task.trailing->until)});
					else
						frames_until = std::min({frames_until, task.poll_deadline, task.deadline, lease_end});
				}
				// The cutover's enabling entry, proposed by the leader as it leads: every consumer is a W5
				// session, which a follower answers only once positions are enabled. A durable leader waits
				// for its history, which cuts the entry's seal 0.
				if (node.worker().role() == kronuz::consensus::Role::Leader && (!node.history() ||
					node.history()->ready()) && !node.state().positions_enabled() && now >= enabling_at) {
					enabling_at = now + std::chrono::seconds(1);
					AdministrativeCommand enable{options_.node.context, AdministrativeKind::EnablePositions, {}, {},
												 {}, {}};
					check(RAND_bytes(reinterpret_cast<unsigned char *>(enable.nonce.data()), enable.nonce.size()) ==
							  1,
						  "positions seed entropy");
					enable.nonce[0] |= 1;
					check(next < (std::uint64_t{1} << 63) - 1, "authority local request exhaustion");
					(void)node.propose_administrative(++next, enable);
				}
				// D136: positioned changes unsealed for seal_after get a seal entry, so relays, which
				// mirror sealed history only, stay current on a quiet cluster.
				if (const auto &seal = node.state().seal(); !seal.transactions || seal.index != unsealed_after) {
					unsealed_after = seal.index;
					unsealed_since.reset();
					if (seal.transactions)
						unsealed_since = now;
				} else if (!unsealed_since) {
					unsealed_since = now;
				} else if (node.worker().role() == kronuz::consensus::Role::Leader &&
						   (!node.history() || node.history()->ready()) && now - *unsealed_since >= options_.seal_after &&
						   now >= sealing_at) {
					sealing_at = now + options_.seal_after;
					check(next < (std::uint64_t{1} << 63) - 1, "authority local request exhaustion");
					(void)node.propose_administrative(
						++next, AdministrativeCommand{options_.node.context, AdministrativeKind::Seal, {}, {}, {}, {}});
				}
				if (framing) {
					auto &slot = *framing;
					auto &delivery = *slot.task->delivery;
					distribution::WorkBudget wire{256 * 1024, 16};
					auto terminate = [&] {
						if (delivery.started)
							delivery.reply->abandon();
						complete(slot.task, {503, "{\"error\":\"distribution_unavailable\"}"});
						slot.retiring = true;
					};
					if (!slot.retiring) {
						try {
							if (delivery.settled.load() || now >= slot.task->deadline) {
								(delivery.settled.load() ? export_disconnected : export_expired).add();
								terminate();
							} else {
								if (!slot.pending && delivery.writable.load())
									slot.exporter->step(wire);
								if (slot.exporter->counted() && !delivery.started) {
									http::Response metadata;
									metadata.status = 200;
									metadata.content_type = "application/vnd.detent.frames";
									metadata.headers.emplace_back("X-Detent-Session", hex(slot.task->session));
									metadata.headers.emplace_back("X-Detent-Coding",
																  slot.task->compressed ? "zstd" : "raw");
									metadata.headers.emplace_back(
										distribution_http::seal_header,
										std::to_string(node.sealed() ? node.sealed()->applied_index() : 0));
									if (delivery.reply->start_chunked(metadata, true) != http::StreamSubmit::Accepted)
										throw std::runtime_error("distribution stream closed");
									delivery.started = true;
								}
								if (!slot.pending && slot.exporter->frame_ready())
									slot.pending = slot.exporter->take_frame();
								if (slot.pending) {
									const auto result = delivery.publish(slot.pending);
									if (result != http::StreamSubmit::Accepted && result != http::StreamSubmit::Busy)
										throw std::runtime_error("distribution stream refused frame");
								}
								if (slot.exporter->done() && !slot.pending) {
									if (delivery.reply->finish() != http::StreamSubmit::Accepted)
										throw std::runtime_error("distribution stream refused finish");
									frames_answers.add();
									complete(slot.task, {200, {}});
									slot.retiring = true;
								}
							}
						} catch (const std::length_error &error) {
							export_limits.add();
							// One line per stopped export: the slot retires here, so a retry is a new export.
							L_WARNING("detent-authority: frames export for session {} (producer {}) stopped at a limit: {}; {}",
									  hex(slot.task->session), slot.task->admission->credential->producer, error.what(),
									  delivery.started ? "stream cut" : "answered 503 distribution_unavailable");
							terminate();
						} catch (const std::exception &) {
							frames_errors.add();
							terminate();
						}
					}
					if (slot.retiring && delivery.settled.load()) {
						slot.task->exporting = false;
						framing.reset();
					}
				}
				frames_sessions->collect(now, 4);
			}
			if (reading && read_budget.records) {
				auto &r = *reading;
				auto retire_read = [&] {
					r.encoder.reset();
					r.reservation.reset();
					r.capture.retire();
					r.retiring = true;
				};
				if (!r.retiring) {
					try {
						if (Clock::now() >= r.task->deadline) {
							complete(r.task, {503, "{\"error\":\"outcome_unknown\"}"});
							retire_read();
						} else {
							if (!r.encoder)
								r.encoder.emplace(r.capture, r.task->name_space, r.task->keys,
												  options_.node.context, options_.reply_bytes - 256);
							r.quota_blocked = false;
							if (!r.encoder->counted())
								r.encoder->step(read_budget);
							if (r.encoder->counted() && (!r.reservation || !r.reservation->active) &&
								read_budget.records && read_budget.bytes >= 256) {
								--read_budget.records;
								read_budget.bytes -= 256;
								if (!r.reservation) {
									r.reservation = std::make_shared<ReplyAdmission>();
									r.reservation->accounting = accounting_;
									r.reservation->bytes = r.encoder->encoded_size() + 256;
								}
								auto &lease = r.reservation;
								{
									std::lock_guard lock(accounting_->mutex);
									if (lease->bytes <= options_.reply_bytes - accounting_->reply_bytes) {
										accounting_->reply_bytes += lease->bytes;
										lease->active = true;
									}
								}
								if (lease->active)
									r.encoder->begin_encoding();
								else
									r.quota_blocked = true;
							}
							if (r.reservation && r.reservation->active)
								r.encoder->step(read_budget);
							if (r.encoder->done()) {
								if (Clock::now() >= r.task->deadline)
									complete(r.task, {503, "{\"error\":\"outcome_unknown\"}"});
								else
									complete(r.task,
											 {200, r.encoder->take(), true, std::move(r.reservation)});
								retire_read();
							}
						}
					} catch (const std::length_error &) {
						complete(r.task, {413, "{\"error\":\"reply_bound\"}"});
						retire_read();
					} catch (const std::bad_alloc &) {
						complete(r.task, {503, "{\"error\":\"outcome_unknown\"}"});
						retire_read();
					}
				}
				if (r.retiring) {
					if (!r.capture.shares_reclamation_with(node.state()))
						r.capture.collect(read_budget);
					if (r.capture.shares_reclamation_with(node.state()) || !r.capture.reclamation_pending())
						reading.reset();
				}
			}
			// Publisher preparation owns task charges across encoding and admission.
			// One encoded command that does not fit is carried to the next batch.
			collect_tasks(publisher_budget);
			if (carry_task && now >= carry_task->deadline) {
				complete(carry_task, {503, "{\"error\":\"outcome_unknown\"}"});
				carry_task.reset();
				carry.reset();
			}
			// W8: this voter's own history, by name, answered only under a read lease ("Answer gate"); a
			// member without one refuses, and the relay reads another.
			auto history_answer = [&](const std::shared_ptr<Task> &task) {
				auto reply = Service::history_reply(*task, node, layout_export, held_file, options_.reply_bytes - 256);
				if (!held_back(task))
					complete(task, std::move(reply));
				else if (!task->settled)
					history_trailing.push_back(task);
			};
			for (auto waiting = std::exchange(history_trailing, {}); auto &task : waiting) {
				if (now >= task->deadline)
					complete(task, {503, "{\"error\":\"outcome_unknown\"}"});
				else if (!still_trailing(task))
					history_answer(task);
				else if (!task->settled)
					history_trailing.push_back(task);
			}
			if (!preparing && publisher_budget.records) {
				std::shared_ptr<Task> first;
				if (carry_task)
					first = std::move(carry_task);
				else {
					std::lock_guard lock(mutex_);
					if (!queue_.empty() &&
						(queue_.front()->kind != Task::Kind::Command || queue_.size() >= 64 ||
						 now >= queue_.front()->deadline - options_.timeout + std::chrono::milliseconds(5))) {
						first = queue_.front();
						queue_.pop_front();
#ifdef DETENT_ROUND_TRACE
						if (first->kind == Task::Kind::Command)
							record(Clock::now(), trace_taken, 0,
								   static_cast<std::uint64_t>(trace_ns(first->deadline - options_.timeout)), 0);
#endif
					}
				}
				if (first && (first->kind == Task::Kind::HistoryLayouts || first->kind == Task::Kind::HistoryFile)) {
					history_answer(first);
					first.reset();
				}
				if (first && first->kind != Task::Kind::Command &&
					node.worker().role() != kronuz::consensus::Role::Leader) {
					// Version 1 reads and results stay at the leader: a follower's read would forward.
					complete(first, {503, "{\"error\":\"source_not_leader\"}"});
					first.reset();
				}
				if (first) {
					check(next < (std::uint64_t{1} << 63) - 1, "authority local request exhaustion");
					if (first->kind != Task::Kind::Command) {
						auto id = ++next;
						// Reserve bookkeeping before accepting the read obligation.
						pending.emplace(id, Tasks{first});
						auto result = node.read(id);
						if (result != kronuz::consensus::SubmitResult::Accepted) {
							pending.erase(id);
							std::lock_guard lock(mutex_);
							queue_.push_front(std::move(first));
						}
					} else {
						preparing.emplace();
						auto &p = *preparing;
						p.request = ++next;
						p.builder.emplace(options_.node.context, options_.node.application,
										  options_.node.consensus.command_bytes);
						p.current = std::move(first);
						if (carry) {
							p.encoded.emplace(std::move(*carry));
							carry.reset();
						}
					}
				}
			}
			if (preparing) {
				auto &p = *preparing;
				if (!p.proposal && ((p.current && now >= p.current->deadline) ||
									std::any_of(p.tasks.begin(), p.tasks.end(),
												[&](const auto &task) { return now >= task->deadline; })))
					p.cancelling = true;
				if (p.proposal && !p.tasks.empty() && now >= p.tasks.front()->deadline)
					p.cancelling = true;
				if (p.cancelling) {
					bool encoder_drained = !p.encoder || p.encoder->discard(publisher_budget);
					if (encoder_drained) {
						p.encoder.reset();
						p.encoded.reset();
						p.builder.reset();
						p.proposal.reset();
						p.waiter = {};
						if (p.current && publisher_budget.records && publisher_budget.bytes >= 256) {
							--publisher_budget.records;
							publisher_budget.bytes -= 256;
							complete(p.current, {503, "{\"error\":\"outcome_unknown\"}"});
							p.current.reset();
						}
						while (!p.current && p.cancelled < p.tasks.size() && publisher_budget.records &&
							   publisher_budget.bytes >= 256) {
							--publisher_budget.records;
							publisher_budget.bytes -= 256;
							complete(p.tasks[p.cancelled++], {503, "{\"error\":\"outcome_unknown\"}"});
						}
						if (!p.current && p.cancelled == p.tasks.size())
							preparing.reset();
					}
				} else {
					while (!p.sealed && publisher_budget.bytes) {
						if (p.builder->command_pending()) {
							p.builder->step(publisher_budget);
							if (p.builder->command_pending())
								break;
						}
						if (p.current) {
							if (!p.encoded) {
								if (!p.encoder)
									p.encoder.emplace(p.current->command, options_.node.application);
								p.encoder->step(publisher_budget);
								if (!p.encoder->done())
									break;
								p.encoded.emplace(p.encoder->take_encoded());
								p.encoder.reset();
							}
							if (!p.builder->append(*p.encoded)) {
								check(p.builder->count() != 0, "publisher command cannot fit an empty batch");
								carry_task = std::move(p.current);
								carry.emplace(std::move(*p.encoded));
								p.encoded.reset();
								p.builder->seal();
								p.sealed = true;
								break;
							}
							p.encoded.reset();
							p.tasks.push_back(std::move(p.current));
							continue;
						}
						if (p.builder->count() == 64) {
							p.builder->seal();
							p.sealed = true;
							break;
						}
						{
							std::lock_guard lock(mutex_);
							if (!queue_.empty() && queue_.front()->kind == Task::Kind::Command &&
								now < queue_.front()->deadline) {
								p.current = queue_.front();
								queue_.pop_front();
							}
						}
						if (!p.current) {
							p.builder->seal();
							p.sealed = true;
							break;
						}
					}
					if (p.sealed && !p.proposal) {
						p.builder->step(publisher_budget);
						if (p.builder->done()) {
							p.proposal.emplace(p.builder->take());
							p.builder.reset();
							PendingTasks reserved;
							reserved.emplace(p.request, p.tasks);
							p.waiter = reserved.extract(p.request);
						}
					}
					if (p.proposal && Clock::now() >= p.tasks.front()->deadline)
						p.cancelling = true;
					if (p.proposal && !p.cancelling) {
						auto id = p.request;
						pending.insert(std::move(p.waiter));
						auto result = node.propose_prepared(id, *p.proposal);
#ifdef DETENT_ROUND_TRACE
						if (result == kronuz::consensus::SubmitResult::Accepted) {
							for (const auto &task : p.tasks)
								record(task->deadline - options_.timeout, trace_admitted, 0, id, 0);
							record(Clock::now(), trace_proposed, 0, id, p.tasks.size());
						}
#endif
						if (result == kronuz::consensus::SubmitResult::Accepted)
							preparing.reset();
						else {
							p.waiter = pending.extract(id);
							if (result == kronuz::consensus::SubmitResult::Fenced)
								p.cancelling = true;
						}
					}
				}
			}
			if (Clock::now() - last_health >= std::chrono::milliseconds(250)) {
				publish_health();
			}
			auto cpu_finished = owner_cpu_ns();
			owner_turn.observe(elapsed_ns(owner_started));
#ifdef DETENT_ROUND_TRACE
			record(owner_started, trace_turn, 0, elapsed_ns(owner_started),
				   cpu_started && cpu_finished && *cpu_finished >= *cpu_started ? *cpu_finished - *cpu_started : 0);
#endif
			if (cpu_started && cpu_finished && *cpu_finished >= *cpu_started) {
				owner_cpu.observe(*cpu_finished - *cpu_started);
			} else {
				cpu_clock_errors.add();
			}
			if (node.application_work_pending() || node.output_pending() || retired_count ||
				(read_count && !reading) ||
				(framing && !framing->retiring && framing->task->delivery->writable.load()) ||
				(reading && (reading->retiring || !reading->quota_blocked)) ||
				completion_cursor < held_completions.size() ||
				(preparing && (!preparing->proposal || preparing->cancelling))) {
				rescan = true;
				scheduled_wakeup = Clock::now();
				co_await task::yield();
				continue;
			}
			if (node.state().applied_index() != applied_seen) {
				applied_seen = node.state().applied_index(); // a change a parked next may answer
				rescan = true;
			}
			bool queued = false;
			{
				std::lock_guard lock(mutex_);
				queued = !queue_.empty() || !service.frames_queue_.empty();
			}
			// Work in flight that this loop advances only by visiting it again, and what Peers leaves the
			// owner without a wake: an input admit() could not hand over, or a snapshot transfer. While the
			// Worker persists, admit() refuses every input and the storage completion wakes the owner.
			const bool retained = peers && peers->occupancy().retained_inputs;
			const bool persisting = node.worker().busy() && active;
			const bool transient = node.worker().runnable() || (retained && !persisting) ||
								   (peers && (node.channel().incoming_snapshot() || node.channel().chunks_in_flight() ||
											  node.worker().snapshot_source())) ||
								   queued || !pending.empty() || read_count || reading || framing || preparing ||
								   carry_task || frames_busy;
			if (!transient && rescan) {
				scheduled_wakeup = Clock::now();
				co_await task::yield();
				continue;
			}
			auto until = Clock::now() + std::chrono::milliseconds(1);
			if ((retained || node.worker().held()) && persisting) {
				retained_io_turns.add();
				if (transient)
					retained_io_polls.add();
			}
			if (!transient) {
				// Session expiry is a sweep of its own; an idle owner runs it whole before sleeping.
				frames_sessions->collect(now, options_.subscriptions.sessions);
				until = std::min({last_health + std::chrono::milliseconds(250), frames_until});
				// Layouts and files waiting for the application wait at most to their deadline or the lease's end.
				for (const auto &task : history_trailing)
					until = std::min({until, task->deadline, lease_clock.steady(task->trailing->until)});
				// The worker's next Tick (heartbeats, elections), in Core time.
				if (const auto deadline = node.worker().next_deadline(); deadline != std::numeric_limits<std::uint64_t>::max())
					until = std::min(until, lease_clock.steady(deadline));
				// A leader's own entries are due at their deadlines: the enabling entry's retry and D136's seal.
				if (node.worker().role() == kronuz::consensus::Role::Leader &&
					(!node.history() || node.history()->ready())) {
					if (!node.state().positions_enabled())
						until = std::min(until, enabling_at);
					if (unsealed_since)
						until = std::min(until, std::max(*unsealed_since + options_.seal_after, sealing_at));
				}
			}
			scheduled_wakeup = until;
			slept_from = Clock::now();
			slept_until = until;
			co_await sleep(timer, until);
			scheduled_wakeup = std::min(scheduled_wakeup, Clock::now());
			rescan = true;
		}
	} catch (...) {
		if (!started) {
			ready.set_exception(std::current_exception());
		} else {
			std::lock_guard lock(mutex_);
			stopping_ = true;
			try {
				throw;
			} catch (const std::exception &error) {
				service.failure_ = error.what();
			} catch (...) {
				service.failure_ = "unknown error";
			}
			service.health_stamp_ = Clock::now();
			health_ = std::string("{\"mode\":\"") +
					  (options_.peers ? "durable_fixed_voters" : "durable_single_voter") +
					  "\",\"fenced\":true}";
		}
	}
	await_history(); // the stop's drain waits for history's writes
	accounting_->subscription_requests->close();
	if (framing && !framing->retiring) {
		if (framing->task->delivery->started)
			framing->task->delivery->reply->abandon();
		framing->task->exporting = false;
	}
	framing.reset();
	{
		std::lock_guard lock(mutex_);
		for (auto &task : service.frames_queue_)
			frames_tasks.push_back(std::move(task));
		service.frames_queue_.clear();
	}
	for (auto &task : frames_tasks) {
		task->exporting = false;
		complete(task, {503, "{\"error\":\"stopping\"}"});
		task->delivery->reply->abandon();
	}
	if (owned_node)
		owned_node->close();
	if (peer_history)
		peer_history->stop();
	if (peers)
		peers->stop();
	if (reading) {
		complete(reading->task, {503, "{\"error\":\"outcome_unknown\"}"});
		reading->encoder.reset();
		reading->reservation.reset();
		reading->capture.retire();
		while (!reading->capture.shares_reclamation_with(owned_node->state()) &&
			   reading->capture.reclamation_pending()) {
			CommandWorkBudget budget;
			reading->capture.collect(budget);
			co_await task::yield();
		}
		reading.reset();
	}
	while (read_count) {
		complete(ready_reads[read_head].task, {503, "{\"error\":\"outcome_unknown\"}"});
		ready_reads[read_head] = {};
		read_head = (read_head + 1) % ready_reads.size();
		--read_count;
		co_await task::yield();
	}
	if (preparing && preparing->encoder) {
		for (;;) {
			CommandWorkBudget budget;
			if (preparing->encoder->discard(budget))
				break;
			co_await task::yield();
		}
	}
	unsigned terminal_callbacks = 0;
	if (preparing) {
		if (preparing->current)
			complete(preparing->current, {503, "{\"error\":\"outcome_unknown\"}"});
		for (auto &task : preparing->tasks) {
			complete(task, {503, "{\"error\":\"outcome_unknown\"}"});
			if (++terminal_callbacks == 8) {
				terminal_callbacks = 0;
				co_await task::yield();
			}
		}
		preparing.reset();
	}
	if (carry_task) {
		complete(carry_task, {503, "{\"error\":\"outcome_unknown\"}"});
		carry_task.reset();
		carry.reset();
	}
	for (auto &task : std::exchange(history_trailing, {}))
		complete(task, {503, "{\"error\":\"outcome_unknown\"}"});
	if (peers)
		peers->stop();
	while (active || history_active || (storage_flight && storage_flight->operation->done()) ||
		   (owned_node && !owned_node->drained()) ||
		   (peers && (!peers->drained() || !owned_node->channel().drained()))) {
		wake.begin_turn();
		if (owned_node) {
			CommandWorkBudget budget;
			owned_node->retirement_step(budget);
			dispatch(owned_node);
		}
		// Retirement with no I/O in flight yields, peers or not. Stopped Peers end with no wake: their drain
		// polls at 1 ms once retirement is done.
		const bool retiring = owned_node && !owned_node->drained();
		if (active || history_active || (peers && !retiring))
			co_await sleep(timer, Clock::now() + (peers && !retiring ? std::chrono::milliseconds(1) : storage_wait));
		else
			co_await task::yield();
	}
	// The stop's own storage work is in the snapshot a reader sees after drain().
	if (started && owned_node && !service.failure())
		publish_health();
#ifdef DETENT_ROUND_TRACE
	if (started)
		write_trace(options_.directory);
#endif

	while (!pending.empty()) {
		auto current = pending.begin();
		auto &tasks = current->second;
		while (!tasks.empty()) {
			complete(tasks.back(), {503, "{\"error\":\"outcome_unknown\"}"});
			tasks.pop_back();
			if (++terminal_callbacks == 8) {
				terminal_callbacks = 0;
				co_await task::yield();
			}
		}
		pending.erase(current);
	}
	for (auto &task : frames_tasks) {
		while (!task->delivery->settled.load())
			co_await task::yield();
		task.reset();
	}
	frames_tasks.clear();
	std::deque<std::shared_ptr<Task>> remaining;
	{
		std::lock_guard lock(mutex_);
		remaining.swap(queue_);
	}
	while (!remaining.empty()) {
		complete(remaining.front(), {503, "{\"error\":\"outcome_unknown\"}"});
		remaining.pop_front();
		if (++terminal_callbacks == 8) {
			terminal_callbacks = 0;
			co_await task::yield();
		}
	}
	while (retired_count) {
		CommandWorkBudget budget;
		collect_tasks(budget);
		co_await task::yield();
	}
}
} // namespace detent::authority

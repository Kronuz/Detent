// A single-voter authority starts and stops without sleeping through its own work. Start, replay and
// stop are steps the owner advances by visiting the node again; only storage or history I/O in flight
// may end a visit in a sleep, until that completion's wake. A step that slept whenever the applied
// index stood still waits the 250 ms bound once per budgeted step: replaying a few transactions then
// takes seconds, and every stop ends in one full sleep. Three restarts must each start within 1 s and
// every stop take under 200 ms, of the owner's own time: a start and a stop exclude the time the owner
// waited on storage, which the service publishes (an F_FULLFSYNC takes hundreds of ms on a busy disk):
// `start_storage_wait_ns`, fixed when the start completes, and the difference in `storage_wait_ns` across
// the stop, history's writes included (its drain waits for them).
// Where the sync seam sees every storage sync (any backend on macOS, the fallback backend on Linux,
// FreeBSD's with aio_fsync refused), a hook on it checks each figure is within 50 ms of the time the syncs
// it covers were in progress (their union), less the owner's blocks below: the owner waits on nothing else
// for long. The figure leaves out an owner that resumes late, so the lower check also leaves out the
// intervals a probe posted to the owner's thread every 2 ms found it away from its loop for 5 ms or more
// (blocked, or not scheduled by the host); the upper check does not. On every backend each figure is capped at the owner's own syncs plus the jobs' drive time,
// to 50 ms. A start does not wait for history's writes, which run on their own queue beside it: its
// check counts history's syncs only when the owner's thread issued them. On Linux a second pass runs the
// default backend (io_uring), whose jobs' syncs never reach the seam: the bounds and the cap hold there,
// and it must have used io_uring. FreeBSD's default backend syncs a file with aio_fsync, in the kernel,
// past the seam too: its hooked pass refuses each aio_fsync (EAGAIN, a full AIO queue's answer), so the
// sync runs on the queue's fallback worker through the seam, and must have refused some; its second pass
// runs aio_fsync and must have run some.
// In a hooked pass round 0 begins its stop while a write's persist is in storage: its sync (the append's
// one barrier) is held until the stop has begun, then runs 250 ms longer, and the stop waits for it, so
// the stop's write is exercised every run; the other rounds stop once storage is idle. That sync also
// blocks the owner's thread twice with posted work: once as it begins, while the owner sleeps on it, and
// once as it ends, so the job's completion waits for the owner. Both blocks are the stop's own time.
// Round 2's start has its first journal sync (the owner's) delayed over the 1 s bound. Each later start
// delays history's first syncs where it issues any (the round line counts them; on macOS none do), so a
// start that waited for them would be over it too. Round 1 delays the first journal sync a job issues by
// 2 s: the start's replay goes on while that job is in flight, and one that slept on it instead would
// end with the job still in flight, its sleeps counted and the job's drive not yet published.
// A stop's figure is the difference from a snapshot read before it begins, so it also holds the storage the
// owner awaited after that snapshot's publication: the journal's syncs and its own, not history's (as in a
// start) until the stop begins. Those syncs are checked from there, and the stop's own time adds them back.
// Round 3 writes once more after that snapshot, its first journal sync 100 ms longer, and the write's seal
// writes history before the stop, its first sync 250 ms longer. That write also stalls the owner for 150 ms,
// unrecorded as a block: the figure is then 50 ms or more under the syncs, which only the probe accounts for.
// A process holds 64 services' sync slots: a 65th start fails with the refusal, and a destroyed
// service's slot serves the next start.
#include "service.hh"
#include "support/handler_harness.hh"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <climits>
#include <cstring>
#include <future>
#include <completion/posix_sync.h>
#include <fcntl.h>
#include <filesystem>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <string_view>
#include <thread>
#include <vector>
#include <unistd.h>
#ifdef __FreeBSD__
#include <aio.h>
#include <cerrno>
#include <cstdlib>
#include <dlfcn.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/user.h>
#endif

using namespace detent::authority;
namespace {
using Clock = std::chrono::steady_clock;
using Writer = detent_test::Writer;
const std::string authority = "\"cluster\":\"63000000000000000000000000000000\",\"group\":\"67000000000000000000000000000000\","
							  "\"epoch\":\"65000000000000000000000000000000\",";
Writer call(Service &service, std::string path, std::string fields) {
	http::Request r;
	r.method = "POST";
	r.path = std::move(path);
	r.headers.emplace_back("Authorization", "Bearer 0123456789abcdef0123456789abcdef");
	Writer w;
	try {
		detent_test::run_handler(service, r, w, "{" + authority + fields + "}");
	} catch (const http::RequestRejected &error) {
		w.code = error.status();
		w.body = error.what();
	}
	return w;
}
ServiceOptions options(const std::filesystem::path &directory, const std::string &backend) {
	ServiceOptions o;
	o.directory = directory;
	o.node.context.cluster[0] = 'c';
	o.node.context.group[0] = 'g';
	o.node.context.epoch[0] = 'e';
	o.node.configuration.cluster = o.node.context.cluster;
	o.node.configuration.configuration = o.node.context.group;
	o.node.configuration.local = 1;
	o.node.configuration.voters = {1};
	o.node.timing = {.heartbeat = 20, .rpc_timeout = 40, .election_min = 100, .election_max = 200};
	o.credentials.push_back({"0123456789abcdef0123456789abcdef", "writer", {"ns"}});
	o.timeout = std::chrono::milliseconds(3000);
	o.seal_after = std::chrono::minutes(1); // no idle seal writes while the test waits for storage to idle
	if (!backend.empty())
		o.storage_backend = backend;
	return o;
}
long long since(Clock::time_point started) {
	return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - started).count();
}
// The /health snapshot, and the number after `"key":` in it (nothing when it has no such field).
std::string health(Service &service) {
	http::Request r;
	r.method = "GET";
	r.path = "/health";
	Writer w;
	detent_test::run_handle(service, r, w);
	return w.body;
}
std::optional<long long> number(const std::string &body, const std::string &key) {
	const auto at = body.find("\"" + key + "\":");
	if (at == std::string::npos)
		return std::nullopt;
	return std::stoll(body.substr(at + key.size() + 3));
}
// The storage jobs' summed drive time in a snapshot, the journal's and history's (`journal_only`: the
// journal's): from a job's start to its completion, so it never covers an owner sleep with no job in flight.
long long drive_ms(const std::string &body, bool journal_only = false) {
	auto sum = [&](const std::string &field) {
		const auto at = body.find("\"" + field + "\":");
		return at == std::string::npos ? 0 : number(body.substr(at), "sum_ns").value_or(0);
	};
	return (sum("io_original_drive_ns") + (journal_only ? 0 : sum("io_history_drive_ns"))) / 1000000;
}
long long submitted(const std::string &body) {
	return number(body, "io_native_submitted").value_or(0) + number(body, "io_fallback_submitted").value_or(0);
}
long long completed(const std::string &body) {
	return number(body, "io_native_completed").value_or(0) + number(body, "io_fallback_completed").value_or(0);
}
// Waits until two snapshots published after `after`, the second after the first was read, show the
// same submissions all completed: no storage I/O in flight for a stop to wait on.
bool storage_idle(Service &service, Clock::time_point after) {
	std::optional<std::pair<long long, Clock::time_point>> first;
	for (const auto deadline = Clock::now() + std::chrono::seconds(30); Clock::now() < deadline;) {
		const auto body = health(service);
		const auto read_at = Clock::now();
		const auto age = number(body, "snapshot_age_ms").value_or(0);
		const auto since_first = first ? since(first->second) : 0;
		const bool fresh = age + 1 < since(after) && (!first || age + 1 < since_first);
		if (fresh && submitted(body) == completed(body) && body.find("\"checkpoint_busy\":true") == std::string::npos) {
			if (first && first->first == submitted(body))
				return true;
			first.emplace(submitted(body), read_at);
		} else if (fresh) {
			first.reset();
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(20));
	}
	return false;
}
// Every sync the storage issues is recorded with its thread and timed (delay included); while armed it
// also takes 250 ms longer: a stop whose own write is that slow is over its bound unless its sync time is
// excluded. Replaces the journal's default sync seam, so it is set before the first service opens a file.
std::atomic<bool> slow_syncs{false};
std::atomic<int> lag_budget{0};			// the journal's next syncs to delay, whatever slow_syncs says
std::atomic<int> history_lag_budget{0}; // history's next syncs to delay
std::atomic<long long> lag_ms{250};		// what a delayed sync of the journal's budget takes longer
std::atomic<int> job_lag_budget{0};		// the next syncs of jobs (off the start's first syncer) to delay 2 s
std::optional<std::thread::id> first_syncer; // the thread of the start's first journal sync: the owner's
std::atomic<long long> sync_lagged{0}, history_lagged{0}, job_lagged{0};
std::atomic<bool> skip_syncs{false}; // the slot test's services: their durability is not under test
std::mutex spans_mutex;
struct SyncSpan {
	Clock::time_point begun, ended;
	bool history;
	std::thread::id thread;
};
std::vector<SyncSpan> sync_spans;
// The owner's blocks: work posted to its thread that holds it, which a figure must leave out.
asio::io_context *owner_io = nullptr;
std::thread::id owner_id;
std::atomic<int> block_stage{0}, blocks_run{0}; // stage 1: the next delayed job sync posts the blocks
std::atomic<bool> stop_begun{false};			  // releases the sync that took stage 1, held until the stop
std::atomic<int> stall_budget{0}, stalls_run{0}; // the next budgeted journal sync stalls the owner, unrecorded
constexpr long long block_begun_ms = 150, block_ended_ms = 300;
using Span = std::pair<Clock::time_point, Clock::time_point>;
std::vector<Span> blocks;
std::vector<Span> stalls; // intervals the owner's thread did not run a probe (see Probe), blocks included
void post_block(long long ms) {
	asio::post(*owner_io, [ms] {
		const auto begun = Clock::now();
		std::this_thread::sleep_for(std::chrono::milliseconds(ms));
		std::lock_guard lock(spans_mutex);
		blocks.emplace_back(begun, Clock::now());
		++blocks_run;
	});
}
// Posts a no-op to the owner's thread every 2 ms and records each that ran 5 ms or more after its post:
// the owner was away from its loop (blocked, or not scheduled by the host) from the post until then.
// Destroy it before the service: its handlers hold nothing of the service.
class Probe {
public:
	explicit Probe(asio::io_context &io) : io_(io), thread_([this] { run(); }) {}
	~Probe() {
		stop_ = true;
		thread_.join();
	}

private:
	void run() {
		while (!stop_) {
			const auto posted = Clock::now();
			auto ran = std::make_shared<std::atomic<bool>>(false);
			asio::post(io_, [posted, ran] {
				if (const auto at = Clock::now(); at - posted >= std::chrono::milliseconds(5)) {
					std::lock_guard lock(spans_mutex);
					stalls.emplace_back(posted, at);
				}
				*ran = true;
			});
			for (; !*ran && !stop_; std::this_thread::sleep_for(std::chrono::milliseconds(1))) {
			}
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
	}
	asio::io_context &io_;
	std::atomic<bool> stop_{false};
	std::thread thread_;
};
std::string history_path; // the history directory: its files' syncs are history's
bool in_history(int fd) {
	char path[PATH_MAX] = "";
#ifdef __APPLE__
	if (::fcntl(fd, F_GETPATH, path) < 0)
		return false;
#elif defined(__linux__)
	if (::readlink(("/proc/self/fd/" + std::to_string(fd)).c_str(), path, sizeof(path) - 1) < 0)
		return false;
#elif defined(__FreeBSD__)
	// No /proc: F_KINFO names the descriptor's file.
	struct kinfo_file info{};
	info.kf_structsize = sizeof(info);
	if (::fcntl(fd, F_KINFO, &info) < 0)
		return false;
	std::strncpy(path, info.kf_path, sizeof(path) - 1);
#endif
	return !history_path.empty() && std::string_view(path).starts_with(history_path);
}
// The time within [from, to] that at least one selected sync was in progress and the owner was not
// blocked: their union less the blocks, as the published figures count overlapping storage once. `stalled`
// also leaves out the intervals the owner's thread did not run (`stalls`): the figure leaves out an
// owner that resumes late (the runtime's StorageWait), whatever kept it from running.
template <class Select>
long long synced_ms(Clock::time_point from, Clock::time_point to, Select select, bool stalled = false) {
	std::vector<std::pair<Clock::time_point, Clock::time_point>> spans;
	std::lock_guard lock(spans_mutex);
	for (const auto &span : sync_spans)
		if (const auto first = std::max(span.begun, from), last = std::min(span.ended, to); first < last && select(span))
			spans.emplace_back(first, last);
	std::sort(spans.begin(), spans.end());
	std::vector<std::pair<Clock::time_point, Clock::time_point>> merged;
	for (const auto &[first, last] : spans)
		if (!merged.empty() && first <= merged.back().second)
			merged.back().second = std::max(merged.back().second, last);
		else
			merged.emplace_back(first, last);
	Clock::duration total{};
	std::vector<Span> away = blocks;
	if (stalled)
		away.insert(away.end(), stalls.begin(), stalls.end());
	std::sort(away.begin(), away.end());
	std::vector<Span> held;
	for (const auto &[first, last] : away)
		if (!held.empty() && first <= held.back().second)
			held.back().second = std::max(held.back().second, last);
		else
			held.emplace_back(first, last);
	for (const auto &[first, last] : merged) {
		total += last - first;
		for (const auto &[begun, ended] : held)
			total -= std::max(Clock::duration{}, std::min(last, ended) - std::max(first, begun));
	}
	return std::chrono::duration_cast<std::chrono::milliseconds>(total).count();
}
// The owner's blocks within [from, to].
long long blocked_ms(Clock::time_point from, Clock::time_point to) {
	Clock::duration total{};
	std::lock_guard lock(spans_mutex);
	for (const auto &[begun, ended] : blocks)
		total += std::max(Clock::duration{}, std::min(to, ended) - std::max(from, begun));
	return std::chrono::duration_cast<std::chrono::milliseconds>(total).count();
}
template <class Call> auto timed(int fd, Call call) {
	const auto history = in_history(fd);
	const auto begun = Clock::now();
	bool lag = slow_syncs.load(std::memory_order_relaxed), budgeted = false, job = false;
	auto &budget = history ? history_lag_budget : lag_budget;
	for (int left = budget.load(); !lag && left > 0;)
		lag = budgeted = budget.compare_exchange_weak(left, left - 1);
	if (!history && job_lag_budget.load()) {
		std::lock_guard lock(spans_mutex);
		if (!first_syncer)
			first_syncer = std::this_thread::get_id();
		else if (*first_syncer != std::this_thread::get_id() && job_lag_budget > 0)
			job = job_lag_budget-- > 0;
	}
	int stage = 1;
	const bool block = lag && !history && std::this_thread::get_id() != owner_id && block_stage.compare_exchange_strong(stage, 2);
	if (block) {
		for (const auto deadline = Clock::now() + std::chrono::seconds(10); !stop_begun && Clock::now() < deadline;)
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		post_block(block_begun_ms);
	}
	if (budgeted && !history && stall_budget.load() > 0 && stall_budget-- > 0)
		asio::post(*owner_io, [] {
			std::this_thread::sleep_for(std::chrono::milliseconds(150));
			++stalls_run;
		});
	if (job) {
		++job_lagged;
		std::this_thread::sleep_for(std::chrono::seconds(2));
	} else if (lag) {
		++(history && budgeted ? history_lagged : sync_lagged);
		std::this_thread::sleep_for(std::chrono::milliseconds(budgeted && !history ? lag_ms.load() : 250));
	}
	if (block)
		post_block(block_ended_ms);
	const auto result = skip_syncs ? 0 : call();
	const auto ended = Clock::now();
	{
		std::lock_guard lock(spans_mutex);
		sync_spans.push_back({begun, ended, history, std::this_thread::get_id()});
	}
	return result;
}
int lagging_fsync(int fd) {
	return timed(fd, [&] { return ::fsync(fd); });
}
#ifdef __APPLE__
int lagging_fcntl(int fd, int command) {
	if (command == F_FULLFSYNC || command == F_BARRIERFSYNC)
		return timed(fd, [&] { return ::fcntl(fd, command); });
	return ::fcntl(fd, command);
}
#endif
#ifdef __linux__
int lagging_fdatasync(int fd) {
	return timed(fd, [&] { return ::fdatasync(fd); });
}
#endif
void lag_syncs() {
	auto &seam = kronuz::journal::detail::sync_seams.entries[0];
	seam.fsync_call = &lagging_fsync;
#ifdef __APPLE__
	seam.fcntl_call = &lagging_fcntl;
#endif
#ifdef __linux__
	seam.fdatasync_call = &lagging_fdatasync;
#endif
}
#ifdef __FreeBSD__
std::atomic<bool> refuse_aio_fsync{false};
std::atomic<long long> aio_fsyncs_refused{0}, aio_fsyncs_run{0};
#endif
} // namespace
#ifdef __FreeBSD__
// FreeBSD's completion queue syncs a file with aio_fsync (O_SYNC, O_DSYNC); refused, it runs the sync on
// its fallback worker, through the seam.
extern "C" int aio_fsync(int op, struct aiocb *control) {
	using Call = int (*)(int, struct aiocb *);
	static const auto next = reinterpret_cast<Call>(::dlsym(RTLD_NEXT, "aio_fsync"));
	if (!next)
		std::abort();
	if (refuse_aio_fsync) {
		++aio_fsyncs_refused;
		errno = EAGAIN;
		return -1;
	}
	++aio_fsyncs_run;
	return next(op, control);
}
#endif
namespace {
std::string generation; // the session's, as the open's answer names it (D262)
// The transaction that sets ns:key to `sequence`, on top of `revision`.
Writer transaction(Service &service, unsigned sequence, unsigned revision) {
	const auto n = std::to_string(sequence);
	return call(service, "/transactions",
				"\"generation\":" + generation + ",\"sequence\":" + n +
					",\"namespace\":\"ns\",\"operations\":[{\"key\":\"ns:key\",\"value\":{\"default\":" + n +
					"},\"expected_revision\":" + std::to_string(revision) +
					(revision ? "" : ",\"absent_namespace_revision\":0") + "}]");
}
std::optional<unsigned> revision_of(const Writer &written) {
	const auto at = written.body.find("\"revision\":");
	if (written.code != 200 || at == std::string::npos)
		return std::nullopt;
	return static_cast<unsigned>(std::stoul(written.body.substr(at + 11)));
}
int fail(const std::string &what) {
	std::cerr << "restart wake: " << what << '\n';
	return 1;
}
// The thread the service's owner runs on: its syncs are the start's own storage waits.
std::thread::id owner_thread(Service &service) {
	std::promise<std::thread::id> id;
	asio::post(service.owner().io(), [&] { id.set_value(std::this_thread::get_id()); });
	return id.get_future().get();
}

// Four restarts on `backend` ("" is the platform's default), named `name` (else the backend's). `hooked`:
// the sync seam sees every storage sync, so the pass delays syncs and cross-checks the published figures.
int restarts(const std::string &backend, bool hooked, std::string name = {}) {
	if (name.empty())
		name = backend.empty() ? "default" : backend;
	const auto directory = std::filesystem::current_path() / ".scratch" /
						   ("authority-restart-wake-" + std::to_string(getpid()) + "-" + name);
	std::filesystem::create_directories(directory.parent_path());
	std::filesystem::remove_all(directory);
	std::filesystem::remove_all(directory.string() + ".history");
	history_path = directory.string() + ".history";
	int status = 0;
	unsigned revision = 0, sequence = 0;
	for (unsigned round = 0; round < 4; ++round) {
		const auto delayed_start = hooked && round == 2;
		const auto delayed_job = hooked && round == 1;
		history_lagged = 0;
		job_lagged = 0;
		lag_budget = delayed_start ? 1 : 0; // the start's first sync, the owner's: alone over the start's bound
		lag_ms = delayed_start ? 1100 : 250;
		history_lag_budget = hooked && round ? 5 : 0; // 250 ms each, for a start that waited for history
		first_syncer.reset();
		job_lag_budget = delayed_job ? 1 : 0; // armed until a job's sync takes it, in the start or after
		blocks_run = 0;
		{
			std::lock_guard lock(spans_mutex);
			blocks.clear();
			stalls.clear();
		}
		auto opened_options = options(directory, backend);
		if (hooked && round == 3)
			opened_options.seal_after = std::chrono::milliseconds(50); // its write's seal writes history before the stop
		auto started = Clock::now();
		Service service(opened_options);
		const auto elapsed_ms = since(started);
		lag_budget = 0;
		history_lag_budget = 0;
		const long long start_history_lagged = history_lagged;
		const auto owner = owner_thread(service);
		owner_io = &service.owner().io();
		owner_id = owner;
		Probe probe(*owner_io);
		if (delayed_job && first_syncer && *first_syncer != owner)
			status = fail(name + " round 1's first journal sync was not the owner's: the job delay cannot tell them apart");
		// The start's snapshot; the syncs it covers end when the service completed the start, which
		// can precede the constructor's return by a wake under load.
		const auto startup = health(service);
		const auto start_storage_ms = number(startup, "start_storage_wait_ns").value_or(0) / 1000000;
		const auto start_wall_ms = std::min(elapsed_ms, number(startup, "start_ns").value_or(elapsed_ms * 1000000) / 1000000);
		const auto start_hook_ms = synced_ms(started, started + std::chrono::milliseconds(start_wall_ms),
											 [&](const SyncSpan &span) { return !span.history || span.thread == owner; });
		const auto start_ms = elapsed_ms - start_storage_ms;
		// The cap: the owner's own syncs (any file) and the journal jobs' drive, which a start waits on.
		const auto start_cap_ms =
			synced_ms(started, started + std::chrono::milliseconds(start_wall_ms),
					  [&](const SyncSpan &span) { return span.thread == owner; }) +
			drive_ms(startup, true);
		if (round == 0) {
			Writer opened;
			for (unsigned attempt = 0; attempt < 50 && opened.code != 200; ++attempt) {
				opened = call(service, "/open", "\"expected_generation\":0,\"nonce\":\"6e000000000000000000000000000000\"");
				if (opened.code != 200)
					std::this_thread::sleep_for(std::chrono::milliseconds(20));
			}
			if (opened.code != 200)
				return fail("open: " + std::to_string(opened.code) + " " + opened.body);
			generation = std::to_string(std::stoull(opened.body.substr(opened.body.find("\"generation\":") + 13)));
		} else {
			// A restarted voter answers once it leads again (an election of 100 to 200 ms).
			Writer read;
			for (unsigned attempt = 0; attempt < 300 && read.code != 200; ++attempt) {
				read = call(service, "/read", "\"namespace\":\"ns\",\"keys\":[\"ns:key\"]");
				if (read.code != 200)
					std::this_thread::sleep_for(std::chrono::milliseconds(20));
			}
			if (read.code != 200)
				return fail("read after restart: " + std::to_string(read.code) + " " + read.body);
		}
		// Each round commits more entries for the next start to replay. A hooked round 0 leaves its last
		// write to the stop; the next round sends it again (a repeat of a committed one returns its receipt).
		for (const unsigned target = round ? 4 * (round + 1) : 3; sequence < target; ++sequence) {
			const auto revised = revision_of(transaction(service, sequence + 1, revision));
			if (!revised)
				return fail("transaction " + std::to_string(sequence + 1));
			revision = *revised;
		}
		if (!storage_idle(service, Clock::now()))
			return fail("round " + std::to_string(round) + ": storage never idle before the stop");
		// The stop's figure is the difference from this snapshot: storage after its publication, before the
		// stop begins, is in it (a job dispatched after storage_idle's snapshots), so the syncs the figure is
		// checked against start at the publication, and the stop's own time adds that storage back.
		const auto idle_read = Clock::now();
		const auto idle = health(service);
		const auto baseline = idle_read - std::chrono::milliseconds(number(idle, "snapshot_age_ms").value_or(0) + 1);
		const auto idle_storage_ns = number(idle, "storage_wait_ns").value_or(0);
		const auto idle_journal_drive_ms = drive_ms(idle, true);
		if (hooked && round == 3) {
			// A write after the baseline, before the stop: its first journal sync 100 ms longer. Its seal
			// follows (seal_after) and writes history, whose first sync is 250 ms longer; the stop begins
			// once that sync has ended and storage is idle again.
			const auto lagged_before = sync_lagged.load();
			lag_ms = 100;
			lag_budget = 1;
			stall_budget = 1;
			stalls_run = 0;
			history_lag_budget = 1;
			const auto revised = revision_of(transaction(service, sequence + 1, revision));
			lag_budget = 0;
			stall_budget = 0;
			if (!revised)
				return fail("round 3's write before the stop");
			revision = *revised;
			++sequence;
			if (sync_lagged == lagged_before)
				status = fail("round 3 delayed no sync before its stop: the test did not exercise storage before the stop");
			auto history_synced = [&] {
				std::lock_guard lock(spans_mutex);
				return std::any_of(sync_spans.begin(), sync_spans.end(), [&](const SyncSpan &span) {
					return span.history && span.begun > baseline && span.ended - span.begun >= std::chrono::milliseconds(250);
				});
			};
			for (const auto deadline = Clock::now() + std::chrono::seconds(10); !history_synced() && Clock::now() < deadline;)
				std::this_thread::sleep_for(std::chrono::milliseconds(1));
			history_lag_budget = 0;
			if (!storage_idle(service, Clock::now()))
				return fail("round 3: storage never idle after its write's seal");
		}
		Writer delayed;
		std::thread delayed_write;
		// History's drive counts in the cap from here: a history job that ended before this snapshot's
		// publication was never awaited.
		const auto ready = health(service);
		const auto ready_history_drive_ms = drive_ms(ready) - drive_ms(ready, true);
		started = Clock::now();
		if (hooked && !round) {
			block_stage = 1;
			slow_syncs = true;
			delayed_write = std::thread([&] { delayed = transaction(service, sequence + 1, revision); });
			// The persist's sync takes stage 1 and holds until the stop has begun.
			const auto deadline = Clock::now() + std::chrono::seconds(10);
			while (block_stage == 1 && Clock::now() < deadline)
				std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		const auto stop_lagged = sync_lagged.load();
		slow_syncs = hooked;
		service.begin_shutdown();
		stop_begun = true;
		service.drain();
		slow_syncs = false;
		block_stage = 0;
		stop_begun = false;
		if (delayed_write.joinable()) {
			delayed_write.join();
			if (const auto revised = revision_of(delayed)) {
				revision = *revised;
				++sequence;
			}
		}
		const auto stopped_ms = since(started);
		const auto stopped = health(service);
		const auto ended = started + std::chrono::milliseconds(stopped_ms);
		const auto block_ms = blocked_ms(started, ended);
		const auto stop_storage_ms = (number(stopped, "storage_wait_ns").value_or(0) - idle_storage_ns) / 1000000;
		const auto all = [](const SyncSpan &) { return true; };
		// Before the stop begins the owner awaits the journal's syncs and its own, not history's (as in a
		// start); from its beginning, history's too.
		const auto awaited = [&](const SyncSpan &span) { return !span.history || span.thread == owner; };
		const auto before_ms = synced_ms(baseline, started, awaited); // the figure's storage before the stop began
		const auto history_before_ms = synced_ms(baseline, started, [&](const SyncSpan &span) { return !awaited(span); });
		const auto hook_ms = before_ms + synced_ms(started, ended, all);
		// The same, less the owner's stalls: what the figure must reach.
		const auto reached_ms = synced_ms(baseline, started, awaited, true) + synced_ms(started, ended, all, true);
		const auto stall_ms = hook_ms - reached_ms;
		// The stop's own time adds back the storage before it that the figure holds, less the owner's stalls.
		const auto stop_ms = stopped_ms - (stop_storage_ms - synced_ms(baseline, started, awaited, true));
		const auto journal_drive_ms = drive_ms(stopped, true) - idle_journal_drive_ms;
		const auto history_drive_ms = drive_ms(stopped) - drive_ms(stopped, true) - ready_history_drive_ms;
		const auto stop_cap_ms =
			synced_ms(baseline, ended, [&](const SyncSpan &span) { return span.thread == owner; }) + journal_drive_ms + history_drive_ms;
		const auto figure_wall_ms = std::chrono::duration_cast<std::chrono::milliseconds>(ended - baseline).count();
		std::cout << name << " round " << round << ": start " << start_ms << " ms (" << elapsed_ms << " ms, storage "
				  << start_storage_ms << " ms, syncs " << start_hook_ms << " ms, cap " << start_cap_ms << " ms, " << start_history_lagged
				  << " history syncs delayed), stop " << stop_ms << " ms (" << stopped_ms << " ms, storage "
				  << stop_storage_ms << " ms, syncs " << hook_ms << " ms, cap " << stop_cap_ms << " ms, " << sync_lagged - stop_lagged
				  << " delayed, blocks " << block_ms << " ms, " << before_ms << " ms before it, " << history_before_ms << " ms history's, " << stall_ms << " ms stalled); jobs " << number(stopped, "io_native_submitted").value_or(0) << " native, "
				  << number(stopped, "io_fallback_submitted").value_or(0) << " fallback\n";
		const auto in_round = name + " round " + std::to_string(round);
		// Delayed syncs within the stop: the persist's, held until the stop began.
		if (hooked && !round && sync_lagged == stop_lagged)
			status = fail(in_round + "'s stop wrote nothing: the test did not exercise the stop's write");
		if (hooked && round == 3 && (stalls_run != 1 || hook_ms < stop_storage_ms + 50))
			status = fail(in_round + " ran " + std::to_string(stalls_run) + " owner stalls and published " + std::to_string(stop_storage_ms) +
						  " ms of storage for " + std::to_string(hook_ms) + " ms of syncs: the test did not exercise a stall the figure leaves out");
		if (hooked && round == 3 && history_before_ms < 250)
			status = fail(in_round + " synced " + std::to_string(history_before_ms) +
						  " ms of history before its stop: the test did not exercise history the figure leaves out there");
		if (delayed_start && elapsed_ms < 1000)
			status = fail(in_round + "'s start took " + std::to_string(elapsed_ms) +
						  " ms with its delayed syncs: the test did not exercise the start's storage time");
		if (delayed_job && job_lagged != 1)
			status = fail(in_round + " delayed " + std::to_string(job_lagged) + " job syncs: the test did not exercise a job in flight");
		job_lag_budget = 0;
		if (hooked && !round && blocks_run != 2)
			status = fail(in_round + " ran " + std::to_string(blocks_run) + " of its 2 blocks: the test did not exercise owner work in a storage wait");
		if (hooked && start_storage_ms + 50 < start_hook_ms)
			status = fail(in_round + " published " + std::to_string(start_storage_ms) + " ms of storage for " +
						  std::to_string(start_hook_ms) + " ms of syncs in its start");
		if (hooked && start_storage_ms > start_hook_ms + 50)
			status = fail(in_round + " published " + std::to_string(start_storage_ms) + " ms of storage over " +
						  std::to_string(start_hook_ms) + " ms of syncs in its start");
		if (start_storage_ms > start_cap_ms + 50)
			status = fail(in_round + " published " + std::to_string(start_storage_ms) + " ms of storage in its start for " +
						  std::to_string(start_cap_ms) + " ms of the owner's syncs and the jobs' drive");
		if (start_storage_ms > start_wall_ms + 50)
			status = fail(in_round + " published " + std::to_string(start_storage_ms) + " ms of storage in a " +
						  std::to_string(start_wall_ms) + " ms start");
		if (hooked && stop_storage_ms + 50 < reached_ms)
			status = fail(in_round + " published " + std::to_string(stop_storage_ms) + " ms of storage for " +
						  std::to_string(reached_ms) + " ms of syncs in its stop (" + std::to_string(stall_ms) +
						  " ms more with the owner stalled)");
		if (hooked && stop_storage_ms > hook_ms + 50)
			status = fail(in_round + " published " + std::to_string(stop_storage_ms) + " ms of storage over " +
						  std::to_string(hook_ms) + " ms of syncs in its stop");
		if (stop_ms + 50 < block_ms)
			status = fail(in_round + "'s stop took " + std::to_string(stop_ms) + " ms of its own for " + std::to_string(block_ms) +
						  " ms of the owner's blocks: they were published as storage");
		if (stop_storage_ms > stop_cap_ms + 50)
			status = fail(in_round + " published " + std::to_string(stop_storage_ms) + " ms of storage in its stop for " +
						  std::to_string(stop_cap_ms) + " ms of the owner's syncs and the jobs' drive");
		if (stop_storage_ms > figure_wall_ms + 50)
			status = fail(in_round + " published " + std::to_string(stop_storage_ms) + " ms of storage in a " +
						  std::to_string(figure_wall_ms) + " ms stop and the time before it since its baseline");
		if (round && start_ms >= 1000)
			status = fail(in_round + " started in " + std::to_string(start_ms) + " ms");
		if (stop_ms - block_ms >= 200)
			status = fail(in_round + " stopped in " + std::to_string(stop_ms) + " ms, " + std::to_string(block_ms) + " ms of them the owner's blocks");
		if (!hooked && stopped.find("\"io_native_available\":true") != std::string::npos &&
			number(stopped, "io_native_submitted").value_or(0) == 0)
			status = fail(in_round + " submitted nothing to io_uring, which is available: the pass did not run the default backend");
	}
	std::filesystem::remove_all(directory);
	std::filesystem::remove_all(directory.string() + ".history");
	return status;
}
// A process holds 64 runtimes' sync slots: the 65th start fails with the refusal, and a destroyed
// service's slot serves the next start.
int slot_limit() {
	const auto root = std::filesystem::current_path() / ".scratch" / ("authority-restart-wake-" + std::to_string(getpid()) + "-slots");
	std::filesystem::remove_all(root);
	std::filesystem::create_directories(root);
	auto start = [&](unsigned index) { return std::make_unique<Service>(options(root / std::to_string(index), "")); };
	int status = 0;
	skip_syncs = true;
	{
		std::vector<std::unique_ptr<Service>> services;
		for (unsigned index = 0; index < 64; ++index)
			services.push_back(start(index));
		try {
			start(64);
			status = fail("a 65th service started: its syncs had no slot to report to");
		} catch (const std::exception &error) {
			if (std::string_view(error.what()) != "authority storage timing: more than 64 services in one process")
				status = fail(std::string("the 65th service failed with another error: ") + error.what());
		}
		services.pop_back();
		try {
			services.push_back(start(65));
		} catch (const std::exception &error) {
			status = fail(std::string("a destroyed service's slot was not freed: ") + error.what());
		}
	}
	skip_syncs = false;
	std::filesystem::remove_all(root);
	return status;
}
} // namespace

int main() {
	lag_syncs();
	int status = 0;
#ifdef __linux__
	status |= restarts("fallback", true); // its worker syncs through the seam
	status |= restarts("", false);		  // io_uring where the kernel has it: its syncs never reach the seam
#elif defined(__FreeBSD__)
	refuse_aio_fsync = true;
	status |= restarts("", true, "aio-fsync-refused"); // every sync on the fallback worker, through the seam
	refuse_aio_fsync = false;
	std::cout << "aio-fsync-refused: " << aio_fsyncs_refused << " aio_fsync refused, " << aio_fsyncs_run << " run\n";
	if (aio_fsyncs_refused == 0 || aio_fsyncs_run != 0)
		status = fail("the hooked pass refused " + std::to_string(aio_fsyncs_refused.load()) + " aio_fsync and ran " +
					  std::to_string(aio_fsyncs_run.load()) + ": the seam did not see every sync");
	aio_fsyncs_refused = aio_fsyncs_run = 0;
	status |= restarts("", false); // aio_fsync: its syncs never reach the seam
	std::cout << "default: " << aio_fsyncs_run << " aio_fsync run\n";
	if (aio_fsyncs_run == 0)
		status = fail("the default pass ran no aio_fsync: it did not run FreeBSD's native syncs");
#else
	status |= restarts("", true);
#endif
	status |= slot_limit();
	if (!status)
		std::cout << "restart wake: starts and stops without sleeping through work\n";
	return status;
}

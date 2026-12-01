// A single-voter authority starts and stops without sleeping through its own work. Start, replay and
// stop are steps the owner advances by visiting the node again; only storage or history I/O in flight
// may end a visit in a sleep, until that completion's wake. A step that slept whenever the applied
// index stood still waits the 250 ms bound once per budgeted step: replaying a few transactions then
// takes seconds, and every stop ends in one full sleep. Three restarts must each start within 1 s and
// every stop take under 200 ms, of the owner's own time: a start and a stop exclude the storage jobs' drive
// time the service publishes (an F_FULLFSYNC takes hundreds of ms on a busy disk): the start's own jobs
// as `start_io_drive_ns`, fixed when the start completes, the stop's own jobs in the snapshot the stop
// publishes last. A hook on the sync seam cross-checks each figure: it must cover the time the syncs took,
// at most the window's wall time (overlapping syncs sum to more), and stay within the wall time to 50 ms.
// Round 0 begins its stop while a write's persist is delayed in storage: the stop waits for it, then
// closes the group (manifest and directory syncs), so the stop's write is exercised every run; the other
// rounds stop once storage is idle. Round 2's start has its first syncs delayed over the 1 s bound.
#include "service.hh"
#include "support/handler_harness.hh"
#include <algorithm>
#include <atomic>
#include <execinfo.h>
#include <map>
#include <chrono>
#include <completion/posix_sync.h>
#include <fcntl.h>
#include <filesystem>
#include <iostream>
#include <mutex>
#include <optional>
#include <thread>
#include <vector>
#include <unistd.h>

using namespace detent::authority;
namespace detent::authority {
struct DiagStep { const char *label; std::chrono::steady_clock::time_point begun, ended; std::thread::id thread; };
extern std::mutex diag_mutex;
extern std::vector<DiagStep> diag_steps;
}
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
ServiceOptions options(const std::filesystem::path &directory) {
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
	return o;
}
long long since(Clock::time_point started) {
	return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - started).count();
}
// The /v1/health snapshot, and the number after `"key":` in it (nothing when it has no such field).
std::string health(Service &service) {
	http::Request r;
	r.method = "GET";
	r.path = "/v1/health";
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
// The storage jobs' summed drive time in a snapshot: from a job's start to its completion, so it
// never covers an owner sleep with no job in flight, nor a wake missed after a completion.
long long drive_ms(const std::string &body) {
	const auto at = body.find("\"io_original_drive_ns\":");
	return at == std::string::npos ? 0 : number(body.substr(at), "sum_ns").value_or(0) / 1000000;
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
// Every sync the storage issues is counted and timed (delay included); while armed it also takes
// 250 ms longer: a stop whose own write is that slow is over its bound unless its sync time is
// excluded. Replaces the journal's default sync seam, so it is set before the first service opens a file.
std::atomic<bool> slow_syncs{false};
std::atomic<int> lag_budget{0}; // the next syncs to delay, whatever slow_syncs says
std::atomic<long long> sync_calls{0}, sync_lagged{0}, sync_ns{0};
std::mutex spans_mutex;
std::vector<std::pair<Clock::time_point, Clock::time_point>> sync_spans; // each sync's begin and end
struct DiagSync { Clock::time_point begun, ended; std::thread::id thread; std::string path; void *frames[20]; int depth; bool lagged; };
std::vector<DiagSync> diag_syncs;
// The time the syncs took within [from, to]; overlapping syncs sum to more than the window.
long long synced_ms(Clock::time_point from, Clock::time_point to) {
	std::lock_guard lock(spans_mutex);
	Clock::duration total{};
	for (const auto &[begun, ended] : sync_spans)
		if (const auto first = std::max(begun, from), last = std::min(ended, to); first < last)
			total += last - first;
	return std::chrono::duration_cast<std::chrono::milliseconds>(total).count();
}
template <class Call> auto timed(int fd, Call call) {
	const auto begun = Clock::now();
	DiagSync d{};
	d.depth = ::backtrace(d.frames, 20);
	char path[1024] = "?";
#ifdef __APPLE__
	::fcntl(fd, F_GETPATH, path);
#endif
	d.path = path;
	d.thread = std::this_thread::get_id();
	++sync_calls;
	bool lag = slow_syncs.load(std::memory_order_relaxed);
	for (int left = lag_budget.load(); !lag && left > 0;)
		lag = lag_budget.compare_exchange_weak(left, left - 1);
	d.lagged = lag;
	if (lag) {
		++sync_lagged;
		std::this_thread::sleep_for(std::chrono::milliseconds(250));
	}
	const auto result = call();
	const auto ended = Clock::now();
	sync_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(ended - begun).count();
	{
		std::lock_guard lock(spans_mutex);
		sync_spans.emplace_back(begun, ended);
		d.begun = begun;
		d.ended = ended;
		diag_syncs.push_back(std::move(d));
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
long long ms_of(Clock::duration d) { return std::chrono::duration_cast<std::chrono::microseconds>(d).count() / 1000; }
void diag_start(unsigned round, Clock::time_point started, long long window_ms, const std::string &body) {
	std::lock_guard lock(spans_mutex);
	std::lock_guard steps_lock(diag_mutex);
	std::cout << "DIAG round " << round << " window " << window_ms << " ms driver " << number(body, "diag_driver_ns").value_or(-1) / 1000000
			  << " history " << number(body, "diag_history_ns").value_or(-1) / 1000000 << " sync " << number(body, "diag_sync_ns").value_or(-1) / 1000000
			  << " start_ns " << number(body, "start_ns").value_or(-1) / 1000000 << '\n';
	std::thread::id owner = diag_steps.empty() ? std::thread::id{} : diag_steps.front().thread;
	for (const auto &step : diag_steps)
		std::cout << "DIAG   step " << step.label << " " << ms_of(step.begun - started) << ".." << ms_of(step.ended - started)
				  << (step.thread == owner ? "" : " OTHER-THREAD") << '\n';
	std::map<std::thread::id, int> threads;
	for (const auto &sync : diag_syncs) {
		if (sync.ended < started || sync.begun > started + std::chrono::milliseconds(window_ms + 500))
			continue;
		const char *covered = "-";
		for (const auto &step : diag_steps) {
			const std::string label = step.label;
			if (label.find("wait") != std::string::npos || label == "replay-service")
				continue;
			if (step.thread == sync.thread && step.begun <= sync.begun && sync.ended <= step.ended)
				covered = step.label;
		}
		const char *during = "-";
		for (const auto &step : diag_steps)
			if (step.begun <= sync.begun && sync.begun <= step.ended)
				during = step.label;
		const auto t = threads.emplace(sync.thread, (int)threads.size()).first->second;
		std::cout << "DIAG   sync " << ms_of(sync.begun - started) << ".." << ms_of(sync.ended - started) << " (" << ms_of(sync.ended - sync.begun)
				  << " ms" << (sync.lagged ? " lagged" : "") << ") thread " << (sync.thread == owner ? std::string("owner") : std::to_string(t))
				  << " covered-by " << covered << " during " << during << " " << sync.path << '\n';
		if (sync.thread == owner && std::string(covered) == "-") {
			char **symbols = ::backtrace_symbols(sync.frames, sync.depth);
			for (int i = 0; i < sync.depth; ++i)
				std::cout << "DIAG       " << symbols[i] << '\n';
			std::free(symbols);
		}
	}
	std::cout.flush();
	diag_steps.clear();
	diag_syncs.clear();
}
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
// The transaction that sets ns:key to `sequence`, on top of `revision`.
Writer transaction(Service &service, unsigned sequence, unsigned revision) {
	const auto n = std::to_string(sequence);
	return call(service, "/v2/transactions",
				"\"generation\":1,\"sequence\":" + n +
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
} // namespace

int main() {
	lag_syncs();
	const auto directory =
		std::filesystem::current_path() / ".scratch" / ("authority-restart-wake-" + std::to_string(getpid()));
	std::filesystem::create_directories(directory.parent_path());
	std::filesystem::remove_all(directory);
	std::filesystem::remove_all(directory.string() + ".history");
	int status = 0;
	unsigned revision = 0, sequence = 0;
	for (unsigned round = 0; round < 4; ++round) {
		const auto delayed_start = round == 2;
		const auto start_lagged = sync_lagged.load();
		lag_budget = delayed_start ? 5 : 0; // 5 x 250 ms: over the start's bound with no storage subtracted
		auto started = Clock::now();
		Service service(options(directory));
		const auto elapsed_ms = since(started);
		lag_budget = 0;
		// The start's snapshot; the syncs it covers end when the service completed the start, which
		// can precede the constructor's return by a wake under load.
		const auto startup = health(service);
		const auto start_io_ms = number(startup, "start_io_drive_ns").value_or(0) / 1000000;
		const auto start_wall_ms = std::min(elapsed_ms, number(startup, "start_ns").value_or(elapsed_ms * 1000000) / 1000000);
		const auto start_hook_ms = synced_ms(started, started + std::chrono::milliseconds(start_wall_ms));
		const auto start_ms = elapsed_ms - start_io_ms;
		diag_start(round, started, elapsed_ms, startup);
		if (round == 0) {
			Writer opened;
			for (unsigned attempt = 0; attempt < 50 && opened.code != 200; ++attempt) {
				opened = call(service, "/v2/open", "\"expected_generation\":0,\"nonce\":\"6e000000000000000000000000000000\"");
				if (opened.code != 200)
					std::this_thread::sleep_for(std::chrono::milliseconds(20));
			}
			if (opened.code != 200)
				return fail("open: " + std::to_string(opened.code) + " " + opened.body);
		} else {
			// A restarted voter answers once it leads again (an election of 100 to 200 ms).
			Writer read;
			for (unsigned attempt = 0; attempt < 100 && read.code != 200; ++attempt) {
				read = call(service, "/v2/read", "\"namespace\":\"ns\",\"keys\":[\"ns:key\"]");
				if (read.code != 200)
					std::this_thread::sleep_for(std::chrono::milliseconds(20));
			}
			if (read.code != 200)
				return fail("read after restart: " + std::to_string(read.code) + " " + read.body);
		}
		// Each round commits more entries for the next start to replay. Round 0 leaves its last write
		// to the stop; the next round sends it again (a repeat of a committed one returns its receipt).
		for (const unsigned target = round ? 4 * (round + 1) : 3; sequence < target; ++sequence) {
			const auto revised = revision_of(transaction(service, sequence + 1, revision));
			if (!revised)
				return fail("transaction " + std::to_string(sequence + 1));
			revision = *revised;
		}
		if (!storage_idle(service, Clock::now()))
			return fail("round " + std::to_string(round) + ": storage never idle before the stop");
		const auto idle_drive_ms = drive_ms(health(service));
		const auto stop_sync_ns = sync_ns.load();
		Writer delayed;
		std::thread delayed_write;
		long long stop_lagged = 0;
		started = Clock::now();
		if (!round) {
			const auto delayed_before = sync_lagged.load();
			slow_syncs = true;
			delayed_write = std::thread([&] { delayed = transaction(service, sequence + 1, revision); });
			const auto deadline = Clock::now() + std::chrono::seconds(10);
			while (sync_lagged == delayed_before && Clock::now() < deadline)
				std::this_thread::sleep_for(std::chrono::milliseconds(1));
		}
		stop_lagged = sync_lagged.load();
		slow_syncs = true;
		service.begin_shutdown();
		service.drain();
		slow_syncs = false;
		if (delayed_write.joinable()) {
			delayed_write.join();
			if (const auto revised = revision_of(delayed)) {
				revision = *revised;
				++sequence;
			}
		}
		const auto stopped_ms = since(started);
		const auto stop_io_ms = drive_ms(health(service)) - idle_drive_ms;
		const auto hook_ms = (sync_ns.load() - stop_sync_ns) / 1000000;
		const auto stop_ms = stopped_ms - stop_io_ms;
		std::cout << "round " << round << ": start " << start_ms << " ms (" << elapsed_ms << " ms, storage " << start_io_ms
				  << " ms, syncs " << start_hook_ms << " ms), stop " << stop_ms
				  << " ms (" << stopped_ms << " ms, storage " << stop_io_ms << " ms, syncs " << hook_ms << " ms in "
				  << sync_lagged - stop_lagged << " delayed)\n";
		// Syncs after the persist's first, within the stop: the persist's own rest and the group close.
		if (!round && sync_lagged == stop_lagged)
			status = fail("round 0's stop wrote nothing: the test did not exercise the stop's write");
		if (delayed_start && sync_lagged - start_lagged < 5)
			status = fail("round 2's start delayed " + std::to_string(sync_lagged - start_lagged) +
						  " syncs: the test did not exercise the start's storage time");
		if (start_io_ms + 50 < std::min(start_hook_ms, start_wall_ms))
			status = fail("round " + std::to_string(round) + " published " + std::to_string(start_io_ms) +
						  " ms of storage for " + std::to_string(start_hook_ms) + " ms of syncs in its start");
		if (start_io_ms > start_wall_ms + 50)
			status = fail("round " + std::to_string(round) + " published " + std::to_string(start_io_ms) +
						  " ms of storage in a " + std::to_string(start_wall_ms) + " ms start");
		if (stop_io_ms + 50 < std::min(hook_ms, stopped_ms))
			status = fail("round " + std::to_string(round) + " published " + std::to_string(stop_io_ms) +
						  " ms of storage for " + std::to_string(hook_ms) + " ms of syncs");
		if (stop_io_ms > stopped_ms + 50)
			status = fail("round " + std::to_string(round) + " published " + std::to_string(stop_io_ms) +
						  " ms of storage in a " + std::to_string(stopped_ms) + " ms stop");
		if (round && start_ms >= 1000)
			status = fail("round " + std::to_string(round) + " started in " + std::to_string(start_ms) + " ms");
		if (stop_ms >= 200)
			status = fail("round " + std::to_string(round) + " stopped in " + std::to_string(stop_ms) + " ms");
	}
	std::filesystem::remove_all(directory);
	std::filesystem::remove_all(directory.string() + ".history");
	if (!status)
		std::cout << "restart wake: starts and stops without sleeping through work\n";
	return status;
}

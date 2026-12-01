// A single-voter authority starts and stops without sleeping through its own work. Start, replay and
// stop are steps the owner advances by visiting the node again; only storage or history I/O in flight
// may end a visit in a sleep, until that completion's wake. A step that slept whenever the applied
// index stood still waits the 250 ms bound once per budgeted step: replaying a few transactions then
// takes seconds, and every stop ends in one full sleep. Three restarts must each start within 1 s and
// every stop take under 200 ms, of the owner's own time: a start and a stop exclude the time the storage
// spent in syncs inside their window (an F_FULLFSYNC takes hundreds of ms on a busy disk), measured by a
// hook on the sync seam; the stop begins once storage is idle.
#include "service.hh"
#include "support/handler_harness.hh"
#include <algorithm>
#include <atomic>
#include <execinfo.h>
#include <cstdlib>
#include <chrono>
#include <completion/posix_sync.h>
#include <fcntl.h>
#include <filesystem>
#include <iostream>
#include <optional>
#include <thread>
#include <unistd.h>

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
	if (const char *le = std::getenv("LE")) o.node.consensus.log_entries = std::stoul(le); // DIAG
	if (const char *ce = std::getenv("CE")) o.node.consensus.control_entries = std::stoul(ce); // DIAG
	// // a checkpoint is due within a round, so a stop writes the store's close record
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
std::atomic<long long> sync_calls{0}, sync_lagged{0}, sync_ns{0};
template <class Call> auto timed(int fd, Call call) {
	const auto begun = Clock::now();
	++sync_calls;
	if (slow_syncs.load(std::memory_order_relaxed)) {
		++sync_lagged;
		char path[1024] = "?";
#ifdef __APPLE__
		::fcntl(fd, F_GETPATH, path);
#endif
		std::cout << "DIAG sync fd " << fd << " " << path << '\n';
		void *frames[24];
		const int n = ::backtrace(frames, 24);
		std::cout.flush();
		::backtrace_symbols_fd(frames, n, 1);
		std::this_thread::sleep_for(std::chrono::milliseconds(250));
	}
	const auto result = call();
	sync_ns += std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - begun).count();
	return result;
}
// The sync time the hook measured since `from` (a sync_ns reading), in ms, clamped to the window.
long long synced_ms(long long from, long long window_ms) {
	return std::min(window_ms, (sync_ns.load() - from) / 1000000);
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
	unsigned revision = 0;
	for (unsigned round = 0; round < 4; ++round) {
		const auto ctor_sync_ns = sync_ns.load();
		auto started = Clock::now();
		Service service(options(directory));
		const auto elapsed_ms = since(started);
		const auto start_ms = elapsed_ms - synced_ms(ctor_sync_ns, elapsed_ms);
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
		// Each round commits more entries for the next start to replay.
		for (unsigned i = 0; i < 4; ++i) {
			const auto sequence = std::to_string(round * 4 + i + 1);
			const auto written = call(service, "/v2/transactions",
									  "\"generation\":1,\"sequence\":" + sequence +
										  ",\"namespace\":\"ns\",\"operations\":[{\"key\":\"ns:key\",\"value\":{\"default\":" +
										  sequence + "},\"expected_revision\":" + std::to_string(revision) +
										  (revision ? "" : ",\"absent_namespace_revision\":0") + "}]");
			const auto at = written.body.find("\"revision\":");
			if (written.code != 200 || at == std::string::npos)
				return fail("transaction " + sequence + ": " + std::to_string(written.code) + " " + written.body);
			revision = static_cast<unsigned>(std::stoul(written.body.substr(at + 11)));
		}
		if (!storage_idle(service, Clock::now()))
			return fail("round " + std::to_string(round) + ": storage never idle before the stop");
		{
			const auto b = health(service);
			std::cout << "DIAG round " << round;
			for (const char *k : {"committed", "applied", "checkpoint_due", "checkpoint_attempts", "checkpoint_captured_boundary", "checkpoint_published_boundary"}) {
				const auto at = b.find(std::string("\"") + k + "\":");
				std::cout << ' ' << k << '=' << (at == std::string::npos ? "?" : b.substr(at + std::string(k).size() + 3, b.find_first_of(",}", at) - at - std::string(k).size() - 3));
			}
			std::cout << '\n';
		}
		const auto stop_sync_ns = sync_ns.load(), stop_lagged = sync_lagged.load();
		started = Clock::now();
		slow_syncs = true;
		service.begin_shutdown();
		service.drain();
		slow_syncs = false;
		const auto stopped_ms = since(started);
		const auto stop_io_ms = synced_ms(stop_sync_ns, stopped_ms);
		const auto stop_ms = stopped_ms - stop_io_ms;
		std::cout << "round " << round << ": start " << start_ms << " ms (" << elapsed_ms << " ms), stop " << stop_ms
				  << " ms (" << stopped_ms << " ms, " << stop_io_ms << " ms in " << sync_lagged - stop_lagged
				  << " delayed syncs)\n";
		if (!round && sync_lagged == stop_lagged)
			status = fail("round 0's stop wrote nothing: the test did not exercise the stop's write");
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

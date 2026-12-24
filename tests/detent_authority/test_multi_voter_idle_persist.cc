// A follower that receives a peer input while its Worker persists waits for that write's
// completion, which wakes the owner, and never polls for the input (D124).
//
// Three voters run in this process from test_multi_voter_idle.py's configurations (argv[1]). Every
// sync of one follower's state files is held until the test releases it: a write committed by the
// other two leaves that follower persisting, and the leader's retry of the unanswered append
// (rpc_timeout) arrives during the write, which admit() refuses. The hold lasts until the follower's
// `/health` counts a turn that ended with such an input (`peer_retained_io_turns`), then 300 ms
// more, in which an owner polling at 1 ms takes hundreds of turns (`peer_retained_io_polls`).
// FreeBSD's completion queue syncs with aio_fsync, in the kernel, past the seam: the test refuses each
// (EAGAIN, a full AIO queue's answer), so the sync runs on the queue's fallback worker through the seam.

#include "service.hh"
#include "support/handler_harness.hh"
#include <array>
#include <atomic>
#include <chrono>
#include <completion/posix_sync.h>
#include <condition_variable>
#include <fcntl.h>
#include <filesystem>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#ifdef __FreeBSD__
#include <aio.h>
#include <cerrno>
#endif

using namespace detent::authority;
namespace {
using Clock = std::chrono::steady_clock;
using Writer = detent_test::Writer;
const std::string authority = "\"cluster\":\"63000000000000000000000000000000\",\"group\":\"67000000000000000000000000000000\","
							  "\"epoch\":\"65000000000000000000000000000000\",";

// The state directory whose syncs block until release(); empty when none is held.
std::mutex hold_mutex;
std::condition_variable hold_released;
std::filesystem::path held_directory;
std::atomic<long long> held_syncs{0};
bool inside(int fd, const std::filesystem::path &directory) {
	struct stat file{};
	if (::fstat(fd, &file) != 0)
		return false;
	auto same = [&](const std::filesystem::path &path) {
		struct stat other{};
		return ::stat(path.c_str(), &other) == 0 && other.st_dev == file.st_dev && other.st_ino == file.st_ino;
	};
	if (same(directory))
		return true;
	std::error_code error;
	for (std::filesystem::recursive_directory_iterator it(directory, error), end; !error && it != end; it.increment(error))
		if (same(it->path()))
			return true;
	return false;
}
template <class Call> int held(int fd, Call call) {
	{
		std::unique_lock lock(hold_mutex);
		if (!held_directory.empty() && inside(fd, held_directory)) {
			++held_syncs;
			hold_released.wait_for(lock, std::chrono::seconds(10), [] { return held_directory.empty(); });
		}
	}
	return call();
}
int held_fsync(int fd) {
	return held(fd, [&] { return ::fsync(fd); });
}
#ifdef __APPLE__
int held_fcntl(int fd, int command) {
	if (command == F_FULLFSYNC || command == F_BARRIERFSYNC)
		return held(fd, [&] { return ::fcntl(fd, command); });
	return ::fcntl(fd, command);
}
#endif
#ifdef __linux__
int held_fdatasync(int fd) {
	return held(fd, [&] { return ::fdatasync(fd); });
}
#endif
// Replaces the journal's default sync seam; set before the first service opens a file.
void hold_syncs() {
	auto &seam = kronuz::journal::detail::sync_seams.entries[0];
	seam.fsync_call = &held_fsync;
#ifdef __APPLE__
	seam.fcntl_call = &held_fcntl;
#endif
#ifdef __linux__
	seam.fdatasync_call = &held_fdatasync;
#endif
}
#ifdef __FreeBSD__
std::atomic<long long> aio_fsyncs_refused{0};
#endif
void hold(const std::filesystem::path &directory) {
	std::lock_guard lock(hold_mutex);
	held_directory = directory;
	held_syncs = 0;
}
void release() {
	{
		std::lock_guard lock(hold_mutex);
		held_directory.clear();
	}
	hold_released.notify_all();
}

} // namespace
#ifdef __FreeBSD__
// FreeBSD's completion queue syncs a file with aio_fsync (O_SYNC, O_DSYNC); refused, it runs the sync on
// its fallback worker, through the seam.
extern "C" int aio_fsync(int, struct aiocb *) {
	++aio_fsyncs_refused;
	errno = EAGAIN;
	return -1;
}
#endif
namespace {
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
std::string health(Service &service) {
	http::Request r;
	r.method = "GET";
	r.path = "/health";
	Writer w;
	detent_test::run_handle(service, r, w);
	return w.body;
}
// The number after `"key":` in a health body, or nothing.
std::optional<long long> number(const std::string &body, const std::string &key) {
	const auto at = body.find("\"" + key + "\":");
	if (at == std::string::npos)
		return std::nullopt;
	return std::stoll(body.substr(at + key.size() + 3));
}
long long counter(Service &service, const std::string &key) {
	return number(health(service), key).value_or(-1);
}
int fail(const std::string &what) {
	std::cerr << "multi-voter persist: " << what << '\n';
	return 1;
}
} // namespace

int main(int argc, char **argv) {
	if (argc != 2)
		return fail("usage: test_authority_multi_voter_persist CONFIGURATIONS");
	hold_syncs();
	const std::filesystem::path configurations = argv[1];
	std::array<ServiceOptions, 3> options;
	for (unsigned i = 0; i < 3; ++i) {
		options[i] = load_service_options(configurations / ("node-" + std::to_string(i) + ".json"));
		// A retry every 200 ms; no election while one follower's write is held below a second.
		options[i].node.timing.rpc_timeout = 200;
		options[i].node.timing.election_min = 2000;
		options[i].node.timing.election_max = 4000;
	}
	std::array<std::filesystem::path, 3> directories;
	for (unsigned i = 0; i < 3; ++i)
		directories[i] = options[i].directory;
	std::array<std::unique_ptr<Service>, 3> services;
	for (unsigned i = 0; i < 3; ++i)
		services[i] = std::make_unique<Service>(std::move(options[i]));
	int status = 0;
	auto run = [&]() -> int {
		std::optional<unsigned> chief;
		for (const auto deadline = Clock::now() + std::chrono::seconds(20); !chief && Clock::now() < deadline;) {
			for (unsigned i = 0; i < 3 && !chief; ++i) {
				const auto body = health(*services[i]);
				if (number(body, "role") == 2 && body.find("\"fenced\":false") != std::string::npos)
					chief = i;
			}
			std::this_thread::sleep_for(std::chrono::milliseconds(20));
		}
		if (!chief)
			return fail("no leader within 20 s");
		auto &leader = *services[*chief];
		Writer opened;
		for (unsigned attempt = 0; attempt < 100 && opened.code != 200; ++attempt) {
			opened = call(leader, "/open", "\"expected_generation\":0,\"nonce\":\"6e000000000000000000000000000000\"");
			if (opened.code != 200)
				std::this_thread::sleep_for(std::chrono::milliseconds(20));
		}
		if (opened.code != 200)
			return fail("open: " + std::to_string(opened.code) + " " + opened.body);
		// The open's answer names the session's generation (D262).
		const auto generation = std::to_string(std::stoull(opened.body.substr(opened.body.find("\"generation\":") + 13)));
		unsigned sequence = 0;
		for (unsigned follower = 0; follower < 3; ++follower) {
			if (follower == *chief)
				continue;
			auto &service = *services[follower];
			const auto turns_before = counter(service, "peer_retained_io_turns");
			hold(directories[follower]);
			++sequence;
			const auto written = call(leader, "/transactions",
									  "\"generation\":" + generation + ",\"sequence\":" + std::to_string(sequence) +
										  ",\"namespace\":\"ns\",\"operations\":[{\"key\":\"ns:key\",\"value\":{\"default\":" +
										  std::to_string(sequence) + "}}]");
			if (written.code != 200) {
				release();
				return fail("transaction " + std::to_string(sequence) + ": " + std::to_string(written.code) + " " + written.body);
			}
			bool persisting = false, retained = false;
			const auto deadline = Clock::now() + std::chrono::milliseconds(1500);
			while (Clock::now() < deadline && !(persisting && retained)) {
				persisting = held_syncs.load() > 0;
				retained = persisting && counter(service, "peer_retained_io_turns") > turns_before;
				if (!retained)
					std::this_thread::sleep_for(std::chrono::milliseconds(10));
			}
			if (retained)
				std::this_thread::sleep_for(std::chrono::milliseconds(300));
			release();
			if (!persisting)
				return fail("node " + std::to_string(follower) + ": no sync of its state was held after transaction " +
							std::to_string(sequence));
			if (!retained)
				return fail("node " + std::to_string(follower) + ": no turn ended with an input retained while it persisted");
			// The next health report covers the hold's last turns.
			std::this_thread::sleep_for(std::chrono::milliseconds(600));
			const auto body = health(service);
			const auto turns = number(body, "peer_retained_io_turns").value_or(-1) - turns_before;
			const auto polls = number(body, "peer_retained_io_polls").value_or(-1);
			std::cout << "node " << follower << " (follower): " << held_syncs.load() << " syncs held, " << turns
					  << " turns and " << polls << " polls with an input retained by a persisting Worker\n";
			if (polls != 0)
				return fail("node " + std::to_string(follower) + ": " + std::to_string(polls) +
							" polls for an input retained by a persisting Worker");
		}
		return 0;
	};
	try {
		status = run();
	} catch (const std::exception &error) {
		release();
		status = fail(std::string("exception: ") + error.what());
	}
	for (auto &service : services)
		service->begin_shutdown();
	for (auto &service : services)
		service->drain();
	services = {};
#ifdef __FreeBSD__
	std::cout << "multi-voter persist: " << aio_fsyncs_refused << " aio_fsync refused\n";
	if (!status && aio_fsyncs_refused == 0)
		status = fail("no aio_fsync was refused: the seam's holds did not meet FreeBSD's native syncs");
#endif
	if (!status)
		std::cout << "multi-voter persist: a retained input waits for the write's wake\n";
	return status;
}

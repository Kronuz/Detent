// A follower whose apply stays below every live grant refuses at the lease end read when its wait
// began, not at the request's deadline (voter-read-freshness.md, "Answer gate").
//
// Three voters run in this process on test_relay_service.py's configurations (argv[1..3]). Every sync
// of one follower's state files is held: a write the other two commit leaves that follower's apply
// below it, while the leader's appends keep granting it a lease (consensus steps a held frame's grant
// during a persist). Once the lease at its applied state has ended, an Open and a layouts request at
// the follower each wait (`lease_waits` moves) and refuse 503 within l_F plus one pass of their send,
// `source_not_leader` and `not_ready`. Released, the follower answers again.
// FreeBSD's completion queue syncs with aio_fsync, past the seam: the test refuses each (EAGAIN), so
// the sync runs on the queue's fallback worker through the seam.

#include "service.hh"
#include "support/handler_harness.hh"
#include <array>
#include <atomic>
#include <chrono>
#include <completion/posix_sync.h>
#include <condition_variable>
#include <cstdlib>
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
// test_relay_service.py's CONTEXT, WRITER (the producer) and MIRROR (a relay) tokens.
const std::string context = "\"cluster\":\"63000000000000000000000000000000\",\"group\":\"67000000000000000000000000000000\","
							"\"epoch\":\"65000000000000000000000000000000\"";
const std::string writer_token = "a1a1a1a1a1a1a1a1a1a1a1a1a1a1a1a1";
const std::string first_token = "d4d4d4d4d4d4d4d4d4d4d4d4d4d4d4d4"; // a second producer, which opens first
const std::string mirror_token = "b2b2b2b2b2b2b2b2b2b2b2b2b2b2b2b2";
const std::string layouts = "{\"namespaces\":[\"a\",\"b\",\"c\",\"d\"]}";
const std::string open_session = "{\"profile\":1,\"coding\":\"raw\",\"namespaces\":[[\"z\"]]}";
// l_F (976.2 ms at election_min 1,000 ms, read-lease.md) and 1 ms of rounding, plus one owner pass.
constexpr auto lease_bound = std::chrono::milliseconds(977 + 250);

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
			hold_released.wait_for(lock, std::chrono::seconds(15), [] { return held_directory.empty(); });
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
extern "C" int aio_fsync(int, struct aiocb *) {
	errno = EAGAIN;
	return -1;
}
#endif
namespace {
Writer call(Service &service, std::string path, const std::string &token, const std::string &body) {
	http::Request r;
	r.method = "POST";
	r.path = std::move(path);
	r.headers.emplace_back("Authorization", "Bearer " + token);
	Writer w;
	try {
		detent_test::intake(service, r, body);
		detent_test::run_handle(service, r, w);
	} catch (const http::RequestRejected &error) {
		w.code = error.status();
		w.body = error.what();
		return w;
	}
	// A reply the owner sends later leaves through the owned stream: plays its transport until it settles.
	std::string head;
	for (const auto deadline = Clock::now() + std::chrono::seconds(10); w.exchange && Clock::now() < deadline;) {
		if (auto original = w.exchange->take_write()) {
			head.append(original->head);
			w.body.append(original->chunk.bytes);
			w.exchange->complete_write(original->serial, http::ReplySettlement::Written);
		}
		if (w.exchange->settle()) {
			if (head.size() > 12 && head.compare(0, 9, "HTTP/1.1 ") == 0)
				w.code = std::atoi(head.c_str() + 9);
			break;
		}
		std::this_thread::sleep_for(std::chrono::microseconds(200));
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
	std::cerr << "follower trailing: " << what << '\n';
	return 1;
}
// Asks until `ask` answers `code` or `limit` passes; the last answer.
template <class Ask> Writer until_answers(int code, std::chrono::milliseconds limit, Ask ask) {
	Writer answer;
	for (const auto deadline = Clock::now() + limit; Clock::now() < deadline;) {
		answer = ask();
		if (answer.code == code)
			break;
		std::this_thread::sleep_for(std::chrono::milliseconds(20));
	}
	return answer;
}
double ms(Clock::duration duration) { return std::chrono::duration<double, std::milli>(duration).count(); }
} // namespace

int main(int argc, char **argv) {
	if (argc != 4)
		return fail("usage: test_relay_follower_trailing VOTER-0 VOTER-1 VOTER-2");
	hold_syncs();
	std::array<std::filesystem::path, 3> directories;
	std::array<std::unique_ptr<Service>, 3> services;
	for (unsigned i = 0; i < 3; ++i) {
		auto options = load_service_options(argv[i + 1]);
		directories[i] = options.directory;
		services[i] = std::make_unique<Service>(std::move(options));
	}
	unsigned sequence = 0;
	long long generation = 0; // the writer's, which its open answers (D262)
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
		auto &follower = *services[(*chief + 1) % 3];
		auto write = [&] {
			++sequence;
			return call(leader, "/transactions", writer_token,
						"{" + context + ",\"generation\":" + std::to_string(generation) + ",\"sequence\":" + std::to_string(sequence) +
							",\"namespace\":\"a\",\"operations\":[{\"key\":\"a:k" + std::to_string(sequence % 5) +
							"\",\"value\":{\"default\":" + std::to_string(sequence) + "}}]}");
		};
		auto open = [&](const std::string &token, const char *nonce) {
			return until_answers(200, std::chrono::seconds(10), [&] {
				return call(leader, "/open", token,
							"{" + context + ",\"expected_generation\":0,\"nonce\":\"" + nonce + "\"}");
			});
		};
		// The first producer's open takes generation 1, so the writer's is the one its own open answers.
		if (const auto first = open(first_token, "6f000000000000000000000000000000"); first.code != 200)
			return fail("first open: " + std::to_string(first.code) + " " + first.body);
		const auto opened = open(writer_token, "6e000000000000000000000000000000");
		if (opened.code != 200)
			return fail("open: " + std::to_string(opened.code) + " " + opened.body);
		generation = number(opened.body, "generation").value_or(0);
		if (generation < 2)
			return fail("open answered generation " + std::to_string(generation) + ": " + opened.body);
		// Positions are enabled and seal 0 cut once the leader's layouts answer.
		if (const auto answer = until_answers(200, std::chrono::seconds(30), [&] { return call(leader, "/history/layouts", mirror_token, layouts); });
			answer.code != 200)
			return fail("the leader's layouts never answered: " + std::to_string(answer.code) + " " + answer.body);
		for (unsigned i = 0; i < 6; ++i)
			if (const auto written = write(); written.code != 200)
				return fail("transaction " + std::to_string(sequence) + ": " + std::to_string(written.code) + " " + written.body);
		struct Ask {
			std::string name, path, body, refusal;
		};
		const std::array asks{Ask{"open", "/distribution/session/open", open_session, "\"source_not_leader\""},
							  Ask{"layouts", "/history/layouts", layouts, "\"not_ready\""}};
		// Leased: the follower answers both before the hold, and again after it.
		auto answers = [&](const char *when) -> std::optional<int> {
			for (const auto &ask : asks)
				if (const auto answer = until_answers(200, std::chrono::seconds(10), [&] { return call(follower, ask.path, mirror_token, ask.body); });
					answer.code != 200)
					return fail("the follower's " + ask.name + " " + when + ": " + std::to_string(answer.code) + " " + answer.body);
			return std::nullopt;
		};
		if (const auto failed = answers("before the hold"))
			return *failed;
		hold(directories[(*chief + 1) % 3]);
		if (const auto written = write(); written.code != 200)
			return fail("the held write: " + std::to_string(written.code) + " " + written.body);
		const auto held_at = Clock::now();
		while (held_syncs.load() == 0 && Clock::now() - held_at < std::chrono::seconds(2))
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
		if (held_syncs.load() == 0)
			return fail("no sync of the follower's state was held after the write");
		// The lease at the follower's applied state ends l_F after the last grant below the write.
		while (counter(follower, "lease_ms") != 0)
			if (Clock::now() - held_at > std::chrono::seconds(3))
				return fail("the follower's lease at its applied state never ended under the hold");
			else
				std::this_thread::sleep_for(std::chrono::milliseconds(20));
		for (const auto &ask : asks) {
			const auto waits = counter(follower, "lease_waits");
			const auto sent = Clock::now();
			const auto answer = call(follower, ask.path, mirror_token, ask.body);
			const auto took = Clock::now() - sent;
			std::this_thread::sleep_for(std::chrono::milliseconds(300)); // the next health report
			const auto waited = counter(follower, "lease_waits") - waits;
			std::cout << "follower trailing: " << ask.name << " answered " << answer.code << " " << answer.body << " after "
					  << ms(took) << " ms, " << waited << " waits, " << held_syncs.load() << " syncs held\n";
			if (answer.code != 503 || answer.body.find(ask.refusal) == std::string::npos)
				return fail(ask.name + " answered " + std::to_string(answer.code) + " " + answer.body + " after " +
							std::to_string(ms(took)) + " ms, not 503 " + ask.refusal);
			if (waited < 1)
				return fail(ask.name + " refused without a wait: the follower's lease had ended");
			if (took > lease_bound)
				return fail(ask.name + " refused " + std::to_string(ms(took)) + " ms after its send, past " +
							std::to_string(ms(lease_bound)) + " ms");
		}
		release();
		return answers("after the release").value_or(0);
	};
	int status = 0;
	try {
		status = run();
	} catch (const std::exception &error) {
		status = fail(std::string("exception: ") + error.what());
	}
	release();
	for (auto &service : services)
		service->begin_shutdown();
	for (auto &service : services)
		service->drain();
	services = {};
	if (!status)
		std::cout << "follower trailing: a follower behind its grants refuses at the lease end its wait began with\n";
	return status;
}

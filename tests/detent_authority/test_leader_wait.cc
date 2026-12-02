// The leader wait of a lone-quorum daemon has three exits and no timing in its verdict: its own
// leader, a stop (quietly) and a failure (with its cause). Each is driven by a flag the test
// flips from a timer, so the wait is open until the test closes it.
#include "leader_wait.hh"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <optional>
#include <string>

namespace {

void check(bool ok, const char* what) {
	if (ok) return;
	std::fprintf(stderr, "leader wait: %s\n", what);
	std::exit(1);
}

struct Outcome {
	std::exception_ptr error;
	bool open_until_flipped = false; // the wait was still running when the test flipped its flag
	int failure_polls = 0;
};

// Runs the wait; `flip` runs from a timer 30 ms in and ends the wait through whichever exit it opens.
template <class Flip>
Outcome run(bool lone_quorum, std::atomic<bool>& leader, std::optional<std::string>& failed,
	task::cancel_source& stop, Flip flip) {
	Outcome outcome;
	asio::io_context io;
	task::asio_scheduler scheduler(io.get_executor());
	bool done = false;
	asio::steady_timer timer(io, std::chrono::milliseconds{30});
	timer.async_wait([&](const std::error_code&) {
		outcome.open_until_flipped = !done;
		flip();
	});
	task::spawn(task::scheduler_ref::of(scheduler),
		detent::authority::wait_for_leader(
			lone_quorum, [&] { return leader.load(); },
			[&] {
				++outcome.failure_polls;
				return failed;
			},
			stop.token()),
		[&](std::exception_ptr error) {
			outcome.error = error;
			done = true;
			io.stop();
		});
	io.run();
	timer.cancel();
	scheduler.close();
	scheduler.destroy_roots();
	return outcome;
}

std::string message(std::exception_ptr error) {
	try {
		std::rethrow_exception(error);
	} catch (const std::exception& e) {
		return e.what();
	}
	return {};
}

} // namespace

int main() {
	{ // The leader appears: the wait ends without an error, after it was open.
		std::atomic<bool> leader{false};
		std::optional<std::string> failed;
		task::cancel_source stop;
		auto out = run(true, leader, failed, stop, [&] { leader = true; });
		check(out.open_until_flipped, "ended before its leader was known");
		check(!out.error, "a leader ended the wait with an error");
		check(out.failure_polls > 0, "the wait never looked for a failure while it was open");
	}
	{ // A stop: the wait ends without an error and without a leader.
		std::atomic<bool> leader{false};
		std::optional<std::string> failed;
		task::cancel_source stop;
		auto out = run(true, leader, failed, stop, [&] { stop.request(task::cancel_reason::shutdown); });
		check(out.open_until_flipped, "ended before the stop");
		check(!out.error, "a stop ended the wait with an error");
		check(!leader.load(), "a stop produced a leader");
	}
	{ // A failure: the wait throws with the cause.
		std::atomic<bool> leader{false};
		std::optional<std::string> failed;
		task::cancel_source stop;
		auto out = run(true, leader, failed, stop, [&] { failed = "disk gone"; });
		check(out.open_until_flipped, "ended before the failure");
		check(static_cast<bool>(out.error), "a failure did not end the wait with an error");
		check(message(out.error) == "authority stopped before a leader was elected: disk gone",
			"the failure's cause did not reach the error");
	}
	{ // Other voters: no wait at all, and no look at the leader.
		std::atomic<bool> leader{false};
		std::optional<std::string> failed;
		task::cancel_source stop;
		auto out = run(false, leader, failed, stop, [] {});
		check(!out.open_until_flipped, "a node with other voters waited for a leader");
		check(!out.error, "a node with other voters failed its wait");
		check(out.failure_polls == 0, "a node with other voters looked for a failure");
	}
	std::printf("leader wait: leader, stop and failure exits, and no wait with other voters, passed\n");
	return 0;
}

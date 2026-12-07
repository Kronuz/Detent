#pragma once

// The leader wait of a daemon that alone is a quorum: it ends when its own leader is known, when
// a stop is requested (no error), or when the node reports a failure, which throws with its cause.
#include <task_asio.hh>

#include <chrono>
#include <optional>
#include <stdexcept>
#include <string>

namespace detent::authority {

template <class HasLeader, class Failure>
task::task<void> wait_for_leader(bool lone_quorum, HasLeader has_leader, Failure failure, task::cancel_token stop) {
	while (lone_quorum && !has_leader() && !stop.requested()) {
		if (std::optional<std::string> reason = failure()) {
			throw std::runtime_error("authority stopped before a leader was elected: " + *reason);
		}
		co_await task::sleep_for(std::chrono::milliseconds{5}, stop);
	}
}

} // namespace detent::authority

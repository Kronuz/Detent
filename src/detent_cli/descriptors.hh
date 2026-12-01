// The descriptor budget of a listening daemon: one descriptor per connection plus what the daemon holds itself
// (docs/mechanisms/server-composition.md, Descriptor budget).
#pragma once

#include <reactor.h>

#include <cstddef>
#include <stdexcept>
#include <string>

namespace detent_cli {

// A condition of the environment the operator must change (exit EX_CONFIG), not a bad option value.
struct config_error : std::runtime_error {
	using std::runtime_error::runtime_error;
};

// What a daemon holds open besides its connections, each term the measured count plus a margin: a fixed part
// (22: standard streams, log, pid, the owner and control loops, the listener, the store and journal), each
// reactor's loop (3: kqueue and its wake pipe, or epoll, eventfd and timerfd) and each peer voter (2 links).
inline constexpr std::size_t kReserveFixed = 32;
inline constexpr std::size_t kReservePerReactor = 4;
inline constexpr std::size_t kReservePerPeer = 4;

inline std::size_t descriptor_reserve(std::size_t reactors, std::size_t peers) {
	return kReserveFixed + kReservePerReactor * reactors + kReservePerPeer * peers;
}

struct FittedClients {
	std::size_t max_clients;
	std::string warning; // empty when max_clients fits as asked
};

// Raises the soft open-files limit to max_clients plus the reserve. An explicit max_clients the limit cannot
// hold throws config_error, and so does a default when not one connection fits; a default otherwise shrinks
// to fit and says so in `warning`.
inline FittedClients fit_clients(std::size_t max_clients, bool explicit_value, std::size_t reserve) {
	const auto wanted = max_clients + reserve;
	const auto limit = reactor::raise_open_files(wanted);
	if (limit >= wanted)
		return {max_clients, {}};
	const auto fits = limit > reserve ? limit - reserve : 0;
	const auto shortfall = "max_clients " + std::to_string(max_clients) + " plus " + std::to_string(reserve) +
						   " reserved descriptors needs an open files limit of " + std::to_string(wanted) +
						   ", but it is " + std::to_string(limit);
	if (explicit_value || fits == 0)
		throw config_error(shortfall);
	return {fits, shortfall + "; max_clients lowered to " + std::to_string(fits)};
}

} // namespace detent_cli

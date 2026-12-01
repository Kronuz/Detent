// The descriptor budget of a listening daemon: one descriptor per connection plus its reserve.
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

// What is open besides connections: logs, the pid lock, the readiness pipe, TLS files, the store.
inline constexpr std::size_t kDescriptorReserve = 64;

struct FittedClients {
	std::size_t max_clients;
	std::string warning; // empty when max_clients fits as asked
};

// Raises the soft open-files limit to max_clients plus the reserve. An explicit max_clients the limit cannot
// hold throws config_error; a default shrinks to fit and says so in `warning`.
inline FittedClients fit_clients(std::size_t max_clients, bool explicit_value) {
	const auto wanted = max_clients + kDescriptorReserve;
	const auto limit = reactor::raise_open_files(wanted);
	if (limit >= wanted)
		return {max_clients, {}};
	const auto fits = limit > kDescriptorReserve ? limit - kDescriptorReserve : 0;
	const auto shortfall = "max_clients " + std::to_string(max_clients) + " plus " +
						   std::to_string(kDescriptorReserve) + " reserved descriptors needs an open files limit of " +
						   std::to_string(wanted) + ", but it is " + std::to_string(limit);
	if (explicit_value || fits == 0)
		throw config_error(shortfall);
	return {fits, shortfall + "; max_clients lowered to " + std::to_string(fits)};
}

} // namespace detent_cli

#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <tuple>

namespace detent_cli {

// What a program reads from its host besides its arguments, environment and files
// (docs/mechanisms/operator-input-freeze.md, D4). main() builds Host::live; A4's dumper builds its own.
struct Host {
	std::filesystem::path root{"/"}; // prefixes every system location
	std::uint32_t uid = 0; // the effective UID: the runtime leaf `detent-UID`, the publisher default
	// A user name's UID; throws `cannot resolve publisher user: NAME`.
	std::function<std::uint32_t(const std::string&)> account;
	// Root `/`, ::geteuid() and the user database. Defined in detent_cli_host, which the dumper does not link.
	static Host live();
};
inline auto fields(const Host& host) { // bound whole, as config.hh's fields(Location)
	const auto& [root, uid, account] = host;
	return std::tie(root, uid, account);
}

} // namespace detent_cli

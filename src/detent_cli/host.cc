#include "host.hh"

#include <algorithm>
#include <cerrno>
#include <pwd.h>
#include <stdexcept>
#include <unistd.h>
#include <vector>

namespace detent_cli {

namespace {
std::uint32_t resolve_account(const std::string& user) {
	const auto suggested = ::sysconf(_SC_GETPW_R_SIZE_MAX);
	constexpr std::size_t maximum = 1024 * 1024;
	std::vector<char> buffer(std::clamp<std::size_t>(suggested > 0 ? suggested : 1024, 1024, maximum));
	for (;;) {
		struct passwd entry{}, *result = nullptr;
		const int error = ::getpwnam_r(user.c_str(), &entry, buffer.data(), buffer.size(), &result);
		if (!error && result) return result->pw_uid;
		if (error != ERANGE || buffer.size() == maximum)
			throw std::runtime_error("cannot resolve publisher user: " + user);
		buffer.resize(std::min(maximum, buffer.size() * 2));
	}
}
} // namespace

Host Host::live(std::filesystem::path argv0) {
	return {"/", static_cast<std::uint32_t>(::geteuid()), resolve_account, std::move(argv0)};
}

} // namespace detent_cli

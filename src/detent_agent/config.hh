#pragma once

#include "../detent_cli/config.hh"
#include <cstdint>
#include <chrono>
#include <optional>

namespace detent_agent {
inline constexpr auto managed_startup_timeout = std::chrono::seconds(180);
// The process settings of the daemon (server composition, Options).
struct ManagedSettings {
	bool detach = false;
	std::chrono::milliseconds shutdown_timeout{35'000};
};

using detent_cli::Config;
using detent_cli::user_config_dir;
using detent_cli::default_runtime_dir;
Config load_config(const detent_cli::Host& host, const std::vector<std::string>& args, bool system_fallback = true);
// --publisher-user or publisher_user (a UID or a name host.account resolves), else host.uid (a system
// read: the service account).
std::uint32_t publisher_uid(const detent_cli::Host& host, std::optional<std::string> user, bool system);

} // namespace detent_agent

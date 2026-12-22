// detent-relay: the relay daemon (host.cc runs it).
// DETENT_PROCESS_SETTINGS_ONLY keeps only detent::relay::process, for A4's configuration dumper
// (tests/release/compat/config_dump.cc).
#include "../detent_cli/config.hh"
#include "../detent_cli/logging.hh"
#include "detent_relay/configuration.hh"
#include "host.hh"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

// The process settings, their flags and defaults (HostSettings's; max_clients's is the role's, the
// same key): the binary's and the dumper's.
namespace detent::relay::process {
// A bad option value exits EX_USAGE.
struct usage_error : std::invalid_argument { using std::invalid_argument::invalid_argument; };

constexpr std::chrono::milliseconds kMaxDuration{std::chrono::hours(24 * 365)};

inline std::uint64_t unsigned_value(const std::string &field, const std::string &value, std::uint64_t minimum,
									std::uint64_t maximum) {
	std::uint64_t number = 0;
	auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), number);
	if (value.empty() || error != std::errc{} || end != value.data() + value.size() || number < minimum ||
		number > maximum)
		throw usage_error(field + " must be an integer between " + std::to_string(minimum) + " and " +
						  std::to_string(maximum));
	return number;
}
inline std::chrono::milliseconds duration_ms(const std::string &field, const std::string &value, std::uint64_t minimum) {
	return std::chrono::milliseconds(unsigned_value(field, value, minimum, std::uint64_t(kMaxDuration.count())));
}

struct Settings {
	HostSettings host; // configuration is the file found, empty for none; detach is --daemonize
	detent_logging::Settings logging;
	bool system = false, status = false, max_clients_explicit = false;
	std::filesystem::path runtime_dir;
};

// The inputs parse reads besides detent_logging's: the mode flags, the flags with a value and the
// file's process fields. A4's dumper lists them.
inline constexpr std::string_view kModeFlags[]{"--system", "--daemonize", "--status"};
inline constexpr std::string_view kValueFlags[]{"--config", "--runtime-dir", "--max-clients", "--max-in-flight",
												"--idle-timeout-ms", "--shutdown-timeout-ms"};
inline const detent_cli::ConfigSchema &schema() {
	using enum detent_cli::FieldKind;
	static const detent_cli::ConfigSchema fields{
		{"log_level", {"--log-level", String}},
		{"verbosity", {"--verbosity", NonnegativeInt}},
		{"color", {"--color", String}},
		{"runtime_dir", {"--runtime-dir", Path}},
		{"max_clients", {"--max-clients", PositiveInt}},
		{"max_in_flight", {"--max-in-flight", NonnegativeInt}},
		{"idle_timeout_ms", {"--idle-timeout-ms", NonnegativeInt}},
		{"shutdown_timeout_ms", {"--shutdown-timeout-ms", PositiveInt}},
	};
	return fields;
}

// Flags override the file's process fields.
inline Settings parse(const detent_cli::Host &machine, std::vector<std::string> args) {
	// One file holds process and role settings; load_config reads the process ones, load_host_options the role's.
	auto file = detent_cli::load_config(machine, args, "detent-relay.json", schema(), true);
	Settings settings;
	auto values = std::move(file.values);
	settings.logging = detent_logging::parse(args, values);
	bool *const modes[]{&settings.system, &settings.host.detach, &settings.status};
	static_assert(sizeof modes / sizeof *modes == std::size(kModeFlags));
	for (std::size_t index = 0; index < args.size(); ++index) {
		const auto &arg = args[index];
		if (const auto mode = std::find(std::begin(kModeFlags), std::end(kModeFlags), arg); mode != std::end(kModeFlags))
			*modes[mode - std::begin(kModeFlags)] = true;
		else if (std::find(std::begin(kValueFlags), std::end(kValueFlags), arg) != std::end(kValueFlags)) {
			if (++index == args.size() || args[index].starts_with("--"))
				throw usage_error(arg + " requires a value");
			if (arg != "--config")
				values[arg] = args[index];
		} else
			throw usage_error("unknown relay option: " + arg);
	}
	auto value = [&](const char *flag) -> std::optional<std::string> {
		if (const auto found = values.find(flag); found != values.end())
			return found->second;
		return std::nullopt;
	};
	auto &host = settings.host;
	if (const auto v = value("--max-clients")) {
		host.max_clients = unsigned_value("max_clients", *v, 1, 65536);
		settings.max_clients_explicit = true;
	} else
		host.max_clients = HostOptions{}.connections; // the role's default
	if (const auto v = value("--max-in-flight"))
		host.max_in_flight = unsigned_value("max_in_flight", *v, 0, 1u << 24);
	if (const auto v = value("--idle-timeout-ms"))
		host.idle_timeout = duration_ms("idle_timeout_ms", *v, 0);
	if (const auto v = value("--shutdown-timeout-ms"))
		host.shutdown_timeout = duration_ms("shutdown_timeout_ms", *v, 1);
	if (settings.system && host.detach)
		throw usage_error("system services must run in the foreground");
	if (settings.status && host.detach)
		throw usage_error("--status and --daemonize are mutually exclusive");
	if (file.path.empty())
		throw usage_error("no relay configuration: pass --config FILE or create detent-relay.json");
	host.configuration = file.path;
	settings.runtime_dir = value("--runtime-dir") ? std::filesystem::path(*value("--runtime-dir"))
												   : detent_cli::default_runtime_dir(machine, settings.system);
	return settings;
}
} // namespace detent::relay::process

#ifndef DETENT_PROCESS_SETTINGS_ONLY
#include "../detent_cli/config.hh"
#include "../detent_cli/descriptors.hh"
#include "../detent_cli/logging.hh"
#include "detent/reader.h"
#include "detent/version.h"
#include "detent_relay/configuration.hh"
#include "detent_transport/https_client.hh"
#include "host.hh"
#include <charconv>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <sysexits.h>

namespace {
using detent::relay::process::usage_error;

const char *kBinary = "detent-relay";
const char *kUsage =
	"Usage: detent-relay [--config FILE] [--system] [--daemonize] [--status] [--runtime-dir DIR]\n"
	"                    [--log-level LEVEL] [--color MODE] [--max-clients N] [--max-in-flight N]\n"
	"                    [--idle-timeout-ms MS] [--shutdown-timeout-ms MS]\n"
	"       detent-relay --help | -h | --version\n"
	"Runs in the foreground by default. --config selects the relay's configuration, else\n"
	"detent-relay.json in the standard Detent config directory: process and role settings, and\n"
	"`secrets`, the path of the one private file (no group or other access) that holds the\n"
	"upstream token and the downstream credentials.\n"
	"--max-clients bounds open connections (default 1024); --max-in-flight bounds admitted requests\n"
	"per reactor (default: the same); --idle-timeout-ms closes an idle connection (default 75000,\n"
	"0 = never). SIGINT or SIGTERM stops: new requests are refused, requests in flight finish and a\n"
	"response being written gets the 5 s grace (at most the bound), within --shutdown-timeout-ms\n"
	"(default 35000). A second signal hurries the stop: a drain not finished is abandoned one grace\n"
	"(5 s) later, not at the bound. A third flushes and dies.\n"
	"Flags override the configuration.\n";

int run(const detent_cli::Host &host, const std::vector<std::string> &args) {
	auto process = detent::relay::process::parse(host, args);
	auto &settings = process.host;
	const bool detach = settings.detach;
	const auto &directory = process.runtime_dir;
	const auto pid = directory / "relay.pid";
	if (process.status) {
		// The probe reads only the main file's endpoint and CA, never the secrets file or the key.
		const auto options = detent::relay::load_status_target(settings.configuration);
		auto endpoint = options.endpoint;
		if (endpoint.address().is_unspecified())
			endpoint.address(endpoint.address().is_v4() ? asio::ip::address(asio::ip::address_v4::loopback())
														: asio::ip::address(asio::ip::address_v6::loopback()));
		const auto body = detent::transport::https_health({"", "", options.certificate_authority}, endpoint,
														  options.hostname, std::chrono::seconds(2), 256 * 1024);
		if (const auto running = detent_cli::locked_pid(pid))
			std::printf("running (pid %d)\n", *running);
		std::printf("%s\n", body.c_str());
		return 0;
	}
	// The relay has no peers; its upstream link is in the reserve's fixed part.
	const auto fitted = detent_cli::fit_clients(*settings.max_clients, process.max_clients_explicit,
												detent_cli::descriptor_reserve(settings.reactors, 0));
	// The terminal hears the warning before the fork; the log, once it is open.
	if (detach && !fitted.warning.empty())
		std::fprintf(stderr, "detent-relay: warning: %s\n", fitted.warning.c_str());
	settings.max_clients = fitted.max_clients;
	return detent_cli::run_daemon(detach, directory / "relay.log", [&](const detent_cli::Ready &ready) {
		detent_cli::ProcessLock lock(pid, process.system);
		if (!lock.acquired()) {
			std::puts("detent-relay: already running");
			return 0;
		}
		task::stop_signals signals; // the first thread after the fork; SIGINT and SIGTERM stop
		std::signal(SIGPIPE, SIG_IGN);
		detent_logging::Session session(process.logging);
		if (!fitted.warning.empty())
			L_WARNING("detent-relay: {}", fitted.warning);
		return detent::relay::run_host(settings, ready, signals);
	});
}
} // namespace

// <binary> <MAJOR.MINOR.PATCH> (<commit>): the commit is detent_version()'s, after its "+".
static void print_version() { std::printf("%s " DETENT_VERSION_STRING " (%s)\n", kBinary, std::strchr(detent_version(), '+') + 1); }

int main(int argc, char **argv) {
	std::vector<std::string> args(argv + 1, argv + argc);
	for (const auto &arg : args) {
		if (arg == "--help" || arg == "-h") {
			std::fputs(kUsage, stdout);
			return 0;
		}
		if (arg == "--version") {
			print_version();
			return 0;
		}
	}
	try {
		return run(detent_cli::Host::live(argv[0]), args);
	} catch (const usage_error &error) {
		std::fprintf(stderr, "detent-relay: %s\n", error.what());
		return EX_USAGE;
	} catch (const detent_cli::config_error &error) {
		std::fprintf(stderr, "detent-relay: %s\n", error.what());
		return EX_CONFIG;
	} catch (const std::exception &error) {
		std::fprintf(stderr, "detent-relay: %s\n", error.what());
		return 1;
	}
}
#endif // DETENT_PROCESS_SETTINGS_ONLY

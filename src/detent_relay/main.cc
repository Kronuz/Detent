// detent-relay: the relay daemon (host.cc runs it).
// DETENT_PROCESS_SETTINGS_ONLY keeps only detent::relay::process, for A4's configuration dumper
// (tests/release/compat/config_dump.cc).
#include "../detent_cli/args.hh"
#include "../detent_cli/config.hh"
#include "../detent_cli/logging.hh"
#include "detent_relay/configuration.hh"
#include "host.hh"

#include <charconv>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <sysexits.h>
#include <system_error>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace detent::relay {
// host.hh's HostSettings, bound here in the relay's own flavor (A5, as detent_cli's fields(Location)).
inline auto fields(const HostSettings &host) {
	const auto &[configuration, detach, reactors, max_clients, max_in_flight, idle_timeout, shutdown_timeout] = host;
	return std::tie(configuration, detach, reactors, max_clients, max_in_flight, idle_timeout, shutdown_timeout);
}
} // namespace detent::relay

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
	std::filesystem::path config_path; // where the lookup looked for the file
};
// Each result struct's members, bound whole beside it (A5, as detent_cli's fields(Location)).
inline auto fields(const Settings &settings) {
	const auto &[host, logging, system, status, max_clients_explicit, runtime_dir, config_path] = settings;
	return std::tie(host, logging, system, status, max_clients_explicit, runtime_dir, config_path);
}


// detent-relay's inputs besides the logging group's: the words its Args reads (`all`, which the dumper
// lists) and --help, -h and --version (`commands`), which configure reads before them. A refusal of
// the words exits EX_USAGE.
struct Inputs {
	using E = detent_cli::Entry<Inputs>;
	using hands_to = detent_cli::Tables<detent_cli::ConfigInputs, detent_cli::LoggingInputs>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "unknown relay option: ";
	static constexpr char kProgram[] = "detent-relay";
	static constexpr int kRefusedStatus = EX_USAGE;
	static constexpr E help{"--help", detent_cli::Kind::mode}, short_help{"-h", detent_cli::Kind::mode},
		version{"--version", detent_cli::Kind::mode};
	static constexpr const E *commands[]{&help, &short_help, &version};
	static constexpr E system{detent_cli::ConfigInputs::system.flag(), detent_cli::Kind::mode},
		daemonize{"--daemonize", detent_cli::Kind::mode}, status{"--status", detent_cli::Kind::mode};
	static constexpr E config{detent_cli::ConfigInputs::config.flag(), detent_cli::Kind::value},
		runtime_dir{"--runtime-dir", detent_cli::Kind::value}, max_clients{"--max-clients", detent_cli::Kind::value},
		max_in_flight{"--max-in-flight", detent_cli::Kind::value},
		idle_timeout_ms{"--idle-timeout-ms", detent_cli::Kind::value},
		shutdown_timeout_ms{"--shutdown-timeout-ms", detent_cli::Kind::value};
	static constexpr const E *all[]{&system, &daemonize, &status, &config, &runtime_dir, &max_clients,
		&max_in_flight, &idle_timeout_ms, &shutdown_timeout_ms};
};
inline std::string flag(detent_cli::Flag<Inputs> entry) { return std::string(entry.flag()); }

// The file's process fields, each by its flag's entry.
inline const detent_cli::ConfigSchema &schema() {
	using enum detent_cli::FieldKind;
	static const detent_cli::ConfigSchema fields{
		{"log_level", {"--log-level", String}},
		{"verbosity", {"--verbosity", NonnegativeInt}},
		{"color", {"--color", String}},
		{"runtime_dir", {flag(Inputs::runtime_dir), Path}},
		{"max_clients", {flag(Inputs::max_clients), PositiveInt}},
		{"max_in_flight", {flag(Inputs::max_in_flight), NonnegativeInt}},
		{"idle_timeout_ms", {flag(Inputs::idle_timeout_ms), NonnegativeInt}},
		{"shutdown_timeout_ms", {flag(Inputs::shutdown_timeout_ms), PositiveInt}},
	};
	return fields;
}

// What run acts on: the answer asked before anything is read, or the settings.
using Configuration = std::variant<detent_cli::Answer, Settings>;

// The one reader of the relay's Args. The first of --help, -h or --version answers before anything is
// read; then flags override the file's process fields.
inline Configuration configure(const detent_cli::Host &machine, detent_cli::Args<Inputs> args) {
	if (const auto asked = args.first_of({Inputs::help, Inputs::short_help, Inputs::version}))
		return *asked == Inputs::version ? detent_cli::Answer::version : detent_cli::Answer::help;
	// One file holds process and role settings; load_config reads the process ones, load_host_options the role's.
	auto file = detent_cli::load_config(machine, detent_cli::location(args.as<detent_cli::ConfigInputs>()), "detent-relay.json", schema(), true);
	Settings settings;
	auto values = std::move(file.values);
	settings.logging = detent_logging::parse(args.take_logging(), values);
	args.check([&](detent_cli::Flag<Inputs> entry, const std::string *word) {
		if (entry == Inputs::system)
			settings.system = true;
		else if (entry == Inputs::daemonize)
			settings.host.detach = true;
		else if (entry == Inputs::status)
			settings.status = true;
		else if (entry != Inputs::config)
			values[flag(entry)] = *word;
	});
	auto value = [&](detent_cli::Flag<Inputs> entry) -> std::optional<std::string> {
		if (const auto found = values.find(flag(entry)); found != values.end())
			return found->second;
		return std::nullopt;
	};
	auto &host = settings.host;
	if (const auto v = value(Inputs::max_clients)) {
		host.max_clients = unsigned_value("max_clients", *v, 1, 65536);
		settings.max_clients_explicit = true;
	} else
		host.max_clients = HostOptions{}.connections; // the role's default
	if (const auto v = value(Inputs::max_in_flight))
		host.max_in_flight = unsigned_value("max_in_flight", *v, 0, 1u << 24);
	if (const auto v = value(Inputs::idle_timeout_ms))
		host.idle_timeout = duration_ms("idle_timeout_ms", *v, 0);
	if (const auto v = value(Inputs::shutdown_timeout_ms))
		host.shutdown_timeout = duration_ms("shutdown_timeout_ms", *v, 1);
	if (settings.system && host.detach)
		throw usage_error("system services must run in the foreground");
	if (settings.status && host.detach)
		throw usage_error("--status and --daemonize are mutually exclusive");
	if (file.path.empty())
		throw usage_error("no relay configuration: pass --config FILE or create detent-relay.json");
	host.configuration = file.path;
	settings.config_path = file.searched;
	const auto runtime = value(Inputs::runtime_dir);
	settings.runtime_dir = runtime ? std::filesystem::path(*runtime) : detent_cli::default_runtime_dir(machine, settings.system);
	return settings;
}

// The image's run and refuse (below the settings), which its program (detent_cli/main.hh) passes start
// with configure.
int run(const Configuration &configuration);
int refuse(const std::exception &error);
} // namespace detent::relay::process

#ifndef DETENT_PROCESS_SETTINGS_ONLY
#include "../detent_cli/config.hh"
#include "../detent_cli/descriptors.hh"
#include "../detent_cli/main.hh"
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
using detent::relay::process::Inputs;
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

int serve(const detent::relay::process::Settings &process) {
	auto settings = process.host;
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

// `<binary> <MAJOR.MINOR.PATCH> (<commit>)`: the commit is detent_version()'s, after its "+".
static std::string version_line() {
	return std::string(kBinary) + " " DETENT_VERSION_STRING " (" + (std::strchr(detent_version(), '+') + 1) + ")\n";
}

int detent::relay::process::run(const Configuration &configuration) {
	if (const auto *asked = std::get_if<detent_cli::Answer>(&configuration))
		return detent_cli::answer(*asked, kUsage, version_line());
	return serve(*std::get_if<detent::relay::process::Settings>(&configuration));
}

int detent::relay::process::refuse(const std::exception &error) {
	std::fprintf(stderr, "%s: %s\n", Inputs::kProgram, error.what());
	if (dynamic_cast<const usage_error *>(&error))
		return EX_USAGE;
	if (dynamic_cast<const detent_cli::config_error *>(&error))
		return EX_CONFIG;
	return 1;
}

int detent_cli::program(detent_cli::Argv argv) {
	return detent_cli::start<detent::relay::process::Inputs>(std::move(argv), detent::relay::process::configure,
		detent::relay::process::run, detent::relay::process::refuse);
}
#endif // DETENT_PROCESS_SETTINGS_ONLY

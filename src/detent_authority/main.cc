// detent-authority: the durable authority daemon. Wires detent::authority::Service into
// http::HttpAsioService and runs it through task::lifecycle (docs/mechanisms/server-composition.md).
//
// Usage:
//   detent-authority [--config PATH] [--daemonize] [--port N] [--reactors N]
//                    [--runtime-dir PATH] [--system]
//   detent-authority --status [--config PATH] [--port N]
// DETENT_PROCESS_SETTINGS_ONLY keeps only detent::authority::process, for A4's configuration dumper
// (tests/release/compat/config_dump.cc).
#include "../detent_cli/args.hh"
#include "../detent_cli/config.hh"
#include "../detent_cli/logging.hh"

#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <cerrno>
#include <sys/stat.h>
#include <sysexits.h>
#include <utility>
#include <variant>
#include <vector>

// The process settings, their flags, environment variables and defaults: the binary's and the dumper's.
namespace detent::authority::process {
// A bad option value exits EX_USAGE.
struct usage_error : std::runtime_error { using std::runtime_error::runtime_error; };
// Release 1's refusal of a start with no main file where it cannot found (D1).
inline constexpr char kNoConfiguration[] = "no configuration file: pass --config FILE or create detent-authority.json";

// The shared option defaults (server-composition note, Options).
constexpr std::size_t kDefaultReactors = 4, kDefaultMaxClients = 1024, kDefaultMaxInFlight = 1024;
constexpr std::chrono::milliseconds kDefaultIdleTimeout{75'000}, kDefaultShutdownTimeout{35'000};
constexpr std::chrono::milliseconds kMaxDuration{std::chrono::hours(24 * 365)};

inline std::uint64_t unsigned_value(const std::string& field, const std::string& value, std::uint64_t minimum, std::uint64_t maximum) {
	std::uint64_t number = 0;
	auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), number);
	if (value.empty() || error != std::errc{} || end != value.data() + value.size() || number < minimum || number > maximum) {
		throw usage_error(field + " must be an integer between " + std::to_string(minimum) + " and " + std::to_string(maximum));
	}
	return number;
}

inline std::chrono::milliseconds duration_ms(const std::string& field, const std::string& value, std::uint64_t minimum) {
	return std::chrono::milliseconds(unsigned_value(field, value, minimum, std::uint64_t(kMaxDuration.count())));
}

// The checked words and variables: what configure reads from the Args, and settings() reads again
// after founding.
struct Request {
	detent_cli::Location location; // --config and --system
	bool detach = false, status = false;
	detent_cli::LoggingWords logging;
	detent_cli::Config values;	  // each value flag's last word, by flag
	detent_cli::Config variables; // each set variable's value, by its flag's
};
// Each result struct's members, bound whole beside it (A5, as detent_cli's fields(Location)).
inline auto fields(const Request& request) {
	const auto& [location, detach, status, logging, values, variables] = request;
	return std::tie(location, detach, status, logging, values, variables);
}

// The words over DETENT_AUTHORITY_* variables over the main file's process fields.
struct Settings {
	std::filesystem::path configuration; // empty: none found
	std::filesystem::path config_path;	 // where the lookup looked for it
	detent_logging::Settings logging;
	unsigned short port = detent_cli::kDefaultPort;
	std::size_t reactors = kDefaultReactors, max_clients = kDefaultMaxClients, max_in_flight = kDefaultMaxInFlight;
	bool max_clients_explicit = false;
	std::chrono::milliseconds idle_timeout = kDefaultIdleTimeout, shutdown_timeout = kDefaultShutdownTimeout;
	std::filesystem::path runtime_dir;
	std::optional<std::string> upstream_ca;
};
inline auto fields(const Settings& settings) {
	const auto& [configuration, config_path, logging, port, reactors, max_clients, max_in_flight, max_clients_explicit,
		idle_timeout, shutdown_timeout, runtime_dir, upstream_ca] = settings;
	return std::tie(configuration, config_path, logging, port, reactors, max_clients, max_in_flight, max_clients_explicit,
		idle_timeout, shutdown_timeout, runtime_dir, upstream_ca);
}

// detent-authority's inputs besides the logging group's: the words its Args reads (`all`, which the
// dumper lists); --help, -h and --version (`commands`), which configure reads before them; its
// variables, each a flag's; the removed worker flag and variable. A refusal of the words exits EX_USAGE.
struct Inputs {
	using E = detent_cli::Entry<Inputs>;
	using hands_to = detent_cli::Tables<detent_cli::ConfigInputs, detent_cli::LoggingInputs>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "unknown argument: ";
	static constexpr char kProgram[] = "detent-authority";
	static constexpr int kRefusedStatus = EX_USAGE;
	static constexpr E help{"--help", detent_cli::Kind::mode}, short_help{"-h", detent_cli::Kind::mode},
		version{"--version", detent_cli::Kind::mode};
	static constexpr const E* commands[]{&help, &short_help, &version};
	static constexpr E workers{detent_cli::kRemovedWorkers.flag, detent_cli::Kind::refused};
	static constexpr E system{detent_cli::ConfigInputs::system.flag(), detent_cli::Kind::mode},
		daemonize{"--daemonize", detent_cli::Kind::mode}, status{"--status", detent_cli::Kind::mode};
	static constexpr E config{detent_cli::ConfigInputs::config.flag(), detent_cli::Kind::value},
		port{"--port", detent_cli::Kind::value}, reactors{"--reactors", detent_cli::Kind::value},
		runtime_dir{"--runtime-dir", detent_cli::Kind::value}, max_clients{"--max-clients", detent_cli::Kind::value},
		max_in_flight{"--max-in-flight", detent_cli::Kind::value},
		idle_timeout_ms{"--idle-timeout-ms", detent_cli::Kind::value},
		shutdown_timeout_ms{"--shutdown-timeout-ms", detent_cli::Kind::value},
		upstream_ca{"--upstream-ca", detent_cli::Kind::value};
	static constexpr const E* all[]{&system, &daemonize, &status, &config, &port, &reactors, &runtime_dir,
		&max_clients, &max_in_flight, &idle_timeout_ms, &shutdown_timeout_ms, &upstream_ca, &workers};
	static constexpr E runtime_dir_variable{"DETENT_AUTHORITY_RUNTIME_DIR", detent_cli::Kind::variable},
		port_variable{"DETENT_AUTHORITY_PORT", detent_cli::Kind::variable},
		reactors_variable{"DETENT_AUTHORITY_REACTORS", detent_cli::Kind::variable},
		workers_variable{detent_cli::kRemovedWorkers.variable, detent_cli::Kind::refused};
	static constexpr const E* variables[]{&runtime_dir_variable, &port_variable, &reactors_variable, &workers_variable};
};
inline std::string flag(detent_cli::Flag<Inputs> entry) { return std::string(entry.flag()); }
// The file's process fields, each by its flag's entry.
inline const detent_cli::ConfigSchema& schema() {
	using enum detent_cli::FieldKind;
	static const detent_cli::ConfigSchema fields{
		{"log_level", {"--log-level", String}},
		{"verbosity", {"--verbosity", NonnegativeInt}},
		{"color", {"--color", String}},
		{"runtime_dir", {flag(Inputs::runtime_dir), Path}},
		{"port", {flag(Inputs::port), NonnegativeInt}},
		{"reactors", {flag(Inputs::reactors), PositiveInt}},
		{"max_clients", {flag(Inputs::max_clients), PositiveInt}},
		{"max_in_flight", {flag(Inputs::max_in_flight), NonnegativeInt}},
		{"idle_timeout_ms", {flag(Inputs::idle_timeout_ms), NonnegativeInt}},
		{"shutdown_timeout_ms", {flag(Inputs::shutdown_timeout_ms), PositiveInt}},
		{"upstream_ca", {flag(Inputs::upstream_ca), Path}},
	};
	return fields;
}

// What run receives: the host, the words and the settings they give with the main file found now.
struct Configured {
	detent_cli::Host host;
	Request request;
	Settings settings;
};
inline auto fields(const Configured& configured) {
	const auto& [host, request, settings] = configured;
	return std::tie(host, request, settings);
}
using Configuration = std::variant<detent_cli::Answer, Configured>;

// One file holds process and role settings; load_config reads the process ones, load_service_options the role's.
inline detent_cli::ConfigFile load(const detent_cli::Host& host, const detent_cli::Location& where) {
	return detent_cli::load_config(host, where, "detent-authority.json", schema(), true);
}

// REQUEST's settings over FILE and LOGGING, the file's logging read with REQUEST's logging words.
inline Settings merged(const detent_cli::Host& host, const Request& request, detent_cli::ConfigFile file,
	detent_logging::Settings logging) {
	Settings settings;
	settings.configuration = file.path;
	settings.config_path = file.searched;
	settings.logging = std::move(logging);
	auto values = std::move(file.values);
	for (const auto& [name, value] : request.variables) values[name] = value;
	for (const auto& [name, word] : request.values) values[name] = word;
	const bool system = request.location.system;
	auto value = [&](detent_cli::Flag<Inputs> entry) -> std::optional<std::string> {
		if (auto it = values.find(flag(entry)); it != values.end()) return it->second;
		return std::nullopt;
	};
	if (auto v = value(Inputs::port)) settings.port = static_cast<unsigned short>(unsigned_value("port", *v, 0, 65535));
	if (auto v = value(Inputs::reactors)) settings.reactors = static_cast<std::size_t>(unsigned_value("reactors", *v, 1, 65535));
	if (auto v = value(Inputs::max_clients)) {
		settings.max_clients = static_cast<std::size_t>(unsigned_value("max_clients", *v, 1, 1u << 24));
		settings.max_clients_explicit = true;
	}
	if (auto v = value(Inputs::max_in_flight)) settings.max_in_flight = static_cast<std::size_t>(unsigned_value("max_in_flight", *v, 0, 1u << 24));
	if (auto v = value(Inputs::idle_timeout_ms)) settings.idle_timeout = duration_ms("idle_timeout_ms", *v, 0);
	if (auto v = value(Inputs::shutdown_timeout_ms)) settings.shutdown_timeout = duration_ms("shutdown_timeout_ms", *v, 1);
	if (system && request.detach) throw usage_error("system services must run in the foreground");
	if (request.status && request.detach) throw usage_error("--status and --daemonize are mutually exclusive");
	if (!request.status && settings.configuration.empty()) {
		// Where a start would found (D1): root first, before any read in S (R1); then an S that cannot be
		// located or searched (release 1's refusal) or that opens and is not the caller's own (R2,
		// docs/mechanisms/state-door.md). Founding, in run, takes the rest: an own S, or none at all.
		if (host.uid == 0) throw usage_error(std::string(kNoConfiguration) + "\ndetent-authority: " + detent_cli::kRootRemedy);
		const auto state = detent_cli::read_state_dir(host, system);
		if (state.foreign()) throw detent_cli::config_error(state.refusal());
		struct stat entry{};
		if (!state.own() && (state.path().empty() || ::lstat(state.path().c_str(), &entry) == 0 || errno != ENOENT))
			throw usage_error(kNoConfiguration);
	}
	auto runtime = value(Inputs::runtime_dir);
	settings.runtime_dir = runtime ? std::filesystem::path(*runtime) : detent_cli::default_runtime_dir(host, system);
	settings.upstream_ca = value(Inputs::upstream_ca);
	return settings;
}

// REQUEST's settings with the main file the lookup finds now: run's, again after founding.
inline Settings settings(const detent_cli::Host& host, const Request& request) {
	auto file = load(host, request.location);
	auto logging = detent_logging::parse(request.logging, file.values);
	return merged(host, request, std::move(file), std::move(logging));
}

// The one reader of the authority's Args. The first of --help, -h or --version answers before anything
// is read; then the refusals come in this order: the removed worker flag, --config's word, the main file, the logging
// words, the other words, then the values merged()' checks.
inline Configuration configure(const detent_cli::Host& host, detent_cli::Args<Inputs> args) {
	if (const auto asked = args.first_of({Inputs::help, Inputs::short_help, Inputs::version}))
		return *asked == Inputs::version ? detent_cli::Answer::version : detent_cli::Answer::help;
	detent_cli::reject_removed(detent_cli::kRemovedWorkers, args.given(Inputs::workers),
		args.given(Inputs::workers_variable));
	Request request;
	auto snapshot = [&](detent_cli::Flag<Inputs> entry, detent_cli::Variable<Inputs> variable) {
		if (auto value = args.environment(variable)) request.variables[flag(entry)] = std::move(*value);
	};
	snapshot(Inputs::runtime_dir, Inputs::runtime_dir_variable);
	snapshot(Inputs::port, Inputs::port_variable);
	snapshot(Inputs::reactors, Inputs::reactors_variable);
	request.location = detent_cli::location(args.as<detent_cli::ConfigInputs>());
	auto file = load(host, request.location);
	request.logging = args.take_logging();
	auto logging = detent_logging::parse(request.logging, file.values);
	args.check([&](detent_cli::Flag<Inputs> entry, const std::string* word) {
		if (entry == Inputs::daemonize) request.detach = true;
		else if (entry == Inputs::status) request.status = true;
		else if (entry != Inputs::system && entry != Inputs::config) request.values[flag(entry)] = *word;
	});
	auto settled = merged(host, request, std::move(file), std::move(logging));
	return Configured{host, std::move(request), std::move(settled)};
}

// The image's run and refuse (below the settings), which its program (detent_cli/main.hh) passes start
// with configure.
int run(const Configuration& configuration);
int refuse(const std::exception& error);
} // namespace detent::authority::process

#ifndef DETENT_PROCESS_SETTINGS_ONLY
#include "founding.hh"
#include "leader_wait.hh"
#include "service.hh"
#include "transport/https_client.hh"
#include "../detent_cli/config.hh"
#include "../detent_cli/daemon.hh"
#include "../detent_cli/descriptors.hh"
#include "../detent_cli/logging.hh"
#include "../detent_cli/main.hh"
#include "detent/reader.h"
#include "detent/version.h"
#include <http_asio.h>
#include <http_asio_tls.h>
#include <lifecycle.hh>
#include <task_asio.hh>
#include <pthread.h>
#include <sysexits.h>
#include <unistd.h>

#include <charconv>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace {
using detent::authority::process::usage_error;

constexpr std::chrono::milliseconds kShutdownGrace{5'000}; // fixed

// run_daemon's child starts with SIGINT and SIGTERM blocked until stop_signals holds them, so a stop
// before its handlers stays pending and is reported; the parent's mask is unchanged.
bool block_stops_after_fork = false;
sigset_t stop_set() {
	sigset_t set;
	sigemptyset(&set);
	sigaddset(&set, SIGINT);
	sigaddset(&set, SIGTERM);
	return set;
}
void block_stops_in_child() {
	if (!block_stops_after_fork) return;
	const sigset_t set = stop_set();
	::pthread_sigmask(SIG_BLOCK, &set, nullptr);
}

#ifdef DETENT_AUTHORITY_STOP_HOOK
// Test-only twin (tests/detent_authority/CMakeLists.txt): DETENT_AUTHORITY_STOP_AT=PHASE sends this
// process SIGTERM (SIGINT or SIGKILL with DETENT_AUTHORITY_STOP_SIGNAL=INT or KILL) at that startup
// phase; once the handlers exist it returns after the stop is requested. DETENT_AUTHORITY_HOLD_AT=PHASE
// creates DETENT_AUTHORITY_HOLD_FILE.reached there and waits until DETENT_AUTHORITY_HOLD_FILE exists.
const task::stop_source* hooked_stop = nullptr;
bool stop_sent = false;
void hold_at(const char* phase) {
	const char* want = std::getenv("DETENT_AUTHORITY_HOLD_AT");
	const char* file = std::getenv("DETENT_AUTHORITY_HOLD_FILE");
	if (!want || !file || std::string_view(want) != phase) return;
	std::fprintf(stderr, "detent-authority: test hook: held at %s\n", phase);
	std::fflush(stderr);
	if (std::FILE* reached = std::fopen((std::string(file) + ".reached").c_str(), "w")) std::fclose(reached);
	while (::access(file, F_OK)) std::this_thread::sleep_for(std::chrono::milliseconds{10});
}
void stop_at(const char* phase, const task::stop_source* handlers = nullptr) {
	if (handlers) hooked_stop = handlers;
	hold_at(phase);
	const char* want = std::getenv("DETENT_AUTHORITY_STOP_AT");
	if (!stop_sent && want && std::string_view(want) == phase) {
		const char* name = std::getenv("DETENT_AUTHORITY_STOP_SIGNAL");
		const std::string_view chosen = name ? name : "";
		const int signal = chosen == "INT" ? SIGINT : chosen == "KILL" ? SIGKILL : SIGTERM;
		std::fprintf(stderr, "detent-authority: test hook: %s at %s\n",
			signal == SIGINT ? "SIGINT" : signal == SIGKILL ? "SIGKILL" : "SIGTERM", phase);
		std::fflush(stderr);
		stop_sent = true;
		::kill(::getpid(), signal);
	}
	while (stop_sent && hooked_stop && !hooked_stop->stop().requested()) {
		std::this_thread::sleep_for(std::chrono::milliseconds{1});
	}
}
#else
void stop_at(const char*, const task::stop_source* = nullptr) {}
#endif

const char* kBinary = "detent-authority";
const char* kUsage =
	"Logging: --log-level LEVEL, -v/-vv, --verbosity 0..2, --color auto|always|never|truecolor|256|16\n"
	"usage: detent-authority [--config PATH] [--daemonize] [--runtime-dir PATH]\n"
	"                        [--port N] [--reactors N] [--max-clients N] [--max-in-flight N]\n"
	"                        [--idle-timeout-ms MS] [--shutdown-timeout-ms MS] [--system]\n"
	"       detent-authority --status [--config PATH] [--runtime-dir PATH] [--port N]\n"
	"                        [--upstream-ca FILE]\n"
	"       detent-authority --help | -h | --version\n"
	"\n"
	"detent-authority: the durable authority daemon. It serves the authority the configuration\n"
	"describes (bounded namespace transactions, producer sessions, snapshot and delta\n"
	"delivery) and replicates through Raft when it lists peers.\n"
	"\n"
	"With no --port: port 8317 (0 binds a free port and logs it).\n"
	"--system selects the system config and runtime directories.\n"
	"Config: --config FILE, else detent-authority.json in the same platform directories as detent-agent.json:\n"
	"process and role settings in one file, and `secrets`, the path of the one private file (no group or\n"
	"other access) that holds the producer credentials. Process fields: port, reactors, max_clients,\n"
	"max_in_flight, idle_timeout_ms, shutdown_timeout_ms, upstream_ca, runtime_dir, log_level, verbosity,\n"
	"color. Paths are config-relative.\n"
	"Flags override DETENT_AUTHORITY_PORT, DETENT_AUTHORITY_REACTORS, DETENT_AUTHORITY_RUNTIME_DIR, which override config.\n"
	"\n"
	"--max-clients bounds open connections (default 1024); --max-in-flight bounds admitted requests per\n"
	"reactor (default 1024); --idle-timeout-ms closes an idle connection (default 75000, 0 = never).\n"
	"SIGINT or SIGTERM stops: new requests are refused, requests in flight finish and a response being\n"
	"written gets the 5 s grace (at most the bound), within --shutdown-timeout-ms (default 35000).\n"
	"A second signal changes nothing (the drain is synchronous, so the bound only caps the grace\n"
	"at 5 s); a third flushes and dies.\n"
	"\n"
	"--status probes the local instance over plain HTTP, or over HTTPS with CA and name\n"
	"verification when the configuration's publisher uses TLS, and prints its pid and health.\n"
	"--upstream-ca names the CA the probe verifies against, instead of the publisher's.\n";

std::string probe_health(const std::optional<detent::authority::StatusTarget>& target, unsigned short port,
	const std::optional<std::string>& upstream_ca) {
	auto address = target ? target->bind : asio::ip::make_address(detent_cli::kLoopbackHost);
	if (address.is_unspecified()) address = address.is_v4()
		? asio::ip::address(asio::ip::address_v4::loopback())
		: asio::ip::address(asio::ip::address_v6::loopback());
	const asio::ip::tcp::endpoint endpoint{address, port};
	if (target && target->certificate_authority) {
		return detent::transport::https_health({"", "", upstream_ca ? *upstream_ca : *target->certificate_authority},
			endpoint, target->name);
	}
	return detent::transport::http_health(endpoint, address.to_string());
}

// The authority state as a component. stop() ends every owner wait with its truthful reply and
// stops admitting, before the http component stops; drain() waits until every task has settled
// and left the owner's loop.
struct AuthorityComponent {
	detent::authority::Service& authority;
	task::task<void> start(task::cancel_token) {
		stop_at("authority");
		co_return;
	}
	void stop() { authority.begin_shutdown(); }
	task::task<std::vector<std::string>> drain(const task::stop_bound&) {
		authority.drain();
		co_return std::vector<std::string>{};
	}
	void flush() {}
	std::string name() const { return "authority"; }
};

// The http listener: start() binds and serves; drain() runs http's stop, which cancels the requests
// in flight (their responses are still written), gives them the grace, then forces.
struct HttpComponent {
	http::HttpAsioService& service;
	unsigned short port;
	std::function<void()> listening;
	task::task<void> start(task::cancel_token) {
		service.start(port);
		listening();
		co_return;
	}
	void stop() {}
	task::task<std::vector<std::string>> drain(const task::stop_bound&) {
		service.stop();
		co_return std::vector<std::string>{};
	}
	void flush() {}
	std::string name() const { return "http"; }
};

// A node that alone is a quorum waits for its own leader before it is ready; with other voters it
// is ready at once, and /health reports ready only when a leader is known. A stop or a runtime
// failure ends the wait without ready, and the parent receives the cause.
struct LeaderComponent {
	detent::authority::Service& authority;
	bool lone_quorum;
	task::task<void> start(task::cancel_token stop) {
		stop_at("leader");
		return detent::authority::wait_for_leader(
			lone_quorum, [this] { return authority.has_leader(); }, [this] { return authority.failure(); }, stop);
	}
	void stop() {}
	task::task<std::vector<std::string>> drain(const task::stop_bound&) { co_return std::vector<std::string>{}; }
	void flush() {}
	std::string name() const { return "leader"; }
};

int serve(const detent::authority::process::Configured& configured) {
	namespace founding = detent::authority::founding;
	namespace process = detent::authority::process;
	using process::kNoConfiguration;
	const auto& host = configured.host;
	const auto& request = configured.request;
	const bool system = request.location.system;
	auto settings = configured.settings;
	std::string founded; // "founded authority <cluster> in <S/founded>" when this start founded
	if (!request.status && settings.configuration.empty()) {
		// D1: founding runs here, never in configure, which the configuration dumper links; it makes the
		// lookup again (N17), and the settings after it read the main file it answers.
		stop_at("parsed");
		const auto start = founding::start(host, system, [&] { return process::settings(host, request).configuration; },
			[](const char* phase) { stop_at(phase); });
		if (start.answer == founding::Start::Answer::no_configuration) throw usage_error(kNoConfiguration);
		settings = process::settings(host, request);
		if (settings.configuration.empty()) throw usage_error(kNoConfiguration);
		if (!start.founded.empty())
			founded = "founded authority " + start.founded + " in " + start.main.parent_path().string();
	} else if (!request.status) {
		founding::settle(host, system, settings.configuration);
	}
	const auto port = settings.port;
	const auto reactors = settings.reactors;
	const auto detach = request.detach;
	const auto& runtime = settings.runtime_dir;
	auto pid_path = runtime / ("detent-authority-" + std::to_string(port) + ".pid");
	if (request.status) {
		// The probe reads only the main file's publisher address and CA, never the secrets file or a key.
		std::optional<detent::authority::StatusTarget> target;
		if (!settings.configuration.empty()) target = detent::authority::load_status_target(settings.configuration);
		try {
			auto body = probe_health(target, port, settings.upstream_ca);
			if (auto pid = detent_cli::locked_pid(pid_path)) std::printf("running (pid %d)\n", *pid);
			std::printf("%s\n", body.c_str());
			return 0;
		} catch (const std::exception& e) {
			std::printf("not reachable: %s\n", e.what());
			return 1;
		}
	}
	auto authority_configuration = detent::authority::load_service_options(settings.configuration);
	const auto& peers = authority_configuration.peers;
	const auto fitted = detent_cli::fit_clients(settings.max_clients, settings.max_clients_explicit,
		detent_cli::descriptor_reserve(reactors, peers ? peers->addresses.size() : 0));
	const auto max_clients = fitted.max_clients;
	// The terminal hears the warning before the fork; the log, once it is open.
	if (detach && !fitted.warning.empty()) std::fprintf(stderr, "detent-authority: warning: %s\n", fitted.warning.c_str());
	if (detach && !founded.empty()) std::fprintf(stderr, "detent-authority: %s\n", founded.c_str());
	if (detach) {
		block_stops_after_fork = true;
		if (::pthread_atfork(nullptr, nullptr, block_stops_in_child)) throw std::runtime_error("pthread_atfork failed");
	}
	return detent_cli::run_daemon(detach, runtime / ("detent-authority-" + std::to_string(port) + ".log"), [&](const detent_cli::Ready& ready) {
		stop_at("fork");
		task::stop_signals signals; // the first thread after the fork; SIGINT and SIGTERM stop, from before the pid file
		block_stops_after_fork = false;
		const sigset_t stops = stop_set();
		::pthread_sigmask(SIG_UNBLOCK, &stops, nullptr); // a stop pending since the fork reaches the handler
		stop_at("handlers", &signals);
		detent_cli::ProcessLock process_lock(pid_path, system);
		if (!process_lock.acquired()) { std::printf("detent-authority: already running\n"); std::fflush(stdout); return 0; }
		stop_at("pidfile");

		// A write to a socket whose peer has reset must fail with EPIPE, not kill the daemon.
		std::signal(SIGPIPE, SIG_IGN);
		detent_logging::Session logging(settings.logging);
		if (!fitted.warning.empty()) L_WARNING("detent-authority: {}", fitted.warning);
		if (!founded.empty()) L_WARNING("detent-authority: {}", founded);
		try {
			auto authority_options = std::move(authority_configuration);
			// Peers names each refused hello or admission, "<site>: <why>"; the hook must not throw.
			if (authority_options.peers)
				authority_options.peers->refused = [](std::string_view why) {
					try { L_WARNING("detent-authority: peer refused: {}", why); } catch (...) {}
				};
			const auto authority_network_timeout = authority_options.timeout;
			const auto authority_bind = authority_options.publisher_bind.to_string();
			const char* authority_mode = authority_options.peers ? "fixed-voter" : "single-voter";
			const bool lone_quorum = !authority_options.peers || authority_options.peers->addresses.empty();
			const bool publisher_https = authority_options.publisher_tls.has_value();
			http::Tls tls;
			if (publisher_https) {
				tls.context = std::make_shared<asio::ssl::context>(asio::ssl::context::tls);
				reactor::tls::configure(*tls.context, *authority_options.publisher_tls, reactor::tls::Role::Server);
				// D7: nothing renews while running, so a start warns of a certificate near its end.
				if (const auto left = reactor::tls::seconds_to_expiry(*tls.context);
					left && *left < reactor::tls::expiry_warning.count())
					L_WARNING("detent-authority: certificate {} expires in {} days", authority_options.publisher_tls->certificate,
						*left / 86400);
			}
			const std::size_t body_cap = authority_options.node.application.request_bytes;
			detent::authority::Service authority(std::move(authority_options));
			// max_in_flight and max_clients default to Detent's own admission limit (1024), so http's
			// gate never refuses a request before Detent's admission does (D4). The request and idle
			// timeouts are the connection bounds; header and inactivity are off.
			constexpr std::chrono::milliseconds off{0};
			const http::Limits limits{.max_clients = max_clients, .max_in_flight = settings.max_in_flight,
				.idle_timeout = settings.idle_timeout, .header_timeout = off, .inactivity_timeout = off,
				.request_timeout = authority_network_timeout,
				.shutdown_grace = std::min(kShutdownGrace, settings.shutdown_timeout), .max_body = body_cap};
			http::HttpAsioService service(authority, reactors, limits, std::move(tls));
			authority.observe_connections(service.connection_observer());
			service.enable_conditional();

			http::AsioBindOptions bind;
			bind.address = authority_bind;
			service.set_bind_options(bind);

			// The control loop runs on this thread; the authority's owner loop keeps its own thread.
			asio::io_context io(1);
			task::asio_scheduler loop(io.get_executor());
			AuthorityComponent authority_component{authority};
			HttpComponent http_component{service, port, [&] {
				L_INFO("detent-authority: durable {} authority listening with {} on {}:{}", authority_mode,
					publisher_https ? "HTTPS" : "HTTP", authority_bind, service.port());
				stop_at("listening");
			}};
			LeaderComponent leader_component{authority, lone_quorum};
			const task::stop_timing timing{settings.shutdown_timeout, std::min<std::chrono::nanoseconds>(kShutdownGrace, settings.shutdown_timeout)};
			task::stopped result;
			stop_at("service");
			const auto reported_ready = [&] {
				stop_at("ready");
				ready();
			};
			task::spawn(task::scheduler_ref::of(loop),
				task::lifecycle(loop, signals, timing, reported_ready, authority_component, http_component, leader_component),
				[&](std::exception_ptr error, std::optional<task::stopped> stopped) {
					result = stopped ? std::move(*stopped) : task::stopped{error};
					io.stop();
				});
			io.run(); // the lifecycle holds the loop's work guard until every flush returned

			// Teardown (D15): the lifecycle stopped and drained the components; close and destroy the
			// roots of every scheduler with every io_context alive; destruction follows in reverse.
			L_NOTICE("detent-authority: shutting down");
			for (const auto& line : result.unfinished) L_WARNING("detent-authority: unfinished: {}", line);
			// The runtime runs from construction, so it is drained here even when the lifecycle started no component.
			authority.drain();
			authority.owner().stop();
			service.close();
			authority.owner().close();
			loop.close();
			service.destroy_roots();
			authority.owner().destroy_roots();
			loop.destroy_roots();
			if (result.failure) std::rethrow_exception(result.failure);
			if (!result.ready && detach) throw std::runtime_error("stopped before startup completed");
			if (!result.unfinished.empty()) return EX_TEMPFAIL;
			return 0;
		} catch (const std::exception& e) {
			L_ERR("detent-authority: {}", e.what());
			throw;
		}
	});
}

} // namespace

// `<binary> <MAJOR.MINOR.PATCH> (<commit>)`: the commit is detent_version()'s, after its "+".
static std::string version_line() {
	return std::string(kBinary) + " " DETENT_VERSION_STRING " (" + (std::strchr(detent_version(), '+') + 1) + ")\n";
}

int detent::authority::process::run(const Configuration& configuration) {
	if (const auto* asked = std::get_if<detent_cli::Answer>(&configuration))
		return detent_cli::answer(*asked, kUsage, version_line());
	return serve(*std::get_if<detent::authority::process::Configured>(&configuration));
}

int detent::authority::process::refuse(const std::exception& error) {
	std::fprintf(stderr, "%s: %s\n", Inputs::kProgram, error.what());
	if (dynamic_cast<const usage_error*>(&error)) return EX_USAGE;
	if (dynamic_cast<const detent_cli::config_error*>(&error)) return EX_CONFIG;
	return 1;
}

int detent_cli::program(detent_cli::Argv argv) {
	return detent_cli::start<detent::authority::process::Inputs>(std::move(argv), detent::authority::process::configure,
		detent::authority::process::run, detent::authority::process::refuse);
}
#endif // DETENT_PROCESS_SETTINGS_ONLY

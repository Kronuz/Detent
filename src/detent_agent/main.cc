// Shared CLI entry point for detent-agent lifecycle and detent reads.
// DETENT_READER excludes daemon and HTTP code from the reader binary.
//
// Configuration: flags override environment variables, then detent-agent.json.
// DETENT_PROCESS_SETTINGS_ONLY keeps only detent_agent::process, for A4's configuration dumper
// (tests/release/compat/config_dump.cc).
#include "../detent_cli/config.hh"
#include "../detent_cli/environment.hh"
#include "config.hh"
#include "reader_capacity.hh"
#ifndef DETENT_READER
#include "../detent_cli/logging.hh"
#include "detent_local/disk_store.hh"
#endif

#include <fcntl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

// The process settings, their flags, environment variables and defaults: the binary's and the dumper's.
namespace detent_agent::process {
// The inputs detent-agent reads besides detent_logging's and the reader_* ones (is_reader_option,
// ReaderCapacity): the mode flags, the flags with a value and the variables (each a flag's). A4's
// dumper lists them; --quiet is accepted for the agent detent get starts and changes nothing.
inline constexpr std::string_view kModeFlags[]{"--system", "--daemonize", "--status", "--initialize-managed", "--quiet"};
inline constexpr std::string_view kValueFlags[]{"--config", "--runtime-dir", "--managed", "--generation-dir",
	"--publisher-user", "--reader-validation", "--shutdown-timeout-ms"};
inline constexpr std::pair<const char*, detent_cli::Variable> kVariables[]{
	{"--runtime-dir", detent_cli::Variable::runtime_dir},
	{"--managed", detent_cli::Variable::managed_config},
	{"--generation-dir", detent_cli::Variable::generation_dir},
};
// detent get's: --system, these flags with a value, the variables above and its mapped-byte cap's.
inline constexpr std::string_view kGetValueFlags[]{"--hash", "--switch", "--default", "--config", "--runtime-dir",
	"--managed", "--generation-dir", "--publisher-user", "--reader-validation", "--reader-mapping-bytes"};
inline constexpr std::pair<const char*, detent_cli::Variable> kGetMappingBytes{"--reader-mapping-bytes",
	detent_cli::Variable::reader_mapping_bytes};

struct Settings {
	bool system = false, daemonize = false, status = false, initialize_managed = false;
	Config config; // detent-agent.json's values, by flag
#ifndef DETENT_READER
	detent_logging::Settings logging;
#endif
	std::optional<std::string> runtime_dir, managed, generation_dir;
	bool default_store = false; // generation_dir is the agent's own store, none named (D4, B9)
};

inline std::optional<std::string> arg_value(const std::vector<std::string>& args, const std::string& flag) {
	for (std::size_t i = 0; i + 1 < args.size(); ++i) {
		if (args[i] == flag) return args[i + 1];
	}
	return std::nullopt;
}

inline bool has_flag(const std::vector<std::string>& args, const std::string& flag) {
	for (const auto& a : args) if (a == flag) return true;
	return false;
}

// A flag, else the environment variable ENV, else the file's value.
inline std::optional<std::string> setting(const Settings& settings, const std::vector<std::string>& args,
										  const std::string& flag, std::optional<detent_cli::Variable> env) {
	if (auto value = arg_value(args, flag)) return value;
	if (env) if (auto value = detent_cli::environment(*env)) return value;
	if (auto it = settings.config.find(flag); it != settings.config.end()) return it->second;
	return std::nullopt;
}

// detent-agent's arguments, after load removed the logging flags: each a mode flag, or a flag
// with its value.
inline void check_args(const std::vector<std::string>& args) {
	for (std::size_t i = 0; i < args.size(); ++i) {
		const auto& arg = args[i];
		if (std::find(std::begin(kModeFlags), std::end(kModeFlags), arg) != std::end(kModeFlags)) continue;
		if (is_reader_option(arg) || std::find(std::begin(kValueFlags), std::end(kValueFlags), arg) != std::end(kValueFlags)) {
			if (++i == args.size() || args[i].starts_with('-')) throw std::runtime_error(arg + " requires a value");
			continue;
		}
		throw std::runtime_error("unknown argument: " + arg);
	}
}

// A command's words in any order: its positionals (words that start no flag) and its flags, each
// value flag (VALUE_FLAGS) with the word after it, whatever that word is, for the command's check.
struct Words {
	std::vector<std::string> positionals, flags;
};

template <class Flags> inline Words split_args(const std::vector<std::string>& args, const Flags& value_flags) {
	Words words;
	for (std::size_t i = 0; i < args.size(); ++i) {
		if (!args[i].starts_with('-')) {
			words.positionals.push_back(args[i]);
			continue;
		}
		words.flags.push_back(args[i]);
		if (std::find(std::begin(value_flags), std::end(value_flags), args[i]) != std::end(value_flags) &&
			i + 1 < args.size())
			words.flags.push_back(args[++i]);
	}
	return words;
}

// detent get's arguments: the knob name and, before or after it, --system or a flag with its value.
// Returns them with the name first.
inline std::vector<std::string> check_get_args(const std::vector<std::string>& given) {
	auto [names, args] = split_args(given, kGetValueFlags);
	if (names.empty())
		throw std::runtime_error("get requires a knob name");
	for (std::size_t i = 0; i < args.size(); ++i) {
		const auto& arg = args[i];
		if (arg == "--system")
			continue;
		if (is_reader_option(arg) && arg != kGetMappingBytes.first)
			throw std::runtime_error(arg + " is detent-agent --status's; detent get caps only its mapped bytes "
										   "(--reader-mapping-bytes)");
		if (std::find(std::begin(kGetValueFlags), std::end(kGetValueFlags), arg) == std::end(kGetValueFlags))
			throw std::runtime_error("unknown argument: " + arg);
		if (++i == args.size() || args[i].starts_with("--"))
			throw std::runtime_error(arg + " requires a value");
		if (arg == "--reader-validation" && args[i] != "prepared")
			throw std::runtime_error("detent get reads prepared generations only; --reader-validation " + args[i] +
									 " is detent-agent --status's");
	}
	if (names.size() > 1)
		throw std::runtime_error("unknown argument: " + names[1]);
	args.insert(args.begin(), names.front());
	return args;
}

// A file founding published, S/founded/NAME, present in an S that opens as the caller's own: D3's
// managed.json, D5's producer.json. Never throws.
inline std::optional<std::string> founded_file(const detent_cli::Host& host, bool system, const char* name) {
	const auto state = detent_cli::read_state_dir(host, system);
	if (!state.own()) return std::nullopt;
	const int founded =
		::openat(state.descriptor(), detent_cli::kFounded, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (founded < 0) return std::nullopt;
	struct stat entry{};
	const bool present = ::fstatat(founded, name, &entry, AT_SYMLINK_NOFOLLOW) == 0;
	::close(founded);
	if (!present) return std::nullopt;
	return (state.path() / detent_cli::kFounded / name).string();
}

// D3's gate: S/founded/managed.json.
inline std::optional<std::string> founded_managed(const detent_cli::Host& host, bool system) {
	return founded_file(host, system, detent_cli::kFoundedManaged);
}

// detent set NAME DEFINITION's (D5), with --system and --config PATH before or after them. Its
// credential is DETENT_PRODUCER_CONFIG, else producer_path in detent-agent.json, else
// S/founded/producer.json; no flag names it.
inline constexpr auto kProducerVariable = detent_cli::Variable::producer_config;
inline constexpr char kProducerKey[] = "producer_path";
// The services' account: _detent on Apple, detent elsewhere (config.cc's system publisher).
#ifdef __APPLE__
inline constexpr char kSystemAccount[] = "_detent";
#else
inline constexpr char kSystemAccount[] = "detent";
#endif

struct SetArgs {
	std::string name, definition;
	std::vector<std::string> flags; // --system and --config PATH, as given
};

inline SetArgs check_set_args(const std::vector<std::string>& given) {
	static constexpr std::string_view value_flags[]{"--config"};
	auto [names, args] = split_args(given, value_flags);
	if (names.size() < 2)
		throw std::runtime_error("set requires a knob name and a definition");
	for (std::size_t i = 0; i < args.size(); ++i) {
		if (args[i] == "--system")
			continue;
		if (args[i] != "--config")
			throw std::runtime_error("unknown argument: " + args[i]);
		if (++i == args.size() || args[i].starts_with("--"))
			throw std::runtime_error("--config requires a value");
	}
	if (names.size() > 2)
		throw std::runtime_error("unknown argument: " + names[2]);
	return {names[0], names[1], std::move(args)};
}

struct SetSettings {
	bool system = false;
	std::optional<std::string> credential; // none: no source names one
	std::filesystem::path state;		   // S, where the founded credential is looked for; empty: not located
};

// FLAGS are check_set_args's. Never reads S as root (R1): cmd_set refuses root before it. A user
// configuration directory that cannot be located (HOME and XDG_CONFIG_HOME unset) holds no
// detent-agent.json, so the refusal names the three sources, not the environment.
inline SetSettings load_set(const detent_cli::Host& host, const std::vector<std::string>& flags) {
	SetSettings set;
	set.system = has_flag(flags, "--system");
	const bool located = set.system || has_flag(flags, "--config") || [] {
		try {
			return !detent_cli::user_config_dir().empty();
		} catch (const std::exception&) {
			return false;
		}
	}();
	Config file;
	if (located) file = detent_agent::load_config(host, flags, false);
	if (auto named = detent_cli::environment(kProducerVariable))
		set.credential = std::move(named);
	else if (const auto key = file.find(kProducerKey); key != file.end())
		set.credential = key->second;
	set.state = detent_cli::locate_state_dir(host, set.system);
	if (!set.credential) set.credential = founded_file(host, set.system, detent_cli::kFoundedProducer);
	return set;
}

// The refusal without a credential: the three sources, and under --system the command that runs as
// the account holding the founded one. Names no filesystem error: an S that cannot be read is one
// with no credential.
inline std::string no_credential(const SetSettings& set) {
	const auto& state = set.state;
	std::string message = "no producer credential: none in " +
						  (state.empty() ? std::string("the state directory's ") + detent_cli::kFounded : (state / detent_cli::kFounded).string()) +
						  "/" + detent_cli::kFoundedProducer + ", " + kProducerKey + " in detent-agent.json or " +
						  std::string(detent_cli::name(kProducerVariable));
	if (set.system)
		message += std::string("; the system authority's founded credential is its account's: run sudo -u ") + kSystemAccount +
				   " detent set --system NAME DEFINITION";
	return message;
}

// The agent's own store: S/agent in user mode, the system agent's under --system.
inline std::filesystem::path agent_store(const detent_cli::Host& host, bool system) {
	auto store = detent_cli::locate_agent_store(host, system);
	if (store.empty()) throw std::runtime_error(detent_cli::kStateUnlocated);
	return store;
}

// Reads the file and the environment; removes the logging flags from ARGS.
inline Settings load(const detent_cli::Host& host, std::vector<std::string>& args) {
	Settings settings;
	// The first four mode flags set a field; --quiet sets none.
	bool* const modes[]{&settings.system, &settings.daemonize, &settings.status, &settings.initialize_managed};
	static_assert(sizeof modes / sizeof *modes + 1 == std::size(kModeFlags));
	for (std::size_t i = 0; i != std::size(modes); ++i) *modes[i] = has_flag(args, std::string(kModeFlags[i]));
	settings.config = detent_agent::load_config(host, args);
#ifndef DETENT_READER
	settings.logging = detent_logging::parse(args, settings.config);
#endif
	std::optional<std::string>* const targets[]{&settings.runtime_dir, &settings.managed, &settings.generation_dir};
	static_assert(sizeof targets / sizeof *targets == std::size(kVariables));
	for (std::size_t i = 0; i != std::size(kVariables); ++i)
		*targets[i] = setting(settings, args, kVariables[i].first, kVariables[i].second);
	if (!settings.managed && !settings.generation_dir) settings.managed = founded_managed(host, settings.system);
	settings.default_store = !settings.generation_dir && (settings.managed || settings.system);
	if (settings.default_store) settings.generation_dir = agent_store(host, settings.system).string();
	return settings;
}

inline std::filesystem::path runtime_dir(const detent_cli::Host& host, const Settings& settings) {
	if (settings.runtime_dir) return *settings.runtime_dir;
	return detent_agent::default_runtime_dir(host, settings.system);
}

inline bool prepared_reader(const Settings& settings, const std::vector<std::string>& args) {
	const auto validation = setting(settings, args, "--reader-validation", std::nullopt).value_or("prepared");
	if (validation != "prepared" && validation != "full")
		throw std::invalid_argument("reader validation must be prepared or full");
	return validation == "prepared";
}

// Unset: ManagedSettings's default.
inline std::optional<std::chrono::milliseconds> shutdown_timeout(const Settings& settings,
																 const std::vector<std::string>& args) {
	const auto timeout = setting(settings, args, "--shutdown-timeout-ms", std::nullopt);
	if (!timeout) return std::nullopt;
	std::uint64_t milliseconds = 0;
	const auto [end, error] = std::from_chars(timeout->data(), timeout->data() + timeout->size(), milliseconds);
	if (error != std::errc{} || end != timeout->data() + timeout->size() || milliseconds < 1 ||
		milliseconds > 365ull * 24 * 3600 * 1000)
		throw std::invalid_argument("shutdown_timeout_ms must be an integer between 1 and 31536000000");
	return std::chrono::milliseconds(milliseconds);
}

// The publisher a managed read trusts: --publisher-user or publisher_user, else this user (a system
// read: the service account).
inline std::uint32_t publisher(const detent_cli::Host& host, const Settings& settings, const std::vector<std::string>& args) {
	return detent_agent::publisher_uid(host, setting(settings, args, "--publisher-user", std::nullopt), settings.system);
}

// detent get's byte cap on the reader's mapped packs and bitmaps: --reader-mapping-bytes, its
// variable or reader_mapping_bytes in the config; 0 (unset) is the core's 512 MiB.
inline std::uint64_t mapping_bytes(const Settings& settings, const std::vector<std::string>& args) {
	const auto text = setting(settings, args, kGetMappingBytes.first, kGetMappingBytes.second);
	if (!text)
		return 0;
	std::uint64_t value = 0;
	const auto [end, error] = std::from_chars(text->data(), text->data() + text->size(), value);
	if (error != std::errc{} || end != text->data() + text->size() || !value)
		throw std::invalid_argument("invalid reader capacity: mapping-bytes");
	return value;
}

// The agent detent get starts (D5, D261): AGENT, the detent-agent beside detent; get's arguments without
// the read's own (--hash, --switch, --default and their values) follow `--daemonize --quiet`.
struct LaunchPlan {
	std::string program;
	std::vector<std::string> argv;
};

inline LaunchPlan launch_plan(const std::string& agent, const std::vector<std::string>& args) {
	LaunchPlan plan;
	plan.program = agent;
	plan.argv = {plan.program, "--daemonize", "--quiet"};
	for (std::size_t i = 1; i < args.size(); ++i) {
		if (args[i] == "--hash" || args[i] == "--switch" || args[i] == "--default") {
			++i;
			continue;
		}
		plan.argv.push_back(args[i]);
	}
	return plan;
}

// Runs PLAN in a child that inherits this process's environment and waits for it to exit 0.
inline void start(LaunchPlan plan) {
	std::vector<char *> argv;
	for (auto &arg : plan.argv)
		argv.push_back(arg.data());
	argv.push_back(nullptr);
	auto child = ::fork();
	if (child < 0)
		throw std::runtime_error("cannot launch detent-agent");
	if (child == 0) {
		::execv(plan.program.c_str(), argv.data());
		std::fprintf(stderr, "detent: cannot execute %s: %s\n", plan.program.c_str(), std::strerror(errno));
		_exit(127);
	}
	int status = 0;
	while (::waitpid(child, &status, 0) < 0) {
		if (errno != EINTR)
			throw std::runtime_error("cannot wait for detent-agent");
	}
	if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
		throw std::runtime_error("detent-agent startup failed");
}

#ifndef DETENT_READER
// The daemon's settings: detach and the shutdown timeout.
inline ManagedSettings managed_settings(const Settings& settings, const std::vector<std::string>& args) {
	ManagedSettings daemon;
	daemon.detach = settings.daemonize;
	if (const auto timeout = shutdown_timeout(settings, args))
		daemon.shutdown_timeout = *timeout;
	return daemon;
}

// What run_agent hands run_managed: the managed file, the store directory, its open mode, --system,
// whether the store is the agent's own default (D4) and the daemon's settings. A4's dumper prints the
// loader's options through it.
struct ManagedRun {
	std::filesystem::path configuration, directory;
	detent::local::StoreOpenMode mode;
	bool system, default_store;
	ManagedSettings settings;
};

inline ManagedRun managed_run(const Settings& settings, const std::vector<std::string>& args) {
	if (!settings.managed)
		throw std::runtime_error("no source configured; pass --managed PRIVATE_CONFIG or set managed_path");
	return {*settings.managed, *settings.generation_dir,
			settings.initialize_managed ? detent::local::StoreOpenMode::FreshEmpty
										: detent::local::StoreOpenMode::ExistingManaged,
			settings.system, settings.default_store, managed_settings(settings, args)};
}
#endif
} // namespace detent_agent::process

#ifndef DETENT_PROCESS_SETTINGS_ONLY
#ifndef DETENT_READER
#include "../detent_cli/logging.hh"
#ifdef DETENT_WITH_MANAGED_AGENT
#include "managed_host.hh"
#endif
#endif
#include "../detent_cli/daemon.hh"
#include "config.hh"
#include "reader_capacity.hh"
#ifdef DETENT_WITH_PRODUCER
#include "producer.hh"
#endif
#include "detent/identity.hh"
#include "../detent_cli/config.hh"
#include "detent/reader.hh"
#include "detent/version.h"
#include "detent_local/generation.hh"
#include "detent_local/reader.hh"

#if defined(__APPLE__)
#include <mach-o/dyld.h>
#elif defined(__FreeBSD__)
#include <sys/sysctl.h>
#endif
#include <climits>
#include <fcntl.h>
#include <signal.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace {

using namespace std::chrono_literals;

using detent_agent::process::arg_value;
using detent_agent::process::has_flag;

detent_agent::process::Settings g_settings;
detent_cli::Host g_host;

std::filesystem::path runtime_dir() { return detent_agent::process::runtime_dir(g_host, g_settings); }

std::filesystem::path pid_path() { return runtime_dir() / "agent.pid"; }

std::optional<std::string> setting(const std::vector<std::string>& args, const detent_agent::ReaderLimit& limit) {
	return detent_agent::process::setting(g_settings, args, std::string(limit.flag), limit.variable);
}

#ifndef DETENT_READER
bool prepared_reader(const std::vector<std::string> &args) { return detent_agent::process::prepared_reader(g_settings, args); }
#endif

std::optional<pid_t> locked_pid() { return detent_cli::locked_pid(pid_path()); }

#ifndef DETENT_READER
int run_agent(const std::vector<std::string> &args) {
	if (g_settings.system && g_settings.daemonize) throw std::runtime_error("system services must run in the foreground");
	const auto run = detent_agent::process::managed_run(g_settings, args);
#ifdef DETENT_WITH_MANAGED_AGENT
	return detent_cli::run_daemon(
		run.settings.detach, runtime_dir() / "agent.log", [&](const detent_cli::Ready &ready) {
			detent_cli::ProcessLock lock(pid_path(), g_settings.system);
			if (!lock.acquired())
				return 0;
			task::stop_signals signals; // the first thread after the fork; SIGINT and SIGTERM stop
			detent_logging::Session logging(g_settings.logging);
			return detent_agent::run_managed(g_host, run.configuration, run.directory, run.mode, run.system,
											 run.default_store, run.settings, ready, signals);
		}, detent_agent::managed_startup_timeout);
#else
	throw std::runtime_error("managed agent support is disabled in this build");
#endif
}

int cmd_status(const std::vector<std::string> &args) {
	auto pid = locked_pid();
	if (pid)
		std::printf("running (pid %d)\n", *pid);
	else
		std::printf("not running\n");
	if (g_settings.generation_dir) {
		try {
			const bool prepared = prepared_reader(args);
			detent_agent::ReaderCapacity capacity([&](const auto &limit) { return setting(args, limit); }, prepared);
			for (const auto &[name, descriptor] : detent::local::read_generation_selections(*g_settings.generation_dir)) {
				detent::local::GenerationReader reader(*g_settings.generation_dir, capacity.limits(), std::nullopt,
					prepared ? std::optional(detent_agent::process::publisher(g_host, g_settings, args)) : std::nullopt,
					name);
				reader.refresh();
				auto view = reader.read_view();
				std::printf("durable revision=%llu knob_count=%u namespace=%s\n",
							(unsigned long long)view.cursor().position, view.size(), name.c_str());
			}
		} catch (const std::exception &error) {
			std::printf("local generation unavailable: %s\n", error.what());
		}
	}
	return pid ? 0 : 1;
}

#endif

#ifdef DETENT_READER
// This executable's own path, its links resolved: never argv[0] or PATH.
std::filesystem::path own_executable() {
	std::string path;
#if defined(__APPLE__)
	std::uint32_t size = 0;
	::_NSGetExecutablePath(nullptr, &size);
	path.resize(size);
	if (::_NSGetExecutablePath(path.data(), &size)) throw std::runtime_error("cannot locate detent's own executable");
	path.resize(std::strlen(path.c_str()));
#elif defined(__FreeBSD__)
	int name[]{CTL_KERN, KERN_PROC, KERN_PROC_PATHNAME, -1};
	std::size_t size = PATH_MAX;
	path.resize(size);
	if (::sysctl(name, 4, path.data(), &size, nullptr, 0)) throw std::runtime_error("cannot locate detent's own executable");
	path.resize(std::strlen(path.c_str()));
#else
	path = "/proc/self/exe";
#endif
	std::error_code error;
	auto resolved = std::filesystem::canonical(path, error);
	if (error) throw std::runtime_error("cannot locate detent's own executable " + path + ": " + error.message());
	return resolved;
}

// The detent-agent beside this executable: the one agent detent get and detent set start, never found
// through argv[0] or PATH.
std::string sibling_agent() { return (own_executable().parent_path() / "detent-agent").string(); }

// Reads one knob through the reader core (D148) and prints its integer; a flag prints 0 or 1. When no
// generation is present and `--managed` names an agent, a user read starts it and waits for the first
// one. A failed lookup is an error, or the per-read `--default`, unless the store failed verification or
// trust.
int cmd_get(const std::vector<std::string> &args) {
	if (!g_settings.generation_dir)
		throw std::runtime_error("no source configured; pass --managed PRIVATE_CONFIG or --generation-dir PATH");
	const auto fallback = arg_value(args, "--default");
	const auto &name = args[0];
	const auto colon = name.find(':');
	std::vector<std::string_view> namespaces;
	if (colon != std::string::npos)
		namespaces.push_back(std::string_view(name).substr(0, colon));
	const detent::Reader reader(*g_settings.generation_dir, detent_agent::process::publisher(g_host, g_settings, args), namespaces,
								detent_agent::process::mapping_bytes(g_settings, args));
	const auto hash = arg_value(args, "--hash"), switch_value = arg_value(args, "--switch");
	auto read = [&] {
		auto view = [](const std::optional<std::string> &text) -> std::optional<std::string_view> {
			if (text) return std::string_view(*text);
			return std::nullopt;
		};
		return reader.lookup(name, 0, view(hash), view(switch_value));
	};
	auto found = read();
	// A durable selected generation remains useful with the daemon stopped.
	if (found.status == DETENT_UNAVAILABLE && !g_settings.system && g_settings.managed) {
		try {
			detent_agent::process::start(detent_agent::process::launch_plan(sibling_agent(), args));
			const auto deadline = std::chrono::steady_clock::now() + detent_agent::managed_startup_timeout;
			while ((found = (reader.refresh(), read())).status == DETENT_UNAVAILABLE &&
				   std::chrono::steady_clock::now() < deadline)
				std::this_thread::sleep_for(20ms);
		} catch (const std::exception &error) {
			if (!fallback)
				std::fprintf(stderr, "detent: managed agent startup: %s\n", error.what());
		}
	}
	if (found) {
		std::printf("%lld\n", static_cast<long long>(found.value));
		return 0;
	}
	if (fallback && found.status != DETENT_SOURCE_FAILURE && found.status != DETENT_UNTRUSTED) {
		std::printf("%s\n", fallback->c_str());
		return 0;
	}
	std::fprintf(stderr, "ERR %s: %s%s\n", detent_status_name(found.status), name.c_str(),
				 found.status == DETENT_UNAVAILABLE ? " (no durable local generation available)" : "");
	return 1;
}


// detent set (D5, D252): runs as the detent-agent beside this executable, whose producer mode holds
// the HTTPS client, so detent links no TLS. Returns only by throwing, naming the agent it could not run.
[[noreturn]] void exec_set(const std::vector<std::string> &args) {
	const auto agent = sibling_agent();
	std::vector<std::string> words{agent, "set"};
	words.insert(words.end(), args.begin(), args.end());
	std::vector<char *> argv;
	for (auto &word : words)
		argv.push_back(word.data());
	argv.push_back(nullptr);
	::execv(agent.c_str(), argv.data());
	throw std::runtime_error("set runs in the detent-agent beside detent: cannot execute " + agent + ": " +
							 std::strerror(errno));
}
#else
// detent-agent set, detent set's producer mode (D5): publishes one knob definition. Root creates
// nothing and gets R1's line, before any read in S.
int cmd_set(const std::vector<std::string> &args) {
	const auto words = detent_agent::process::check_set_args(args);
	if (g_host.uid == 0)
		throw std::runtime_error(detent_cli::kRootRemedy);
	const auto settings = detent_agent::process::load_set(g_host, words.flags);
	if (!settings.credential)
		throw std::runtime_error(detent_agent::process::no_credential(settings));
#ifdef DETENT_WITH_PRODUCER
	const auto credential = detent_agent::producer::load_credential(*settings.credential);
	return detent_agent::producer::set(g_host, settings.system, credential, words.name, words.definition);
#else
	throw std::runtime_error("producer support is disabled in this build");
#endif
}
#endif

#ifdef DETENT_READER
const char *kBinary = "detent";
const char *kUsage = "usage: detent get NAME [--hash VAL] [--switch VAL] [--default VAL]\n"
					 "                  [--config PATH] [--runtime-dir PATH] [--system]\n"
					 "                  [--generation-dir PATH] [--managed PRIVATE_CONFIG]\n"
					 "       detent set NAMESPACE:KEY DEFINITION [--config PATH] [--system]\n"
					 "       detent help | --help | --version\n"
					 "set publishes DEFINITION (a knob definition such as '{\"default\":25}', or null to\n"
					 "delete) with the producer credential: DETENT_PRODUCER_CONFIG, else producer_path in\n"
					 "detent-agent.json, else the state directory's founded/producer.json. It exits 0 when\n"
					 "applied or unchanged, 1 when refused, 75 when the outcome stays unknown (rerun it).\n"
					 "set runs in the detent-agent installed beside detent. Flags may come before or after\n"
					 "the knob name and the definition.\n"
					 "A user read starts the managed detent-agent when no durable generation is present;\n"
					 "system reads attach to the managed service. Without --managed or --generation-dir\n"
					 "(or managed_path or generation_dir in the config) the managed file is the state\n"
					 "directory's founded/managed.json, when present; else the read fails: no source\n"
					 "configured. A --system read with neither reads the system agent's store.\n"
					 "Config: detent-agent.json in the standard Detent config directory.\n"
					 "Managed readers: --publisher-user USER_OR_UID; --reader-mapping-bytes N caps the\n"
					 "bytes the reader maps (default 512 MiB). The other reader_* settings are detent-agent's.\n"
					 "Flags override environment variables, which override config.\n";
#else
const char *kBinary = "detent-agent";
const char *kUsage =
	"Logging: --log-level LEVEL, -v/-vv, --verbosity 0..2, --color auto|always|never|truecolor|256|16\n"
	"detent-agent: host-local managed configuration agent\n"
	"\n"
	"usage:\n"
	"  detent-agent --managed PRIVATE_CONFIG [--daemonize] [--generation-dir PATH]\n"
	"               [--initialize-managed]\n"
	"  detent-agent --status\n"
	"  detent-agent set NAMESPACE:KEY DEFINITION [--config PATH] [--system]\n"
	"  detent-agent --help | -h | --version\n"
	"\n"
	"Without --managed or --generation-dir (or managed_path or generation_dir in the config) the\n"
	"managed file is the state directory's founded/managed.json, when present; else it fails: no\n"
	"source configured. An absent or empty store directory is initialized, never by root.\n"
	"Runs in the foreground unless --daemonize is supplied.\n"
	"SIGINT or SIGTERM stops: delivery closes and drains within --shutdown-timeout-ms (default 35000).\n"
	"A second signal hurries the stop: a drain not finished is abandoned one grace (5 s) later, not at\n"
	"the bound. A third flushes and dies.\n"
	"Use signals or the service manager to stop/restart.\n"
	"Use detent get NAME to read or auto-start a user agent.\n"
	"set is detent set's producer mode, which detent set runs: see detent --help.\n"
	"\n"
	"Configuration: --config PATH, else $XDG_CONFIG_HOME/detent/detent-agent.json\n"
	"(Linux/FreeBSD: ~/.config/detent; macOS: ~/Library/Application Support/Detent).\n"
	"System fallback: /etc/detent (FreeBSD: /usr/local/etc/detent; macOS: /Library/Application "
	"Support/Detent).\n"
	"JSON fields:\n"
	"runtime_dir, managed_path, generation_dir, publisher_user, shutdown_timeout_ms.\n"
	"managed_path and generation_dir select durable authority delivery.\n"
	"Paths in config are relative to the config file.\n"
	"Flags override environment variables, which override config settings.\n"
	"reader_* settings configure status reads; see USAGE.md for limits and trust policy.\n"
	"Managed readers: --publisher-user USER_OR_UID, --reader-validation prepared|full.\n"
	"--runtime-dir PATH selects the runtime directory for any command.\n"
	"--system uses system config and /run/detent (BSD/macOS: /var/run/detent).\n"
	"System agents run in the foreground; get does not start them.\n"
	"environment variables (optional):\n"
	"  DETENT_RUNTIME_DIR       pid/log directory\n"
	"                           (default $XDG_RUNTIME_DIR/detent, else $TMPDIR/detent-<uid>)\n"
	"  DETENT_MANAGED_CONFIG    private managed configuration\n"
	"  DETENT_GENERATION_DIR    durable generation directory\n";

#endif

} // namespace

// <binary> <MAJOR.MINOR.PATCH> (<commit>): the commit is detent_version()'s, after its "+".
static void print_version() { std::printf("%s " DETENT_VERSION_STRING " (%s)\n", kBinary, std::strchr(detent_version(), '+') + 1); }

int main(int argc, char** argv) {
	g_host = detent_cli::Host::live(argv[0]);
#ifdef DETENT_READER
	if (argc < 2) { std::fprintf(stderr, "%s", kUsage); return 2; }
	std::string command = argv[1];
	std::vector<std::string> args(argv + 2, argv + argc);
	if (command == "--help" || command == "-h" || command == "help") { std::fputs(kUsage, stdout); return 0; }
	if (command == "--version") { print_version(); return 0; }
#else
	std::vector<std::string> args(argv + 1, argv + argc);
	const bool producer = !args.empty() && args.front() == "set"; // detent set's mode (D252)
	if (producer) args.erase(args.begin());
	else if (has_flag(args, "--help") || has_flag(args, "-h")) { std::fputs(kUsage, stdout); return 0; }
	else if (has_flag(args, "--version")) { print_version(); return 0; }
#endif
	try {
#ifdef DETENT_READER
		if (command != "get" && command != "set")
			throw std::runtime_error("unknown command: " + command);
		if (args.empty()) {
			std::fputs(kUsage, stderr);
			return 2;
		}
		if (command == "set") exec_set(args);
		args = detent_agent::process::check_get_args(args);
#else
		if (producer) return cmd_set(args);
#endif
		g_settings = detent_agent::process::load(g_host, args);
#ifndef DETENT_READER
		detent_agent::process::check_args(args);
		if (g_settings.status) {
			if (g_settings.daemonize) throw std::runtime_error("--status and --daemonize are mutually exclusive");
			return cmd_status(args);
		}
		return run_agent(args);
#else
		if (command == "get") return cmd_get(args);
		throw std::runtime_error("unknown command: " + command);
#endif
	} catch (const std::exception& e) {
		std::fprintf(stderr, "detent: %s\n", e.what());
		return 1;
	}
}
#endif // DETENT_PROCESS_SETTINGS_ONLY

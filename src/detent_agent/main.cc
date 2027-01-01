// Shared CLI entry point for detent-agent lifecycle and detent reads.
// DETENT_READER excludes daemon and HTTP code from the reader binary.
//
// Configuration: flags override environment variables, then detent-agent.json.
// DETENT_PROCESS_SETTINGS_ONLY keeps only detent_agent::process, for A4's configuration dumper
// (tests/release/compat/config_dump.cc).
#include "../detent_cli/config.hh"
#include "config.hh"
#include "../detent_cli/logging.hh"
#include "reader_capacity.hh"
#ifndef DETENT_READER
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
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

// The process settings, their flags, environment variables and defaults: the binary's and the dumper's.
// The tables (AgentInputs, GetInputs, SetInputs) are config.hh's.
namespace detent_agent::process {
using detent_cli::Args;

// The settings a program's words give: TABLE's, detent-agent's or detent get's.
template <class Table> struct Settings {
	bool system = false, daemonize = false, status = false, initialize_managed = false;
	Config words;	  // each value flag's first word, by flag
	Config variables; // each of TABLE's variables set, by name: configure's snapshot of the environment
	Config config;	  // detent-agent.json's values, by flag
	std::filesystem::path config_path; // where the lookup looked for it
	detent_logging::Settings logging;
	std::optional<std::string> runtime_dir, managed, generation_dir;
	bool default_store = false; // generation_dir is the agent's own store, none named (D4, B9)
};
// Each result struct's members, bound whole beside it (A5, as detent_cli's fields(Location));
// settings_fields instantiates Settings' in this TU for both tables.
template <class Table> inline auto fields(const Settings<Table>& settings) {
	const auto& [system, daemonize, status, initialize_managed, words, variables, config, config_path, logging,
		runtime_dir, managed, generation_dir, default_store] = settings;
	return std::tie(system, daemonize, status, initialize_managed, words, variables, config, config_path, logging,
		runtime_dir, managed, generation_dir, default_store);
}
inline void settings_fields(const Settings<AgentInputs>& agent, const Settings<GetInputs>& get) {
	(void)fields(agent);
	(void)fields(get);
}

// ENTRY's first word.
template <class Table>
inline std::optional<std::string> word(const Settings<Table>& settings, const detent_cli::Entry<Table>& entry) {
	if (auto it = settings.words.find(std::string(entry.flag())); it != settings.words.end()) return it->second;
	return std::nullopt;
}

// ENTRY's word, else VARIABLE's value (when ENTRY has one), else the file's value.
template <class Table>
inline std::optional<std::string> setting(const Settings<Table>& settings, const detent_cli::Entry<Table>& entry,
										  const detent_cli::Entry<Table>* variable = nullptr) {
	if (auto value = word(settings, entry)) return value;
	if (variable)
		if (auto it = settings.variables.find(std::string(variable->flag())); it != settings.variables.end())
			return it->second;
	if (auto it = settings.config.find(std::string(entry.flag())); it != settings.config.end()) return it->second;
	return std::nullopt;
}

// Each value entry of TABLE's `all` with its first word, by flag.
template <class Table> inline Config first_words(const Args<Table>& args) {
	Config words;
	[&]<std::size_t... I>(std::index_sequence<I...>) {
		auto store = [&](detent_cli::Flag<Table> entry) {
			if (auto value = args.first(entry)) words.emplace(entry.flag(), std::move(*value));
		};
		auto value_entry = [&]<std::size_t J>() {
			if constexpr (Table::all[J]->kind() == detent_cli::Kind::value) store(*Table::all[J]);
		};
		(value_entry.template operator()<I>(), ...);
	}(std::make_index_sequence<std::size(Table::all)>{});
	return words;
}

// Each of TABLE's variables that is set, by name.
template <class Table> inline Config variables(const Args<Table>& args) {
	Config values;
	[&]<std::size_t... I>(std::index_sequence<I...>) {
		auto store = [&](std::string_view name, std::optional<std::string> value) {
			if (value) values.emplace(name, std::move(*value));
		};
		(store(Table::variables[I]->flag(), args.environment(*Table::variables[I])), ...);
	}(std::make_index_sequence<std::size(Table::variables)>{});
	return values;
}

// detent-agent's arguments, after load removed the logging flags: each a mode flag, or a flag
// with its value.
inline void check_args(const Args<AgentInputs>& args) {
	args.check([](detent_cli::Flag<AgentInputs>, const std::string*) {});
}

// detent get's arguments: the knob name and, before or after it, --system or a flag with its value.
struct GetArgs {
	std::string name;
	Args<GetInputs> flags;
};

inline GetArgs check_get_args(const Args<GetInputs>& given) {
	auto split = given.split();
	auto name = split.positional(GetInputs::name);
	if (!name)
		throw std::runtime_error("get requires a knob name");
	split.flags.check([](detent_cli::Flag<GetInputs> entry, const std::string* value) {
		if (entry == GetInputs::reader_validation && *value != "prepared")
			throw std::runtime_error("detent get reads prepared generations only; --reader-validation " + *value +
									 " is detent-agent --status's");
	});
	split.check_positionals();
	return {std::move(*name), std::move(split.flags)};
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
// credential is SetInputs::producer_config, else producer_path in detent-agent.json, else
// S/founded/producer.json; no flag names it.
inline constexpr char kProducerKey[] = "producer_path";

struct SetArgs {
	std::string name, definition;
	Args<SetInputs> flags; // --system and --config PATH, as given
};

inline SetArgs check_set_args(const Args<SetInputs>& given) {
	auto split = given.split();
	auto name = split.positional(SetInputs::name), definition = split.positional(SetInputs::definition);
	if (!name || !definition)
		throw std::runtime_error("set requires a knob name and a definition");
	split.flags.check([](detent_cli::Flag<SetInputs>, const std::string*) {});
	split.check_positionals();
	return {std::move(*name), std::move(*definition), std::move(split.flags)};
}

struct SetSettings {
	bool system = false;
	std::optional<std::string> credential; // none: no source names one
	std::filesystem::path state;		   // S, where the founded credential is looked for; empty: not located
	std::filesystem::path config_path;	   // where detent-agent.json was looked for; empty: not located
};
inline auto fields(const SetSettings& settings) {
	const auto& [system, credential, state, config_path] = settings;
	return std::tie(system, credential, state, config_path);
}

// FLAGS are check_set_args's. Never reads S as root (R1): configure refuses root before it. A user
// configuration directory that cannot be located (HOME and XDG_CONFIG_HOME unset) holds no
// detent-agent.json, so the refusal names the three sources, not the environment.
inline SetSettings load_set(const detent_cli::Host& host, const Args<SetInputs>& flags) {
	SetSettings set;
	set.system = flags.present(SetInputs::system);
	const bool located = set.system || flags.present(SetInputs::config) || [] {
		try {
			return !detent_cli::user_config_dir().empty();
		} catch (const std::exception&) {
			return false;
		}
	}();
	detent_cli::ConfigFile file;
	if (located) file = detent_agent::load_file(host, flags.as<detent_cli::ConfigInputs>(), false);
	set.config_path = file.searched;
	if (auto named = flags.environment(SetInputs::producer_config))
		set.credential = std::move(named);
	else if (const auto key = file.values.find(kProducerKey); key != file.values.end())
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
						  std::string(SetInputs::producer_config.flag());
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

// Reads the file and the environment; removes the logging flags from ARGS (detent-agent's, or detent
// get's: TABLE).
template <class Table> inline Settings<Table> load(const detent_cli::Host& host, Args<Table>& args) {
	Settings<Table> settings;
	settings.system = args.present(Table::system);
	if constexpr (std::is_same_v<Table, AgentInputs>) {
		settings.daemonize = args.present(Table::daemonize);
		settings.status = args.present(Table::status);
		settings.initialize_managed = args.present(Table::initialize_managed);
	}
	auto file = detent_agent::load_file(host, args.template as<detent_cli::ConfigInputs>());
	settings.config = std::move(file.values);
	settings.config_path = std::move(file.searched);
#ifndef DETENT_READER
	if constexpr (detent_cli::lists<typename Table::hands_to, detent_cli::LoggingInputs>)
		settings.logging = detent_logging::parse(args.take_logging(), settings.config);
#endif
	settings.words = first_words(args);
	settings.variables = variables(args);
	settings.runtime_dir = setting(settings, Table::runtime_dir, &Table::runtime_dir_variable);
	settings.managed = setting(settings, Table::managed, &Table::managed_variable);
	settings.generation_dir = setting(settings, Table::generation_dir, &Table::generation_dir_variable);
	if (!settings.managed && !settings.generation_dir) settings.managed = founded_managed(host, settings.system);
	settings.default_store = !settings.generation_dir && (settings.managed || settings.system);
	if (settings.default_store) settings.generation_dir = agent_store(host, settings.system).string();
	return settings;
}

template <class Table>
inline std::filesystem::path runtime_dir(const detent_cli::Host& host, const Settings<Table>& settings) {
	if (settings.runtime_dir) return *settings.runtime_dir;
	return detent_agent::default_runtime_dir(host, settings.system);
}

inline bool prepared_reader(const Settings<AgentInputs>& settings) {
	const auto validation = setting(settings, AgentInputs::reader_validation).value_or("prepared");
	if (validation != "prepared" && validation != "full")
		throw std::invalid_argument("reader validation must be prepared or full");
	return validation == "prepared";
}

// Unset: ManagedSettings's default.
inline std::optional<std::chrono::milliseconds> shutdown_timeout(const Settings<AgentInputs>& settings) {
	const auto timeout = setting(settings, AgentInputs::shutdown_timeout_ms);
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
template <class Table>
inline std::uint32_t publisher(const detent_cli::Host& host, const Settings<Table>& settings) {
	return detent_agent::publisher_uid(host, setting(settings, Table::publisher_user), settings.system);
}

// detent get's byte cap on the reader's mapped packs and bitmaps: --reader-mapping-bytes, its
// variable or reader_mapping_bytes in the config; 0 (unset) is the core's 512 MiB.
template <class Table> inline std::uint64_t mapping_bytes(const Settings<Table>& settings) {
	const auto text = setting(settings, Table::reader_mapping_bytes, &Table::reader_mapping_bytes_variable);
	if (!text)
		return 0;
	std::uint64_t value = 0;
	const auto [end, error] = std::from_chars(text->data(), text->data() + text->size(), value);
	if (error != std::errc{} || end != text->data() + text->size() || !value)
		throw std::invalid_argument("invalid reader capacity: mapping-bytes");
	return value;
}

// The words of the agent detent get starts (D5, D261) after its path: `--daemonize --quiet`, then get's
// arguments without the read's own (--hash, --switch, --default and their values).
inline detent_cli::Forwarded launch_words(const Args<GetInputs>& flags) {
	return flags.forward({"--daemonize", "--quiet"}, {GetInputs::hash, GetInputs::switch_value, GetInputs::default_value});
}

// Runs AGENT with WORDS in a child that inherits this process's environment and waits for it to exit 0.
inline void start(const std::string& agent, const detent_cli::Forwarded& words) {
	auto child = ::fork();
	if (child < 0)
		throw std::runtime_error("cannot launch detent-agent");
	if (child == 0) {
		detent_cli::exec(agent, words);
		std::fprintf(stderr, "detent: cannot execute %s: %s\n", agent.c_str(), std::strerror(errno));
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
inline ManagedSettings managed_settings(const Settings<AgentInputs>& settings) {
	ManagedSettings daemon;
	daemon.detach = settings.daemonize;
	if (const auto timeout = shutdown_timeout(settings))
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
inline auto fields(const ManagedRun& run) {
	const auto& [configuration, directory, mode, system, default_store, settings] = run;
	return std::tie(configuration, directory, mode, system, default_store, settings);
}

inline ManagedRun managed_run(const Settings<AgentInputs>& settings) {
	if (!settings.managed)
		throw std::runtime_error("no source configured; pass --managed PRIVATE_CONFIG or set managed_path");
	return {*settings.managed, *settings.generation_dir,
			settings.initialize_managed ? detent::local::StoreOpenMode::FreshEmpty
										: detent::local::StoreOpenMode::ExistingManaged,
			settings.system, settings.default_store, managed_settings(settings)};
}
#endif

// What each program's run receives (docs/mechanisms/operator-input-freeze.md, "Args"): one struct per
// mode, each with the host it runs on. detent's: set runs as the detent-agent beside detent (D252)
// with these words after its path.
struct ExecSet {
	detent_cli::Forwarded words;
};
inline auto fields(const ExecSet& set) {
	const auto& [words] = set;
	return std::tie(words);
}
// detent get NAME: the knob, the settings get's words give and the words of the agent a read starts.
struct Get {
	detent_cli::Host host;
	std::string name;
	Settings<GetInputs> settings;
	detent_cli::Forwarded launch;
};
inline auto fields(const Get& get) {
	const auto& [host, name, settings, launch] = get;
	return std::tie(host, name, settings, launch);
}
using DetentConfiguration = std::variant<detent_cli::Answer, ExecSet, Get>;

// detent-agent's: set, detent set's producer mode (D5): the knob, its definition and its credential.
struct Produce {
	detent_cli::Host host;
	std::string name, definition;
	SetSettings settings;
};
inline auto fields(const Produce& produce) {
	const auto& [host, name, definition, settings] = produce;
	return std::tie(host, name, definition, settings);
}
// --status: the pid file's lock and the generations the settings name.
struct Status {
	detent_cli::Host host;
	Settings<AgentInputs> settings;
};
inline auto fields(const Status& status) {
	const auto& [host, settings] = status;
	return std::tie(host, settings);
}
// The daemon: run_managed with managed_run(settings).
struct Daemon {
	detent_cli::Host host;
	Settings<AgentInputs> settings;
};
inline auto fields(const Daemon& daemon) {
	const auto& [host, settings] = daemon;
	return std::tie(host, settings);
}
using AgentConfiguration = std::variant<detent_cli::Answer, Produce, Status, Daemon>;

// The one reader of detent's Args: no words, or a command with none after it, is usage on stderr; help
// and version answer; set forwards its words untouched; get checks its words, then load reads.
inline DetentConfiguration configure(const detent_cli::Host& host, Args<GetInputs> words) {
	if (words.empty()) return detent_cli::Answer::usage;
	const auto command = words.command({GetInputs::help, GetInputs::short_help, GetInputs::help_word,
		GetInputs::version, GetInputs::get, GetInputs::set});
	if (!command) words.unknown_command("unknown command: ");
	if (*command == GetInputs::help || *command == GetInputs::short_help || *command == GetInputs::help_word)
		return detent_cli::Answer::help;
	if (*command == GetInputs::version) return detent_cli::Answer::version;
	auto args = *words.after(*command);
	if (args.empty()) return detent_cli::Answer::usage;
	if (*command == GetInputs::set) return ExecSet{args.forward({"set"})};
	auto get = check_get_args(args);
	auto settings = load(host, get.flags);
	return Get{host, std::move(get.name), std::move(settings), launch_words(get.flags)};
}

// The one reader of detent-agent's Args. set's words go to its own table: they are checked, root is
// refused before any read in S (R1), then load_set reads. Otherwise --help, -h, then --version answer;
// then load reads (the file, the logging words, the environment), every word is checked, and the modes
// refuse their conflicts.
inline AgentConfiguration configure(const detent_cli::Host& host, Args<AgentInputs> args) {
	if (const auto producer = args.after(AgentInputs::set)) {
		auto words = check_set_args(producer->as<SetInputs>());
		if (host.uid == 0) throw std::runtime_error(detent_cli::kRootRemedy);
		auto settings = load_set(host, words.flags);
		return Produce{host, std::move(words.name), std::move(words.definition), std::move(settings)};
	}
	if (args.present(AgentInputs::help) || args.present(AgentInputs::short_help)) return detent_cli::Answer::help;
	if (args.present(AgentInputs::version)) return detent_cli::Answer::version;
	auto settings = load(host, args);
	check_args(args);
	if (settings.status) {
		if (settings.daemonize) throw std::runtime_error("--status and --daemonize are mutually exclusive");
		return Status{host, std::move(settings)};
	}
	if (settings.system && settings.daemonize) throw std::runtime_error("system services must run in the foreground");
	return Daemon{host, std::move(settings)};
}

// The image's run and refuse (below the settings), detent's (DETENT_READER) or detent-agent's, which
// its program (detent_cli/main.hh) passes start with the configure of the image's table.
#ifdef DETENT_READER
int run(const DetentConfiguration& configuration);
#else
int run(const AgentConfiguration& configuration);
#endif
int refuse(const std::exception& error);
} // namespace detent_agent::process

#ifndef DETENT_PROCESS_SETTINGS_ONLY
#ifndef DETENT_READER
#include "../detent_cli/logging.hh"
#ifdef DETENT_WITH_MANAGED_AGENT
#include "managed_host.hh"
#endif
#endif
#include "../detent_cli/daemon.hh"
#include "../detent_cli/main.hh"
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

using detent_agent::process::AgentInputs;
using detent_agent::process::GetInputs;

#ifndef DETENT_READER
std::filesystem::path pid_path(const detent_cli::Host &host, const detent_agent::process::Settings<AgentInputs> &settings) {
	return detent_agent::process::runtime_dir(host, settings) / "agent.pid";
}

int run_agent(const detent_agent::process::Daemon &daemon) {
	const auto &settings = daemon.settings;
	const auto run = detent_agent::process::managed_run(settings);
#ifdef DETENT_WITH_MANAGED_AGENT
	return detent_cli::run_daemon(
		run.settings.detach, detent_agent::process::runtime_dir(daemon.host, settings) / "agent.log",
		[&](const detent_cli::Ready &ready) {
			detent_cli::ProcessLock lock(pid_path(daemon.host, settings), settings.system);
			if (!lock.acquired())
				return 0;
			task::stop_signals signals; // the first thread after the fork; SIGINT and SIGTERM stop
			detent_logging::Session logging(settings.logging);
			return detent_agent::run_managed(daemon.host, run.configuration, run.directory, run.mode, run.system,
											 run.default_store, run.settings, ready, signals);
		}, detent_agent::managed_startup_timeout);
#else
	throw std::runtime_error("managed agent support is disabled in this build");
#endif
}

int cmd_status(const detent_agent::process::Status &status) {
	const auto &settings = status.settings;
	auto pid = detent_cli::locked_pid(pid_path(status.host, settings));
	if (pid)
		std::printf("running (pid %d)\n", *pid);
	else
		std::printf("not running\n");
	if (settings.generation_dir) {
		try {
			const bool prepared = detent_agent::process::prepared_reader(settings);
			detent_agent::ReaderCapacity capacity(
				[&](const detent_agent::ReaderLimit &limit) {
					return detent_agent::process::setting(settings, limit.entry, &limit.variable);
				},
				prepared);
			for (const auto &[name, descriptor] : detent::local::read_generation_selections(*settings.generation_dir)) {
				detent::local::GenerationReader reader(*settings.generation_dir, capacity.limits(), std::nullopt,
					prepared ? std::optional(detent_agent::process::publisher(status.host, settings)) : std::nullopt,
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
int cmd_get(const detent_agent::process::Get &get) {
	const auto &settings = get.settings;
	if (!settings.generation_dir)
		throw std::runtime_error("no source configured; pass --managed PRIVATE_CONFIG or --generation-dir PATH");
	using detent_agent::process::word;
	const auto fallback = word(settings, GetInputs::default_value);
	const auto &name = get.name;
	const auto colon = name.find(':');
	std::vector<std::string_view> namespaces;
	if (colon != std::string::npos)
		namespaces.push_back(std::string_view(name).substr(0, colon));
	const detent::Reader reader(*settings.generation_dir, detent_agent::process::publisher(get.host, settings), namespaces,
								detent_agent::process::mapping_bytes(settings));
	const auto hash = word(settings, GetInputs::hash), switch_value = word(settings, GetInputs::switch_value);
	auto read = [&] {
		auto view = [](const std::optional<std::string> &text) -> std::optional<std::string_view> {
			if (text) return std::string_view(*text);
			return std::nullopt;
		};
		return reader.lookup(name, 0, view(hash), view(switch_value));
	};
	auto found = read();
	// A durable selected generation remains useful with the daemon stopped.
	if (found.status == DETENT_UNAVAILABLE && !settings.system && settings.managed) {
		try {
			detent_agent::process::start(sibling_agent(), get.launch);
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
[[noreturn]] void exec_set(const detent_agent::process::ExecSet &set) {
	const auto agent = sibling_agent();
	detent_cli::exec(agent, set.words);
	throw std::runtime_error("set runs in the detent-agent beside detent: cannot execute " + agent + ": " +
							 std::strerror(errno));
}
#else
// detent-agent set, detent set's producer mode (D5): publishes one knob definition (configure refused
// root before any read in S).
int cmd_set(const detent_agent::process::Produce &produce) {
	const auto &settings = produce.settings;
	if (!settings.credential)
		throw std::runtime_error(detent_agent::process::no_credential(settings));
#ifdef DETENT_WITH_PRODUCER
	const auto credential = detent_agent::producer::load_credential(*settings.credential);
	return detent_agent::producer::set(produce.host, settings.system, credential, produce.name, produce.definition);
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

// `<binary> <MAJOR.MINOR.PATCH> (<commit>)`: the commit is detent_version()'s, after its "+".
static std::string version_line() {
	return std::string(kBinary) + " " DETENT_VERSION_STRING " (" + (std::strchr(detent_version(), '+') + 1) + ")\n";
}

#ifdef DETENT_READER
using Inputs = GetInputs;
// detent COMMAND ARGS...: get or set; help and version as the command.
int detent_agent::process::run(const DetentConfiguration &configuration) {
	if (const auto *asked = std::get_if<detent_cli::Answer>(&configuration))
		return detent_cli::answer(*asked, kUsage, version_line());
	if (const auto *set = std::get_if<detent_agent::process::ExecSet>(&configuration)) exec_set(*set);
	return cmd_get(*std::get_if<detent_agent::process::Get>(&configuration));
}
#else
using Inputs = AgentInputs;
// detent-agent [ARGS...], or detent-agent set ARGS... (detent set's mode, D252).
int detent_agent::process::run(const AgentConfiguration &configuration) {
	if (const auto *asked = std::get_if<detent_cli::Answer>(&configuration))
		return detent_cli::answer(*asked, kUsage, version_line());
	if (const auto *produce = std::get_if<detent_agent::process::Produce>(&configuration)) return cmd_set(*produce);
	if (const auto *status = std::get_if<detent_agent::process::Status>(&configuration)) return cmd_status(*status);
	return run_agent(*std::get_if<detent_agent::process::Daemon>(&configuration));
}
#endif

int detent_agent::process::refuse(const std::exception &error) {
	std::fprintf(stderr, "%s: %s\n", ::Inputs::kProgram, error.what());
	return 1;
}

// detent's table (DETENT_READER) or detent-agent's.
int detent_cli::program(detent_cli::Argv argv) {
	return detent_cli::start<::Inputs>(std::move(argv), detent_agent::process::configure, detent_agent::process::run,
		detent_agent::process::refuse);
}
#endif // DETENT_PROCESS_SETTINGS_ONLY

#pragma once

#include "../detent_cli/args.hh"
#include "../detent_cli/config.hh"
#include "../detent_cli/environment.hh"
#include <cstdint>
#include <chrono>
#include <optional>
#include <stdexcept>
#include <string_view>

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
// The services' account: _detent on Apple, detent elsewhere.
#ifdef __APPLE__
inline constexpr char kSystemAccount[] = "_detent";
#else
inline constexpr char kSystemAccount[] = "detent";
#endif
// detent-agent.json through ARGS' --config and --system: its values, the file and where it was looked for.
detent_cli::ConfigFile load_file(const detent_cli::Host& host, const detent_cli::Args<detent_cli::ConfigInputs>& args,
	bool system_fallback = true);
// load_file's values.
inline Config load_config(const detent_cli::Host& host, const detent_cli::Args<detent_cli::ConfigInputs>& args,
	bool system_fallback = true) {
	return load_file(host, args, system_fallback).values;
}
// --publisher-user or publisher_user (a UID or a name host.account resolves), else host.uid (a system
// read: kSystemAccount).
std::uint32_t publisher_uid(const detent_cli::Host& host, std::optional<std::string> user, bool system);

} // namespace detent_agent

// detent-agent's and detent's inputs (docs/mechanisms/operator-input-freeze.md, "Args"): the table
// each program's Args reads, shared by main.cc, the reader limits and A4's dumper.
namespace detent_agent::process {


using detent_cli::Kind;
struct SetInputs;

// detent-agent's: the words its Args reads besides the logging group's (`all`, which the dumper
// lists: the mode flags, the flags with a value and the reader limits); `set`, its producer mode
// (D252); --help, -h and --version, which main reads before them. --quiet is accepted for the agent
// detent get starts and changes nothing.
struct AgentInputs {
	using E = detent_cli::Entry<AgentInputs>;
	using Refusal = std::runtime_error;
	using hands_to = detent_cli::Tables<detent_cli::ConfigInputs, SetInputs>;
	static constexpr std::string_view kValueRule = "-", kUnknown = "unknown argument: ";
	static constexpr E set{"set", Kind::mode}, help{"--help", Kind::mode}, short_help{"-h", Kind::mode},
		version{"--version", Kind::mode};
	static constexpr E system{detent_cli::ConfigInputs::system.flag(), Kind::mode},
		daemonize{"--daemonize", Kind::mode}, status{"--status", Kind::mode},
		initialize_managed{"--initialize-managed", Kind::mode}, quiet{"--quiet", Kind::mode};
	static constexpr E config{detent_cli::ConfigInputs::config.flag(), Kind::value},
		runtime_dir{"--runtime-dir", Kind::value}, managed{"--managed", Kind::value},
		generation_dir{"--generation-dir", Kind::value}, publisher_user{"--publisher-user", Kind::value},
		reader_validation{"--reader-validation", Kind::value},
		shutdown_timeout_ms{"--shutdown-timeout-ms", Kind::value};
	static constexpr E reader_records{"--reader-records", Kind::value},
		reader_namespaces{"--reader-namespaces", Kind::value}, reader_overrides{"--reader-overrides", Kind::value},
		reader_image_bytes{"--reader-image-bytes", Kind::value},
		reader_string_bytes{"--reader-string-bytes", Kind::value}, reader_pages{"--reader-pages", Kind::value},
		reader_segments{"--reader-segments", Kind::value}, reader_heap_bytes{"--reader-heap-bytes", Kind::value},
		reader_mapping_bytes{"--reader-mapping-bytes", Kind::value}, reader_owners{"--reader-owners", Kind::value};
	static constexpr const E* all[]{&system, &daemonize, &status, &initialize_managed, &quiet, &config,
		&runtime_dir, &managed, &generation_dir, &publisher_user, &reader_validation, &shutdown_timeout_ms,
		&reader_records, &reader_namespaces, &reader_overrides, &reader_image_bytes, &reader_string_bytes,
		&reader_pages, &reader_segments, &reader_heap_bytes, &reader_mapping_bytes, &reader_owners};

	// The reader's limits, in ViewLimits's order: each a key of detent-agent.json, its flag's entry and
	// its variable.
	struct Limit {
		std::string_view key;
		const E& entry;
		detent_cli::Variable variable;
	};
	static constexpr Limit reader[]{
		{"reader_records", reader_records, detent_cli::Variable::reader_records},
		{"reader_namespaces", reader_namespaces, detent_cli::Variable::reader_namespaces},
		{"reader_overrides", reader_overrides, detent_cli::Variable::reader_overrides},
		{"reader_image_bytes", reader_image_bytes, detent_cli::Variable::reader_image_bytes},
		{"reader_string_bytes", reader_string_bytes, detent_cli::Variable::reader_string_bytes},
		{"reader_pages", reader_pages, detent_cli::Variable::reader_pages},
		{"reader_segments", reader_segments, detent_cli::Variable::reader_segments},
		{"reader_heap_bytes", reader_heap_bytes, detent_cli::Variable::reader_heap_bytes},
		{"reader_mapping_bytes", reader_mapping_bytes, detent_cli::Variable::reader_mapping_bytes},
		{"reader_owners", reader_owners, detent_cli::Variable::reader_owners},
	};
};

// detent's: its commands (`get`, `set`, and help and version, as the first word), then get's words:
// the knob name and, before or after it, --system and the flags with a value (`all`). The other reader
// limits are detent-agent --status's, refused by name. daemonize, status and initialize_managed are
// no word of get's (load reads them, and check_get_args refuses them as unknown).
struct GetInputs {
	using E = detent_cli::Entry<GetInputs>;
	using Refusal = std::runtime_error;
	using hands_to = detent_cli::Tables<detent_cli::ConfigInputs>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "unknown argument: ";
	static constexpr E get{"get", Kind::mode}, set{"set", Kind::mode}, help{"--help", Kind::mode},
		short_help{"-h", Kind::mode}, help_word{"help", Kind::mode}, version{"--version", Kind::mode};
	static constexpr E system{detent_cli::ConfigInputs::system.flag(), Kind::mode};
	static constexpr E hash{"--hash", Kind::value}, switch_value{"--switch", Kind::value},
		default_value{"--default", Kind::value}, config{detent_cli::ConfigInputs::config.flag(), Kind::value},
		runtime_dir{"--runtime-dir", Kind::value}, managed{"--managed", Kind::value},
		generation_dir{"--generation-dir", Kind::value}, publisher_user{"--publisher-user", Kind::value},
		reader_validation{"--reader-validation", Kind::value},
		reader_mapping_bytes{"--reader-mapping-bytes", Kind::value};
	static constexpr std::string_view kStatusOnly =
		" is detent-agent --status's; detent get caps only its mapped bytes (--reader-mapping-bytes)";
	static constexpr E reader_records{"--reader-records", Kind::refused, kStatusOnly},
		reader_namespaces{"--reader-namespaces", Kind::refused, kStatusOnly},
		reader_overrides{"--reader-overrides", Kind::refused, kStatusOnly},
		reader_image_bytes{"--reader-image-bytes", Kind::refused, kStatusOnly},
		reader_string_bytes{"--reader-string-bytes", Kind::refused, kStatusOnly},
		reader_pages{"--reader-pages", Kind::refused, kStatusOnly},
		reader_segments{"--reader-segments", Kind::refused, kStatusOnly},
		reader_heap_bytes{"--reader-heap-bytes", Kind::refused, kStatusOnly},
		reader_owners{"--reader-owners", Kind::refused, kStatusOnly};
	static constexpr E daemonize{"--daemonize", Kind::mode}, status{"--status", Kind::mode},
		initialize_managed{"--initialize-managed", Kind::mode};
	static constexpr const E* all[]{&system, &hash, &switch_value, &default_value, &config, &runtime_dir,
		&managed, &generation_dir, &publisher_user, &reader_validation, &reader_mapping_bytes, &reader_records,
		&reader_namespaces, &reader_overrides, &reader_image_bytes, &reader_string_bytes, &reader_pages,
		&reader_segments, &reader_heap_bytes, &reader_owners};
	// detent get NAME: the knob.
	static constexpr E name{"NAME", Kind::positional};
	static constexpr const E* positionals[]{&name};
};

// detent set NAME DEFINITION's flags (D5), before, between or after the two words.
struct SetInputs {
	using E = detent_cli::Entry<SetInputs>;
	using Refusal = std::runtime_error;
	using hands_to = detent_cli::Tables<detent_cli::ConfigInputs>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "unknown argument: ";
	static constexpr E system{detent_cli::ConfigInputs::system.flag(), Kind::mode},
		config{detent_cli::ConfigInputs::config.flag(), Kind::value};
	static constexpr const E* all[]{&system, &config};
	static constexpr E name{"NAME", Kind::positional}, definition{"DEFINITION", Kind::positional};
	static constexpr const E* positionals[]{&name, &definition};
};
} // namespace detent_agent::process

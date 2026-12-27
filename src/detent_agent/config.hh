#pragma once

#include "../detent_cli/args.hh"
#include "../detent_cli/config.hh"
#include <cstdint>
#include <chrono>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <tuple>

namespace detent_agent {
inline constexpr auto managed_startup_timeout = std::chrono::seconds(180);
// The process settings of the daemon (server composition, Options).
struct ManagedSettings {
	bool detach = false;
	std::chrono::milliseconds shutdown_timeout{35'000};
};
inline auto fields(const ManagedSettings& settings) { // bound whole, as detent_cli's fields(Location)
	const auto& [detach, shutdown_timeout] = settings;
	return std::tie(detach, shutdown_timeout);
}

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
// (D252), and --help, -h and --version (`commands`), which configure reads before them; its variables.
// --quiet is accepted for the agent detent get starts and changes nothing. A refusal exits 1.
struct AgentInputs {
	using E = detent_cli::Entry<AgentInputs>;
	using hands_to = detent_cli::Tables<detent_cli::ConfigInputs, SetInputs, detent_cli::LoggingInputs>;
	static constexpr std::string_view kValueRule = "-", kUnknown = "unknown argument: ";
	static constexpr char kProgram[] = "detent";
	static constexpr int kRefusedStatus = 1;
	static constexpr E set{"set", Kind::mode}, help{"--help", Kind::mode}, short_help{"-h", Kind::mode},
		version{"--version", Kind::mode};
	static constexpr const E* commands[]{&set, &help, &short_help, &version};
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
	static constexpr E runtime_dir_variable{"DETENT_RUNTIME_DIR", Kind::variable},
		managed_variable{"DETENT_MANAGED_CONFIG", Kind::variable},
		generation_dir_variable{"DETENT_GENERATION_DIR", Kind::variable};
	static constexpr E reader_records_variable{"DETENT_READER_RECORDS", Kind::variable},
		reader_namespaces_variable{"DETENT_READER_NAMESPACES", Kind::variable},
		reader_overrides_variable{"DETENT_READER_OVERRIDES", Kind::variable},
		reader_image_bytes_variable{"DETENT_READER_IMAGE_BYTES", Kind::variable},
		reader_string_bytes_variable{"DETENT_READER_STRING_BYTES", Kind::variable},
		reader_pages_variable{"DETENT_READER_PAGES", Kind::variable},
		reader_segments_variable{"DETENT_READER_SEGMENTS", Kind::variable},
		reader_heap_bytes_variable{"DETENT_READER_HEAP_BYTES", Kind::variable},
		reader_mapping_bytes_variable{"DETENT_READER_MAPPING_BYTES", Kind::variable},
		reader_owners_variable{"DETENT_READER_OWNERS", Kind::variable};
	static constexpr const E* variables[]{&runtime_dir_variable, &managed_variable, &generation_dir_variable,
		&reader_records_variable, &reader_namespaces_variable, &reader_overrides_variable,
		&reader_image_bytes_variable, &reader_string_bytes_variable, &reader_pages_variable,
		&reader_segments_variable, &reader_heap_bytes_variable, &reader_mapping_bytes_variable,
		&reader_owners_variable};

	// The reader's limits, in ViewLimits's order: each a key of detent-agent.json, its flag's entry and
	// its variable's.
	struct Limit {
		std::string_view key;
		const E& entry;
		const E& variable;
	};
	static constexpr Limit reader[]{
		{"reader_records", reader_records, reader_records_variable},
		{"reader_namespaces", reader_namespaces, reader_namespaces_variable},
		{"reader_overrides", reader_overrides, reader_overrides_variable},
		{"reader_image_bytes", reader_image_bytes, reader_image_bytes_variable},
		{"reader_string_bytes", reader_string_bytes, reader_string_bytes_variable},
		{"reader_pages", reader_pages, reader_pages_variable},
		{"reader_segments", reader_segments, reader_segments_variable},
		{"reader_heap_bytes", reader_heap_bytes, reader_heap_bytes_variable},
		{"reader_mapping_bytes", reader_mapping_bytes, reader_mapping_bytes_variable},
		{"reader_owners", reader_owners, reader_owners_variable},
	};
};

// detent's: its commands (`get`, `set`, and help and version, as the first word: `commands`), then
// get's words: the knob name and, before or after it, --system and the flags with a value (`all`); its
// variables, detent-agent's spellings. The other reader limits are detent-agent --status's, refused by
// name. A refusal exits 1.
struct GetInputs {
	using E = detent_cli::Entry<GetInputs>;
	using hands_to = detent_cli::Tables<detent_cli::ConfigInputs>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "unknown argument: ";
	static constexpr char kProgram[] = "detent";
	static constexpr int kRefusedStatus = 1;
	static constexpr E get{"get", Kind::mode}, set{"set", Kind::mode}, help{"--help", Kind::mode},
		short_help{"-h", Kind::mode}, help_word{"help", Kind::mode}, version{"--version", Kind::mode};
	static constexpr const E* commands[]{&get, &set, &help, &short_help, &help_word, &version};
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
	static constexpr const E* all[]{&system, &hash, &switch_value, &default_value, &config, &runtime_dir,
		&managed, &generation_dir, &publisher_user, &reader_validation, &reader_mapping_bytes, &reader_records,
		&reader_namespaces, &reader_overrides, &reader_image_bytes, &reader_string_bytes, &reader_pages,
		&reader_segments, &reader_heap_bytes, &reader_owners};
	// detent get NAME: the knob.
	static constexpr E name{"NAME", Kind::positional};
	static constexpr const E* positionals[]{&name};
	static constexpr E runtime_dir_variable{AgentInputs::runtime_dir_variable.flag(), Kind::variable},
		managed_variable{AgentInputs::managed_variable.flag(), Kind::variable},
		generation_dir_variable{AgentInputs::generation_dir_variable.flag(), Kind::variable},
		reader_mapping_bytes_variable{AgentInputs::reader_mapping_bytes_variable.flag(), Kind::variable};
	static constexpr const E* variables[]{&runtime_dir_variable, &managed_variable, &generation_dir_variable,
		&reader_mapping_bytes_variable};
};

// detent set NAME DEFINITION's flags (D5), before, between or after the two words; its credential's
// variable.
struct SetInputs {
	using E = detent_cli::Entry<SetInputs>;
	using hands_to = detent_cli::Tables<detent_cli::ConfigInputs>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "unknown argument: ";
	static constexpr E system{detent_cli::ConfigInputs::system.flag(), Kind::mode},
		config{detent_cli::ConfigInputs::config.flag(), Kind::value};
	static constexpr const E* all[]{&system, &config};
	static constexpr E name{"NAME", Kind::positional}, definition{"DEFINITION", Kind::positional};
	static constexpr const E* positionals[]{&name, &definition};
	static constexpr E producer_config{"DETENT_PRODUCER_CONFIG", Kind::variable};
	static constexpr const E* variables[]{&producer_config};
};
} // namespace detent_agent::process

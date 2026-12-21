#include "config.hh"

#include "detent/config_trust_internal.hh"
#include "detent/json_fields_internal.hh"
#include "detent/json_schema_internal.hh"
#include <rapidjson/document.h>

#include <algorithm>
#include <cstdlib>
#include <unistd.h>
#include <filesystem>
#include <span>
#include <stdexcept>
#include <string_view>
#include <system_error>

namespace detent_cli {

namespace {
// The variables each location reads (A4's dumper lists them through the input observer).
constexpr std::string_view kConfigVariables[]{"XDG_CONFIG_HOME", "HOME"};
constexpr std::string_view kStateVariables[]{"XDG_STATE_HOME", "HOME"};
// XDG_RUNTIME_DIR, then std::filesystem::temp_directory_path's order (libc++ and libstdc++).
constexpr std::string_view kRuntimeVariables[]{"XDG_RUNTIME_DIR", "TMPDIR", "TMP", "TEMP", "TEMPDIR"};

std::filesystem::path temp_directory() {
	for (const auto name : std::span(kRuntimeVariables).subspan(1))
		if (const char* value = std::getenv(std::string(name).c_str()); value && *value) {
			if (!std::filesystem::is_directory(value))
				throw std::filesystem::filesystem_error("temp_directory_path", value,
					std::make_error_code(std::errc::not_a_directory));
			return value;
		}
	return "/tmp";
}
} // namespace

std::filesystem::path user_config_dir() {
	detent::internal::observe_inputs("env", "config location", kConfigVariables);
	if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg && *xdg && std::filesystem::path(xdg).is_absolute()) {
		return std::filesystem::path(xdg) / "detent";
	}
	if (const char* home = std::getenv("HOME"); home && *home) {
#ifdef __APPLE__
		return std::filesystem::path(home) / "Library" / "Application Support" / "Detent";
#else
		return std::filesystem::path(home) / ".config" / "detent";
#endif
	}
	throw std::runtime_error("cannot locate user config directory: HOME is unset");
}

std::filesystem::path default_runtime_dir(bool system) {
	if (system) {
#ifdef __linux__
		return "/run/detent";
#else
		return "/var/run/detent";
#endif
	}
	detent::internal::observe_inputs("env", "runtime location", kRuntimeVariables);
	if (const char* xdg = std::getenv("XDG_RUNTIME_DIR"); xdg && *xdg && std::filesystem::path(xdg).is_absolute()) {
		return std::filesystem::path(xdg) / "detent";
	}
	// A private per-user temporary directory is the portable fallback when
	// no session manager supplies XDG_RUNTIME_DIR.
	return temp_directory() / ("detent-" + std::to_string(::geteuid()));
}

std::filesystem::path default_state_dir(bool system) {
	if (system) {
#ifdef __linux__
		return "/var/lib/detent";
#else
		return "/var/db/detent";
#endif
	}
	detent::internal::observe_inputs("env", "state location", kStateVariables);
	if (const char* xdg = std::getenv("XDG_STATE_HOME"); xdg && *xdg && std::filesystem::path(xdg).is_absolute()) {
		return std::filesystem::path(xdg) / "detent";
	}
	if (const char* home = std::getenv("HOME"); home && *home) {
#ifdef __APPLE__
		return std::filesystem::path(home) / "Library" / "Application Support" / "Detent" / "state";
#else
		return std::filesystem::path(home) / ".local" / "state" / "detent";
#endif
	}
	throw std::runtime_error("cannot locate state directory: HOME is unset");
}

std::filesystem::path system_config_dir() {
#ifdef __APPLE__
	return "/Library/Application Support/Detent";
#elif defined(__FreeBSD__)
	return "/usr/local/etc/detent";
#else
	return "/etc/detent";
#endif
}

std::filesystem::path default_agent_state_dir(bool system) {
	if (!system)
		return default_state_dir(false) / "agent";
#ifdef __linux__
	return "/var/lib/detent-agent";
#else
	return "/var/db/detent-agent";
#endif
}

namespace {

std::filesystem::path config_path(const std::vector<std::string>& args, const std::string& filename, bool& explicit_path) {
	for (std::size_t i = 0; i < args.size(); ++i) {
		if (args[i] != "--config") continue;
		if (i + 1 == args.size() || args[i + 1].starts_with("--")) {
			throw std::runtime_error("--config requires a path");
		}
		explicit_path = true;
		return args[i + 1];
	}
	if (std::find(args.begin(), args.end(), "--system") != args.end()) return system_config_dir() / filename;
	auto user_path = user_config_dir() / filename;
	if (std::filesystem::exists(user_path)) return user_path;
	return system_config_dir() / filename;
}

std::filesystem::path searched_path(const std::vector<std::string>& args, const std::string& filename, bool& explicit_path) {
	auto path = config_path(args, filename, explicit_path);
	const std::string text = path.string();
	const std::string_view searched[]{text};
	detent::internal::observe_inputs("value", "config path", searched);
	return path;
}

} // namespace

namespace {
struct RemovedOption { std::string_view program, flag, field, env, reason; };
constexpr RemovedOption kRemoved[] = {
	{"detent-authority", "--workers", "workers", "DETENT_AUTHORITY_WORKERS", "requests run on the reactor loops (--reactors sets their count)"},
};
} // namespace

void reject_removed_options(const std::string& program, const std::vector<std::string>& args) {
	for (const auto& removed : kRemoved) {
		if (removed.program != program) continue;
		for (const auto& arg : args)
			if (arg == removed.flag) throw std::runtime_error(std::string(removed.flag) + " was removed: " + std::string(removed.reason));
		if (const char* value = std::getenv(std::string(removed.env).c_str()); value && *value)
			throw std::runtime_error(std::string(removed.env) + " was removed: " + std::string(removed.reason));
	}
}

ConfigFile load_config(const std::vector<std::string>& args, const std::string& filename, const ConfigSchema& schema,
	bool role_fields) {
	bool explicit_path = false;
	auto path = searched_path(args, filename, explicit_path);
	if (!explicit_path && !std::filesystem::exists(path)) return {};
	auto fail = [&](const std::string& message) -> void {
		throw std::runtime_error("config " + path.string() + ": " + message);
	};
	// Every field of a daemon's main file is trusted: the one private-file reader, no group or other write.
	std::string bytes;
	try {
		bytes = detent::internal::read_private_configuration(path, detent::internal::main_file);
	} catch (const std::invalid_argument& error) {
		fail(error.what());
	}
	if (bytes.size() > 64 * 1024) fail("file exceeds 64 KiB");
	if (detent::internal::nesting_depth_exceeds(bytes, 16)) fail("JSON nesting exceeds limit");
	rapidjson::Document doc;
	doc.Parse<rapidjson::kParseIterativeFlag | rapidjson::kParseValidateEncodingFlag>(bytes.data(), bytes.size());
	if (doc.HasParseError() || !doc.IsObject()) fail("expected a JSON object");

	if (detent::internal::input_observer) [[unlikely]] {
		std::vector<std::string_view> accepted, present;
		for (const auto& [key, field] : schema) accepted.push_back(key);
		for (auto it = doc.MemberBegin(); it != doc.MemberEnd(); ++it)
			present.emplace_back(it->name.GetString(), it->name.GetStringLength());
		detent::internal::input_observer("key", filename, accepted, present);
	}
	Config settings;
	for (auto it = doc.MemberBegin(); it != doc.MemberEnd(); ++it) {
		std::string key(it->name.GetString(), it->name.GetStringLength());
		auto field = schema.find(key);
		if (field == schema.end()) {
			if (role_fields) continue;
			for (const auto& removed : kRemoved)
				if (removed.field == key && filename == std::string(removed.program) + ".json")
					fail(std::string(removed.field) + " was removed: " + std::string(removed.reason));
			fail("unknown field " + detent::internal::quoted_field(key));
		}
		const auto& flag = field->second.flag;
		if (settings.contains(flag)) fail("duplicate field " + detent::internal::quoted_field(key));
		std::string value;
		if (field->second.kind == FieldKind::StringOrUint64 && it->value.IsUint64()) {
			value = std::to_string(it->value.GetUint64());
		} else if (field->second.kind == FieldKind::PositiveInt || field->second.kind == FieldKind::NonnegativeInt) {
			const bool positive = field->second.kind == FieldKind::PositiveInt;
			if (!it->value.IsInt() || it->value.GetInt() < (positive ? 1 : 0)) fail(key + (positive ? " must be a positive integer" : " must be a nonnegative integer"));
			value = std::to_string(it->value.GetInt());
		} else if (field->second.kind == FieldKind::PositiveUint64 || field->second.kind == FieldKind::NonnegativeUint64) {
			if (!it->value.IsUint64() || (field->second.kind == FieldKind::PositiveUint64 && !it->value.GetUint64()))
				fail(key + " must be an unsigned capacity integer");
			value = std::to_string(it->value.GetUint64());
		} else {
			if (!it->value.IsString() || it->value.GetStringLength() == 0) fail(key + " must be a nonempty string");
			value.assign(it->value.GetString(), it->value.GetStringLength());
			if (value.find('\0') != std::string::npos) fail(key + " contains a NUL byte");
			if (field->second.kind == FieldKind::Path) {
				value = std::filesystem::absolute(path.parent_path() / value).lexically_normal().string();
			}
		}
		settings.emplace(flag, std::move(value));
	}
	return {std::move(settings), std::filesystem::absolute(path)};
}

} // namespace detent_cli

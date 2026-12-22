#include "config.hh"

#include "detent/config_trust_internal.hh"
#include "detent/json_fields_internal.hh"
#include "detent/json_schema_internal.hh"
#include "detent_local/directory.hh"
#include <rapidjson/document.h>

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <stdexcept>
#include <string_view>
#include <sys/stat.h>
#include <system_error>
#include <unistd.h>
#include <utility>

namespace detent_cli {

namespace {
// The variables each location reads (A4's dumper lists them through the input observer).
constexpr std::string_view kConfigVariables[]{"XDG_CONFIG_HOME", "HOME"};
constexpr std::string_view kStateVariables[]{"XDG_STATE_HOME", "HOME"};
// XDG_RUNTIME_DIR, then std::filesystem::temp_directory_path's order (libc++ and libstdc++).
constexpr std::string_view kRuntimeVariables[]{"XDG_RUNTIME_DIR", "TMPDIR", "TMP", "TEMP", "TEMPDIR"};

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

std::filesystem::path default_runtime_dir(const Host& host, bool system) {
	if (system) {
#ifdef __linux__
		return host.root / "run/detent";
#else
		return host.root / "var/run/detent";
#endif
	}
	detent::internal::observe_inputs("env", "runtime location", kRuntimeVariables);
	if (const char* xdg = std::getenv("XDG_RUNTIME_DIR"); xdg && *xdg && std::filesystem::path(xdg).is_absolute()) {
		return std::filesystem::path(xdg) / "detent";
	}
	// A private per-user temporary directory is the portable fallback when
	// no session manager supplies XDG_RUNTIME_DIR. Honor TMPDIR on all OSes.
	return std::filesystem::temp_directory_path() / ("detent-" + std::to_string(host.uid));
}

std::filesystem::path locate_state_dir(const Host& host, bool system) {
	if (system) {
#ifdef __linux__
		return host.root / "var/lib/detent";
#else
		return host.root / "var/db/detent";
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
	return {};
}

std::filesystem::path default_state_dir(const Host& host, bool system) {
	auto path = locate_state_dir(host, system);
	if (path.empty()) throw std::runtime_error("cannot locate state directory: HOME is unset");
	return path;
}

namespace {

// R2 on a directory's descriptor (opened O_DIRECTORY): the caller its owner, and no one else may
// write in it, by mode or by access control list, as the store's directories are checked
// (`acceptable_acl`, deny entries allowed). Empty when it holds.
std::string not_own(int descriptor, std::uint32_t uid) {
	struct stat status{};
	if (::fstat(descriptor, &status)) return std::string("cannot inspect: ") + std::strerror(errno);
	if (status.st_uid != uid) return "owned by uid " + std::to_string(status.st_uid) + ", not " + std::to_string(uid);
	if (status.st_mode & 022) {
		char mode[8];
		std::snprintf(mode, sizeof mode, "%04o", unsigned(status.st_mode & 07777));
		return std::string("group- or other-writable (mode ") + mode + ")";
	}
	if (!detent::internal::acceptable_acl(descriptor, detent::internal::AclPolicy::DenialsAllowed))
		return "an access control list grants beyond its mode";
	return {};
}

// Why S itself did not open, from its own entry: a link or a non-directory is S's; empty when the
// failure is the path's (absent, an ancestor, not searchable). Its answer decides only absent
// against foreign for a name that opened nothing, so a swap after the open changes the refusal, not
// what is used: R2's own is decided on a descriptor.
std::string entry_reason(const std::filesystem::path& path) {
	struct stat entry{};
	if (::lstat(path.c_str(), &entry)) return {};
	if (S_ISLNK(entry.st_mode)) return "a symbolic link";
	if (!S_ISDIR(entry.st_mode)) return "not a directory";
	return {};
}

std::string refusal_of(const std::filesystem::path& path, const std::string& reason) {
	return "state directory " + path.string() + " is not the caller's own: " + reason;
}

} // namespace

StateDirectory::StateDirectory(std::filesystem::path path, Standing standing, int descriptor, std::string reason)
	: path_(std::move(path)), standing_(standing), descriptor_(descriptor), reason_(std::move(reason)) {}
StateDirectory::StateDirectory(StateDirectory&& other) noexcept
	: path_(std::move(other.path_)), standing_(other.standing_), descriptor_(std::exchange(other.descriptor_, -1)),
	  reason_(std::move(other.reason_)) {}
StateDirectory::~StateDirectory() {
	if (descriptor_ >= 0) ::close(descriptor_);
}
std::string StateDirectory::refusal() const { return refusal_of(path_, reason_); }

StateDirectory read_state_dir(const Host& host, bool system) {
	auto path = locate_state_dir(host, system);
	if (path.empty()) return {std::move(path), StateDirectory::Standing::absent, -1, {}};
	const int descriptor = ::open(path.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (descriptor < 0) {
		auto reason = (errno == ELOOP || errno == EMLINK || errno == ENOTDIR) ? entry_reason(path) : std::string();
		const auto standing = reason.empty() ? StateDirectory::Standing::absent : StateDirectory::Standing::foreign;
		return {std::move(path), standing, -1, std::move(reason)};
	}
	if (auto reason = not_own(descriptor, host.uid); !reason.empty()) {
		::close(descriptor);
		return {std::move(path), StateDirectory::Standing::foreign, -1, std::move(reason)};
	}
	return {std::move(path), StateDirectory::Standing::own, descriptor, {}};
}

detent::local::ProvisionedDirectory provision_state_dir(const Host& host, bool system) {
	const auto path = locate_state_dir(host, system);
	if (path.empty()) throw config_error("cannot locate state directory: HOME is unset");
	if (host.uid == 0) throw config_error("state directory " + path.string() + ": " + kRootRemedy);
	auto opened = [&] {
		try {
			return system ? detent::local::open_directory(path) : detent::local::provision_directory(path, 0700);
		} catch (const std::exception& error) {
			auto reason = entry_reason(path);
			if (!reason.empty()) throw config_error(refusal_of(path, reason));
			throw config_error("state directory " + path.string() + ": " + error.what());
		}
	}();
	if (auto reason = not_own(opened.descriptor(), host.uid); !reason.empty()) throw config_error(refusal_of(path, reason));
	return opened;
}

std::filesystem::path system_config_dir(const Host& host) {
#ifdef __APPLE__
	return host.root / "Library/Application Support/Detent";
#elif defined(__FreeBSD__)
	return host.root / "usr/local/etc/detent";
#else
	return host.root / "etc/detent";
#endif
}

std::filesystem::path default_agent_state_dir(const Host& host, bool system) {
	if (!system)
		return default_state_dir(host, false) / "agent";
#ifdef __linux__
	return host.root / "var/lib/detent-agent";
#else
	return host.root / "var/db/detent-agent";
#endif
}

namespace {

// The authority's last candidate (design D1): S/founded/detent-authority.json, which founding
// publishes (src/detent_authority/founding.hh names the same). Read only through the door, never as
// root (R1); present as a regular file in a directory S/founded, neither a link.
constexpr char kFounded[] = "founded", kFoundedMain[] = "detent-authority.json";
std::filesystem::path founded_main(const Host& host, bool system) {
	if (host.uid == 0) return {};
	const auto state = read_state_dir(host, system);
	if (!state.own()) return {};
	std::error_code error;
	const auto founded = state.path() / kFounded;
	if (std::filesystem::symlink_status(founded, error).type() != std::filesystem::file_type::directory || error) return {};
	auto main = founded / kFoundedMain;
	if (std::filesystem::symlink_status(main, error).type() != std::filesystem::file_type::regular || error) return {};
	return main;
}

std::filesystem::path config_path(const Host& host, const std::vector<std::string>& args, const std::string& filename,
	bool& explicit_path) {
	for (std::size_t i = 0; i < args.size(); ++i) {
		if (args[i] != "--config") continue;
		if (i + 1 == args.size() || args[i + 1].starts_with("--")) {
			throw std::runtime_error("--config requires a path");
		}
		explicit_path = true;
		return args[i + 1];
	}
	const bool system = std::find(args.begin(), args.end(), "--system") != args.end();
	auto path = system_config_dir(host) / filename;
	if (!system)
		if (auto user_path = user_config_dir() / filename; std::filesystem::exists(user_path)) return user_path;
	if (filename == kFoundedMain && !std::filesystem::exists(path))
		if (auto founded = founded_main(host, system); !founded.empty()) return founded;
	return path;
}

std::filesystem::path searched_path(const Host& host, const std::vector<std::string>& args, const std::string& filename,
	bool& explicit_path) {
	auto path = config_path(host, args, filename, explicit_path);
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

ConfigFile load_config(const Host& host, const std::vector<std::string>& args, const std::string& filename,
	const ConfigSchema& schema, bool role_fields) {
	bool explicit_path = false;
	auto path = searched_path(host, args, filename, explicit_path);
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

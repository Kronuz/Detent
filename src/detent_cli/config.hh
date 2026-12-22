#pragma once

#include "host.hh"

#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace detent_cli {

inline constexpr int kDefaultPort = 8317;
inline constexpr char kLoopbackHost[] = "127.0.0.1";
using Config = std::map<std::string, std::string>;
enum class FieldKind { String, Path, PositiveInt, NonnegativeInt, PositiveUint64, NonnegativeUint64, StringOrUint64 };
struct ConfigField { std::string flag; FieldKind kind; };
using ConfigSchema = std::map<std::string, ConfigField>;
struct ConfigFile { Config values; std::filesystem::path path; };

std::filesystem::path user_config_dir();
// The system locations are under host.root; the per-user runtime leaf is `detent-<host.uid>`.
std::filesystem::path system_config_dir(const Host& host);
std::filesystem::path default_runtime_dir(const Host& host, bool system = false);
std::filesystem::path default_state_dir(const Host& host, bool system = false);
std::filesystem::path default_agent_state_dir(const Host& host, bool system = false);
// Options a program no longer has. A flag, an environment variable or a config field that names
// one fails with an error that says so, instead of "unknown argument".
void reject_removed_options(const std::string& program, const std::vector<std::string>& args);
// One file holds process and role settings (D125). With `role_fields` the fields the schema does not name are
// the role's: they are skipped here and validated by the role's own loader. The path is empty when no file exists.
ConfigFile load_config(const Host& host, const std::vector<std::string>& args, const std::string& filename,
	const ConfigSchema& schema, bool role_fields = false);

} // namespace detent_cli

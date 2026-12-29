#pragma once

#include "args.hh"
#include "host.hh"

#include <filesystem>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

namespace detent::local {
class ProvisionedDirectory; // detent_local/directory.hh
}

namespace detent_cli {

inline constexpr int kDefaultPort = 8317;
inline constexpr char kLoopbackHost[] = "127.0.0.1";
using Config = std::map<std::string, std::string>;
enum class FieldKind { String, Path, PositiveInt, NonnegativeInt, PositiveUint64, NonnegativeUint64, StringOrUint64 };
struct ConfigField { std::string flag; FieldKind kind; };
using ConfigSchema = std::map<std::string, ConfigField>;
// A main file's values by flag, the file read (empty: none) and where the lookup looked (empty: no
// location, a user file only when none is found).
struct ConfigFile { Config values; std::filesystem::path path, searched; };

std::filesystem::path user_config_dir();
// The system locations are under host.root; the per-user runtime leaf is `detent-<host.uid>`.
std::filesystem::path system_config_dir(const Host& host);
std::filesystem::path default_runtime_dir(const Host& host, bool system = false);
// Where locate_state_dir finds no S.
inline constexpr char kStateUnlocated[] = "cannot locate state directory: HOME is unset";
// Throws kStateUnlocated where locate_state_dir finds none.
std::filesystem::path default_state_dir(const Host& host, bool system = false);
// A condition of the environment the operator must change (exit EX_CONFIG), not a bad option value.
struct config_error : std::runtime_error {
	using std::runtime_error::runtime_error;
};

// The state directory S's one door (docs/mechanisms/state-door.md; design D1, R1, R2). S is used
// only when it opens as the caller's own: O_NOFOLLOW | O_DIRECTORY, then on that descriptor
// host.uid the owner and no group or other write.
// R1's remedy, the line beside a refusal where root would found or create S.
inline constexpr char kRootRemedy[] =
	"not as root: run as your own user, or start the system service, which runs as its account";
// The names founding publishes in S (docs/mechanisms/authority-founding.md): S/founded, its main
// file, the authority's last lookup candidate, the agent's managed file (D3) and the producer's
// credential (D5).
inline constexpr char kFounded[] = "founded", kFoundedMain[] = "detent-authority.json",
					  kFoundedManaged[] = "managed.json", kFoundedProducer[] = "producer.json";
// S's location; empty when user mode has neither XDG_STATE_HOME nor HOME. Never throws.
std::filesystem::path locate_state_dir(const Host& host, bool system = false);
// The agent's own store: S/agent in user mode, the system agent's directory under --system (B9).
// Empty where locate_state_dir finds no S. Never throws.
std::filesystem::path locate_agent_store(const Host& host, bool system = false);
// A read of S. Never throws: an S that cannot be located, opened or searched is absent; one that
// opens and is not the caller's own is foreign, with the reason. Only an own S has a descriptor.
class StateDirectory {
  public:
	enum class Standing { own, absent, foreign };
	StateDirectory(const StateDirectory&) = delete;
	StateDirectory& operator=(const StateDirectory&) = delete;
	StateDirectory(StateDirectory&&) noexcept;
	~StateDirectory();
	const std::filesystem::path& path() const noexcept { return path_; }
	Standing standing() const noexcept { return standing_; }
	bool own() const noexcept { return standing_ == Standing::own; }
	bool foreign() const noexcept { return standing_ == Standing::foreign; }
	int descriptor() const noexcept { return descriptor_; } // -1 unless own
	const std::string& reason() const noexcept { return reason_; } // a foreign S's
	std::string refusal() const; // `state directory PATH is not the caller's own: REASON`

  private:
	friend StateDirectory read_state_dir(const Host&, bool);
	StateDirectory(std::filesystem::path, Standing, int, std::string);
	std::filesystem::path path_;
	Standing standing_;
	int descriptor_;
	std::string reason_;
};
StateDirectory read_state_dir(const Host& host, bool system = false);
// The one way to create or open S for writing. User mode creates S `0700` with its missing
// ancestors (detent::local::provision_directory); --system opens the package's S and creates
// nothing. The returned descriptor passed R2. Throws config_error naming S and the reason: root
// (R1), S not located, not opened, or not the caller's own; nothing is created inside S.
detent::local::ProvisionedDirectory provision_state_dir(const Host& host, bool system = false);

// An option a program no longer has: its flag, its file field and its variable, each refused by name
// with the reason instead of "unknown argument". The program's table refuses the flag's and the
// variable's spellings (Kind::refused entries); load_config refuses the field.
struct RemovedOption { std::string_view program, flag, field, variable, reason; };
inline constexpr RemovedOption kRemovedWorkers{"detent-authority", "--workers", "workers", "DETENT_AUTHORITY_WORKERS",
	"requests run on the reactor loops (--reactors sets their count)"};
// Throws `FLAG was removed: REASON` when FLAG_GIVEN, else `VARIABLE was removed: REASON` when VARIABLE_SET.
void reject_removed(const RemovedOption& removed, bool flag_given, bool variable_set);

// The location inputs every program shares: `--config PATH` and `--system`. A program's table spells
// its own entries with these flags; load_config reads its words through this table.
struct ConfigInputs {
	using E = Entry<ConfigInputs>;
	using hands_to = Tables<>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "unknown argument: ";
	static constexpr E config{"--config", Kind::value}, system{"--system", Kind::mode};
	static constexpr const E* all[]{&config, &system};
	// The location variables: only config.cc's location functions read them (user_config_dir,
	// default_runtime_dir, locate_state_dir), each program through those. `locations` is no list a
	// token accepts, and Variable refuses these names in any table.
	static constexpr E xdg_config_home{kLocationVariables[0], Kind::variable}, home{kLocationVariables[1], Kind::variable},
		xdg_state_home{kLocationVariables[2], Kind::variable}, xdg_runtime_dir{kLocationVariables[3], Kind::variable};
	static constexpr const E* locations[]{&xdg_config_home, &home, &xdg_state_home, &xdg_runtime_dir};
};
// Where load_config looks: --config's path, else the user or the system file by --system.
struct Location {
	std::optional<std::filesystem::path> config;
	bool system = false;
};
// Each struct's members, bound whole beside it (A5): every TU that defines the struct compiles the
// binding, so a member no binding names does not compile in any flavor, and the dumper prints
// through it.
inline auto fields(const Location& location) {
	const auto& [config, system] = location;
	return std::tie(config, system);
}
// ARGS' location words. Throws std::runtime_error(`--config requires a path`) when no path follows --config.
Location location(const Args<ConfigInputs>& args);
// One file holds process and role settings (D125). With `role_fields` the fields the schema does not name are
// the role's: they are skipped here and validated by the role's own loader. The path is empty when no file exists.
// Without `system_fallback` a user-mode lookup reads only --config or the user file, never the system file.
ConfigFile load_config(const Host& host, const Location& where, const std::string& filename,
	const ConfigSchema& schema, bool role_fields = false, bool system_fallback = true);

} // namespace detent_cli

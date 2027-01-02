// The state directory's door (docs/mechanisms/state-door.md): C3a's checks that need no second
// account. Another user's S is a Host whose uid is not S's owner; the container script runs the
// same door as root and as a second login user, through `probe`.
//   test_state_door SCRATCH                     the checks
//   test_state_door probe read|provision [--system]  one door call on this host, for the container
#include "../../src/detent_authority/main.cc"
#include "../../src/detent_cli/host.hh"
#include "../../src/detent_cli/testing.hh"
#include "detent_local/directory.hh"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <pwd.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

namespace fs = std::filesystem;
namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
	if (!ok) {
		std::printf("FAIL %s\n", what.c_str());
		++failures;
	}
}
void same(const std::string& got, const std::string& want, const std::string& what) {
	check(got == want, what + ": got \"" + got + "\", want \"" + want + "\"");
}

const std::string kNone = "no configuration file: pass --config FILE or create detent-authority.json";

// What configure answers a start with no main file: `usage: M`, `config: M`, `other: M` or `parsed`.
std::string start(const detent_cli::Host& host, std::vector<std::string> args = {}) {
	try {
		detent::authority::process::configure(host, detent_cli::testing::args<detent::authority::process::Inputs>(std::move(args)));
		return "parsed";
	} catch (const detent_cli::Refused& refused) {
		return "usage: " + detent_cli::testing::text(refused);
	} catch (const detent::authority::process::usage_error& error) {
		return std::string("usage: ") + error.what();
	} catch (const detent_cli::config_error& error) {
		return std::string("config: ") + error.what();
	} catch (const std::exception& error) {
		return std::string("other: ") + error.what();
	}
}

// The provisioning call's answer: `own` with S's identity checked, `config: M`, or `other: M`.
std::string provision(const detent_cli::Host& host, bool system = false) {
	try {
		auto directory = detent_cli::provision_state_dir(host, system);
		struct stat by_descriptor{};
		if (::fstat(directory.descriptor(), &by_descriptor)) return "other: fstat";
		const auto identity = directory.identity();
		if (identity.device != std::uint64_t(by_descriptor.st_dev) || identity.inode != std::uint64_t(by_descriptor.st_ino))
			return "other: descriptor is not the identity";
		return "own";
	} catch (const detent_cli::config_error& error) {
		return std::string("config: ") + error.what();
	} catch (const std::exception& error) {
		return std::string("other: ") + error.what();
	}
}

std::string standing(const detent_cli::StateDirectory& state) {
	switch (state.standing()) {
	case detent_cli::StateDirectory::Standing::own: return state.descriptor() >= 0 ? "own" : "own without descriptor";
	case detent_cli::StateDirectory::Standing::absent: return state.descriptor() < 0 ? "absent" : "absent with descriptor";
	case detent_cli::StateDirectory::Standing::foreign: return "foreign: " + state.reason();
	}
	return "?";
}

// Every entry under a directory, so a refused call is shown to have created nothing.
std::string entries(const fs::path& directory) {
	std::string listing;
	std::error_code error;
	if (fs::symlink_status(directory, error).type() == fs::file_type::not_found) return "<absent>";
	for (auto it = fs::recursive_directory_iterator(directory, fs::directory_options::none, error);
		 !error && it != fs::recursive_directory_iterator(); it.increment(error))
		listing += it->path().lexically_relative(directory).string() + ";";
	return error ? "<unreadable>" : listing;
}

void make_directory(const fs::path& path, unsigned mode) {
	fs::create_directories(path);
	check(::chmod(path.c_str(), mode) == 0, "chmod " + path.string());
}

// Runs a shell command (an ACL tool); true when it exits 0.
bool shell(const std::string& command) { return std::system(command.c_str()) == 0; }

// S's mode bits, or -1 when it does not stat as a directory.
int directory_mode(const fs::path& path) {
	struct stat status{};
	if (::lstat(path.c_str(), &status) || !S_ISDIR(status.st_mode)) return -1;
	return int(status.st_mode & 07777);
}

int probe(int argc, char** argv) {
	// One door call as this host's caller, for test_state_door_container.sh: one line, the answer.
	const auto host = detent_cli::Host::live();
	const std::string what = argc > 2 ? argv[2] : "";
	const bool system = argc > 3 && std::string(argv[3]) == "--system";
	if (what == "read") {
		std::printf("%s\n", standing(detent_cli::read_state_dir(host, system)).c_str());
	} else if (what == "provision") {
		std::printf("%s\n", provision(host, system).c_str());
	} else {
		std::printf("setup: usage: probe read|provision [--system]\n");
		return 2;
	}
	return 0;
}

} // namespace

int main(int argc, char** argv) {
	if (argc > 1 && std::string(argv[1]) == "probe") return probe(argc, argv);
	if (argc != 2) {
		std::printf("setup: usage: test_state_door SCRATCH\n");
		return 2;
	}
	const fs::path scratch = fs::absolute(argv[1]);
	std::error_code ignored;
	fs::remove_all(scratch, ignored);
	fs::create_directories(scratch / "config");
	::setenv("XDG_CONFIG_HOME", (scratch / "config").c_str(), 1);
	const auto uid = std::uint32_t(::geteuid());
	if (uid == 0) { // root's cases are the container script's; here root would own every S it makes
		std::printf("SKIP test_state_door: run as a non-root user\n");
		return 77;
	}
	const detent_cli::Host me{scratch / "root", uid, nullptr};
	const detent_cli::Host other{scratch / "root", uid + 1, nullptr};
	const detent_cli::Host root_user{scratch / "root", 0, nullptr};
	int index = 0;
	// Each case its own XDG_STATE_HOME; S is its `detent`.
	auto state_home = [&](const std::string& name) {
		const auto home = scratch / (std::to_string(++index) + "-" + name);
		fs::create_directories(home);
		::setenv("XDG_STATE_HOME", home.c_str(), 1);
		return home / "detent";
	};
	const std::string refusal = "state directory ";

	{ // Absent S: a read is absent, parse leaves a start to founding (C3b), provisioning creates S 0700.
		const auto s = state_home("absent");
		same(standing(detent_cli::read_state_dir(me)), "absent", "absent: read");
		same(start(me), "parsed", "absent: start, which founding takes");
		same(entries(s), "<absent>", "absent: the start created nothing");
		same(provision(me), "own", "absent: provisioning");
		struct stat status{};
		check(::lstat(s.c_str(), &status) == 0 && S_ISDIR(status.st_mode) && (status.st_mode & 07777) == 0700 &&
				  status.st_uid == uid,
			"absent: provisioning created S a 0700 directory of the caller's");
		same(standing(detent_cli::read_state_dir(me)), "own", "absent: read after provisioning");
		same(start(me), "parsed", "own: start, which founding takes");
		same(provision(me), "own", "own: provisioning again");
		same(entries(s), "", "own: nothing created inside S");
	}
	{ // Another user's S at 0777: foreign by owner and mode (R2's fstat).
		const auto s = state_home("other-0777");
		make_directory(s, 0777);
		const std::string reason = "owned by uid " + std::to_string(uid) + ", not " + std::to_string(uid + 1);
		same(standing(detent_cli::read_state_dir(other)), "foreign: " + reason, "other 0777: read");
		same(start(other), "config: " + refusal + s.string() + " is not the caller's own: " + reason, "other 0777: start");
		same(provision(other), "config: " + refusal + s.string() + " is not the caller's own: " + reason,
			"other 0777: provisioning");
		same(entries(s), "", "other 0777: nothing created inside S");
	}
	{ // Another user's S at 0755: foreign by owner alone.
		const auto s = state_home("other-0755");
		make_directory(s, 0755);
		const std::string reason = "owned by uid " + std::to_string(uid) + ", not " + std::to_string(uid + 1);
		same(standing(detent_cli::read_state_dir(other)), "foreign: " + reason, "other 0755: read");
		same(provision(other), "config: " + refusal + s.string() + " is not the caller's own: " + reason,
			"other 0755: provisioning");
		same(entries(s), "", "other 0755: nothing created inside S");
	}
	for (const unsigned mode : {0770u, 0702u}) { // The caller's S, group- or other-writable.
		char octal[8];
		std::snprintf(octal, sizeof octal, "%04o", mode);
		const std::string name = std::string("writable ") + octal;
		const auto s = state_home(std::string("writable-") + octal);
		make_directory(s, mode);
		const std::string reason = std::string("group- or other-writable (mode ") + octal + ")";
		same(standing(detent_cli::read_state_dir(me)), "foreign: " + reason, name + ": read");
		same(start(me), "config: " + refusal + s.string() + " is not the caller's own: " + reason, name + ": start");
		same(provision(me), "config: " + refusal + s.string() + " is not the caller's own: " + reason, name + ": provisioning");
		same(entries(s), "", name + ": nothing created inside S");
	}
	{ // S a link to the caller's own 0700 directory: never followed.
		const auto s = state_home("link");
		const auto target = s.parent_path() / "target";
		make_directory(target, 0700);
		fs::create_directory_symlink(target, s);
		const std::string reason = "a symbolic link";
		same(standing(detent_cli::read_state_dir(me)), "foreign: " + reason, "link: read");
		same(start(me), "config: " + refusal + s.string() + " is not the caller's own: " + reason, "link: start");
		same(provision(me), "config: " + refusal + s.string() + " is not the caller's own: " + reason, "link: provisioning");
		same(entries(target), "", "link: nothing created inside the target");
	}
	{ // S a file.
		const auto s = state_home("file");
		std::ofstream(s) << "x";
		check(::chmod(s.c_str(), 0600) == 0, "chmod file");
		const std::string reason = "not a directory";
		same(standing(detent_cli::read_state_dir(me)), "foreign: " + reason, "file: read");
		same(start(me), "config: " + refusal + s.string() + " is not the caller's own: " + reason, "file: start");
		same(provision(me), "config: " + refusal + s.string() + " is not the caller's own: " + reason, "file: provisioning");
	}
	{ // B10: the caller's S at 0000 cannot be searched: absent, release 1's refusal.
		const auto s = state_home("0000");
		make_directory(s, 0000);
		same(standing(detent_cli::read_state_dir(me)), "absent", "0000: read");
		same(start(me), "usage: " + kNone, "0000: start");
		same(start(me, {"--status"}), "parsed", "0000: --status");
		check(provision(me).starts_with("config: " + refusal + s.string() + ": "), "0000: provisioning refused naming S");
		::chmod(s.c_str(), 0700);
		same(entries(s), "", "0000: nothing created inside S");
	}
	{ // B10: XDG_CONFIG_HOME set, HOME and XDG_STATE_HOME unset: S cannot be located, and nothing throws.
		const char* home = std::getenv("HOME");
		const std::string saved = home ? home : "";
		::unsetenv("HOME");
		::unsetenv("XDG_STATE_HOME");
		same(detent_cli::locate_state_dir(me).string(), "", "no HOME: locate");
		same(standing(detent_cli::read_state_dir(me)), "absent", "no HOME: read");
		same(start(me), "usage: " + kNone, "no HOME: start");
		same(start(me, {"--status"}), "parsed", "no HOME: --status");
		same(provision(me), "config: cannot locate state directory: HOME is unset", "no HOME: provisioning");
		if (home) ::setenv("HOME", saved.c_str(), 1);
	}
	{ // R1: root's start gets release 1's refusal and the remedy, before any read in S; root's
	  // provisioning creates nothing, S's missing ancestors included.
		const auto s = state_home("root") / "below";
		::setenv("XDG_STATE_HOME", s.parent_path().c_str(), 1);
		same(start(root_user), "usage: " + kNone + "\ndetent-authority: " + detent_cli::kRootRemedy, "root: start");
		same(start(root_user, {"--system"}), "usage: " + kNone + "\ndetent-authority: " + detent_cli::kRootRemedy,
			"root: --system start");
		same(start(root_user, {"--status"}), "parsed", "root: --status");
		same(provision(root_user), "config: " + refusal + (s.parent_path() / "detent").string() + ": " + detent_cli::kRootRemedy,
			"root: provisioning");
		same(entries(s.parent_path()), "<absent>", "root: provisioning created nothing");
		make_directory(s.parent_path() / "detent", 0700);
		same(start(root_user), "usage: " + kNone + "\ndetent-authority: " + detent_cli::kRootRemedy, "root: start beside S");
		same(provision(root_user), "config: " + refusal + (s.parent_path() / "detent").string() + ": " + detent_cli::kRootRemedy,
			"root: provisioning beside S");
	}
	{ // --system: the package's S is opened, never created, and checked as in user mode (N36).
		const fs::path s = detent_cli::locate_state_dir(me, true);
		same(s.string(), (scratch / "root").string() +
#ifdef __linux__
			"/var/lib/detent",
#else
			"/var/db/detent",
#endif
			"system: located under the host root");
		same(standing(detent_cli::read_state_dir(me, true)), "absent", "system absent: read");
		check(provision(me, true).starts_with("config: " + refusal + s.string() + ": "), "system absent: provisioning refused");
		same(entries(scratch / "root"), "<absent>", "system absent: nothing created");
		make_directory(s, 0700);
		same(provision(me, true), "own", "system own: provisioning");
		const std::string reason = "owned by uid " + std::to_string(uid) + ", not " + std::to_string(uid + 1);
		same(standing(detent_cli::read_state_dir(other, true)), "foreign: " + reason, "system other: read");
		same(start(other, {"--system"}), "config: " + refusal + s.string() + " is not the caller's own: " + reason,
			"system other: start");
		same(provision(other, true), "config: " + refusal + s.string() + " is not the caller's own: " + reason,
			"system other: provisioning");
		check(::chmod(s.c_str(), 0770) == 0, "chmod system S");
		same(provision(me, true), "config: " + refusal + s.string() + " is not the caller's own: group- or other-writable (mode 0770)",
			"system writable: provisioning");
		same(entries(s), "", "system: nothing created inside S");
	}
	for (const unsigned mask : {0022u, 0077u, 0277u, 0477u, 0777u}) { // Provisioning's modes, whatever the umask.
		char octal[8];
		std::snprintf(octal, sizeof octal, "%04o", mask);
		const std::string name = std::string("umask ") + octal;
		const auto home = state_home(std::string("umask-") + octal).parent_path() / "a" / "b";
		::setenv("XDG_STATE_HOME", home.c_str(), 1);
		const auto saved = ::umask(mask);
		const auto answer = provision(me);
		::umask(saved);
		same(answer, "own", name + ": provisioning");
		for (const auto& created : {home.parent_path(), home, home / "detent"}) {
			char got[8];
			std::snprintf(got, sizeof got, "%04o", unsigned(directory_mode(created)));
			check(directory_mode(created) == 0700, name + ": " + created.lexically_relative(home.parent_path().parent_path()).string() +
				" is private to the caller (mode " + (directory_mode(created) < 0 ? std::string("absent") : got) + ")");
		}
		same(standing(detent_cli::read_state_dir(me)), "own", name + ": read after");
		::chmod(home.parent_path().c_str(), 0700);
		::chmod(home.c_str(), 0700);
	}
#ifdef __APPLE__
	{ // R2 by ACL, the store directories' rule: any allow entry is foreign at every site; deny entries pass.
		const std::string writes = "list,search,add_file,add_subdirectory,delete_child";
		const std::string everyone = "an access control list grants beyond its mode";
		auto refused = [&](const fs::path& s, const std::string& reason, const std::string& name, bool system = false) {
			same(standing(detent_cli::read_state_dir(me, system)), "foreign: " + reason, name + ": read");
			same(start(me, system ? std::vector<std::string>{"--system"} : std::vector<std::string>{}),
				"config: " + refusal + s.string() + " is not the caller's own: " + reason, name + ": start");
			same(provision(me, system), "config: " + refusal + s.string() + " is not the caller's own: " + reason,
				name + ": provisioning");
		};
		{ // A: a parent whose inheritable entry grants everyone write. Provisioning refuses the parent, an
		  // ancestor others may write in, and creates nothing; an S made there inherits the entry: foreign.
			const auto s = state_home("acl-inherited");
			check(shell("/bin/chmod +a 'everyone allow " + writes + ",file_inherit,directory_inherit' '" +
				s.parent_path().string() + "'"), "acl A: chmod +a");
			same(provision(me), "config: " + refusal + s.string() + ": managed directory component " +
				s.parent_path().string() + " has an access control list that grants beyond its mode", "acl A: provisioning");
			same(entries(s.parent_path()), "", "acl A: provisioning created nothing");
			fs::create_directory(s);
			check(::chmod(s.c_str(), 0700) == 0 && directory_mode(s) == 0700, "acl A: S private by mode, yet foreign");
			same(standing(detent_cli::read_state_dir(me)), "foreign: " + everyone, "acl A, S inherited: read");
			same(start(me), "config: " + refusal + s.string() + " is not the caller's own: " + everyone,
				"acl A, S inherited: start");
			same(entries(s), "", "acl A: nothing created inside S");
		}
		{ // B: the caller's S private by mode, an explicit entry granting everyone write.
			const auto s = state_home("acl-explicit");
			make_directory(s, 0700);
			check(shell("/bin/chmod +a 'everyone allow " + writes + "' '" + s.string() + "'"), "acl B: chmod +a");
			refused(s, everyone, "acl B");
			same(entries(s), "", "acl B: nothing created inside S");
		}
		{ // An inherit-only entry reaches what is written inside S.
			const auto s = state_home("acl-inherit-only");
			make_directory(s, 0700);
			check(shell("/bin/chmod +a 'everyone allow add_file,only_inherit,file_inherit' '" + s.string() + "'"),
				"acl inherit-only: chmod +a");
			refused(s, everyone, "acl inherit-only");
		}
		{ // A deny entry (macOS puts `everyone deny delete` on home directories) leaves S the caller's own.
			const auto s = state_home("acl-deny");
			make_directory(s, 0700);
			check(shell("/bin/chmod +a 'everyone deny delete,add_file' '" + s.string() + "'"), "acl deny: chmod +a");
			same(standing(detent_cli::read_state_dir(me)), "own", "acl deny: read");
			same(provision(me), "own", "acl deny: provisioning");
			same(start(me), "parsed", "acl deny: start, which founding takes");
		}
		{ // The owner's own allow entry is beyond the mode too, as for the store's directories.
			const auto s = state_home("acl-owner");
			make_directory(s, 0700);
			const auto* account = ::getpwuid(uid);
			check(account && shell("/bin/chmod +a 'user:" + std::string(account ? account->pw_name : "") + " allow " +
				writes + "' '" + s.string() + "'"), "acl owner: chmod +a");
			refused(s, everyone, "acl owner");
		}
		{ // --system: the package's S, opened, is checked the same.
			const fs::path s = detent_cli::locate_state_dir(me, true);
			check(::chmod(s.c_str(), 0700) == 0, "acl system: chmod");
			check(shell("/bin/chmod +a 'everyone allow " + writes + "' '" + s.string() + "'"), "acl system: chmod +a");
			refused(s, everyone, "acl system", true);
			check(shell("/bin/chmod -N '" + s.string() + "'"), "acl system: chmod -N");
			same(provision(me, true), "own", "acl system, entry removed: provisioning");
		}
	}
#endif
#ifdef __linux__
	if (::access("/usr/bin/setfacl", X_OK) == 0) { // POSIX ACLs: a named entry's rights are masked by the group bits.
		const std::string named = "u:" + std::to_string(uid + 1) + ":rwx";
		{ // A named write entry raises the mask, so the group bits refuse S.
			const auto s = state_home("acl-named");
			make_directory(s, 0700);
			check(shell("/usr/bin/setfacl -m " + named + " '" + s.string() + "'"), "acl named: setfacl");
			same(standing(detent_cli::read_state_dir(me)), "foreign: group- or other-writable (mode 0770)", "acl named: read");
			same(provision(me), "config: " + refusal + s.string() + " is not the caller's own: group- or other-writable (mode 0770)",
				"acl named: provisioning");
		}
		{ // A parent's default entry: the S provisioning creates inherits it under an empty mask.
			const auto s = state_home("acl-default");
			check(shell("/usr/bin/setfacl -d -m " + named + ",m::rwx '" + s.parent_path().string() + "'"), "acl default: setfacl");
			same(provision(me), "own", "acl default: provisioning");
			check(directory_mode(s) == 0700, "acl default: S's mask (its group bits) grants nothing");
			same(standing(detent_cli::read_state_dir(me)), "own", "acl default: read");
		}
	} else {
		std::printf("note: no /usr/bin/setfacl; the POSIX ACL cases are the container's\n");
	}
#endif
	{ // The thrown default keeps release 1's message for its callers outside the door.
		::unsetenv("XDG_STATE_HOME");
		const char* home = std::getenv("HOME");
		const std::string saved = home ? home : "";
		::unsetenv("HOME");
		std::string message = "accepted";
		try { detent_cli::default_state_dir(me); } catch (const std::exception& error) { message = error.what(); }
		same(message, "cannot locate state directory: HOME is unset", "default_state_dir without HOME");
		if (home) ::setenv("HOME", saved.c_str(), 1);
	}
	fs::remove_all(scratch, ignored);
	if (failures) return 1;
	std::printf("PASS test_state_door\n");
	return 0;
}

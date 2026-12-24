#pragma once
// D175: one rule per kind of private file, checked through each daemon's own loader. A main file refuses group or
// other write; a secrets file or a TLS private key refuses any group or other access; each refuses a second link,
// a final symlink and any extended ACL, a read, write or empty (deny-only) entry alike (D179). Owner checks need
// another account, so they are not run here; under CI the ACL cases must run.

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <vector>

namespace private_config {

enum class Kind { Main, Secret };

inline void require(bool value, const std::string &what) {
	if (!value)
		throw std::runtime_error("private file rule: " + what);
}

inline std::string octal(mode_t bits) {
	char text[8];
	std::snprintf(text, sizeof text, "%04o", unsigned(bits));
	return text;
}

// The extended ACL entries each kind refuses: another account's write, read, and an entry granting nothing.
#if defined(__APPLE__)
inline const std::vector<std::string> acl_entries{"everyone allow write", "everyone allow read", "everyone deny delete"};
#else
inline const std::vector<std::string> acl_entries{"u:nobody:rw", "u:nobody:r", "u:nobody:---"};
#endif

// Adds `entry` to the file's ACL, or removes every entry when it is empty; false when this host has no ACL tool.
inline bool acl(const std::filesystem::path &file, const std::string &entry) {
#if defined(__APPLE__)
	const std::string command =
		(entry.empty() ? "chmod -N '" : "chmod +a '" + entry + "' '") + file.string() + "'";
#else
	// FreeBSD's `-b` leaves a mask entry, so the ACL stays non-trivial; `-bn` drops it too.
#if defined(__FreeBSD__)
	const char *remove = "setfacl -bn '";
#else
	const char *remove = "setfacl -b '";
#endif
	const std::string command =
		(entry.empty() ? remove : "setfacl -m '" + entry + "' '") + file.string() + "' 2>/dev/null";
#endif
	return std::system(command.c_str()) == 0;
}

// `load` reads the whole configuration that names `file` and checks the values it loaded; it returns the refusal
// message, or empty when accepted. Each case changes one property of `file` and requires a refusal containing
// `refusal`, then restores it and requires the load to be accepted again.
inline void check(Kind kind, const std::filesystem::path &file, const std::function<std::string()> &load,
				  const std::string &refusal) {
	const auto name = file.filename().string();
	auto accepted = [&](const std::string &when) {
		const auto message = load();
		require(message.empty(), name + " " + when + ": refused: " + message);
	};
	auto refused = [&](const std::string &when) {
		const auto message = load();
		require(message.find(refusal) != std::string::npos,
				name + " " + when + ": expected a refusal containing '" + refusal + "', got '" + message + "'");
	};
	auto mode = [&](mode_t bits) { require(::chmod(file.c_str(), bits) == 0, "chmod " + name); };
	const mode_t passes = kind == Kind::Main ? 0644 : 0600;
	// A main file: group write, other write, both. A secret: each group and other bit alone.
	const auto loose = kind == Kind::Main ? std::vector<mode_t>{0664, 0646, 0666}
										  : std::vector<mode_t>{0640, 0620, 0610, 0604, 0602, 0601};
	mode(passes);
	accepted("at " + octal(passes));
	for (const auto bits : loose) {
		mode(bits);
		refused("at " + octal(bits));
	}
	mode(passes);
	accepted("at " + octal(passes) + " again");

	const auto link = file.parent_path() / (name + ".link");
	std::filesystem::create_hard_link(file, link);
	refused("with a second link");
	std::filesystem::remove(link);
	accepted("with one link again");

	const auto target = file.parent_path() / (name + ".target");
	std::filesystem::rename(file, target);
	std::filesystem::create_symlink(target.filename(), file);
	refused("as a symlink");
	std::filesystem::remove(file);
	std::filesystem::rename(target, file);
	accepted("as a regular file again");

	for (const auto &entry : acl_entries) {
		if (!acl(file, entry)) {
			require(!std::getenv("CI"), "the ACL case '" + entry + "' of " + name + " must run in CI");
			std::fprintf(stderr, "private file rule: no ACL tool here, the ACL cases of %s did not run\n",
						 name.c_str());
			break;
		}
		refused("with the ACL entry '" + entry + "'");
		require(acl(file, ""), "remove the ACL of " + name);
		accepted("without the ACL");
	}
}

} // namespace private_config

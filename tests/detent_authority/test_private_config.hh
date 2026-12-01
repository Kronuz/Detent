#pragma once
// D175: one rule per kind of private file, checked through each daemon's own loader. A main file refuses group or
// other write; a secrets file or a TLS private key refuses any group or other access; each refuses a second link,
// an ACL and a final symlink. Owner checks need another account, so they are not run here.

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

// Grants another account write through the ACL, or removes every entry; false when this host has no ACL tool.
inline bool acl(const std::filesystem::path &file, bool grant) {
#if defined(__APPLE__)
	const std::string command = grant ? "chmod +a 'everyone allow write' '" + file.string() + "'"
									  : "chmod -N '" + file.string() + "'";
#else
	const std::string command =
		(grant ? "setfacl -m u:nobody:rw '" : "setfacl -b '") + file.string() + "' 2>/dev/null";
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

	if (acl(file, true)) {
		refused("with an ACL grant");
		require(acl(file, false), "remove the ACL of " + name);
		accepted("without the ACL");
	} else {
		std::fprintf(stderr, "private file rule: no ACL tool here, the ACL case of %s did not run\n", name.c_str());
	}
}

} // namespace private_config

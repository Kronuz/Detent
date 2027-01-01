#include "directory.hh"
#include "directory_internal.hh"
#include "generation_file_access.hh"
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

namespace l = detent::local;
namespace {
unsigned calls = 0, fail_at = 0, replace_at = 0, failures = 0;
std::filesystem::path replacement;
// When set, the barrier on the directory `swap_parent` swaps its entry `swap_name` for a link to
// `swap_target`, once.
std::filesystem::path swap_parent, swap_name, swap_target;
void check(bool value) {
	if (!value)
		throw std::runtime_error("directory provisioning invariant");
}
void synchronize(int descriptor) {
	++calls;
	if (calls == fail_at)
		throw std::runtime_error("injected directory barrier failure");
	check(::fsync(descriptor) == 0);
	if (!swap_parent.empty()) {
		struct stat held{}, named{};
		check(::fstat(descriptor, &held) == 0 && ::stat(swap_parent.c_str(), &named) == 0);
		if (held.st_dev == named.st_dev && held.st_ino == named.st_ino) {
			const auto entry = swap_parent / swap_name;
			std::filesystem::rename(entry, entry.string() + ".real");
			std::filesystem::create_directory_symlink(swap_target, entry);
			swap_parent.clear();
		}
	}
	if (calls == replace_at) {
		std::filesystem::rename(replacement, replacement.string() + ".displaced");
		std::filesystem::create_directory(replacement);
	}
}
unsigned mode(const std::filesystem::path &path) {
	struct stat info{};
	check(::stat(path.c_str(), &info) == 0);
	return info.st_mode & 0777;
}
template <class Operation> void rejects(Operation operation) {
	bool rejected = false;
	try {
		operation();
	} catch (const std::exception &) {
		rejected = true;
	}
	check(rejected);
}
// Each case reports its own FAIL line and the run goes on, so one log shows every case.
void verdict_is(const char *name, const std::string &expected, const std::string &got) {
	if (got != expected) {
		++failures;
		std::cout << "FAIL " << name << ": expected \"" << expected << "\", got \"" << got << "\"\n";
	} else
		std::cout << "ok " << name << "\n";
}
template <class Operation> void refused_with(const char *name, const std::string &expected, Operation operation) {
	std::string got = "no refusal";
	try {
		operation();
	} catch (const std::exception &error) {
		got = error.what();
	}
	verdict_is(name, expected, got);
}
template <class Operation> void provisions(const char *name, Operation operation) {
	try {
		operation();
		std::cout << "ok " << name << "\n";
	} catch (const std::exception &error) {
		++failures;
		std::cout << "FAIL " << name << ": " << error.what() << "\n";
	}
}
void stays_absent(const char *name, const std::filesystem::path &path) {
	if (std::filesystem::exists(path)) {
		++failures;
		std::cout << "FAIL " << name << ": " << path.string() << " was created\n";
	}
}
// A directory of the system another user owns, below ancestors the walk accepts, to be refused by the
// owner rule alone: macOS's /var/at, a service's directory under /var/lib on Linux.
std::optional<std::filesystem::path> foreign_directory(uid_t caller) {
	namespace fs = std::filesystem;
	const auto trusted = [](const fs::path &path) {
		for (auto at = path; ; at = at.parent_path()) {
			struct stat status{};
			if (::stat(at.c_str(), &status) || status.st_uid != 0 || ((status.st_mode & 0022) && !(status.st_mode & S_ISVTX)))
				return false;
			if (at == at.root_path())
				return true;
		}
	};
	for (const char *parent : {"/var", "/var/lib", "/var/spool", "/var/cache", "/var/log", "/usr/local"}) {
		std::error_code error;
		if (!trusted(fs::canonical(parent, error)) || error)
			continue;
		for (const auto &entry : fs::directory_iterator(parent, error)) {
			struct stat status{};
			if (::lstat(entry.path().c_str(), &status) == 0 && S_ISDIR(status.st_mode) && status.st_uid != 0 &&
				status.st_uid != caller && ::access(entry.path().c_str(), R_OK | X_OK) == 0)
				return entry.path();
		}
	}
	return std::nullopt;
}
// What a walk did with `path`: "provisioned", "opened" or its refusal.
std::string provision_verdict(const std::filesystem::path &path) {
	try {
		l::detail::DirectoryProvisioning::run(path, 0700, [](int) {}, ::geteuid()).verify_name();
		return "provisioned";
	} catch (const std::exception &error) {
		return error.what();
	}
}
std::string reader_verdict(const std::filesystem::path &path) {
	try {
		l::detail::RecoveryFile held(l::detail::open_publisher_directory(path, ::geteuid()));
		return "opened";
	} catch (const std::exception &error) {
		return error.what();
	}
}
// One component limit for both walks, counting every component entered, the caller's links' targets
// included: a path provisioning accepts is one the reader opens, at every depth around the limit.
void limit_cases(const std::filesystem::path &root) {
	namespace fs = std::filesystem;
	auto deep = root / "count";
	for (int i = 0; i != 200; ++i)
		deep /= "c";
	std::string chain;
	unsigned accepted = 0, refused = 0, disagreed = 0;
	for (int depth = 1; depth <= 100; ++depth) {
		chain += depth == 1 ? "d" : "/d";
		fs::create_directories(deep / chain / "z");
		const auto link = deep / ("L" + std::to_string(depth));
		fs::create_directory_symlink(chain, link);
		const auto provisioned = provision_verdict(link / "z"), opened = reader_verdict(link / "z");
		if (provisioned == "provisioned" && opened == "opened")
			++accepted;
		else if (provisioned == "managed directory path has too many components" &&
				 opened == "publisher directory has too many components")
			++refused;
		else {
			++disagreed;
			std::cout << "FAIL one limit at link depth " << depth << ": provisioning \"" << provisioned
					  << "\", reader \"" << opened << "\"\n";
		}
	}
	// 200 components, then the caller's link expanding to 100 more, then the store.
	verdict_is("302 components through the caller's link", "managed directory path has too many components",
			   provision_verdict(deep / "L100" / "z"));
	verdict_is("the reader refuses 302 components through the caller's link",
			   "publisher directory has too many components", reader_verdict(deep / "L100" / "z"));
	// The links cross the limit (the test root's own components count too): both walks agree at each.
	if (disagreed || !accepted || !refused) {
		++failures;
		std::cout << "FAIL one limit for both walks: " << accepted << " accepted, " << refused << " refused, "
				  << disagreed << " disagreed\n";
	} else
		std::cout << "ok one limit for both walks (" << accepted << " accepted, " << refused << " refused)\n";
	// A path spelled `L/.` provisions through the caller's leaf link, as the reader opens `L`.
	fs::create_directories(root / "dot" / "real");
	fs::create_directory_symlink("real", root / "dot" / "L");
	verdict_is("the caller's leaf link spelled L/. provisions its target", "provisioned",
			   provision_verdict(root / "dot" / "L" / "."));
	verdict_is("the reader opens the caller's leaf link", "opened", reader_verdict(root / "dot" / "L"));
}
void walk_cases(const std::filesystem::path &root) {
	namespace fs = std::filesystem;
	using fs::perms;
	const auto physical = fs::canonical(root);
	auto component = [](const fs::path &path) { return "managed directory component " + path.string(); };
	// The caller's own links are followed, as a symlinked HOME: at the first component of a relative
	// path (the walk resolves it below the working directory) and in the middle. The leaf is never one.
	const auto first = root / "first";
	fs::create_directories(first / "real");
	fs::create_directory_symlink("real", first / "link");
	const auto working = fs::current_path();
	fs::current_path(first);
	provisions("caller's link at the first component", [&] {
		l::provision_directory("link/a", 0700).verify_name();
		check(fs::is_directory(first / "real" / "a") && mode(first / "real" / "a") == 0700);
	});
	fs::current_path(working);
	fs::create_directories(root / "middle" / "real");
	fs::create_directory_symlink("real", root / "middle" / "link");
	provisions("caller's link at a middle component", [&] {
		l::provision_directory(root / "middle" / "link" / "a" / "b", 0700).verify_name();
		check(fs::is_directory(root / "middle" / "real" / "a" / "b") && mode(root / "middle" / "real" / "a") == 0700);
	});
	// One rule with the reader core's trust check: the store provisioned there is one it opens.
	provisions("the reader opens the store below the caller's link", [&] {
		const auto store = root / "middle" / "link" / "a" / "b";
		l::detail::RecoveryFile held(l::detail::open_publisher_directory(store, ::geteuid()));
		struct stat opened{}, expected{};
		check(::fstat(held.fd, &opened) == 0 && ::stat((root / "middle" / "real" / "a" / "b").c_str(), &expected) == 0);
		check(opened.st_dev == expected.st_dev && opened.st_ino == expected.st_ino);
	});
	refused_with("link at the last component", component(physical / "middle" / "link") + " is a symbolic link",
				 [&] { l::provision_directory(root / "middle" / "link", 0700); });
	refused_with("link at the last component, trailing slash",
				 component(physical / "middle" / "link") + " is a symbolic link",
				 [&] { l::provision_directory((root / "middle" / "link").string() + "/", 0700); });
	// A middle component others may write in, by other or by group (umask 002's 0775); a followed link's
	// target is entered under the same rule.
	fs::create_directories(root / "open");
	fs::permissions(root / "open", perms::all);
	refused_with("other-writable middle component",
				 component(physical / "open") + " is group- or other-writable (mode 0777)",
				 [&] { l::provision_directory(root / "open" / "a", 0700); });
	fs::create_directories(root / "group");
	fs::permissions(root / "group", perms::owner_all | perms::group_all | perms::others_read | perms::others_exec);
	refused_with("group-writable middle component",
				 component(physical / "group") + " is group- or other-writable (mode 0775)",
				 [&] { l::provision_directory(root / "group" / "a", 0700); });
	fs::create_directory_symlink("open", root / "to-open");
	refused_with("caller's link to an other-writable directory",
				 component(physical / "open") + " is group- or other-writable (mode 0777)",
				 [&] { l::provision_directory(root / "to-open" / "a", 0700); });
	fs::create_directories(root / "group-store" / "s");
	fs::permissions(root / "group-store", perms::owner_all | perms::group_all | perms::others_read | perms::others_exec);
	refused_with("the reader refuses a store below a group-writable ancestor",
				 "publisher directory has untrusted ancestry: " + (physical / "group-store").string() +
					 " is group- or other-writable (mode 0775)",
				 [&] { l::detail::RecoveryFile held(l::detail::open_publisher_directory(root / "group-store" / "s", ::geteuid())); });
	stays_absent("other-writable middle component", root / "open" / "a");
	stays_absent("group-writable middle component", root / "group" / "a");
	// A relative path is walked from `/`, so the working directory's ancestors are checked as well.
	fs::create_directories(root / "open" / "inner" / "s");
	fs::permissions(root / "open" / "inner", perms::owner_all);
	fs::current_path(root / "open" / "inner");
	refused_with("relative path below an other-writable ancestor",
				 component(physical / "open") + " is group- or other-writable (mode 0777)",
				 [&] { l::provision_directory("a", 0700); });
	refused_with("the reader refuses a relative store below an other-writable ancestor",
				 "publisher directory has untrusted ancestry: " + (physical / "open").string() +
					 " is group- or other-writable (mode 0777)",
				 [&] { l::detail::RecoveryFile held(l::detail::open_publisher_directory("s", ::geteuid())); });
	fs::current_path(working);
	stays_absent("relative path below an other-writable ancestor", root / "open" / "inner" / "a");
	// A link's `..` is named as the reader names it: the directory it reaches, not the spelling.
	fs::create_directories(root / "climb" / "in");
	fs::create_directory_symlink("../../open", root / "climb" / "in" / "up");
	refused_with("caller's link climbing into an other-writable directory",
				 component(physical / "open") + " is group- or other-writable (mode 0777)",
				 [&] { l::provision_directory(root / "climb" / "in" / "up" / "a", 0700); });
	refused_with("the reader refuses the link climbing into an other-writable directory",
				 "publisher directory has untrusted ancestry: " + (physical / "open").string() +
					 " is group- or other-writable (mode 0777)",
				 [&] { l::detail::RecoveryFile held(l::detail::open_publisher_directory(root / "climb" / "in" / "up" / "inner", ::geteuid())); });
	limit_cases(root);
	// Another user's directory or link: the rule by value, then the walk on a directory of the system's
	// (macOS's /var/at) and, as root, on ones it gives away.
	const uid_t caller = ::geteuid(), other = caller == 4242 ? 4243 : 4242;
	const auto owned_by = [&](const char *what) {
		return std::string(what) + "owned by uid " + std::to_string(other) + ", not the caller (uid " +
			   std::to_string(caller) + ") or root";
	};
	struct stat planted{};
	planted.st_mode = S_IFLNK | 0755;
	planted.st_uid = other;
	refused_with("rule: another user's link", owned_by("is a symbolic link "), [&] {
		if (auto reason = l::detail::link_refusal(planted, caller); !reason.empty())
			throw std::runtime_error(reason);
	});
	for (const uid_t owner : {caller, uid_t(0)}) {
		planted.st_uid = owner;
		provisions(owner ? "rule: the caller's link" : "rule: root's link", [&] {
			check(l::detail::link_refusal(planted, caller).empty());
		});
	}
	if (const auto found = foreign_directory(caller)) {
		const auto named = fs::canonical(*found);
		struct stat status{};
		check(::stat(named.c_str(), &status) == 0);
		refused_with("another user's directory of the system",
					 component(named) + " is owned by uid " + std::to_string(status.st_uid) + ", not the caller (uid " +
						 std::to_string(caller) + ") or root",
					 [&] { l::provision_directory(*found / ("detent-walk-" + std::to_string(::getpid())), 0700); });
	} else
		std::cout << "skip another user's directory of the system: none found\n";
	if (caller == 0) {
		fs::create_directories(root / "foreign");
		check(::chown((root / "foreign").c_str(), other, other) == 0);
		refused_with("foreign-owned middle component", component(physical / "foreign") + " " + owned_by("is "),
					 [&] { l::provision_directory(root / "foreign" / "a", 0700); });
		fs::create_directory_symlink("real", root / "middle" / "foreign-link");
		check(::lchown((root / "middle" / "foreign-link").c_str(), other, other) == 0);
		refused_with("foreign-owned link", component(physical / "middle" / "foreign-link") + " " +
											   owned_by("is a symbolic link "),
					 [&] { l::provision_directory(root / "middle" / "foreign-link" / "c", 0700); });
		stays_absent("foreign-owned link", root / "middle" / "real" / "c");
	} else
		std::cout << "skip foreign-owned middle component and link: needs root to chown\n";
	// The attacker's own case without root: the caller's link in the system's sticky /tmp, walked as
	// another user, is a link that user does not own.
	const auto shared = fs::canonical("/tmp");
	struct stat shared_status{};
	if (caller != 0 && ::stat(shared.c_str(), &shared_status) == 0 && shared_status.st_uid == 0 &&
		(shared_status.st_mode & S_ISVTX)) {
		const auto planted_link = shared / ("detent-walk-link-" + std::to_string(::getpid()));
		fs::create_directories(root / "planted");
		fs::create_directory_symlink(root / "planted", planted_link);
		const auto planted_by_caller = "is a symbolic link owned by uid " + std::to_string(caller) + ", not the caller (uid " +
									   std::to_string(other) + ") or root";
		refused_with("another user's link, walked as its victim", component(planted_link) + " " + planted_by_caller, [&] {
			l::detail::DirectoryProvisioning::run(planted_link / "a", 0700, synchronize, other);
		});
		refused_with("the reader refuses another user's link",
					 "publisher directory has an untrusted alias: " + planted_link.string() + " " + planted_by_caller,
					 [&] { l::detail::RecoveryFile held(l::detail::open_publisher_directory(planted_link / "a", other)); });
		fs::remove(planted_link);
		stays_absent("another user's link, walked as its victim", root / "planted" / "a");
	} else
		std::cout << "skip another user's link, walked as its victim: needs a non-root caller and a root-owned sticky /tmp\n";
	// Compliant trees still provision: an existing private tree, a sticky shared ancestor, and the
	// system's temporary directory (macOS reaches it through its root-owned /var link).
	fs::create_directories(root / "tree" / "a" / "b");
	fs::permissions(root / "tree" / "a", perms::owner_all | perms::group_read | perms::group_exec |
										 perms::others_read | perms::others_exec);
	provisions("existing compliant tree", [&] {
		l::provision_directory(root / "tree" / "a" / "b" / "c", 0700).verify_name();
		check(mode(root / "tree" / "a" / "b" / "c") == 0700);
	});
	fs::create_directories(root / "sticky");
	fs::permissions(root / "sticky", perms::all | perms::sticky_bit);
	provisions("sticky shared ancestor", [&] { l::provision_directory(root / "sticky" / "a", 0700).verify_name(); });
	provisions("the reader opens a store below a sticky ancestor", [&] {
		l::detail::RecoveryFile held(l::detail::open_publisher_directory(root / "sticky" / "a", ::geteuid()));
		struct stat opened{}, expected{};
		check(::fstat(held.fd, &opened) == 0 && ::stat((root / "sticky" / "a").c_str(), &expected) == 0);
		check(opened.st_dev == expected.st_dev && opened.st_ino == expected.st_ino);
	});
	refused_with("the reader refuses a sticky store", "publisher directory is group- or other-writable",
				 [&] { l::detail::RecoveryFile held(l::detail::open_publisher_directory(root / "sticky", ::geteuid())); });
	const auto temporary = fs::temp_directory_path() / ("detent-walk-" + std::to_string(::getpid()));
	provisions("system temporary directory", [&] { l::provision_directory(temporary / "a", 0700).verify_name(); });
	fs::remove_all(temporary);
	// A2: a component swapped between two walks, and during one after its parent is held, for a link to
	// a directory others may write in: the walk enters what the link names and refuses it.
	const auto swap = root / "swap";
	provisions("swap: first walk", [&] { l::provision_directory(swap / "a" / "b", 0700); });
	fs::rename(swap / "a", swap / "a.real");
	fs::create_directory(swap / "open");
	fs::permissions(swap / "open", perms::all);
	fs::create_directory_symlink("open", swap / "a");
	refused_with("swap between walks", component(physical / "swap" / "open") + " is group- or other-writable (mode 0777)",
				 [&] { l::provision_directory(swap / "a" / "b", 0700); });
	stays_absent("swap between walks", swap / "open" / "b");
	const auto race = root / "race";
	fs::create_directories(race / "a" / "b");
	fs::create_directory(race / "open");
	fs::permissions(race / "open", perms::all);
	swap_parent = race;
	swap_name = "a";
	swap_target = "open";
	refused_with("swap during the walk", component(physical / "race" / "open") + " is group- or other-writable (mode 0777)",
				 [&] { l::detail::DirectoryProvisioning::run(race / "a" / "b" / "c", 0700, synchronize, ::geteuid()); });
	check(swap_parent.empty());
	stays_absent("swap during the walk", race / "a.real" / "b" / "c");
	stays_absent("swap during the walk", race / "open" / "b");
}
} // namespace
int main() {
	try {
		const auto root = std::filesystem::current_path() / ".scratch" /
						  ("directory-provisioning-" + std::to_string(::getpid()));
		std::filesystem::create_directories(root);
		std::filesystem::permissions(root, std::filesystem::perms::owner_all);
		const auto nested = root / "reference" / "a" / "b";
		auto reference = l::detail::DirectoryProvisioning::run(nested, 0700, synchronize, ::geteuid());
		reference.verify_name();
		check(mode(nested) == 0700 && mode(nested.parent_path()) == 0700);
		const auto barriers = calls;
		check(barriers >= 6);
		for (unsigned index = 1; index <= barriers; ++index) {
			calls = 0;
			fail_at = index;
			const auto candidate = root / ("failure-" + std::to_string(index)) / "a" / "b";
			rejects([&] { l::detail::DirectoryProvisioning::run(candidate, 0700, synchronize, ::geteuid()); });
			check(calls == index);
			fail_at = 0;
			auto retried = l::provision_directory(candidate, 0700);
			retried.verify_name();
			check(mode(candidate) == 0700);
		}
		const auto existing = root / "existing";
		std::filesystem::create_directory(existing);
		std::filesystem::permissions(existing, std::filesystem::perms::owner_all |
												   std::filesystem::perms::group_read |
												   std::filesystem::perms::group_exec);
		auto retained = l::provision_directory(existing, 0755);
		check(mode(existing) == 0750);
		std::filesystem::create_directory_symlink(existing, root / "link");
		rejects([&] { l::provision_directory(root / "link", 0700); });
		rejects([&] { l::provision_directory((root / "link").string() + "/", 0700); });
		std::filesystem::rename(existing, root / "displaced");
		std::filesystem::create_directory(existing);
		rejects([&] { retained.verify_name(); });
		walk_cases(root);
		calls = 0;
		replacement = root / "replaced" / "a" / "b";
		replace_at = barriers;
		rejects([&] { l::detail::DirectoryProvisioning::run(replacement, 0700, synchronize, ::geteuid()); });
		check(calls == barriers);
		replace_at = 0;
		std::filesystem::remove_all(root);
		if (failures) {
			std::cerr << failures << " provisioning walk case(s) failed\n";
			return 1;
		}
		std::cout << "nested provisioning, " << barriers
				  << " barrier failure/retry schedules, "
					 "existing modes, final symlink, walk refusals and replacement rejection passed\n";
	} catch (const std::exception &error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}

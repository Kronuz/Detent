#include "directory_internal.hh"
#include <filesystem>
#include <iostream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

namespace l = detent::local;
namespace {
unsigned calls = 0, fail_at = 0, replace_at = 0, failures = 0;
std::filesystem::path replacement;
// When set, the barrier on the directory `swap_parent` swaps its entry `swap_name` for a link, once.
std::filesystem::path swap_parent, swap_name;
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
			std::filesystem::create_directory_symlink(swap_name.string() + ".real", entry);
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
// Each refusal case reports its own FAIL line and the run goes on, so one log shows every case.
template <class Operation> void refused_with(const char *name, const std::string &expected, Operation operation) {
	std::string got = "no refusal";
	try {
		operation();
	} catch (const std::exception &error) {
		got = error.what();
	}
	if (got != expected) {
		++failures;
		std::cout << "FAIL " << name << ": expected \"" << expected << "\", got \"" << got << "\"\n";
	} else
		std::cout << "ok " << name << "\n";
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
void walk_cases(const std::filesystem::path &root) {
	namespace fs = std::filesystem;
	using fs::perms;
	const auto physical = fs::canonical(root);
	auto component = [](const fs::path &path) { return "managed directory component " + path.string(); };
	// A link at the first component of a relative path, the walk starting at the working directory.
	const auto first = root / "first";
	fs::create_directories(first / "real");
	fs::create_directory_symlink("real", first / "link");
	const auto working = fs::current_path();
	fs::current_path(first);
	refused_with("link at the first component", component("link") + " is a symbolic link",
				 [] { l::provision_directory("link/a", 0700); });
	fs::current_path(working);
	stays_absent("link at the first component", first / "real" / "a");
	// A link in the middle, and as the last component (with and without a trailing slash).
	fs::create_directories(root / "middle" / "real");
	fs::create_directory_symlink("real", root / "middle" / "link");
	refused_with("link at a middle component", component(physical / "middle" / "link") + " is a symbolic link",
				 [&] { l::provision_directory(root / "middle" / "link" / "a" / "b", 0700); });
	stays_absent("link at a middle component", root / "middle" / "real" / "a");
	refused_with("link at the last component", component(physical / "middle" / "link") + " is a symbolic link",
				 [&] { l::provision_directory(root / "middle" / "link", 0700); });
	refused_with("link at the last component, trailing slash",
				 component(physical / "middle" / "link") + " is a symbolic link",
				 [&] { l::provision_directory((root / "middle" / "link").string() + "/", 0700); });
	// A middle component others may write in, by other or by group; one owned by another user.
	fs::create_directories(root / "open");
	fs::permissions(root / "open", perms::all);
	refused_with("other-writable middle component",
				 component(physical / "open") + " is group- or other-writable (mode 0777)",
				 [&] { l::provision_directory(root / "open" / "a", 0700); });
	fs::create_directories(root / "group");
	fs::permissions(root / "group", perms::owner_all | perms::group_all);
	refused_with("group-writable middle component",
				 component(physical / "group") + " is group- or other-writable (mode 0770)",
				 [&] { l::provision_directory(root / "group" / "a", 0700); });
	stays_absent("other-writable middle component", root / "open" / "a");
	stays_absent("group-writable middle component", root / "group" / "a");
	if (::geteuid() == 0) {
		fs::create_directories(root / "foreign");
		check(::chown((root / "foreign").c_str(), 4242, 4242) == 0);
		refused_with("foreign-owned middle component",
					 component(physical / "foreign") + " is owned by uid 4242, not the caller (uid 0) or root",
					 [&] { l::provision_directory(root / "foreign" / "a", 0700); });
	} else
		std::cout << "skip foreign-owned middle component: needs root to chown; the writable cases cover it\n";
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
	refused_with("sticky shared leaf", component(physical / "sticky") + " is group- or other-writable (mode 1777)",
				 [&] { l::provision_directory(root / "sticky", 0700); });
	const auto temporary = fs::temp_directory_path() / ("detent-walk-" + std::to_string(::getpid()));
	provisions("system temporary directory", [&] { l::provision_directory(temporary / "a", 0700).verify_name(); });
	fs::remove_all(temporary);
	// A2: a component swapped for a link between two walks, and during one, after its parent is held.
	const auto swap = root / "swap";
	provisions("swap: first walk", [&] { l::provision_directory(swap / "a" / "b", 0700); });
	fs::rename(swap / "a", swap / "a.real");
	fs::create_directory_symlink("a.real", swap / "a");
	refused_with("swap between walks", component(physical / "swap" / "a") + " is a symbolic link",
				 [&] { l::provision_directory(swap / "a" / "b", 0700); });
	const auto race = root / "race";
	fs::create_directories(race / "a" / "b");
	swap_parent = race;
	swap_name = "a";
	refused_with("swap during the walk", component(physical / "race" / "a") + " is a symbolic link",
				 [&] { l::detail::DirectoryProvisioning::run(race / "a" / "b" / "c", 0700, synchronize); });
	check(swap_parent.empty());
	stays_absent("swap during the walk", race / "a.real" / "b" / "c");
}
} // namespace
int main() {
	try {
		const auto root = std::filesystem::current_path() / ".scratch" /
						  ("directory-provisioning-" + std::to_string(::getpid()));
		std::filesystem::create_directories(root);
		std::filesystem::permissions(root, std::filesystem::perms::owner_all);
		const auto nested = root / "reference" / "a" / "b";
		auto reference = l::detail::DirectoryProvisioning::run(nested, 0700, synchronize);
		reference.verify_name();
		check(mode(nested) == 0700 && mode(nested.parent_path()) == 0700);
		const auto barriers = calls;
		check(barriers >= 6);
		for (unsigned index = 1; index <= barriers; ++index) {
			calls = 0;
			fail_at = index;
			const auto candidate = root / ("failure-" + std::to_string(index)) / "a" / "b";
			rejects([&] { l::detail::DirectoryProvisioning::run(candidate, 0700, synchronize); });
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
		rejects([&] { l::detail::DirectoryProvisioning::run(replacement, 0700, synchronize); });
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

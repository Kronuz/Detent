#pragma once
#include "detent/config_trust_internal.hh"
#include <cstddef>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <optional>
#include <string>
#include <sys/stat.h>
#include <sys/types.h>

// The rule a walk to a store applies to each directory and link on its way, OpenSSH's StrictModes
// (D282, docs/mechanisms/directory-provisioning.md). Each returns the refusal's reason, empty when the
// rule holds; `owner` is the store's owner: the caller, for provisioning.
namespace detent::local::detail {
inline std::string not_owner(const char *what, uid_t uid, uid_t owner) {
	return std::string(what) + "owned by uid " + std::to_string(uid) + ", not the caller (uid " +
		   std::to_string(owner) + ") or root";
}
// A directory: `owner`'s or root's, writable by no one else unless sticky (where others can neither
// rename nor remove what they do not own), and no access control list grant beyond its mode.
inline std::string directory_refusal(int descriptor, const struct stat &status, uid_t owner) {
	if (!S_ISDIR(status.st_mode))
		return "is not a directory";
	if (status.st_uid != 0 && status.st_uid != owner)
		return not_owner("is ", status.st_uid, owner);
	if ((status.st_mode & 0022) && !(status.st_mode & S_ISVTX)) {
		char mode[8];
		std::snprintf(mode, sizeof mode, "%04o", unsigned(status.st_mode & 07777));
		return std::string("is group- or other-writable (mode ") + mode + ")";
	}
	if (!internal::acceptable_acl(descriptor, internal::AclPolicy::DenialsAllowed))
		return "has an access control list that grants beyond its mode";
	return {};
}
// A link in a directory the rule accepted: followed when `owner` or root made it (a symlinked HOME, the
// system's aliases); its target is walked under the same rule.
inline std::string link_refusal(const struct stat &link, uid_t owner) {
	if (link.st_uid != 0 && link.st_uid != owner)
		return not_owner("is a symbolic link ", link.st_uid, owner);
	return {};
}
// The components a walk still enters from `/`: the path's, then each followed link's target before the
// rest. One limit for both walks: at most 256 components taken in all, links' targets, `.` and `..`
// included, and at most 40 links followed.
class WalkComponents {
  public:
	static constexpr std::size_t most_components = 256;
	static constexpr unsigned most_links = 40;
	// Queues `target`'s components before the rest; false when the walk would take too many.
	bool prepend(const std::filesystem::path &target) {
		std::deque<std::filesystem::path> parts;
		for (const auto &part : target.relative_path())
			if (!part.empty())
				parts.push_back(part);
		if (taken_ + pending_.size() + parts.size() > most_components)
			return false;
		pending_.insert(pending_.begin(), parts.begin(), parts.end());
		return true;
	}
	bool empty() const { return pending_.empty(); }
	// The next component, counted; nullopt past the limit (a component taken again counts again).
	std::optional<std::filesystem::path> take() {
		if (pending_.empty() || taken_ == most_components)
			return std::nullopt;
		++taken_;
		auto part = std::move(pending_.front());
		pending_.pop_front();
		return part;
	}
	// Queues a taken component to be taken again (it was replaced while it was opened).
	void again(std::filesystem::path part) { pending_.push_front(std::move(part)); }
	// Counts a link followed; false past the limit.
	bool follow() { return ++links_ <= most_links; }

  private:
	std::deque<std::filesystem::path> pending_;
	std::size_t taken_ = 0;
	unsigned links_ = 0;
};
} // namespace detent::local::detail

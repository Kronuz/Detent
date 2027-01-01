#pragma once
#include "detent/config_trust_internal.hh"
#include <cstdio>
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
} // namespace detent::local::detail

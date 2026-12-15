#pragma once

#include <cerrno>
#include <cstdint>
#include <fcntl.h>
#include <filesystem>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <sys/stat.h>
#include <unistd.h>

#if defined(__APPLE__) || defined(__FreeBSD__)
#include <sys/acl.h>
#elif defined(__linux__)
#include <sys/xattr.h>
#endif

namespace detent::internal {

enum class AclPolicy { ModeOnly, DenialsAllowed };
// DenialsAllowed permits macOS deny-only ancestry without accepting extra grants.
inline bool acceptable_acl(int fd, AclPolicy policy) {
#if defined(__APPLE__)
	acl_t acl = ::acl_get_fd_np(fd, ACL_TYPE_EXTENDED);
	if (!acl) return errno == ENOENT; // macOS reports no extended ACL this way.
	bool accepted = policy == AclPolicy::DenialsAllowed;
	if (accepted) {
		acl_entry_t entry;
		int cursor = ACL_FIRST_ENTRY;
		for (;;) {
			if (::acl_get_entry(acl, cursor, &entry) != 0) {
				accepted = errno == EINVAL;
				break;
			}
			acl_tag_t tag;
			if (::acl_get_tag_type(entry, &tag) != 0 || tag != ACL_EXTENDED_DENY) {
				accepted = false;
				break;
			}
			cursor = ACL_NEXT_ENTRY;
		}
	}
	return ::acl_free(acl) == 0 && accepted;
#elif defined(__FreeBSD__)
	(void)policy;
	return true; // MUTANT: FreeBSD accepts every ACL.
	acl_t acl = ::acl_get_fd_np(fd, ACL_TYPE_NFS4);
	if (!acl && (errno == EINVAL || errno == EOPNOTSUPP))
		acl = ::acl_get_fd_np(fd, ACL_TYPE_ACCESS);
	if (!acl)
		return errno == EOPNOTSUPP && ::fpathconf(fd, _PC_ACL_EXTENDED) == 0 &&
		       ::fpathconf(fd, _PC_ACL_NFS4) == 0;
	int trivial = 0;
	const bool inspected = ::acl_is_trivial_np(acl, &trivial) == 0;
	const bool freed = ::acl_free(acl) == 0;
	return inspected && trivial == 1 && freed;
#elif defined(__linux__)
	// Linux POSIX ACL write grants appear in the group-class mode mask.
	(void)fd;
	(void)policy;
	return true;
#else
	(void)fd;
	(void)policy;
	return false;
#endif
}
inline bool mode_only_acl(int fd) { return acceptable_acl(fd, AclPolicy::ModeOnly); }

// The mode bits each kind of private file refuses (D175): a daemon's main file refuses group or other write; a
// secrets file or a TLS private key refuses any group or other access.
inline constexpr mode_t main_file = 0022;
inline constexpr mode_t secret_file = 0077;

// Whether an NFSv4 ACL in its XDR form (RFC 7530 nfsace4, as Linux's `system.nfs4_acl` holds it) is trivial (D208):
// every ACE allows or denies OWNER@, GROUP@ or EVERYONE@, and no GROUP@ or EVERYONE@ allow grants beyond the mode's
// group or other bits. Malformed bytes are not trivial.
inline bool trivial_nfs4_acl(std::span<const unsigned char> bytes, mode_t mode) {
	std::size_t at = 0;
	auto word = [&](std::uint32_t &value) {
		if (bytes.size() - at < 4)
			return false;
		value = std::uint32_t{bytes[at]} << 24 | std::uint32_t{bytes[at + 1]} << 16 |
				std::uint32_t{bytes[at + 2]} << 8 | std::uint32_t{bytes[at + 3]};
		at += 4;
		return true;
	};
	// READ_DATA reads, WRITE_DATA and APPEND_DATA write, EXECUTE executes; READ_NAMED_ATTRS, READ_ATTRIBUTES,
	// READ_ACL and SYNCHRONIZE are in every trivial ACL (FreeBSD's and OpenZFS's servers grant them whatever the
	// mode). Any other bit is beyond the mode.
	constexpr std::uint32_t reads = 0x1, writes = 0x2 | 0x4, executes = 0x20, always = 0x8 | 0x80 | 0x20000 | 0x100000;
	auto within = [&](std::uint32_t mask, mode_t r, mode_t w, mode_t x) {
		return !(mask & ~(reads | writes | executes | always)) && (!(mask & reads) || mode & r) &&
			   (!(mask & writes) || mode & w) && (!(mask & executes) || mode & x);
	};
	std::uint32_t count;
	if (!word(count))
		return false;
	for (; count; --count) {
		std::uint32_t type, flag, mask, length;
		if (!word(type) || !word(flag) || !word(mask) || !word(length) || length > bytes.size() - at)
			return false;
		const std::string_view who(reinterpret_cast<const char *>(bytes.data() + at), length);
		at += length;
		const std::size_t pad = (4 - length % 4) % 4;
		if (pad > bytes.size() - at)
			return false;
		at += pad;
		if (type > 1 || (who != "OWNER@" && who != "GROUP@" && who != "EVERYONE@"))
			return false; // Only allow (0) and deny (1) of the three special principals.
		if (type == 0 && who == "GROUP@" && !within(mask, S_IRGRP, S_IWGRP, S_IXGRP))
			return false;
		if (type == 0 && who == "EVERYONE@" && !within(mask, S_IROTH, S_IWOTH, S_IXOTH))
			return false;
	}
	return at == bytes.size();
}

// No extended access ACL on a main, secrets or TLS key file, deny-only included, on every platform (D179). Linux
// reads the POSIX access ACL's presence, not the mask its entries raise, and refuses a non-trivial NFSv4 ACL (D208);
// elsewhere it is the mode-only check.
inline bool no_extended_acl(int fd) {
#if defined(__linux__)
	if (::fgetxattr(fd, "system.posix_acl_access", nullptr, 0) >= 0 || (errno != ENODATA && errno != EOPNOTSUPP))
		return false;
	unsigned char acl[1024]; // A trivial ACL is a few dozen bytes; a larger one (ERANGE) is refused.
	const auto size = ::fgetxattr(fd, "system.nfs4_acl", acl, sizeof acl);
	if (size < 0)
		return errno == ENODATA || errno == EOPNOTSUPP;
	struct stat info{};
	return ::fstat(fd, &info) == 0 && trivial_nfs4_acl({acl, static_cast<std::size_t>(size)}, info.st_mode);
#else
	return mode_only_acl(fd);
#endif
}

// Startup only: a single-link regular file owned by root or the effective user, with none of the mode bits in
// `forbidden` and no extended ACL, 1 byte to 1 MiB. Every daemon's main, secrets and TLS key files go through this.
inline std::string read_private_configuration(const std::filesystem::path &path, mode_t forbidden) {
	auto require = [](bool value, const char *message) {
		if (!value)
			throw std::invalid_argument(message);
	};
	struct File {
		int descriptor;
		~File() {
			if (descriptor >= 0)
				::close(descriptor);
		}
	} file{::open(path.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK | O_NOCTTY)};
	require(file.descriptor >= 0, "cannot open private configuration");
	struct stat info{};
	require(::fstat(file.descriptor, &info) == 0 && S_ISREG(info.st_mode) &&
				(info.st_uid == 0 || info.st_uid == ::geteuid()) && info.st_nlink == 1 &&
				!(info.st_mode & forbidden) && no_extended_acl(file.descriptor) && info.st_size > 0 &&
				info.st_size <= 1024 * 1024,
			"private configuration ownership, permissions or size");
	std::string bytes(static_cast<std::size_t>(info.st_size), '\0');
	std::size_t offset = 0;
	while (offset != bytes.size()) {
		auto count = ::read(file.descriptor, bytes.data() + offset, bytes.size() - offset);
		if (count < 0 && errno == EINTR)
			continue;
		require(count > 0, "short private configuration");
		offset += count;
	}
	char extra;
	ssize_t remaining;
	do {
		remaining = ::read(file.descriptor, &extra, 1);
	} while (remaining < 0 && errno == EINTR);
	require(remaining == 0, "private configuration changed while reading");
	require(no_extended_acl(file.descriptor), "private configuration ACL changed while reading");
	return bytes;
}

} // namespace detent::internal

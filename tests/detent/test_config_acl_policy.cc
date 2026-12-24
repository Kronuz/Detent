#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#if defined(__FreeBSD__)
#include <sys/acl.h>
namespace {
int nfs_error = EOPNOTSUPP, access_error = EOPNOTSUPP;
long extended = 0, nfs4 = 0;
unsigned queries = 0;
acl_t failed_acl(int, acl_type_t type) {
	errno = type == ACL_TYPE_NFS4 ? nfs_error : access_error;
	return nullptr;
}
long capability(int, int name) {
	++queries;
	errno = 0;
	return name == _PC_ACL_EXTENDED ? extended : nfs4;
}
}
#define acl_get_fd_np failed_acl
#define fpathconf capability
#include "detent/config_trust_internal.hh"
#undef fpathconf
#undef acl_get_fd_np
#elif defined(__linux__)
#include <sys/xattr.h>
namespace {
// The attributes a mocked descriptor carries: an absent one fails with its errno.
int posix_error = EOPNOTSUPP, nfs4_error = EOPNOTSUPP;
std::vector<unsigned char> nfs4_value;
ssize_t mocked_xattr(int, const char *name, void *value, size_t size) {
	const bool nfs4_name = std::string_view(name) == "system.nfs4_acl";
	if (nfs4_name && !nfs4_error) {
		if (size < nfs4_value.size())
			return errno = ERANGE, -1;
		std::memcpy(value, nfs4_value.data(), nfs4_value.size());
		return static_cast<ssize_t>(nfs4_value.size());
	}
	errno = nfs4_name ? nfs4_error : posix_error;
	return errno ? -1 : 0;
}
}
#define fgetxattr mocked_xattr
#include "detent/config_trust_internal.hh"
#undef fgetxattr
#else
#include "detent/config_trust_internal.hh"
#endif

namespace {
int failures = 0;
void check(bool value, const char *what) {
	if (!value) {
		std::printf("FAIL %s\n", what);
		++failures;
	}
}

// One nfsace4 as nfs4_getfacl prints it ("A::OWNER@:rwatTcCy"), XDR-encoded as Linux's system.nfs4_acl carries it.
struct Ace {
	char type;
	std::string_view who, mask;
	std::uint32_t flag = 0; // 0x40: ACE_IDENTIFIER_GROUP, which servers set on GROUP@
};
std::uint32_t mask_of(std::string_view letters) {
	std::uint32_t mask = 0;
	for (const char letter : letters) {
		switch (letter) {
		case 'r': mask |= 0x1; break;
		case 'w': mask |= 0x2; break;
		case 'a': mask |= 0x4; break;
		case 'n': mask |= 0x8; break;
		case 'N': mask |= 0x10; break;
		case 'x': mask |= 0x20; break;
		case 'D': mask |= 0x40; break;
		case 't': mask |= 0x80; break;
		case 'T': mask |= 0x100; break;
		case 'd': mask |= 0x10000; break;
		case 'c': mask |= 0x20000; break;
		case 'C': mask |= 0x40000; break;
		case 'o': mask |= 0x80000; break;
		case 'y': mask |= 0x100000; break;
		default: throw std::invalid_argument("mask letter");
		}
	}
	return mask;
}
std::vector<unsigned char> encode(std::initializer_list<Ace> aces) {
	std::vector<unsigned char> out;
	auto word = [&](std::uint32_t value) {
		for (int shift = 24; shift >= 0; shift -= 8)
			out.push_back(static_cast<unsigned char>(value >> shift));
	};
	word(static_cast<std::uint32_t>(aces.size()));
	for (const auto &ace : aces) {
		word(ace.type == 'A' ? 0 : ace.type == 'D' ? 1 : ace.type == 'U' ? 2 : 3);
		word(ace.flag);
		word(mask_of(ace.mask));
		word(static_cast<std::uint32_t>(ace.who.size()));
		out.insert(out.end(), ace.who.begin(), ace.who.end());
		out.resize(out.size() + (4 - ace.who.size() % 4) % 4);
	}
	return out;
}
bool trivial(const std::vector<unsigned char> &acl, mode_t mode) {
	return detent::internal::trivial_nfs4_acl(acl, mode);
}

// The client ACLs of probe job 261209-053034-0c0cb0 (knfsd NFSv4.2 export, nfs4_getfacl on the client); E is B's.
const auto case_a = encode({{'A', "OWNER@", "rwatTcCy"}, {'A', "GROUP@", "rtcy"}, {'A', "EVERYONE@", "rtcy"}});
const auto case_b = encode({{'A', "OWNER@", "rwatTcCy"},
							{'A', "2001", "rwatcy"},
							{'A', "GROUP@", "rtcy"},
							{'A', "EVERYONE@", "rtcy"}});
const auto case_c = encode({{'A', "OWNER@", "rwatTcCy"},
							{'A', "2001", "rtcy"},
							{'A', "GROUP@", "rtcy"},
							{'A', "EVERYONE@", "rtcy"}});
const auto case_d = encode({{'A', "OWNER@", "rwatTcCy"}, {'A', "GROUP@", "rwatcy"}, {'A', "EVERYONE@", "rwatcy"}});

void nfs4_cases() {
	// The probe's sizes: 80 bytes for the three special ACEs, 100 with a named one.
	check(case_a.size() == 80 && case_b.size() == 100 && case_c.size() == 100 && case_d.size() == 80, "probe sizes");
	check(trivial(case_a, 0644), "A: trivial at 0644");
	check(!trivial(case_b, 0664), "B and E: a named write ACE");
	check(!trivial(case_c, 0644), "C and F: a named read ACE at 0644");
	check(trivial(case_d, 0666), "D: GROUP@ and EVERYONE@ write at 0666 (the mode check refuses it)");
	check(!trivial(case_d, 0644), "D at 0644: GROUP@ and EVERYONE@ write the mode does not show");
	check(!trivial(case_a, 0600), "A at 0600: GROUP@ and EVERYONE@ read the mode does not show");
	check(!trivial(case_a, 0640), "A at 0640: EVERYONE@ read the mode does not show");
	// A FreeBSD or OpenZFS server's trivial ACL (UFS acl_nfs4_trivial_from_mode, OpenZFS acl_trivial_access_masks):
	// GROUP@ and EVERYONE@ always carry READ_NAMED_ATTRS, whatever the mode; the leg's log shows it at 0644.
	check(trivial(encode({{'A', "OWNER@", "rwatTnNcCoy"}, {'A', "GROUP@", "rtncy", 0x40}, {'A', "EVERYONE@", "rtncy"}}), 0644),
		  "FreeBSD's trivial ACL at 0644");
	check(trivial(encode({{'A', "OWNER@", "rwatTnNcCoy"}, {'A', "GROUP@", "rtncy", 0x40}, {'A', "EVERYONE@", "tncy"}}), 0640),
		  "FreeBSD's trivial ACL at 0640");
	check(trivial(encode({{'A', "OWNER@", "rwatTnNcCoy"}, {'A', "GROUP@", "tncy", 0x40}, {'A', "EVERYONE@", "tncy"}}), 0600),
		  "FreeBSD's trivial ACL at 0600, the secrets file's mode");
	check(!trivial(encode({{'A', "OWNER@", "rwatTnNcCoy"}, {'A', "GROUP@", "rtncy", 0x40}, {'A', "EVERYONE@", "tncy"}}), 0600),
		  "FreeBSD's ACL at 0600 with GROUP@ read");
	check(trivial(encode({{'A', "OWNER@", "rwatTcCy"}}), 0600), "OWNER@ alone at 0600");
	check(trivial(encode({}), 0600), "an empty ACL");
	check(trivial(encode({{'D', "GROUP@", "wa"}, {'A', "OWNER@", "rwatTcCy"}, {'A', "EVERYONE@", "rtcy"}}), 0644),
		  "a deny of a special principal");
	check(!trivial(encode({{'D', "2001", "rwa"}, {'A', "OWNER@", "rwatTcCy"}}), 0600), "a named deny");
	check(!trivial(encode({{'A', "OWNER@", "rwatTcCy"}, {'U', "EVERYONE@", "rwa"}}), 0644), "an audit ACE");
	check(!trivial(encode({{'A', "OWNER@", "rwatTcCy"}, {'A', "GROUP@", "rtcCy"}}), 0644), "GROUP@ WRITE_ACL");
	check(!trivial(encode({{'A', "OWNER@", "rwatTcCy"}, {'A', "EVERYONE@", "rtoy"}}), 0644), "EVERYONE@ WRITE_OWNER");
	check(!trivial(encode({{'A', "OWNER@", "rwatTcCy"}, {'A', "EVERYONE@", "rdtcy"}}), 0644), "EVERYONE@ DELETE");
	check(!trivial(encode({{'A', "OWNER@", "rwatTcCy"}, {'A', "GROUP@", "atcy"}}), 0644), "GROUP@ append");
	check(!trivial(encode({{'A', "OWNER@", "rwatTcCy"}, {'A', "GROUP@", "xtcy"}}), 0644), "GROUP@ execute");
	check(!trivial(encode({{'A', "OWNER@", "rwatTcCy"}, {'A', "AUTHENTICATED@", "rtcy"}}), 0644),
		  "another special principal");
	auto truncated = case_a;
	truncated.pop_back();
	check(!trivial(truncated, 0644), "truncated");
	auto trailing = case_a;
	trailing.push_back(0);
	check(!trivial(trailing, 0644), "trailing bytes");
	auto counted = case_a;
	counted[3] = 4;
	check(!trivial(counted, 0644), "more ACEs counted than encoded");
	auto long_who = case_a;
	long_who[16] = 0xff; // The first ACE's who length: count, type, flag and mask precede it.
	check(!trivial(long_who, 0644), "a who longer than the bytes");
	check(!trivial({}, 0644), "no count");
	auto short_who = encode({{'A', "OWNER@", "rwatTcCy"}});
	short_who.resize(4 + 16 + 2); // count and the ACE's four words, then 2 of its who's 6 bytes
	check(!trivial(short_who, 0600), "a who of 6 bytes with 2 left");
	auto in_pad = encode({{'A', "OWNER@", "rwatTcCy"}, {'A', "GROUP@", "rtcy"}, {'A', "EVERYONE@", "rtcy"}});
	in_pad.resize(4 + 24 + 16 + 6 + 1); // the middle ACE ends inside its 2 bytes of padding
	check(!trivial(in_pad, 0644), "a middle ACE truncated inside its padding");
	check(!trivial(encode({{'A', "OWNER@", "rwatTcCy"}, {'A', "EVERYONE@", "rtTcy"}}), 0644), "EVERYONE@ WRITE_ATTRIBUTES");
}

#if defined(__linux__)
// no_extended_acl on a real descriptor whose attributes the mock supplies.
void linux_cases() {
	char path[] = "acl-policy-XXXXXX";
	const int fd = ::mkstemp(path);
	check(fd >= 0 && ::unlink(path) == 0 && ::fchmod(fd, 0644) == 0, "temporary file");
	using detent::internal::no_extended_acl;
	posix_error = nfs4_error = EOPNOTSUPP;
	check(no_extended_acl(fd), "Linux: no attributes");
	nfs4_error = ENODATA;
	check(no_extended_acl(fd), "Linux: no NFSv4 ACL");
	nfs4_error = 0;
	nfs4_value = case_a;
	check(no_extended_acl(fd), "Linux: the probe's trivial ACL (case A) passes");
	for (const auto *acl : {&case_b, &case_c, &case_d}) {
		nfs4_value = *acl;
		check(!no_extended_acl(fd), "Linux: the probe's ACLs B, C and D are refused at 0644");
	}
	nfs4_value.assign(2048, 0);
	check(!no_extended_acl(fd), "Linux: an ACL larger than the buffer");
	nfs4_error = EIO;
	check(!no_extended_acl(fd), "Linux: an NFSv4 ACL read error");
	nfs4_error = EOPNOTSUPP;
	posix_error = 0;
	check(!no_extended_acl(fd), "Linux: a POSIX access ACL");
	::close(fd);
}
#endif

#if defined(__FreeBSD__)
void freebsd_cases() {
	using namespace detent::internal;
	for (const auto policy : {AclPolicy::ModeOnly, AclPolicy::DenialsAllowed}) {
		for (const int error : {EOPNOTSUPP, EINVAL}) {
			nfs_error = error;
			access_error = EOPNOTSUPP;
			for (const long first : {-1L, 0L, 1L}) {
				for (const long second : {-1L, 0L, 1L}) {
					extended = first;
					nfs4 = second;
					check(acceptable_acl(123, policy) == (first == 0 && second == 0), "FreeBSD capability results");
				}
			}
		}
		for (const int error : {EACCES, ENOMEM, EIO, EBADF, EINVAL}) {
			nfs_error = EOPNOTSUPP;
			access_error = error;
			extended = nfs4 = 0;
			queries = 0;
			check(!acceptable_acl(123, policy) && queries == 0, "FreeBSD access ACL errors");
		}
		for (const int error : {EACCES, ENOMEM, EIO, EBADF}) {
			nfs_error = error;
			access_error = EOPNOTSUPP;
			queries = 0;
			check(!acceptable_acl(123, policy) && queries == 0, "FreeBSD NFSv4 ACL errors");
		}
	}
}
#endif
} // namespace

int main() {
	nfs4_cases();
#if defined(__linux__)
	linux_cases();
#endif
#if defined(__FreeBSD__)
	freebsd_cases();
#endif
	if (failures)
		return 1;
	std::printf("PASS test_config_acl_policy\n");
}

#include "directory_internal.hh"
#include "detent/config_trust_internal.hh"
#include <array>
#include <cerrno>
#include <cstdio>
#include <deque>
#include <fcntl.h>
#include <optional>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <system_error>
#include <unistd.h>
#include <utility>

namespace detent::local {
namespace {
[[noreturn]] void failure(const char *operation) {
	throw std::system_error(errno, std::generic_category(), operation);
}
[[noreturn]] void refuse(const std::filesystem::path &component, const std::string &reason) {
	throw std::runtime_error("managed directory component " + component.string() + " " + reason);
}
struct File {
	int descriptor = -1;
	~File() {
		if (descriptor >= 0)
			::close(descriptor);
	}
};
struct stat inspect(int descriptor) {
	struct stat result{};
	if (::fstat(descriptor, &result))
		failure("inspect provisioned directory");
	return result;
}
DirectoryIdentity identity_of(const struct stat &value) {
	return {std::uint64_t(value.st_dev), std::uint64_t(value.st_ino)};
}
// The walk's rule for every ancestor it enters (docs/mechanisms/directory-provisioning.md): owned by
// the caller or root, no access control list grant beyond its mode, and writable by no one else unless
// sticky, where others cannot rename or remove what they do not own. Empty when it holds.
std::string refusal(int descriptor, const struct stat &status) {
	const auto caller = ::geteuid();
	if (status.st_uid != 0 && status.st_uid != caller)
		return "is owned by uid " + std::to_string(status.st_uid) + ", not the caller (uid " +
			   std::to_string(caller) + ") or root";
	if ((status.st_mode & 0022) && !(status.st_mode & S_ISVTX)) {
		char mode[8];
		std::snprintf(mode, sizeof mode, "%04o", unsigned(status.st_mode & 07777));
		return std::string("is group- or other-writable (mode ") + mode + ")";
	}
	if (!internal::acceptable_acl(descriptor, internal::AclPolicy::DenialsAllowed))
		return "has an access control list that grants beyond its mode";
	return {};
}
// The leaf is its caller's to judge (R2, the store's owner check), by their stricter rule and words.
void enter(int descriptor, const struct stat &status, const std::filesystem::path &component, bool leaf) {
	if (auto reason = leaf ? std::string() : refusal(descriptor, status); !reason.empty())
		refuse(component, reason);
}
int open_anchor(const std::filesystem::path &anchor) {
	const int descriptor = ::open(anchor.empty() ? "." : anchor.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (descriptor < 0)
		failure("open provisioning ancestor");
	return descriptor;
}
bool readonly(int descriptor) {
	struct statvfs status{};
	if (::fstatvfs(descriptor, &status))
		failure("inspect directory filesystem");
	return status.f_flag & ST_RDONLY;
}
void synchronize(int descriptor) {
	int result;
	do {
		result = ::fsync(descriptor);
	} while (result < 0 && errno == EINTR);
	if (result < 0)
		failure("synchronize provisioned directory");
}
} // namespace
ProvisionedDirectory::ProvisionedDirectory(int descriptor, std::filesystem::path path,
										   DirectoryIdentity identity)
	: descriptor_(descriptor), path_(std::move(path)), identity_(identity) {}
ProvisionedDirectory::ProvisionedDirectory(ProvisionedDirectory &&other) noexcept
	: descriptor_(std::exchange(other.descriptor_, -1)), path_(std::move(other.path_)),
	  identity_(other.identity_) {}
ProvisionedDirectory::~ProvisionedDirectory() {
	if (descriptor_ >= 0)
		::close(descriptor_);
}
void ProvisionedDirectory::verify_name() const {
	File named{::open(path_.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC)};
	if (named.descriptor < 0)
		failure("reopen provisioned directory");
	if (identity_of(inspect(named.descriptor)) != identity_ || identity_of(inspect(descriptor_)) != identity_)
		throw std::runtime_error("provisioned directory was replaced");
}
ProvisionedDirectory detail::DirectoryProvisioning::run(const std::filesystem::path &input, unsigned mode,
														Sync sync) {
	if (input.empty() || input.native().size() > 4096 || !sync || (mode & ~0777u) || (mode & 0022) ||
		(mode & 0700) != 0700)
		throw std::invalid_argument("invalid directory provisioning options");
	// Allocate the eventual handoff path before namespace effects.
	auto path = input;
	while (path.filename().empty() && path.has_relative_path())
		path = path.parent_path();
	// Components still to enter, the input's and those of the root-owned links it crosses.
	std::deque<std::filesystem::path> pending;
	auto prepend = [&](const std::filesystem::path &target) {
		std::deque<std::filesystem::path> parts;
		for (const auto &part : target.relative_path())
			if (!part.empty())
				parts.push_back(part);
		if (parts.size() + pending.size() > 256)
			throw std::runtime_error("managed directory path has too many components");
		pending.insert(pending.begin(), parts.begin(), parts.end());
	};
	prepend(path);
	// `walked` names the directory `parent` holds, as the walk reached it.
	std::filesystem::path walked = path.root_path();
	File parent{open_anchor(walked)};
	enter(parent.descriptor, inspect(parent.descriptor), walked.empty() ? "." : walked, pending.empty());
	std::optional<dev_t> created_device;
#ifdef __APPLE__
	std::optional<dev_t> writable_device;
#endif
	unsigned links = 0;
	while (!pending.empty()) {
		const auto component = pending.front().native();
		pending.pop_front();
		const bool final = pending.empty();
		const auto named = walked / component;
		const bool created = ::mkdirat(parent.descriptor, component.c_str(), mode) == 0;
		if (!created && errno != EEXIST)
			failure("create managed directory component");
		// Every component is opened relative to the descriptor of the one before, never through a link.
		constexpr int flags = O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC;
		File child{::openat(parent.descriptor, component.c_str(), flags)};
		// A umask that clears the owner's bits leaves a new component unopenable: set its mode on
		// the entry itself, never through a link, and open it again.
		if (child.descriptor < 0 && created && errno == EACCES) {
			if (::fchmodat(parent.descriptor, component.c_str(), mode, AT_SYMLINK_NOFOLLOW))
				failure("set new managed directory permissions");
			child.descriptor = ::openat(parent.descriptor, component.c_str(), flags);
		}
		if (child.descriptor < 0) {
			// O_NOFOLLOW on a link fails ELOOP, or EMLINK on FreeBSD; O_DIRECTORY on a file, ENOTDIR.
			if (created || (errno != ELOOP && errno != EMLINK && errno != ENOTDIR))
				failure("open managed directory component");
			struct stat entry{};
			if (::fstatat(parent.descriptor, component.c_str(), &entry, AT_SYMLINK_NOFOLLOW))
				failure("inspect managed directory component");
			if (!S_ISLNK(entry.st_mode))
				refuse(named, S_ISDIR(entry.st_mode) ? "was replaced while it was opened" : "is not a directory");
			// Only the system's own aliases (a root-owned link in a root-owned directory, as /var and /tmp
			// on macOS) lead the walk elsewhere, and never as the last component.
			if (final || entry.st_uid != 0 || inspect(parent.descriptor).st_uid != 0)
				refuse(named, "is a symbolic link");
			if (++links > 40)
				refuse(named, "leads through too many symbolic links");
			std::array<char, 4097> target{};
			struct stat after{};
			const auto count = ::readlinkat(parent.descriptor, component.c_str(), target.data(), target.size());
			if (count <= 0 || std::size_t(count) >= target.size() ||
				::fstatat(parent.descriptor, component.c_str(), &after, AT_SYMLINK_NOFOLLOW) ||
				identity_of(after) != identity_of(entry) || after.st_uid != entry.st_uid ||
				after.st_mode != entry.st_mode)
				refuse(named, "changed while it was read");
			const std::filesystem::path resolved(std::string(target.data(), std::size_t(count)));
			prepend(resolved);
			if (resolved.is_absolute()) {
				walked = "/";
				File anchor{open_anchor(walked)};
				enter(anchor.descriptor, inspect(anchor.descriptor), walked, pending.empty());
				std::swap(parent.descriptor, anchor.descriptor);
			}
			continue;
		}
		const auto before = inspect(parent.descriptor), current = inspect(child.descriptor);
		enter(child.descriptor, current, named, final);
		const bool child_readonly = readonly(child.descriptor), parent_readonly = readonly(parent.descriptor);
#ifdef __APPLE__
		// Also cover retries whose names survived an earlier incomplete attempt.
		// One final owner-file fullsync must cover every writable namespace edge.
		for (const auto &edge :
			 {std::pair{before.st_dev, parent_readonly}, std::pair{current.st_dev, child_readonly}}) {
			if (!edge.second) {
				if (writable_device && *writable_device != edge.first)
					throw std::runtime_error("macOS provisioning requires one writable filesystem");
				writable_device = edge.first;
			}
		}
#endif
		if (created) {
			if (before.st_dev != current.st_dev || (created_device && *created_device != current.st_dev))
				throw std::runtime_error("created directory crosses provisioning filesystem");
			created_device = current.st_dev;
			if (::fchmod(child.descriptor, mode))
				failure("set new managed directory permissions");
		}
		if (created_device && *created_device != current.st_dev)
			throw std::runtime_error("provisioning device flush cannot cover created ancestors");
		// Existing writable edges are synced too: a prior failed attempt may
		// have created this name without completing its parent barrier.
		if (created || !child_readonly)
			sync(child.descriptor);
		if (created || !parent_readonly)
			sync(parent.descriptor);
		struct stat entry{};
		if (::fstatat(parent.descriptor, component.c_str(), &entry, AT_SYMLINK_NOFOLLOW))
			failure("verify provisioned name");
		if (!S_ISDIR(entry.st_mode) || identity_of(entry) != identity_of(current))
			throw std::runtime_error("managed directory component was replaced");
		walked = named;
		::close(parent.descriptor);
		parent.descriptor = std::exchange(child.descriptor, -1);
	}
	const auto final_identity = identity_of(inspect(parent.descriptor));
	ProvisionedDirectory result(std::exchange(parent.descriptor, -1), std::move(path), final_identity);
	result.verify_name();
	return result;
}
ProvisionedDirectory provision_directory(const std::filesystem::path &path, unsigned mode) {
	return detail::DirectoryProvisioning::run(path, mode, synchronize);
}
ProvisionedDirectory open_directory(const std::filesystem::path &path) {
	File opened{::open(path.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC)};
	if (opened.descriptor < 0)
		failure("open directory");
	const auto identity = identity_of(inspect(opened.descriptor));
	return ProvisionedDirectory(std::exchange(opened.descriptor, -1), path, identity);
}
} // namespace detent::local

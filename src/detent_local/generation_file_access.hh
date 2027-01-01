#pragma once
#include "detent_local/read_counters.hh"
#include "detent/config_trust_internal.hh"
#include "detent_local/generation.hh"
#include "detent_local/paged_layout.hh"
#include "detent_local/store_table.hh"
#include "directory.hh"
#include "generation_mapping.hh"
#include <array>
#include <cerrno>
#include <deque>
#include <fcntl.h>
#include <filesystem>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <sys/stat.h>
#include <vector>

namespace detent::local::detail {
// Qualification hook after a record's open and before its checks, on the installing thread.
struct RecordTesting {
	static void install(void (*)(std::string_view name, void *), void *) noexcept;
};
void record_opened(std::string_view name) noexcept;
// Why a store file's descriptor fails the owner, link, mode, extent and ACL checks, or null; fills
// `info`. Every file the store reads or maps passes it on the descriptor it reads.
inline const char *generation_file_refusal(int fd, struct stat &info, uid_t owner, std::uint64_t length) {
	return fd < 0 || ::fstat(fd, &info) != 0 ? "unreadable"
	       : !S_ISREG(info.st_mode)           ? "not a regular file"
	       : info.st_uid != owner             ? "owner"
	       : info.st_nlink != 1               ? "link count"
	       : (info.st_mode & 0022)            ? "group or other write"
	       : info.st_size < 0 || std::uint64_t(info.st_size) != length ? "size"
	       : !internal::mode_only_acl(fd)     ? "ACL"
	                                          : nullptr;
}
[[noreturn]] inline void refuse_generation_file(const char *refused, const struct stat &info) {
	throw std::runtime_error(std::string("invalid local generation descriptor: ") + refused + " (links " +
	                         std::to_string(info.st_nlink) + ", size " + std::to_string(info.st_size) + ")");
}
inline void check_generation_file(int fd, uid_t owner, std::uint64_t length) {
	struct stat info{};
	if (const auto refused = generation_file_refusal(fd, info, owner, length))
		refuse_generation_file(refused, info);
}
// check_generation_file, except that a regular file renamed over or collected since its open
// (no links left) reports false, so the caller opens the name again.
inline bool checked_or_unlinked(int fd, uid_t owner, std::uint64_t length) {
	struct stat info{};
	const auto refused = generation_file_refusal(fd, info, owner, length);
	if (refused && fd >= 0 && S_ISREG(info.st_mode) && info.st_nlink == 0)
		return false;
	if (refused)
		refuse_generation_file(refused, info);
	return true;
}
inline void read_generation_record(int fd, std::span<char> bytes) {
	DETENT_COUNT(table_bytes, bytes.size());
	for (std::size_t offset = 0; offset < bytes.size();) {
		const auto count = ::pread(fd, bytes.data() + offset, bytes.size() - offset, offset);
		if (count < 0 && errno == EINTR)
			continue;
		if (count <= 0)
			throw std::runtime_error("invalid local generation descriptor: short read");
		offset += static_cast<std::size_t>(count);
	}
}
// `selected` is the agent store's table (docs/status/namespace-s7.md): an entry per namespace, each naming
// its selected generation, whose cursor its image holds (D88). Absent, GenerationUnavailable; nullopt
// when the image it names is gone, so the table moved on and the caller reads it again.
struct Selected {
	Descriptor descriptor;
	// The `.image` record select_entry read, its root and its reader metadata: attach checks both, from
	// that one read of one inode.
	std::array<char, paged::root_bytes> image{};
	std::array<char, prepared_metadata_bytes> metadata{};
};
// Whether `image` begins with a whole root of an older format whose digest is `root`, its entry's: the
// store is of another layout (D43).
bool older_root(std::span<const char> image, const std::array<char, 32> &root);
// The table entry `name` (D8), or the table's only entry when `name` is empty.
std::optional<Selected> read_selected(int directory, uid_t owner, std::string_view name = {});
// The table, its header and index checked; nullopt when a publish renamed the next one over it since the
// open. With an account, its verified pages are marked (PagedTable).
std::optional<PagedTable> read_store_table(int directory, uid_t owner,
                                           std::shared_ptr<distribution::StorageLedger> account = {});
// One entry of a table of `profile` read by read_store_table: nullopt when the image it names is gone.
std::optional<Selected> select_entry(int directory, uid_t owner, const distribution::Profile &profile,
                                     const TableEntry &);
// The walk's descriptors are only stat'ed, ACL-checked and walked from, so macOS opens them for search:
// a read open of a directory costs about 6 times as much there (docs/perf/first-read-1ms.md).
#ifdef __APPLE__
inline constexpr int directory_search = O_SEARCH | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW;
#else
inline constexpr int directory_search = O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW;
#endif
// The store's directory, walked from `/` one component at a time under provisioning's rule (D282,
// directory.hh): a store provisioning accepts is one the reader opens. The leaf must be `owner`'s and
// writable by no one else; a link at any position is followed by the same rule.
inline int open_publisher_directory(const std::filesystem::path &path, uid_t owner) {
	DETENT_COUNT(directory_trust, 1);
	if (path.empty() || path.native().find('\0') != std::string::npos)
		throw std::invalid_argument("invalid publisher directory path");
	const auto absolute = path.is_absolute() ? path : std::filesystem::current_path() / path;
	RecoveryFile current(::open("/", directory_search));
	struct stat anchor{};
	if (current.fd < 0 || ::fstat(current.fd, &anchor) != 0 || !directory_refusal(current.fd, anchor, owner).empty())
		throw std::runtime_error("cannot open publisher directory anchor");
	auto refuse = [](const char *what, const std::filesystem::path &component, const std::string &reason) {
		throw std::runtime_error(std::string(what) + ": " + component.string() + " " + reason);
	};
	std::vector<std::unique_ptr<RecoveryFile>> parents;
	std::deque<std::filesystem::path> pending;
	auto prepend = [&](const std::filesystem::path &target) {
		std::vector<std::filesystem::path> parts;
		for (const auto &part : target.relative_path())
			parts.push_back(part);
		if (parts.size() + pending.size() > 256)
			throw std::runtime_error("publisher directory has too many components");
		for (auto it = parts.rbegin(); it != parts.rend(); ++it)
			pending.push_front(*it);
	};
	prepend(absolute);
	// `walked` names the directory `current` holds, as the walk reached it.
	std::filesystem::path walked = "/";
	unsigned components = 0, links = 0;
	while (!pending.empty()) {
		if (++components > 256)
			throw std::runtime_error("publisher directory has too many components");
		const auto part = std::move(pending.front());
		pending.pop_front();
		if (part.empty() || part == ".")
			continue;
		if (part == "..") {
			if (!parents.empty()) {
				std::swap(current.fd, parents.back()->fd);
				parents.pop_back();
				walked = walked.parent_path();
			}
			continue;
		}
		// An open that fails is classified: an alias to resolve, a directory to open again, or a refusal.
		RecoveryFile next(::openat(current.fd, part.c_str(), directory_search));
		if (next.fd < 0) {
			if (errno == ENOENT)
				throw GenerationUnavailable("publisher directory is not available");
			struct stat entry{};
			// O_NOFOLLOW on a symlink fails ELOOP, or EMLINK on FreeBSD.
			if ((errno != ENOTDIR && errno != ELOOP && errno != EMLINK) || ::fstatat(current.fd, part.c_str(), &entry, AT_SYMLINK_NOFOLLOW) != 0)
				throw std::runtime_error("cannot inspect publisher directory component");
			if (S_ISDIR(entry.st_mode)) {
				pending.push_front(part); // replaced by a directory since the open: open it again
				continue;
			}
			if (!S_ISLNK(entry.st_mode))
				refuse("publisher directory has untrusted ancestry", walked / part, "is not a directory");
			// The link's directory already passed the rule, so only `owner` or root could have made it.
			if (auto reason = link_refusal(entry, owner); !reason.empty())
				refuse("publisher directory has an untrusted alias", walked / part, reason);
			if (++links > 40)
				refuse("publisher directory has an untrusted alias", walked / part, "leads through too many symbolic links");
			struct stat after{};
			std::array<char, 4097> target{};
			const auto count = ::readlinkat(current.fd, part.c_str(), target.data(), target.size());
			if (count <= 0 || std::size_t(count) >= target.size() ||
			    ::fstatat(current.fd, part.c_str(), &after, AT_SYMLINK_NOFOLLOW) != 0 ||
			    entry.st_dev != after.st_dev || entry.st_ino != after.st_ino ||
			    entry.st_uid != after.st_uid || entry.st_mode != after.st_mode)
				throw std::runtime_error("publisher directory alias changed");
			const std::filesystem::path resolved(std::string(target.data(), std::size_t(count)));
			if (resolved.is_absolute()) {
				while (!parents.empty()) {
					std::swap(current.fd, parents.back()->fd);
					parents.pop_back();
				}
				walked = "/";
			}
			prepend(resolved);
			continue;
		}
		struct stat held{}, named{};
		if (::fstat(next.fd, &held) != 0)
			throw std::runtime_error("cannot inspect publisher directory component");
		if (auto reason = directory_refusal(next.fd, held, owner); !reason.empty())
			refuse("publisher directory has untrusted ancestry", walked / part, reason);
		if (::fstatat(current.fd, part.c_str(), &named, AT_SYMLINK_NOFOLLOW) != 0 ||
		    held.st_dev != named.st_dev || held.st_ino != named.st_ino)
			throw std::runtime_error("publisher directory has untrusted ancestry");
		parents.push_back(std::make_unique<RecoveryFile>(-1));
		std::swap(current.fd, parents.back()->fd);
		std::swap(current.fd, next.fd);
		walked /= part;
	}
	// The leaf is the store itself: `owner`'s, and a sticky one is still writable by others.
	struct stat final_status{};
	if (::fstat(current.fd, &final_status) != 0 || final_status.st_uid != owner)
		throw std::runtime_error("publisher directory has an unexpected owner");
	if (final_status.st_mode & 0022)
		throw std::runtime_error("publisher directory is group- or other-writable");
	return std::exchange(current.fd, -1);
}
} // namespace detent::local::detail

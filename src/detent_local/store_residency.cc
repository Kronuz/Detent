#include "store_residency.hh"
#include <algorithm>
#include <cerrno>
#include <fcntl.h>
#include <limits>
#include <set>
#include <string_view>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#ifndef __APPLE__
#include <sys/syscall.h>
#endif
#include <unistd.h>

namespace detent::local {
namespace {
std::string error_name(int error) {
	switch (error) {
	case EAGAIN: return "EAGAIN";
	case ENOMEM: return "ENOMEM";
	case EPERM: return "EPERM";
	case EINVAL: return "EINVAL";
	case EBADF: return "EBADF";
	case ENOENT: return "ENOENT";
	case EACCES: return "EACCES";
	default: return "errno " + std::to_string(error);
	}
}
// mlock as the kernel answers it: sanitizer runtimes replace mlock(2) with one that locks nothing and
// returns 0, which would count pages wired that are not. macOS has no supported raw call (syscall(2)).
int lock(void *address, std::size_t size) noexcept {
#ifdef __APPLE__
	return ::mlock(address, size);
#else
	return int(::syscall(SYS_mlock, address, size));
#endif
}
std::string limit_text(std::uint64_t limit) {
	return limit == std::numeric_limits<std::uint64_t>::max() ? "unlimited" : std::to_string(limit);
}
} // namespace

std::string residency_line(const ResidencyStats &s) {
	const auto refused = s.refusals ? "refused (" + error_name(s.last_errno) + ") with RLIMIT_MEMLOCK " +
										  limit_text(s.limit)
									: std::string();
	const auto capped = s.capped_files ? "capped at " + std::to_string(s.cap_bytes) + " bytes in " +
											 std::to_string(s.cap_files) + " files, " +
											 std::to_string(s.capped_files) + " files of " +
											 std::to_string(s.capped_bytes) + " bytes left out"
									   : std::string();
	const auto why = refused.empty() ? capped : capped.empty() ? refused : refused + "; " + capped;
	const auto skipped = s.skipped_files ? "; " + std::to_string(s.skipped_files) + " files skipped (" +
											   error_name(s.skip_errno) + ")"
										 : std::string();
	switch (s.state) {
	case ResidencyState::Disabled:
		return "residency disabled";
	case ResidencyState::On:
		return "residency on: " + std::to_string(s.wired_bytes) + " bytes in " + std::to_string(s.wired_files) +
			   " files wired" + skipped;
	case ResidencyState::Partial:
		return "residency partial: " + std::to_string(s.wired_bytes) + " of " + std::to_string(s.wanted_bytes) +
			   " bytes in " + std::to_string(s.wired_files) + " of " + std::to_string(s.wanted_files) +
			   " files wired; " + why + "; the rest page in" + skipped;
	case ResidencyState::Off:
		break;
	}
	return "residency off: " + why + ", store reader files " + std::to_string(s.wanted_bytes) + " bytes in " +
		   std::to_string(s.wanted_files) + " files; reads page in" + skipped;
}
} // namespace detent::local

namespace detent::local::detail {
namespace {
void (*stat_hook)(void *, const std::string &) noexcept = nullptr;
void *stat_hook_context = nullptr;
} // namespace
StoreResidency::StoreResidency(bool enabled, ResidencyCap cap) noexcept {
	if (!enabled)
		return;
	stats_.state = ResidencyState::On;
	stats_.cap_bytes = cap.bytes;
	stats_.cap_files = cap.files;
}
StoreResidency::~StoreResidency() {
	for (const auto &[name, mapping] : wired_)
		if (mapping.address)
			::munmap(mapping.address, mapping.size); // the lock goes with the mapping
}
void StoreResidency::install_stat_hook(void (*hook)(void *, const std::string &) noexcept, void *context) noexcept {
	stat_hook = hook;
	stat_hook_context = context;
}
void StoreResidency::refuse(int error) noexcept {
	++stats_.refusals;
	stats_.last_errno = error;
	struct rlimit limit{};
	stats_.limit = ::getrlimit(RLIMIT_MEMLOCK, &limit) != 0 || limit.rlim_cur == RLIM_INFINITY
					   ? std::numeric_limits<std::uint64_t>::max()
					   : std::uint64_t(limit.rlim_cur);
}
void StoreResidency::skip(int error) noexcept {
	++stats_.skipped_files;
	stats_.skip_errno = error;
}
void StoreResidency::wire(int directory, std::span<const File> wanted) noexcept {
	if (stats_.state == ResidencyState::Disabled)
		return;
	try {
		wire_pass(directory, wanted);
	} catch (...) {
		skip(ENOMEM); // an allocation of the pass itself
	}
	stats_.wired_bytes = held_bytes_;
	stats_.wired_files = wired_.size();
	stats_.state = stats_.wired_files == stats_.wanted_files ? ResidencyState::On
				   : stats_.wired_files ? ResidencyState::Partial
										: ResidencyState::Off;
}
void StoreResidency::wire_pass(int directory, std::span<const File> wanted) {
	const auto unmap = [&](auto at) {
		if (at->second.address)
			::munmap(at->second.address, at->second.size); // unlocks: a remap never holds a page twice
		held_bytes_ -= at->second.size;
		return wired_.erase(at);
	};
	std::set<std::string_view> names;
	for (const auto &file : wanted)
		names.insert(file.name);
	for (auto at = wired_.begin(); at != wired_.end();)
		at = names.contains(at->first) ? std::next(at) : unmap(at);
	stats_.wanted_files = stats_.wanted_bytes = stats_.skipped_files = stats_.capped_files = stats_.capped_bytes = 0;
	bool refused = false; // the walk stops at the limit's first refusal: one refused call at most
	for (const auto &file : wanted) {
		const auto found = wired_.find(file.name);
		if (found != wired_.end() && !file.changes) {
			++stats_.wanted_files;
			stats_.wanted_bytes += found->second.size;
			continue;
		}
		struct stat info{};
		if (::fstatat(directory, file.name.c_str(), &info, AT_SYMLINK_NOFOLLOW) != 0) {
			if (found != wired_.end())
				unmap(found);
			skip(errno);
			continue;
		}
		if (found != wired_.end()) {
			const auto &held = found->second;
			if (held.device == std::uint64_t(info.st_dev) && held.inode == std::uint64_t(info.st_ino) &&
				held.size == std::uint64_t(info.st_size)) {
				++stats_.wanted_files;
				stats_.wanted_bytes += held.size;
				continue;
			}
			unmap(found);
		}
		if (refused) {
			++stats_.wanted_files;
			stats_.wanted_bytes += std::uint64_t(info.st_size);
			continue;
		}
		const auto size = std::uint64_t(info.st_size);
		if (wired_.size() >= stats_.cap_files || size > stats_.cap_bytes - std::min(held_bytes_, stats_.cap_bytes)) {
			++stats_.wanted_files;
			stats_.wanted_bytes += size;
			++stats_.capped_files;
			stats_.capped_bytes += size;
			continue;
		}
		if (stat_hook)
			stat_hook(stat_hook_context, file.name);
		const int fd = ::openat(directory, file.name.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
		if (fd < 0) {
			skip(errno);
			continue;
		}
		// The mapping takes the descriptor's file, which a rename may have replaced since the stat.
		Mapping mapping;
		int error = 0;
		bool limit = false, over = false;
		if (::fstat(fd, &info) != 0)
			error = errno;
		else if ((mapping.size = std::uint64_t(info.st_size)) > stats_.cap_bytes - std::min(held_bytes_, stats_.cap_bytes))
			over = true; // the opened file is not the one stat saw, and it does not fit
		else if (mapping.size) {
			auto *address = ::mmap(nullptr, mapping.size, PROT_READ, MAP_SHARED, fd, 0);
			if (address == MAP_FAILED)
				error = errno;
			else if (lock(address, mapping.size) != 0) {
				error = errno;
				limit = error == ENOMEM || error == EPERM || error == EAGAIN;
				::munmap(address, mapping.size);
			} else
				mapping.address = address;
		}
		::close(fd);
		if (error && !limit) {
			skip(error);
			continue;
		}
		++stats_.wanted_files;
		stats_.wanted_bytes += mapping.size;
		if (over) {
			++stats_.capped_files;
			stats_.capped_bytes += mapping.size;
			continue;
		}
		if (limit) {
			refuse(error);
			refused = true;
			continue;
		}
		mapping.device = std::uint64_t(info.st_dev);
		mapping.inode = std::uint64_t(info.st_ino);
		try {
			wired_.emplace(file.name, mapping);
			held_bytes_ += mapping.size;
		} catch (...) {
			if (mapping.address)
				::munmap(mapping.address, mapping.size);
			throw;
		}
	}
}
} // namespace detent::local::detail

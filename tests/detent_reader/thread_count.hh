#pragma once
// The calling process's threads, for the reader tests' checks that a core started no thread.
#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>
#include <unistd.h>
#ifdef __APPLE__
#include <mach/mach.h>
#elif defined(__FreeBSD__)
#include <sys/sysctl.h>
#include <sys/user.h>
#endif

namespace detent::reader::testing {
[[noreturn]] inline void thread_count_failed(const char *what) {
	std::fprintf(stderr, "thread count: %s failed (errno %d)\n", what, errno);
	std::abort();
}
// The calling process's threads by kernel id, sorted. A joined thread can stay listed for a while
// after pthread_join returns (macOS task_threads lists one in about 5% of joins).
inline std::vector<std::uint64_t> thread_ids() {
	std::vector<std::uint64_t> ids;
#ifdef __APPLE__
	thread_act_array_t list = nullptr;
	mach_msg_type_number_t count = 0;
	if (::task_threads(::mach_task_self(), &list, &count) != KERN_SUCCESS)
		thread_count_failed("task_threads");
	for (mach_msg_type_number_t i = 0; i != count; ++i) {
		thread_identifier_info_data_t info;
		mach_msg_type_number_t size = THREAD_IDENTIFIER_INFO_COUNT;
		// A thread that ended since the list was taken answers no info: it is gone.
		if (::thread_info(list[i], THREAD_IDENTIFIER_INFO, thread_info_t(&info), &size) == KERN_SUCCESS)
			ids.push_back(info.thread_id);
		::mach_port_deallocate(::mach_task_self(), list[i]);
	}
	::vm_deallocate(::mach_task_self(), vm_address_t(list), count * sizeof *list);
#elif defined(__FreeBSD__)
	// One kinfo_proc per thread; the table may grow between the two calls.
	int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PID | KERN_PROC_INC_THREAD, int(::getpid())};
	for (;;) {
		std::size_t size = 0;
		if (::sysctl(mib, 4, nullptr, &size, nullptr, 0) != 0)
			thread_count_failed("sysctl size");
		std::vector<kinfo_proc> list(size / sizeof(kinfo_proc) + 8);
		size = list.size() * sizeof(kinfo_proc);
		if (::sysctl(mib, 4, list.data(), &size, nullptr, 0) == 0) {
			if (size == 0 || size % sizeof(kinfo_proc) != 0)
				thread_count_failed("sysctl table");
			for (std::size_t i = 0; i != size / sizeof(kinfo_proc); ++i)
				ids.push_back(std::uint64_t(list[i].ki_tid));
			break;
		}
		if (errno != ENOMEM)
			thread_count_failed("sysctl");
	}
#else
	for (const auto &entry : std::filesystem::directory_iterator("/proc/self/task"))
		ids.push_back(std::stoull(entry.path().filename().string()));
#endif
	std::sort(ids.begin(), ids.end());
	return ids;
}
inline std::size_t thread_count() { return thread_ids().size(); }
// Whether a thread not in `before`, an earlier thread_ids(), is listed: one started since is still alive.
// Unlike a count, a thread of `before` that leaves the list late does not hide one that stays.
inline bool threads_started_since(const std::vector<std::uint64_t> &before) {
	const auto now = thread_ids();
	return !std::includes(before.begin(), before.end(), now.begin(), now.end());
}
} // namespace detent::reader::testing

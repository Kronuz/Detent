#pragma once
// The calling process's thread count, for the reader tests' checks that a core started no thread.
#include <cerrno>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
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
inline std::size_t thread_count() {
#ifdef __APPLE__
	thread_act_array_t list = nullptr;
	mach_msg_type_number_t count = 0;
	if (::task_threads(::mach_task_self(), &list, &count) != KERN_SUCCESS)
		thread_count_failed("task_threads");
	for (mach_msg_type_number_t i = 0; i != count; ++i)
		::mach_port_deallocate(::mach_task_self(), list[i]);
	::vm_deallocate(::mach_task_self(), vm_address_t(list), count * sizeof *list);
	return count;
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
			return size / sizeof(kinfo_proc);
		}
		if (errno != ENOMEM)
			thread_count_failed("sysctl");
	}
#else
	std::size_t count = 0;
	for ([[maybe_unused]] const auto &entry : std::filesystem::directory_iterator("/proc/self/task"))
		++count;
	return count;
#endif
}
} // namespace detent::reader::testing

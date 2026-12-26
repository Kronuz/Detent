// Generation switch under load, injected parks, no threads and fork (reader.md T3, T6, D5, D10).
// DETENT_READER_SWITCH_SECONDS (default 30), DETENT_READER_SWITCH_PUBLISHES (default 300) and
// DETENT_READER_SWITCH_READERS (default 2) size T3 to one test's share of a suite's light hold; the
// sanitizer legs and the soak set 60, 1000 and 16.
#include "detent/reader.h"
#include "detent_testing/generation_writer.hh"
#include "testing.hh"
#include "thread_count.hh"
#include "lazy_page_access.hh"
#include <algorithm>
#include <cerrno>
#include <climits>
#include <csignal>
#include <cstdio>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <poll.h>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <vector>
#ifdef __APPLE__
#include <libproc.h>
#include <mach/mach.h>
#include <mach/mach_vm.h>
#endif
#ifdef __FreeBSD__
#include <sys/sysctl.h>
#include <sys/user.h>
#endif

namespace t = detent::reader::testing;
using namespace std::chrono_literals;
namespace {
// The forked children of this process: a failing exit kills them, since each holds the stdout and
// stderr pipe ctest reads and a live child keeps the test running past its failure.
pid_t main_pid = 0;
volatile pid_t children[16];
pid_t track(pid_t pid) {
	for (auto &slot : children)
		if (!slot) {
			slot = pid;
			break;
		}
	return pid;
}
void untrack(pid_t pid) {
	for (auto &slot : children)
		if (slot == pid)
			slot = 0;
}
[[noreturn]] void die(int code) {
	if (::getpid() == main_pid)
		for (auto &slot : children)
			if (slot > 0)
				::kill(slot, SIGKILL);
	std::_Exit(code);
}
void check(bool value, int line) {
	if (!value) {
		std::cerr << "FAIL reader switch invariant at line " << line << std::endl;
		die(1);
	}
}
#define CHECK(value) check(value, __LINE__)
// A lookup that must answer: a refusal prints its status and the last recorded failure.
void check_ok(detent_status status, int line) {
	if (status != DETENT_OK)
		std::cerr << "lookup status " << int(status) << " (" << t::last_failure() << ")" << std::endl;
	check(status == DETENT_OK, line);
}
#define CHECK_OK(status) check_ok(status, __LINE__)
detent_str S(std::string_view s) { return {s.data(), s.size()}; }
std::string knobs(std::int64_t rev) {
	return R"({"schema_version":1,"knobs":{"t:rev":{"default":)" + std::to_string(rev) +
	       R"(},"t:flag":{"default":1}}})";
}
std::uint64_t env(const char *name, std::uint64_t fallback) {
	const char *value = std::getenv(name);
	return value && *value ? std::strtoull(value, nullptr, 10) : fallback;
}

// One phase's budget: past it the process prints `FAIL reader switch: phase <name> past <N> s` and
// exits, so no join or wait in the phase can run on to ctest's timeout. The budgets of the default
// phases sum to 300 s; a stress run (more than 2 readers) gets four times each.
char watchdog_message[96];
std::size_t watchdog_length = 0;
void watchdog_fire(int) {
	(void)!::write(2, watchdog_message, watchdog_length);
	die(1);
}
template <class Body> void phase(const char *name, std::uint64_t seconds, Body body) {
	seconds *= env("DETENT_READER_SWITCH_READERS", 2) > 2 ? 4 : 1;
	watchdog_length = std::size_t(std::snprintf(watchdog_message, sizeof watchdog_message,
	                                            "FAIL reader switch: phase %s past %llu s\n", name,
	                                            static_cast<unsigned long long>(seconds)));
	std::signal(SIGALRM, watchdog_fire);
	::alarm(unsigned(seconds));
	body();
	::alarm(0);
}
// A thread arms one window; the hook parks it there until the test releases it.
struct Park {
	std::atomic<int> state{0}; // 0 armed, 1 parked, 2 released
};
thread_local t::Window armed_window{};
thread_local Park *armed = nullptr;
thread_local t::Window then_window{}; // armed once the first park is released
thread_local Park *then = nullptr;
void hook(t::Window at, void *) noexcept {
	if (!armed || at != armed_window)
		return;
	auto *park = std::exchange(armed, nullptr);
	park->state.store(1);
	while (park->state.load() != 2)
		std::this_thread::sleep_for(100us);
	armed = std::exchange(then, nullptr);
	armed_window = then_window;
}
void wait_parked(Park &park) {
	for (auto deadline = std::chrono::steady_clock::now() + 30s; park.state.load() != 1;) {
		CHECK(std::chrono::steady_clock::now() < deadline);
		std::this_thread::sleep_for(100us);
	}
}
void release(Park &park) { park.state.store(2); }
std::thread parked(Park &park, t::Window at, std::function<void()> body, Park *next = nullptr,
                   t::Window next_at = {}) {
	std::thread thread([&park, at, next, next_at, body = std::move(body)] {
		armed_window = at;
		armed = &park;
		then_window = next_at;
		then = next;
		body();
	});
	wait_parked(park);
	return thread;
}

std::int64_t get(detent_reader *h) {
	std::int64_t out = -1;
	CHECK_OK(detent_get(h, S("t:rev"), {nullptr, 0}, {nullptr, 0}, -1, &out));
	return out;
}
std::size_t descriptors() {
	std::size_t count = 0;
	for (int fd = 0; fd != 4096; ++fd)
		count += ::fcntl(fd, F_GETFD) != -1;
	return count;
}
std::vector<int> open_descriptors() {
	std::vector<int> open;
	for (int fd = 0; fd != 4096; ++fd)
		if (::fcntl(fd, F_GETFD) != -1)
			open.push_back(fd);
	return open;
}
// Each descriptor in `now` and not in `before`, with its path or its file type.
void name_descriptors(const std::vector<int> &before, const std::vector<int> &now) {
	for (const int fd : now) {
		if (std::find(before.begin(), before.end(), fd) != before.end())
			continue;
		struct stat info{};
		const char *type = ::fstat(fd, &info) != 0 ? "?" : S_ISFIFO(info.st_mode) ? "pipe" : S_ISSOCK(info.st_mode) ? "socket"
		                   : S_ISREG(info.st_mode) ? "file" : S_ISDIR(info.st_mode) ? "directory" : "other";
		char path[PATH_MAX] = "";
#ifdef F_GETPATH
		(void)::fcntl(fd, F_GETPATH, path);
#endif
		std::fprintf(stderr, "  descriptor %d: %s %s\n", fd, type, path);
	}
}
// Mappings of files under `store`.
std::size_t mappings(const std::filesystem::path &store) {
	const auto prefix = std::filesystem::canonical(store).string();
	std::size_t count = 0;
#ifdef __APPLE__
	mach_vm_address_t address = 0;
	for (;;) {
		mach_vm_size_t size = 0;
		vm_region_extended_info_data_t info;
		mach_msg_type_number_t length = VM_REGION_EXTENDED_INFO_COUNT;
		mach_port_t object;
		if (mach_vm_region(mach_task_self(), &address, &size, VM_REGION_EXTENDED_INFO,
		                   vm_region_info_t(&info), &length, &object) != KERN_SUCCESS)
			break;
		// Only file-backed regions have a pager; naming the rest is slow under ASan's shadow regions.
		char path[PROC_PIDPATHINFO_MAXSIZE];
		if (info.external_pager && proc_regionfilename(::getpid(), address, path, sizeof path) > 0 &&
		    std::string_view(path).starts_with(prefix))
			++count;
		address += size;
	}
#elif defined(__FreeBSD__)
	// Variable-length kinfo_vmentry records, each kve_structsize bytes; vnode-backed ones carry a path.
	int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_VMMAP, int(::getpid())};
	std::vector<char> table;
	for (;;) {
		std::size_t size = 0;
		CHECK(::sysctl(mib, 4, nullptr, &size, nullptr, 0) == 0);
		table.resize(size + size / 4 + 4096);
		size = table.size();
		if (::sysctl(mib, 4, table.data(), &size, nullptr, 0) == 0) {
			table.resize(size);
			break;
		}
		CHECK(errno == ENOMEM);
	}
	CHECK(!table.empty());
	for (std::size_t offset = 0; offset < table.size();) {
		kinfo_vmentry entry{};
		std::memcpy(&entry, table.data() + offset, std::min(sizeof entry, table.size() - offset));
		CHECK(entry.kve_structsize > 0);
		if (entry.kve_type == KVME_TYPE_VNODE && std::string_view(entry.kve_path).starts_with(prefix))
			++count;
		offset += std::size_t(entry.kve_structsize);
	}
#else
	std::ifstream maps("/proc/self/maps");
	for (std::string line; std::getline(maps, line);)
		count += line.find(prefix) != std::string::npos;
#endif
	return count;
}
struct Opened {
	detent_reader *handle = nullptr;
	explicit Opened(const std::filesystem::path &store) {
		const auto path = store.string();
		detent_open_options options{sizeof options, S(path), nullptr, 0, uint32_t(::getuid())};
		CHECK(detent_open(&options, &handle) == DETENT_OK);
	}
	~Opened() { detent_close(handle); }
};

// T3: DETENT_READER_SWITCH_READERS threads read while a publisher process writes generations;
// values never go backwards and never come from the future, every status is OK, at most four views
// live, the core starts no thread, and descriptors and mappings return to their pre-open counts after
// close. The publisher is a child process so this process's threads, descriptors and mappings are
// the reader's alone.
struct Shared {
	std::atomic<std::int64_t> ceiling{0}; // set before each publish: no reader may see more
	std::atomic<bool> go{false}, done{false};
};
void switching(const std::filesystem::path &root, bool lagging_list) {
	const auto store = root / (lagging_list ? "switch-lagging" : "switch");
	const auto seconds = env("DETENT_READER_SWITCH_SECONDS", 30);
	const auto publishes = env("DETENT_READER_SWITCH_PUBLISHES", 300);
	const auto reader_threads = env("DETENT_READER_SWITCH_READERS", 2);
	auto *shared = static_cast<Shared *>(
	    ::mmap(nullptr, sizeof(Shared), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0));
	CHECK(shared != MAP_FAILED);
	new (shared) Shared;
	const pid_t parent = ::getpid();
	const pid_t publisher = track(::fork());
	CHECK(publisher >= 0);
	if (publisher == 0) {
		{
			detent::testing::GenerationWriter writer(store, detent::testing::GenerationWriter::Layout::PerNamespace);
			shared->ceiling = 1;
			if (writer.publish_json(knobs(1)) != 1)
				std::_Exit(4);
			for (auto deadline = std::chrono::steady_clock::now() + 120s; !shared->go.load();) {
				if (std::chrono::steady_clock::now() > deadline || ::getppid() != parent)
					std::_Exit(3); // the test process is gone
				std::this_thread::sleep_for(1ms);
			}
			for (std::uint64_t rev = 2; rev <= publishes; ++rev) {
				if (::getppid() != parent)
					std::_Exit(3);
				shared->ceiling.store(std::int64_t(rev));
				if (writer.publish_json(knobs(std::int64_t(rev))) != rev)
					std::_Exit(5);
			}
		}
		shared->done = true;
		std::_Exit(0);
	}
	for (auto deadline = std::chrono::steady_clock::now() + 60s;
	     !std::filesystem::exists(store / "selected") || !std::filesystem::exists(store / "change");)
		CHECK(std::chrono::steady_clock::now() < deadline);
	std::this_thread::sleep_for(100ms);
	// A sanitizer runtime starts its own thread on the first pthread_create; the primer starts it, so
	// `before` lists it. A joined primer the kernel still lists leaves `before` later, which changes nothing.
	t::ListedThenGone primer_lag(lagging_list);
	std::thread([] {}).join();
	primer_lag.leave();
	t::ListedThenGone run_lag(lagging_list);
	const auto fds = descriptors(), maps = mappings(store);
	const auto before = t::thread_ids();
	const auto open_before = open_descriptors();
	std::atomic<bool> stop{false};
	std::atomic<std::uint64_t> lookups{0}, max_live{0}, refreshes{0}, unavailable{0};
	{
		Opened r(store);
		run_lag.leave();
		CHECK(!t::threads_started_since(before)); // a started thread never leaves: no wait
		std::vector<std::thread> readers;
		for (std::uint64_t i = 0; i != reader_threads; ++i)
			readers.emplace_back([&] {
				std::int64_t last = 0;
				std::uint64_t mine = 0;
				while (!stop.load(std::memory_order_relaxed)) {
					const auto value = get(r.handle);
					CHECK(value >= last && value >= 1 && value <= shared->ceiling.load());
					last = value;
					std::int64_t flag = 0;
					CHECK_OK(detent_get(r.handle, S("t:flag"), {nullptr, 0}, {nullptr, 0}, 0, &flag));
					CHECK(flag == 1);
					++mine;
				}
				// Every reader reaches the last publish once publishing stops.
				for (auto deadline = std::chrono::steady_clock::now() + 30s; get(r.handle) != std::int64_t(publishes);)
					CHECK(std::chrono::steady_clock::now() < deadline);
				lookups += mine;
			});
		std::thread monitor([&] {
			while (!stop.load(std::memory_order_relaxed)) {
				const auto stats = t::stats(r.handle);
				CHECK(stats.live_views <= 4);
				if (stats.live_views > max_live.load())
					max_live = stats.live_views;
				// A publish storm can outrun attach's retries: unavailable is truthful, anything else is not.
				if (const auto status = detent_refresh(r.handle); status == DETENT_UNAVAILABLE)
					++unavailable;
				else if (status != DETENT_OK) {
					std::fprintf(stderr, "refresh status %d: %s\n", int(status), t::last_failure());
					CHECK(false);
				}
				++refreshes;
				std::this_thread::sleep_for(5ms);
			}
		});
		const auto start = std::chrono::steady_clock::now();
		shared->go = true;
		int status = 0;
		// A publisher that makes no progress for 60 s is stuck: the wait ends there with a FAIL line.
		auto progress = shared->ceiling.load();
		auto progress_at = start;
		double published = -1; // seconds until the publisher finished
		while (!shared->done.load() || std::chrono::steady_clock::now() - start < std::chrono::seconds(seconds)) {
			if (published < 0 && shared->done.load())
				published = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
			if (const auto now = std::chrono::steady_clock::now(); progress != shared->ceiling.load()) {
				progress = shared->ceiling.load();
				progress_at = now;
			} else if (!shared->done.load())
				CHECK(now - progress_at < 60s);
			if (!shared->done.load() && ::waitpid(publisher, &status, WNOHANG) == publisher) {
				untrack(publisher);
				std::fprintf(stderr, "FAIL reader switch: publisher exited early: status %d\n", status); // never sets `done`
				die(2);
			}
			std::this_thread::sleep_for(10ms);
		}
		const auto elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
		stop = true;
		for (auto &reader : readers)
			reader.join();
		monitor.join();
		CHECK(::waitpid(publisher, &status, 0) == publisher);
		untrack(publisher);
		CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
		const auto stats = t::stats(r.handle);
		std::cout << "T3: " << reader_threads << " readers, " << lookups.load() << " lookup pairs, " << stats.publishes << " view publishes, "
		          << stats.refused << " refused, " << refreshes.load() << " refreshes (" << unavailable.load() << " unavailable), max live views "
		          << max_live.load() << ", " << publishes << " generations in " << elapsed << " s (published in " << published << " s)\n";
		CHECK(stats.live_views <= 4 && stats.generations >= 1 && stats.generations <= 4);
		t::await_started_gone(before, [] { return true; });
		const auto held_fds = descriptors(), held_maps = mappings(store);
		if (held_fds <= fds || held_maps <= maps)
			std::fprintf(stderr, "held: descriptors %zu (before %zu), mappings %zu (before %zu)\n", held_fds, fds,
			             held_maps, maps);
		CHECK(held_fds > fds);
		CHECK(held_maps > maps);
	}
	t::await_started_gone(before, [] { return true; });
	const auto end_fds = descriptors(), end_maps = mappings(store);
	std::fprintf(stderr, "T3 after close: threads started since [%s] (before %zu), descriptors %zu (before %zu), mappings %zu (before %zu)\n",
	             t::thread_id_list(t::thread_ids_added(before, t::thread_ids())).c_str(), before.size(), end_fds, fds, end_maps, maps);
	name_descriptors(open_before, open_descriptors());
	CHECK(end_fds == fds && end_maps == maps);
	::munmap(shared, sizeof(Shared));
}

// T3's injected parks: a reader parked between its `current` load and its increment across four
// publishes, and one parked mid-lookup; each resumes without reading a freed view (ASan), and the
// publishes the pinned slot refuses are counted.
void parks(const std::filesystem::path &root) {
	const auto store = root / "parks";
	detent::testing::GenerationWriter writer(store, detent::testing::GenerationWriter::Layout::PerNamespace);
	std::int64_t rev = 1;
	CHECK(writer.publish_json(knobs(rev)) == 1);
	Opened r(store);
	CHECK(get(r.handle) == 1);
	auto publish = [&] {
		++rev;
		CHECK(writer.publish_json(knobs(rev)) == std::uint64_t(rev));
		CHECK(detent_refresh(r.handle) == DETENT_OK);
	};
	{
		Park park;
		std::int64_t seen = 0;
		auto reader = parked(park, t::Window::BeforePin, [&] { seen = get(r.handle); });
		for (int i = 0; i != 4; ++i)
			publish();
		CHECK(t::stats(r.handle).refused == 0 && t::stats(r.handle).live_views == 1);
		release(park);
		reader.join();
		CHECK(seen == rev); // its recheck failed, so it retried on the newest view
	}
	{
		// The recheck (D5): a reader that loaded `current` before a publish keeps no pin on the slot
		// that publish found unpinned and is freeing; it pins the new slot instead.
		Park before, pinned, freeing;
		std::int64_t seen = 0;
		const auto s = t::stats(r.handle).current;
		auto reader = parked(
		    before, t::Window::BeforePin, [&] { seen = get(r.handle); }, &pinned, t::Window::Pinned);
		++rev;
		CHECK(writer.publish_json(knobs(rev)) == std::uint64_t(rev));
		auto publisher = parked(freeing, t::Window::Freeing, [&] { CHECK(detent_refresh(r.handle) == DETENT_OK); });
		release(before);
		wait_parked(pinned);
		const auto stats = t::stats(r.handle);
		CHECK(stats.current == s + 1 && stats.pins[s % 4] == 0 && stats.pins[(s + 1) % 4] == 1);
		release(freeing);
		publisher.join();
		release(pinned);
		reader.join();
		CHECK(seen == rev && t::stats(r.handle).live_views == 1);
	}
	{
		Park park;
		std::int64_t seen = 0;
		const auto pinned_rev = rev;
		auto reader = parked(park, t::Window::Pinned, [&] { seen = get(r.handle); });
		const auto refused = t::stats(r.handle).refused;
		for (int i = 0; i != 6; ++i)
			publish();
		// The retry clock stays closed past the park, so the released reader reads through its pinned view
		// even when it resumes after the longest backoff (200 ms), as a slow runner's can.
		t::hold_retry(r.handle);
		const auto stats = t::stats(r.handle);
		// The ring wraps to the pinned slot after three publishes; the rest are refused.
		CHECK(stats.refused == refused + 3 && stats.live_views == 2);
		CHECK(get(r.handle) == pinned_rev + 3); // the installed view still answers
		std::this_thread::sleep_for(std::chrono::milliseconds(250));
		release(park);
		reader.join();
		CHECK(seen == pinned_rev); // the pinned view stayed mapped
		CHECK(detent_refresh(r.handle) == DETENT_OK && get(r.handle) == rev);
		CHECK(t::stats(r.handle).live_views == 1);
	}
}

// T6's fork cases: the child sees every one of ten publishes and the parent finishes its parked work.
struct Child {
	pid_t pid;
	int to_child, from_child;
	const char *scenario;
	std::int64_t current; // the child's `current` at fork, before it does anything
};
Child fork_child(detent_reader *handle, const char *scenario) {
	int down[2], up[2];
	CHECK(::pipe(down) == 0 && ::pipe(up) == 0);
	const pid_t pid = track(::fork());
	CHECK(pid >= 0);
	if (pid == 0) {
		::close(down[1]);
		::close(up[0]);
		const std::int64_t initial = std::int64_t(t::stats(handle).current);
		if (::write(up[1], &initial, sizeof initial) != sizeof initial)
			std::_Exit(3);
		std::int64_t expected;
		while (::read(down[0], &expected, sizeof expected) == sizeof expected) {
			std::int64_t value = -1;
			// The child's own lookups switch; a refused publish would leave it behind.
			for (int attempt = 0; attempt != 200 && value != expected; ++attempt) {
				detent_refresh(handle);
				value = -1;
				detent_get(handle, S("t:rev"), {nullptr, 0}, {nullptr, 0}, -1, &value);
				if (value != expected)
					std::this_thread::sleep_for(1ms);
			}
			const auto stats = t::stats(handle);
			const std::int64_t reply[2] = {value, std::int64_t(stats.live_views)};
			if (::write(up[1], reply, sizeof reply) != sizeof reply)
				std::_Exit(3);
		}
		std::_Exit(0);
	}
	::close(down[0]);
	::close(up[1]);
	Child child{pid, down[1], up[0], scenario, -1};
	pollfd ready{child.from_child, POLLIN, 0};
	CHECK(::poll(&ready, 1, 30000) == 1);
	CHECK(::read(child.from_child, &child.current, sizeof child.current) == sizeof child.current);
	return child;
}
std::int64_t ask(Child &child, std::int64_t expected) {
	CHECK(::write(child.to_child, &expected, sizeof expected) == sizeof expected);
	pollfd ready{child.from_child, POLLIN, 0};
	const int result = ::poll(&ready, 1, 30000);
	if (result != 1)
		std::fprintf(stderr, "fork reply: case %s, child %d, expected %lld, poll %d, errno %d, events %d\n",
		             child.scenario, int(child.pid), static_cast<long long>(expected), result, errno,
		             int(ready.revents));
	CHECK(result == 1);
	std::int64_t reply[2];
	CHECK(::read(child.from_child, reply, sizeof reply) == sizeof reply);
	CHECK(reply[1] <= 4);
	return reply[0];
}
void finish(Child &child) {
	::close(child.to_child);
	int status = 0;
	CHECK(::waitpid(child.pid, &status, 0) == child.pid);
	untrack(child.pid);
	CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	::close(child.from_child);
}
// Ten publishes in the parent, each seen by the child.
std::size_t ten(detent::testing::GenerationWriter &writer, std::int64_t &rev, Child &child) {
	std::size_t seen = 0;
	for (int i = 0; i != 10; ++i) {
		++rev;
		CHECK(writer.publish_json(knobs(rev)) == std::uint64_t(rev));
		seen += ask(child, rev) == rev;
	}
	return seen;
}
void forks(const std::filesystem::path &root) {
	const auto store = root / "fork";
	detent::testing::GenerationWriter writer(store, detent::testing::GenerationWriter::Layout::PerNamespace);
	std::int64_t rev = 1;
	CHECK(writer.publish_json(knobs(rev)) == 1);
	Opened r(store);
	CHECK(get(r.handle) == 1);
	auto publish = [&] {
		++rev;
		CHECK(writer.publish_json(knobs(rev)) == std::uint64_t(rev));
		CHECK(detent_refresh(r.handle) == DETENT_OK);
	};
	{
		// A parent thread parked mid-lookup: its count would pin its slot forever in the child.
		Park park;
		std::int64_t seen = 0;
		auto reader = parked(park, t::Window::Pinned, [&] { seen = get(r.handle); });
		const auto current = t::stats(r.handle).current;
		auto child = fork_child(r.handle, "pinned");
		CHECK(child.current == std::int64_t(current));
		CHECK(ten(writer, rev, child) == 10);
		finish(child);
		release(park);
		reader.join();
		CHECK(seen == rev); // its sequence moved: it switched before answering (D4)
		CHECK(detent_refresh(r.handle) == DETENT_OK && get(r.handle) == rev);
	}
	{
		// A parent thread holding `refreshing` idle: the prepare handler waits it out.
		Park park;
		auto holder = parked(park, t::Window::Refreshing, [&] { CHECK(detent_refresh(r.handle) == DETENT_OK); });
		std::thread releaser([&] {
			std::this_thread::sleep_for(50ms);
			release(park);
		});
		auto child = fork_child(r.handle, "refreshing");
		releaser.join();
		holder.join();
		CHECK(ten(writer, rev, child) == 10);
		finish(child);
		CHECK(get(r.handle) == rev);
	}
	{
		// A parent publish parked after free_view (fork-midfree): the child forks after it completes.
		// A lookup pinned through three publishes loses `refreshing` to a parked holder, so it answers
		// from its pinned view and leaves that view in the next slot with no count for the holder to free.
		Park pin, hold, freed;
		std::int64_t seen = 0;
		const auto pinned_rev = rev;
		auto reader = parked(pin, t::Window::Pinned, [&] { seen = get(r.handle); });
		for (int i = 0; i != 3; ++i)
			publish();
		++rev;
		CHECK(writer.publish_json(knobs(rev)) == std::uint64_t(rev));
		auto publisher = parked(
		    hold, t::Window::Refreshing, [&] { CHECK(detent_refresh(r.handle) == DETENT_OK); }, &freed,
		    t::Window::AfterFree);
		release(pin);
		reader.join();
		CHECK(seen == pinned_rev && t::stats(r.handle).live_views == 2);
		const auto current = t::stats(r.handle).current;
		release(hold);
		wait_parked(freed);
		CHECK(t::stats(r.handle).live_views == 1 && t::stats(r.handle).current == current);
		std::thread releaser([&] {
			std::this_thread::sleep_for(50ms);
			release(freed);
		});
		auto child = fork_child(r.handle, "midfree");
		releaser.join();
		publisher.join();
		CHECK(t::stats(r.handle).current == current + 1 && get(r.handle) == rev);
		// The child forked only after the parked publish finished: no half-finished publish.
		CHECK(child.current == std::int64_t(current + 1));
		CHECK(ask(child, rev) == rev);
		CHECK(ten(writer, rev, child) == 10);
		finish(child);
		CHECK(detent_refresh(r.handle) == DETENT_OK && get(r.handle) == rev);
	}
}
enum class ColdMode { InFlight, Starting, Counted };
struct ColdThread {
	Park before, counted;
	std::atomic<int> outcome{0}; // 1 blocked by freeze, 2 admitted
	std::atomic<bool> done{false};
};
struct ColdFork {
	ColdMode mode;
	ColdThread threads[2];
	std::atomic<bool> prepared{false};
	std::atomic<unsigned> waits{0};
};
thread_local ColdThread *cold_thread = nullptr;
void cold_wait(const std::function<bool()> &ready) {
	const auto deadline = std::chrono::steady_clock::now() + 5s;
	while (!ready()) {
		CHECK(std::chrono::steady_clock::now() < deadline);
		std::this_thread::yield();
	}
}
// The cold-fork child's step, which its alarm names: a hang guard, not a time bound.
volatile std::sig_atomic_t cold_step = 0;
void cold_alarm(int) {
	char message[] = "cold fork child: alarm at step 0\n";
	message[sizeof message - 3] = char('0' + cold_step);
	(void)!::write(2, message, sizeof message - 1);
	std::_Exit(14);
}
void cold_forks(const std::filesystem::path &root) {
	using namespace detent::local::detail;
	for (const auto mode : {ColdMode::InFlight, ColdMode::Starting, ColdMode::Counted}) {
		const auto store = root / ("cold-" + std::to_string(int(mode)));
		detent::testing::GenerationWriter writer(store, detent::testing::GenerationWriter::Layout::PerNamespace);
		CHECK(writer.publish_json(knobs(1)) == 1);
		const auto baseline = mappings(store), fds = descriptors();
		Opened first(store), second(store);
		ColdFork race{mode};
		LazyPageTesting::install([](LazyPageWindow at, void *context) noexcept {
			auto &race = *static_cast<ColdFork *>(context);
			if (at == LazyPageWindow::ForkWaiting) {
				++race.waits;
				if (race.mode == ColdMode::InFlight)
					for (auto &thread : race.threads)
						release(thread.before);
			}
			if (!cold_thread)
				return;
			auto &thread = *cold_thread;
			if (at == LazyPageWindow::PreparationBlocked)
				thread.outcome = 1;
			if (at == LazyPageWindow::Miss && thread.outcome.load() == 0)
				thread.outcome = 2;
			const bool before = race.mode == ColdMode::InFlight ? at == LazyPageWindow::Publish
			                                                       : at == LazyPageWindow::BeforePreparation;
			Park *park = before ? &thread.before
			             : race.mode == ColdMode::Counted && at == LazyPageWindow::PreparationCounted
			                 ? &thread.counted : nullptr;
			if (park && park->state.load() == 0) {
				park->state = 1;
				while (park->state.load() != 2)
					std::this_thread::yield();
			}
		}, &race);
		t::install([](t::Window at, void *context) noexcept {
			auto &race = *static_cast<ColdFork *>(context);
			if (at != t::Window::ForkPrepared || race.prepared.exchange(true))
				return;
			if (race.mode == ColdMode::InFlight)
				return;
			for (auto &thread : race.threads)
				release(thread.before);
			for (auto &thread : race.threads) {
				if (race.mode == ColdMode::Counted)
					cold_wait([&] { return thread.counted.state.load() == 1; });
				else {
					cold_wait([&] { return thread.outcome.load() != 0; });
					CHECK(thread.outcome.load() == 1);
				}
			}
		}, &race);
		std::thread readers[2];
		detent_reader *handles[] = {first.handle, second.handle};
		for (unsigned i = 0; i != 2; ++i)
			readers[i] = std::thread([&, i] {
				cold_thread = &race.threads[i];
				CHECK(get(handles[i]) == 1);
				race.threads[i].done = true;
			});
		for (auto &thread : race.threads)
			wait_parked(thread.before);
		const auto child = track(::fork());
		CHECK(child >= 0);
		if (child == 0) {
			std::signal(SIGALRM, cold_alarm);
			::alarm(30);
			cold_step = 1;
			CHECK(get(first.handle) == 1 && get(second.handle) == 1);
			cold_step = 2;
			{
				// Accounting: each inherited handle charges what a fresh one charges for the same read.
				Opened fresh(store);
				CHECK(get(fresh.handle) == 1);
				const auto expected = t::stats(fresh.handle).mapped_bytes;
				CHECK(expected > 0 && t::stats(first.handle).mapped_bytes == expected &&
				      t::stats(second.handle).mapped_bytes == expected);
			}
			// A transient increment copied after the drain must not pin the child's next fork.
			cold_step = 3;
			const auto grandchild = ::fork();
			CHECK(grandchild >= 0);
			if (grandchild == 0)
				std::_Exit(0);
			int status = 0;
			CHECK(::waitpid(grandchild, &status, 0) == grandchild && WIFEXITED(status) && WEXITSTATUS(status) == 0);
			cold_step = 4;
			detent_close(std::exchange(first.handle, nullptr));
			detent_close(std::exchange(second.handle, nullptr));
			const auto remaining = mappings(store);
			if (remaining != baseline)
				std::fprintf(stderr, "cold fork %d: mappings after close %zu, baseline %zu\n", int(mode), remaining, baseline);
			CHECK(remaining == baseline && descriptors() == fds);
			std::_Exit(0);
		}
		for (auto &thread : race.threads)
			release(thread.counted);
		for (auto &thread : race.threads)
			cold_wait([&] { return thread.done.load(); });
		for (auto &reader : readers)
			reader.join();
		int status = 0;
		CHECK(::waitpid(child, &status, 0) == child);
		untrack(child);
		if (!WIFEXITED(status) || WEXITSTATUS(status))
			std::fprintf(stderr, "cold fork %d: child status %d, exit %d, signal %d\n", int(mode), status,
						 WIFEXITED(status) ? WEXITSTATUS(status) : -1, WIFSIGNALED(status) ? WTERMSIG(status) : 0);
		CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
		CHECK(mode != ColdMode::InFlight || race.waits.load() > 0);
		// Parent thaw retains its live preparation counts and allows another fork.
		const auto check_parent = ::fork();
		CHECK(check_parent >= 0);
		if (check_parent == 0)
			std::_Exit(0);
		CHECK(::waitpid(check_parent, &status, 0) == check_parent && WIFEXITED(status) && WEXITSTATUS(status) == 0);
		detent_close(std::exchange(first.handle, nullptr));
		detent_close(std::exchange(second.handle, nullptr));
		CHECK(mappings(store) == baseline && descriptors() == fds);
		LazyPageTesting::install(nullptr, nullptr);
		t::install(hook, nullptr);
		std::cout << "cold fork mode " << int(mode) << ": parent/child values, nested fork and cleanup pass\n";
	}
}
// Security review pending 3: `change` size and the mapping cap under stress. `change` is mapped
// whole; the mapping cap has main's client default (reader-core.md, Bounds) and follows the live views.
void capacity(const std::filesystem::path &root) {
	const auto store = root / "capacity";
	detent::testing::GenerationWriter writer(store, detent::testing::GenerationWriter::Layout::PerNamespace);
	CHECK(writer.publish_json(knobs(1)) == 1);
	const auto change = store / "change";
	const auto baseline = mappings(store), fds = descriptors();
	// The agent only extends `change`; a large one maps whole, lazily, and answers in bounded time.
	for (const std::uint64_t bytes : {std::uint64_t(1) << 20, std::uint64_t(64) << 20, std::uint64_t(1) << 30}) {
		CHECK(::truncate(change.c_str(), off_t(bytes)) == 0);
		const auto start = std::chrono::steady_clock::now();
		{
			Opened r(store);
			CHECK(get(r.handle) == 1);
			const auto took = std::chrono::steady_clock::now() - start;
			const auto stats = t::stats(r.handle);
			std::cout << "change " << bytes << " bytes: mapped " << stats.change_bytes << ", open and first read "
			          << std::chrono::duration_cast<std::chrono::microseconds>(took).count() << " us\n";
			CHECK(stats.change_bytes == bytes && took < 2s);
		}
		CHECK(mappings(store) == baseline && descriptors() == fds);
	}
	// The mapping cap's charge follows the live views, not the publishes: equal after 10 and after 40.
	// A fresh store, since the writer's census counts `change`, now at its 1 GiB disk limit.
	const auto ledgers = root / "capacity-ledgers";
	detent::testing::GenerationWriter ledger_writer(ledgers, detent::testing::GenerationWriter::Layout::PerNamespace);
	CHECK(ledger_writer.publish_json(knobs(1)) == 1);
	Opened r(ledgers);
	std::uint64_t mapped = 0;
	for (std::int64_t rev = 2; rev <= 41; ++rev) {
		CHECK(ledger_writer.publish_json(knobs(rev)) == std::uint64_t(rev));
		CHECK(detent_refresh(r.handle) == DETENT_OK && get(r.handle) == rev);
		CHECK(detent_refresh(r.handle) == DETENT_OK); // frees the unpinned older views
		const auto stats = t::stats(r.handle);
		CHECK(stats.live_views <= 4 && stats.generations == 1);
		if (rev == 11)
			mapped = stats.mapped_bytes;
		if (rev == 41) {
			std::cout << "mapped after 10 publishes " << mapped << ", after 40 " << stats.mapped_bytes << "\n";
			CHECK(stats.mapped_bytes == mapped && mapped > 0);
		}
	}
}
} // namespace
int main(int argc, char **argv) {
	const auto root = std::filesystem::current_path() / ".scratch" / ("reader-switch-" + std::to_string(::getpid()));
	std::filesystem::remove_all(root);
	std::filesystem::create_directories(root);
	struct Cleanup {
		std::filesystem::path path;
		~Cleanup() { std::filesystem::remove_all(path); }
	} cleanup{root};
	main_pid = ::getpid();
	t::install(hook, nullptr);
	std::cout << std::unitbuf; // a killed run keeps the lines it printed
	const auto began = std::chrono::steady_clock::now();
	const std::string only = argc > 1 ? argv[1] : "";
	// The switch case forks its publisher first, while this process has no other thread.
	const auto switch_budget = std::max<std::uint64_t>(105, env("DETENT_READER_SWITCH_SECONDS", 30) + 45);
	if (only.empty() || only == "switch")
		phase("switch", switch_budget, [&] { switching(root, false); });
	if (only.empty() || only == "switch_lagging_list")
		phase("switch_lagging_list", switch_budget, [&] { switching(root, true); });
	if (only.empty() || only == "parks")
		phase("parks", 20, [&] { parks(root); });
	if (only.empty() || only == "forks")
		phase("forks", 20, [&] { forks(root); });
	if (only.empty() || only == "cold")
		phase("cold", 40, [&] { cold_forks(root); });
	if (only.empty() || only == "capacity")
		phase("capacity", 10, [&] { capacity(root); });
	std::cout << "ok: " << std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count()
	          << " s, " << env("DETENT_READER_SWITCH_READERS", 2) << " readers\n";
	return 0;
}

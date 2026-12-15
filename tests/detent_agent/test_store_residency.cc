// Store residency (docs/mechanisms/store-residency.md): the agent store wires the files its readers
// read, within RLIMIT_MEMLOCK; a refusal is counted and reported, and reads page in as before.
#include "agent_store_fixture.hh"
#include "detent/reader.h"
#include "detent_local/store_residency.hh"
#include "detent_testing/generation_writer.hh"
#include "store_residency.hh"
#include <array>
#include <cerrno>
#include <cstdio>
#include <fcntl.h>
#include <fstream>
#include <limits>
#include <set>
#include <spawn.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#ifdef __FreeBSD__
#include <algorithm>
#include <cstring>
#include <sys/param.h>
#include <sys/sysctl.h>
#include <sys/user.h>
#include <vector>
#endif
#include <unistd.h>

extern char **environ;

using namespace fixture;
namespace c = kronuz::io::completion;
namespace {
const d::Profile profile{};
constexpr int knobs = 64; // per namespace, `a` and `b`
#if defined(__APPLE__) || defined(__FreeBSD__)
using CoreVector = char;
#else
using CoreVector = unsigned char;
#endif

std::filesystem::path fresh(const std::filesystem::path &path) {
	std::filesystem::remove_all(path);
	std::filesystem::create_directories(path);
	check(::chmod(path.c_str(), 0700) == 0);
	return path;
}
std::unique_ptr<l::AgentStore> open(const std::filesystem::path &root,
									l::ResidencyCap cap = l::default_residency_cap) {
	l::AgentStore::Options options;
	options.residency = true;
	options.residency_cap = cap;
	return std::make_unique<l::AgentStore>(
		std::make_shared<c::PosixIO>(root, c::PosixIOOptions{c::FlushMode::full}, 0644), options);
}
// The files the store's readers read, summed here: `selected`, `change`, each entry's `.image` (root
// and metadata), and the packs its `.live` names.
struct Wanted {
	std::vector<std::string> names;
	std::uint64_t bytes = 0;
};
Wanted wanted(const std::filesystem::path &root, const std::set<std::string> &failed = {}) {
	Wanted w;
	const auto add = [&](std::string name) {
		w.bytes += std::filesystem::file_size(root / name);
		w.names.push_back(std::move(name));
	};
	add("selected");
	add("change");
	const auto table = l::decode_table(slurp(root / "selected"));
	std::set<std::string> packs;
	for (const auto &entry : table.entries) {
		if (failed.contains(entry.name))
			continue; // a failed namespace's files are not read
		add(generation_file(entry.generation, ".image"));
		const auto live = l::detail::decode_live_record(slurp(root / generation_file(entry.generation, ".live")), 1u << 20);
		for (const auto &row : live.rows)
			packs.emplace(l::detail::SegmentNames(row.segment).payload_name());
	}
	for (const auto &pack : packs)
		add(pack);
	return w;
}
// Drops the file's pages from the page cache, as the C3p cell does, after writing back any dirty
// ones; wired pages stay.
void evict(int fd) {
	struct stat info{};
	check(::fstat(fd, &info) == 0);
	if (!info.st_size)
		return;
	check(::fsync(fd) == 0);
#ifndef __APPLE__
	check(::posix_fadvise(fd, 0, 0, POSIX_FADV_DONTNEED) == 0);
#endif
#ifndef __linux__
	// FreeBSD's DONTNEED releases the buffer cache's hold and only deactivates the pages; invalidating
	// a mapping frees the clean, unwired ones (vm_object_page_remove). macOS has no fadvise.
	auto *map = ::mmap(nullptr, std::size_t(info.st_size), PROT_READ, MAP_SHARED, fd, 0);
	check(map != MAP_FAILED);
	const int invalidated = ::msync(map, std::size_t(info.st_size), MS_INVALIDATE);
	::munmap(map, std::size_t(info.st_size));
#ifdef __FreeBSD__
	check(invalidated == 0); // wired pages stay without an error
#else
	(void)invalidated; // macOS refuses a range with wired pages
#endif
#endif
}
// The file's pages in the page cache, and its pages, by mincore on a fresh mapping.
std::pair<std::size_t, std::size_t> resident(int fd) {
	struct stat info{};
	check(::fstat(fd, &info) == 0);
	if (!info.st_size)
		return {0, 0};
	const auto size = std::size_t(info.st_size), page = std::size_t(::sysconf(_SC_PAGESIZE));
	auto *map = ::mmap(nullptr, size, PROT_READ, MAP_SHARED, fd, 0);
	check(map != MAP_FAILED);
	std::vector<CoreVector> pages((size + page - 1) / page);
	check(::mincore(map, size, pages.data()) == 0);
	::munmap(map, size);
	std::size_t in = 0;
	for (const auto bits : pages)
		in += bits & 1;
	return {in, pages.size()};
}
#ifdef __FreeBSD__
// The bytes this process has locked: its map entries the kernel marks user-wired (mlock clips an entry
// to the range it wires), from KERN_PROC_VMMAP's variable-length kinfo_vmentry records.
std::uint64_t process_locked_bytes() {
	int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_VMMAP, int(::getpid())};
	std::vector<char> table;
	for (;;) {
		std::size_t size = 0;
		check(::sysctl(mib, 4, nullptr, &size, nullptr, 0) == 0);
		table.resize(size + size / 4 + 4096);
		size = table.size();
		if (::sysctl(mib, 4, table.data(), &size, nullptr, 0) == 0) {
			table.resize(size);
			break;
		}
		check(errno == ENOMEM);
	}
	if (table.empty())
		throw std::runtime_error("no map entries from KERN_PROC_VMMAP");
	std::uint64_t bytes = 0;
	for (std::size_t offset = 0; offset < table.size();) {
		kinfo_vmentry entry{};
		std::memcpy(&entry, table.data() + offset, std::min(sizeof entry, table.size() - offset));
		if (entry.kve_structsize <= 0)
			throw std::runtime_error("a KERN_PROC_VMMAP record without its size");
		if (entry.kve_flags & KVME_FLAG_USER_WIRED)
			bytes += entry.kve_end - entry.kve_start;
		offset += std::size_t(entry.kve_structsize);
	}
	return bytes;
}
#elif !defined(__APPLE__)
// The bytes this process has locked (`VmLck`). Linux drops no page another mapping holds, so an
// eviction cannot show what the store left unwired; the kernel's own count does.
std::uint64_t process_locked_bytes() {
	std::ifstream in("/proc/self/status");
	for (std::string line; std::getline(in, line);)
		if (line.starts_with("VmLck:"))
			return std::stoull(line.substr(6)) * 1024;
	throw std::runtime_error("no VmLck in /proc/self/status");
}
#endif
struct Fd {
	int fd;
	explicit Fd(const std::filesystem::path &path) : fd(::open(path.c_str(), O_RDONLY | O_CLOEXEC)) { check(fd >= 0); }
	Fd(const Fd &) = delete;
	~Fd() { ::close(fd); }
};
// After evicting every wanted file but `skip`: how many of their pages stayed, and of how many.
std::pair<std::size_t, std::size_t> evicted(const std::filesystem::path &root, const Wanted &w,
											std::string_view skip = {}) {
	std::pair<std::size_t, std::size_t> sum;
	for (const auto &name : w.names) {
		if (name == skip)
			continue;
		Fd file(root / name);
		evict(file.fd);
		const auto [in, pages] = resident(file.fd);
		sum.first += in;
		sum.second += pages;
	}
	return sum;
}
std::string knobs_json(std::int64_t base) {
	std::string json = R"({"schema_version":1,"knobs":{)";
	for (const char space : {'a', 'b'})
		for (int i = 0; i < knobs; ++i)
			json += std::string(json.back() == '{' ? "" : ",") + '"' + space + ":k" + std::to_string(i) +
					R"(":{"default":)" + std::to_string(base + (space - 'a') * 1000 + i) + "}";
	return json + "}}";
}
detent_str S(std::string_view text) { return {text.data(), text.size()}; }
// Every knob of the store reads its value through the reader library.
void reads_every_knob(const std::filesystem::path &root, std::int64_t base) {
	const auto path = root.string();
	detent_open_options options{sizeof(detent_open_options), S(path), nullptr, 0, std::uint32_t(::getuid()), 0};
	detent_reader *handle = nullptr;
	check(detent_open(&options, &handle) == DETENT_OK);
	for (const char space : {'a', 'b'})
		for (int i = 0; i < knobs; ++i) {
			const auto name = std::string(1, space) + ":k" + std::to_string(i);
			std::int64_t out = -1;
			check(detent_get(handle, S(name), {}, {}, -1, &out) == DETENT_OK &&
				  out == base + (space - 'a') * 1000 + i);
		}
	detent_close(handle);
}
std::uint64_t locked_bytes(const std::filesystem::path &dir);
// The counters say on, and every wanted file stays in the page cache through an eviction.
void wired(const l::AgentStore &store, const std::filesystem::path &root) {
	const auto r = store.residency();
	const auto w = wanted(root);
	check(r.state == l::ResidencyState::On && r.refusals == 0);
	check(r.wanted_files == w.names.size() && r.wired_files == w.names.size());
	check(r.wanted_bytes == w.bytes && r.wired_bytes == w.bytes);
	const auto [in, pages] = evicted(root, w);
	check(pages > 0 && in == pages);
#ifndef __APPLE__
	check(process_locked_bytes() == locked_bytes(root)); // pages a mapping holds stay through an eviction
#endif
}

// 1. Granted: every page of every wanted file stays through an eviction that drops a file the store
// does not wire; a publish and a collection unwire what left; the store's close unwires the rest.
void granted(const std::filesystem::path &real, const std::filesystem::path &root) {
	{
		const auto store = open(real);
		wired(*store, real);
		const auto table = l::decode_table(slurp(real / "selected"));
		Fd control(real / generation_file(table.entries.front().generation, ".live")); // read at open, not wired
		evict(control.fd);
		check(resident(control.fd).first == 0 && resident(control.fd).second > 0);
		reads_every_knob(real, 0);
	}
	const auto [in, pages] = evicted(real, wanted(real));
	check(pages > 0 && in == 0);

	const auto dir = fresh(root / "follows");
	const auto store = open(dir);
	const auto a1 = generation(profile, "a", cursor('i', 1), {}, 0, {}, 2, 'a');
	const auto b1 = generation(profile, "b", cursor('j', 1), {}, 0, {}, 1, 'p');
	check(store->publish({identity('c'), 1}, std::array{a1.prepared, b1.prepared}) == 1);
	wired(*store, dir);
	// The next publish replaces `selected` and a1; the test keeps their files open past the collection.
	std::vector<std::unique_ptr<Fd>> left;
	left.push_back(std::make_unique<Fd>(dir / "selected"));
	left.push_back(std::make_unique<Fd>(dir / generation_file(a1.id, ".image")));
	for (const auto &segment : a1.segments)
		left.push_back(std::make_unique<Fd>(dir / std::string(l::detail::SegmentNames(segment.id).payload_name())));
	const auto a2 = generation(profile, "a", cursor('i', 2), {}, 0, {}, 1, 'x');
	check(store->publish({identity('c'), 2}, std::array{a2.prepared}) == 2);
	store->collect();
	check(!std::filesystem::exists(dir / generation_file(a1.id, ".image")));
	wired(*store, dir);
	for (const auto &file : left) {
		evict(file->fd);
		check(resident(file->fd).first == 0);
	}
}

// A file renamed over (`selected`) or grown under its name (`change`) is remapped without locking a
// page twice (review F3). Each case runs in a child spawned under a limit of exactly the pages wired
// after it, at a pass whose peak is the remap, so a double lock exceeds it; `renamed` measures its
// limit on a twin store first.
const std::array<l::PreparedGeneration, 3> &three() {
	static const auto a = generation(profile, "a", cursor('i', 1), {}, 0, {}, 2, 'a');
	static const auto b = generation(profile, "b", cursor('j', 1), {}, 0, {}, 1, 'p');
	static const auto n = generation(profile, "n", cursor('k', 1), {}, 0, {}, 1, 's');
	static const std::array<l::PreparedGeneration, 3> all{a.prepared, b.prepared, n.prepared};
	return all;
}
std::uint64_t locked_bytes(const std::filesystem::path &dir) {
	const auto page = std::uint64_t(::sysconf(_SC_PAGESIZE));
	std::uint64_t pages = 0;
	for (const auto &name : wanted(dir).names)
		pages += (std::filesystem::file_size(dir / name) + page - 1) / page;
	return pages * page;
}
// A publish that adds a namespace grows `change`; one that republishes `b` as it is replaces `selected`
// and wires nothing more, so the second publish is where a double lock would cross the limit.
std::uint64_t renamed(const std::filesystem::path &dir) {
	const auto &g = three();
	const auto store = open(dir);
	store->publish({identity('c'), 1}, std::span(g).first(1));
	const auto change = std::filesystem::file_size(dir / "change");
	store->publish({identity('c'), 2}, std::span(g).subspan(1));
	check(std::filesystem::file_size(dir / "change") > change);
	wired(*store, dir);
	struct stat before{}, after{};
	check(::stat((dir / "selected").c_str(), &before) == 0);
	store->publish({identity('c'), 3}, std::span(g).subspan(1, 1));
	check(::stat((dir / "selected").c_str(), &after) == 0 && after.st_ino != before.st_ino);
	wired(*store, dir);
	return locked_bytes(dir);
}
int renamed_child(const std::filesystem::path &dir) {
	fresh(dir);
	renamed(dir);
	return 0;
}
// `change` grown from one page to two under a two-page limit.
int grown_child(const std::filesystem::path &dir) {
	fresh(dir);
	const auto page = std::size_t(::sysconf(_SC_PAGESIZE));
	const auto write = [&](std::size_t size) {
		std::ofstream out(dir / "change", std::ios::binary | std::ios::app);
		out << std::string(size - (std::filesystem::exists(dir / "change") ? std::filesystem::file_size(dir / "change") : 0), 'w');
	};
	write(page);
	const int directory = ::open(dir.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	check(directory >= 0);
	{
		l::detail::StoreResidency residency(true);
		const std::array<l::detail::StoreResidency::File, 1> files{{{"change", true}}};
		residency.wire(directory, files);
		check(residency.stats().state == l::ResidencyState::On && residency.stats().wired_bytes == page);
		write(2 * page);
		residency.wire(directory, files);
		const auto r = residency.stats();
		check(r.state == l::ResidencyState::On && r.refusals == 0 && r.wired_files == 1 && r.wired_bytes == 2 * page);
		Fd file(dir / "change");
		evict(file.fd);
		check(resident(file.fd) == std::pair<std::size_t, std::size_t>{2, 2});
	}
	::close(directory);
	return 0;
}
// A namespace whose files do not verify at open fails, and its files are not wanted: the rest is wired
// with no refusal (review F4).
void failed_namespace(const std::filesystem::path &root) {
	const auto dir = fresh(root / "failed");
	const auto a = generation(profile, "a", cursor('i', 1), {}, 0, {}, 2, 'a');
	const auto b = generation(profile, "b", cursor('j', 1), {}, 0, {}, 1, 'p');
	open(dir)->publish({identity('c'), 1}, std::array{a.prepared, b.prepared});
	std::filesystem::remove(dir / std::string(l::detail::SegmentNames(a.segments.front().id).payload_name()));
	const auto store = open(dir);
	check(store->failed().size() == 1 && store->failed().front() == "a");
	const auto r = store->residency();
	const auto w = wanted(dir, {"a"});
	check(r.state == l::ResidencyState::On && r.refusals == 0 && r.skipped_files == 0);
	check(r.wanted_files == w.names.size() && r.wired_files == w.names.size() && r.wired_bytes == w.bytes);
}
// A file that does not open is skipped and counted apart; the walk wires the rest (review F4).
void skipped_file(const std::filesystem::path &root) {
	const auto dir = fresh(root / "skipped");
	for (const auto *name : {"x", "y"}) {
		std::ofstream out(dir / name, std::ios::binary);
		out << std::string(5000, *name);
	}
	const int directory = ::open(dir.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	check(directory >= 0);
	{
		l::detail::StoreResidency residency(true);
		const std::array<l::detail::StoreResidency::File, 3> files{{{"x"}, {"missing"}, {"y"}}};
		residency.wire(directory, files);
		const auto r = residency.stats();
		check(r.state == l::ResidencyState::On && r.refusals == 0 && r.skipped_files == 1 && r.skip_errno == ENOENT);
		check(r.wanted_files == 2 && r.wired_files == 2 && r.wired_bytes == 10000);
		check(l::residency_line(r) == "residency on: 10000 bytes in 2 files wired; 1 files skipped (ENOENT)");
	}
	::close(directory);
}

// 2. Refused, in a child whose RLIMIT_MEMLOCK is 0: the store opens and publishes, each costs one
// refused call, the counters and the line say off, and every knob reads its value from evicted files.
int refused(const std::filesystem::path &real, const std::filesystem::path &root) {
	struct rlimit limit{};
	check(::getrlimit(RLIMIT_MEMLOCK, &limit) == 0 && limit.rlim_cur == 0);
	{
		const auto store = open(real);
		const auto r = store->residency();
		const auto w = wanted(real);
		check(r.state == l::ResidencyState::Off && r.refusals == 1 && r.limit == 0);
		check(r.last_errno == EAGAIN || r.last_errno == ENOMEM || r.last_errno == EPERM);
		check(r.wired_files == 0 && r.wired_bytes == 0 && r.wanted_files == w.names.size() && r.wanted_bytes == w.bytes);
		check(l::residency_line(r).starts_with("residency off: refused (E"));
#ifdef __APPLE__
		// Nothing wired: the eviction drops every page but those of `change`, which the store maps to write.
		const auto [in, pages] = evicted(real, w, "change");
		check(pages > 0 && in == 0);
#else
		check(process_locked_bytes() == 0);
#endif
		reads_every_knob(real, 0);
	}
	const auto dir = fresh(root / "refused");
	const auto store = open(dir);
	check(store->residency().state == l::ResidencyState::Off && store->residency().refusals == 1); // `change`
	const auto a1 = generation(profile, "a", cursor('i', 1), {}, 0, {}, 2, 'a');
	check(store->publish({identity('c'), 1}, std::array{a1.prepared}) == 1 && table_verifies(dir, store->table()));
	check(store->residency().state == l::ResidencyState::Off && store->residency().refusals == 2);
	const auto a2 = generation(profile, "a", cursor('i', 2), {}, 0, {}, 1, 'x');
	check(store->publish({identity('c'), 2}, std::array{a2.prepared}) == 2 && table_verifies(dir, store->table()));
	check(store->residency().refusals == 3 && store->residency().wanted_bytes == wanted(dir).bytes);
	return 0;
}
// The bytes of the pages `path` locks.
std::uint64_t pages_of(const std::filesystem::path &path) {
	const auto page = std::uint64_t(::sysconf(_SC_PAGESIZE));
	return (std::filesystem::file_size(path) + page - 1) / page * page;
}
// 3. Partial, in a child whose RLIMIT_MEMLOCK holds `selected` and `change` and no more: the walk wires
// those two, the first `.image` is refused, and the counters say so by value (review T1).
int partial(const std::filesystem::path &real) {
	struct rlimit limit{};
	check(::getrlimit(RLIMIT_MEMLOCK, &limit) == 0 &&
		  limit.rlim_cur == pages_of(real / "selected") + pages_of(real / "change"));
	const auto store = open(real);
	const auto r = store->residency();
	const auto w = wanted(real);
	check(w.names.size() > 2);
	check(r.state == l::ResidencyState::Partial && r.refusals == 1 && r.limit == limit.rlim_cur);
	check(r.last_errno == EAGAIN || r.last_errno == ENOMEM || r.last_errno == EPERM);
	check(r.wired_files == 2 && r.wanted_files == w.names.size() && r.wanted_bytes == w.bytes);
	check(r.wired_bytes ==
		  std::filesystem::file_size(real / "selected") + std::filesystem::file_size(real / "change"));
	check(l::residency_line(r).starts_with("residency partial: " + std::to_string(r.wired_bytes) + " of " +
										   std::to_string(w.bytes) + " bytes in 2 of "));
	// The two wired files stay resident through an eviction.
	for (const auto *name : {"selected", "change"}) {
		Fd file(real / name);
		evict(file.fd);
		const auto [in, pages] = resident(file.fd);
		check(pages > 0 && in == pages);
	}
#ifndef __APPLE__
	check(process_locked_bytes() == limit.rlim_cur); // their pages, and no page of the refused `.image`
#endif
	return 0;
}
// Runs this binary's `mode` in a child whose RLIMIT_MEMLOCK soft limit is `soft` (inherited across exec).
void spawn(const char *self, const char *mode, std::uint64_t soft, std::vector<std::string> arguments) {
	struct rlimit limit{};
	check(::getrlimit(RLIMIT_MEMLOCK, &limit) == 0);
	struct rlimit lowered = limit;
	lowered.rlim_cur = rlim_t(soft);
	check(::setrlimit(RLIMIT_MEMLOCK, &lowered) == 0);
	std::vector<char *> argv{const_cast<char *>(self), const_cast<char *>(mode)};
	for (auto &argument : arguments)
		argv.push_back(argument.data());
	argv.push_back(nullptr);
	pid_t child = 0;
	const int spawned = ::posix_spawn(&child, self, nullptr, nullptr, argv.data(), environ);
	check(::setrlimit(RLIMIT_MEMLOCK, &limit) == 0);
	check(spawned == 0);
	int status = 0;
	check(::waitpid(child, &status, 0) == child);
	if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
		throw std::runtime_error(std::string(mode) + ": the child failed");
}

// 4. The cap (A1): a store opened with a cap below its reader files wires at most the cap's bytes and
// files, counts the rest as capped (not refused: no refusal, no errno), and its files read as before.
void capped(const std::filesystem::path &real) {
	const auto w = wanted(real);
	const auto size = [&](const char *name) { return std::filesystem::file_size(real / name); };
	const auto check_cap = [&](l::ResidencyCap cap, std::uint64_t files, std::uint64_t bytes) {
		const auto store = open(real, cap);
		const auto r = store->residency();
		check(w.names.size() > 4);
		check(r.state == (files ? l::ResidencyState::Partial : l::ResidencyState::Off));
		check(r.refusals == 0 && r.last_errno == 0 && r.skipped_files == 0);
		check(r.cap_bytes == cap.bytes && r.cap_files == cap.files);
		check(r.wired_files == files && r.wired_bytes == bytes);
		check(r.wanted_files == w.names.size() && r.wanted_bytes == w.bytes);
		check(r.capped_files == w.names.size() - files && r.capped_bytes == w.bytes - bytes);
		check(l::residency_line(r).find("capped at " + std::to_string(cap.bytes) + " bytes in " +
										std::to_string(cap.files) + " files, " + std::to_string(r.capped_files) +
										" files of " + std::to_string(r.capped_bytes) + " bytes left out") !=
			  std::string::npos);
		reads_every_knob(real, 0); // the unwired files read as before
	};
	check_cap({std::uint64_t(-1), 3}, 3, size("selected") + size("change") + std::filesystem::file_size(real / w.names[2]));
	check_cap({size("selected") + size("change"), std::uint64_t(-1)}, 2, size("selected") + size("change"));
	check_cap({std::uint64_t(-1), 0}, 0, 0);
	check_cap({0, std::uint64_t(-1)}, 0, 0);
}

// F1: a rename between a file's stat and its open puts a larger file under the name; the cap is
// checked against the opened file, so nothing past the bytes cap is wired and the file counts as capped.
void renamed_over_cap(const std::filesystem::path &root) {
	const auto dir = fresh(root / "over-cap");
	const auto page = std::size_t(::sysconf(_SC_PAGESIZE));
	const auto put = [&](const char *name, std::size_t size) {
		std::ofstream(dir / name, std::ios::binary) << std::string(size, 'x');
	};
	put("a", 100);
	put("big", 16 * page);
	const int directory = ::open(dir.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	check(directory >= 0);
	struct Seam {
		const std::filesystem::path *dir;
	} seam{&dir};
	l::detail::StoreResidency::install_stat_hook(
		[](void *context, const std::string &name) noexcept {
			if (name == "a") {
				const auto &dir = *static_cast<Seam *>(context)->dir;
				::rename((dir / "big").c_str(), (dir / "a").c_str());
			}
		},
		&seam);
	{
		l::detail::StoreResidency residency(true, {200, 10});
		const std::array<l::detail::StoreResidency::File, 1> files{{{"a"}}};
		residency.wire(directory, files);
		const auto r = residency.stats();
		check(r.wired_bytes == 0 && r.wired_files == 0 && r.refusals == 0);
		check(r.wanted_files == 1 && r.wanted_bytes == 16 * page && r.capped_files == 1 && r.capped_bytes == 16 * page);
	}
	l::detail::StoreResidency::install_stat_hook(nullptr, nullptr);
	::close(directory);
}

// The default cap (A2): under a quarter of Linux's default vm.max_map_count (65530), a bound in bytes
// (macOS has no RLIMIT_MEMLOCK bound), and the one the options carry.
void defaults() {
	constexpr auto cap = l::default_residency_cap;
	check(cap.bytes == (256ull << 20) && cap.files == 16000);
	check(cap.files <= 65530 / 4 && 65530 - cap.files >= 49530); // headroom of the default vm.max_map_count
	// R2's release workload (docs/perf/last-mile-reads.md, jobs 91b18f, 1d0ef8) wires whole.
	for (const auto [bytes, files] : {std::pair<std::uint64_t, std::uint64_t>{2802822, 27}, {4762618, 6003}})
		check(bytes <= cap.bytes && files <= cap.files);
	check(cap.files > 6003);                                        // one mapping per file at S1000
	check(cap.bytes < std::numeric_limits<std::uint64_t>::max() && cap.bytes > 4800000); // S1000's 4.8 MB fits
	check(l::AgentStore::Options{}.residency_cap == cap);
	check(l::ResidencyStats{}.cap_bytes == 0 && !l::AgentStore::Options{}.residency);
}

// 3. The report: the agent's log line at each state.
void report() {
	using S = l::ResidencyState;
	check(l::residency_line({S::On, 2802822, 22, 2802822, 22, 0, 0, 0}) ==
		  "residency on: 2802822 bytes in 22 files wired");
	check(l::residency_line({S::Off, 2802822, 22, 0, 0, 1, EAGAIN, 0}) ==
		  "residency off: refused (EAGAIN) with RLIMIT_MEMLOCK 0, store reader files 2802822 bytes in 22 files; "
		  "reads page in");
	check(l::residency_line({S::Partial, 2802822, 22, 65536, 3, 2, ENOMEM, 65536}) ==
		  "residency partial: 65536 of 2802822 bytes in 3 of 22 files wired; refused (ENOMEM) with RLIMIT_MEMLOCK "
		  "65536; the rest page in");
	check(l::residency_line({S::Off, 10, 1, 0, 0, 1, EPERM, ~std::uint64_t(0)}) ==
		  "residency off: refused (EPERM) with RLIMIT_MEMLOCK unlimited, store reader files 10 bytes in 1 files; "
		  "reads page in");
	check(l::residency_line({}) == "residency disabled");
	check(l::residency_line({S::Partial, 30, 3, 10, 1, 1, EAGAIN, 16384, 2, ENOENT}) ==
		  "residency partial: 10 of 30 bytes in 1 of 3 files wired; refused (EAGAIN) with RLIMIT_MEMLOCK 16384; "
		  "the rest page in; 2 files skipped (ENOENT)");
}
} // namespace

int main(int argc, char **argv) {
	try {
		if (argc == 4 && std::string_view(argv[1]) == "refused")
			return refused(argv[2], argv[3]);
		if (argc == 3 && std::string_view(argv[1]) == "renamed")
			return renamed_child(argv[2]);
		if (argc == 3 && std::string_view(argv[1]) == "partial")
			return partial(argv[2]);
		if (argc == 3 && std::string_view(argv[1]) == "grown")
			return grown_child(argv[2]);
		check(argc == 2);
		const std::filesystem::path root = argv[1];
		fresh(root);
		const auto real = fresh(root / "real");
		{
			detent::testing::GenerationWriter writer(real, detent::testing::GenerationWriter::Layout::PerNamespace);
			check(writer.publish_json(knobs_json(0)) == 1);
		}
		report();
		defaults();
		if (::geteuid() == 0)
			std::puts("test_store_residency: SKIP refused and partial: root is not bound by RLIMIT_MEMLOCK");
		else {
			spawn(argv[0], "refused", 0, {real.string(), root.string()});
			spawn(argv[0], "partial", pages_of(real / "selected") + pages_of(real / "change"), {real.string()});
		}
		struct rlimit limit{};
		check(::getrlimit(RLIMIT_MEMLOCK, &limit) == 0);
		limit.rlim_cur = limit.rlim_max;
		check(::setrlimit(RLIMIT_MEMLOCK, &limit) == 0);
		if (limit.rlim_cur != RLIM_INFINITY && limit.rlim_cur < (1u << 20))
			std::printf("test_store_residency: SKIP granted: RLIMIT_MEMLOCK hard limit %llu\n",
						static_cast<unsigned long long>(limit.rlim_cur));
		else {
			granted(real, root);
			capped(real);
			renamed_over_cap(root);
			const auto exact = renamed(fresh(root / "renamed-twin"));
			spawn(argv[0], "renamed", exact, {(root / "renamed").string()});
			spawn(argv[0], "grown", 2 * std::uint64_t(::sysconf(_SC_PAGESIZE)), {(root / "grown").string()});
			failed_namespace(root);
			skipped_file(root);
		}
		std::filesystem::remove_all(root);
	} catch (const std::exception &error) {
		std::fprintf(stderr, "FAIL test_store_residency: %s\n", error.what());
		return 1;
	}
	return 0;
}

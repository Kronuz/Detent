// Last-mile read probe (docs/design/last-mile-reads.md, docs/perf/last-mile-reads.md): the release
// workload's stores and the reader core's warm and cold cells, timed with steady_clock per call.
//   lmr_probe generate DIR S4|S1000               the store: 100,000 int knobs and NS:tick per namespace
//   lmr_probe publish DIR S4|S1000 PERIOD_MS      a one-knob delta per period, round-robin, until killed
//   lmr_probe first DIR NAME LOW HIGH [HASH]      C1/C3: detent_open and the first detent_get, one JSON line
//   lmr_probe warm DIR S4|S1000 CALLS OUT         W: hot, scattered and hashed loops; samples to OUT.<case>
//   lmr_probe replace DIR S4|S1000 COUNT          C2: publish to a namespace, time its first read
//       (LMR_CALIBRATE=1: a fixed CPU loop timed just before each read, as calibration_ns)
//   lmr_probe touch DIR S4|S1000 COUNT            C4: first reads of COUNT keys in a fresh handle
//   lmr_probe pageout DIR                         C3p: evict DIR's file pages (vnodes stay cached), one JSON line
//   lmr_probe lock DIR                            residency: mlock every file of DIR, one JSON line, hold until stdin closes
//   lmr_probe agent DIR                           the agent store's residency (store-residency.md): DIR opened by an
//       AgentStore with residency on, its counters as one JSON line, held until stdin closes; a tree without
//       residency prints {"state":"absent"} and holds nothing
//   lmr_probe resident DIR OUT                    the page ranges resident in DIR's files, to OUT (name offset length)
//       (`first` with LMR_PREFETCH=OUT: the oracle; every range is read by its own thread from the timed start)
//   lmr_probe spawn COUNT OUT -- CMD...           wall time of COUNT runs of CMD, spawn to exit
//   lmr_probe hook COUNT LIBRARY -- CMD...        as spawn, LIBRARY inserted and FRP set: one JSON line per
//       run with the spawn, the child's hook and FRP marks on the shared clock, and the child's rusage
// Built with LMR_HOOK, this file is that library: its constructor and exit handler print their times.
#ifdef LMR_HOOK
#include <cstdio>
#include <cstdlib>
#include <mach/mach_time.h>
#include <sys/resource.h>

namespace {
unsigned long long hook_ns() {
	mach_timebase_info_data_t base{};
	mach_timebase_info(&base);
	return mach_absolute_time() * base.numer / base.denom;
}
unsigned long long init_ns = 0;
rusage init_usage{};
void hook_exit() {
	const auto exit_ns = hook_ns();
	rusage u{};
	::getrusage(RUSAGE_SELF, &u);
	std::fprintf(stderr, "LMRHOOK {\"init\":%llu,\"exit\":%llu,\"init_minor\":%ld,\"init_major\":%ld,\"minor\":%ld,\"major\":%ld}\n",
				 init_ns, exit_ns, init_usage.ru_minflt, init_usage.ru_majflt, u.ru_minflt, u.ru_majflt);
}
__attribute__((constructor)) void hook_start() {
	init_ns = hook_ns();
	::getrusage(RUSAGE_SELF, &init_usage);
	std::atexit(hook_exit);
}
} // namespace
#else
#include "detent/reader.h"
#include "detent_local/read_counters.hh"
#include "detent_testing/generation_writer.hh"
#if __has_include("detent_local/store_residency.hh")
#include "detent_local/agent_store.hh"
#define LMR_RESIDENCY 1
#endif
#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <mach/mach_time.h>
#include <random>
#include <spawn.h>
#include <stdexcept>
#include <string>
#include <filesystem>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <vector>

extern char **environ;

namespace {
using Clock = std::chrono::steady_clock;
constexpr std::size_t knobs = 100'000;

std::int64_t ns(Clock::time_point from, Clock::time_point to) {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(to - from).count();
}
struct Shape {
	std::size_t namespaces;
	std::string prefix;
	int width;
};
Shape shape(const std::string &name) {
	if (name == "S4") return {4, "load", 1};
	if (name == "S1000") return {1000, "n", 3};
	throw std::invalid_argument("shape must be S4 or S1000");
}
std::string pad(std::size_t value, int width) {
	auto text = std::to_string(value);
	return std::string(text.size() < std::size_t(width) ? width - text.size() : 0, '0') + text;
}
std::string space(const Shape &s, std::size_t j) { return s.prefix + pad(j, s.width); }
// Knob i: NS(i % namespaces):k<i, 7 digits> = 3i + 1; one in ten rolls out 3i + 2 to half the hashes.
std::string name(const Shape &s, std::size_t i) { return space(s, i % s.namespaces) + ":k" + pad(i, 7); }
bool rollout(std::size_t i) { return i % 10 == 9; }

struct Usage {
	std::int64_t user_us, system_us, minor, major, inblock;
};
Usage usage() {
	rusage u{};
	::getrusage(RUSAGE_SELF, &u);
	const auto us = [](const timeval &t) { return std::int64_t(t.tv_sec) * 1000000 + t.tv_usec; };
	return {us(u.ru_utime), us(u.ru_stime), u.ru_minflt, u.ru_majflt, u.ru_inblock};
}
// The profile build (`last-mile-reads.sh profile-prepare`) includes first-read-probe.py's marks: each
// timed read starts them afresh and prints each label's summed nanoseconds.
#ifdef LMR_FRP
void marks_reset() {
	frp::count = 0;
	FRP("start");
}
int frp_count() { return frp::count; }
void marks_print(std::size_t limit = 256) {
	mach_timebase_info_data_t base{};
	mach_timebase_info(&base);
	std::vector<std::pair<std::string, unsigned long long>> sums;
	std::vector<int> counts;
	for (int i = 1; i < std::min<int>(frp::count, int(limit)); ++i) {
		const std::string label = frp::marks[i].label;
		const auto delta = (frp::marks[i].t - frp::marks[i - 1].t) * base.numer / base.denom;
		auto at = std::find_if(sums.begin(), sums.end(), [&](const auto &p) { return p.first == label; });
		if (at == sums.end()) sums.emplace_back(label, delta), counts.push_back(1);
		else at->second += delta, ++counts[std::size_t(at - sums.begin())];
	}
	std::cout << ",\"marks\":{";
	for (std::size_t i = 0; i != sums.size(); ++i)
		std::cout << (i ? "," : "") << '"' << sums[i].first << "\":" << sums[i].second;
	// How often each mark ran: seg.mmap is a segment opened, seg.bitmap one published (opened or
	// adopted), page.verify a page hashed.
	std::cout << "},\"mark_counts\":{";
	for (std::size_t i = 0; i != sums.size(); ++i)
		std::cout << (i ? "," : "") << '"' << sums[i].first << "\":" << counts[i];
	std::cout << '}';
}
#else
void marks_reset() {}
int frp_count() { return 0; }
void marks_print(std::size_t = 256) {}
#endif
namespace counters = detent::local::counters;
// With DETENT_READ_COUNTERS (`last-mile-reads.sh profile-prepare OUT counters`): what one read did.
void counters_print(const counters::Snapshot &d) {
	if (!counters::enabled)
		return;
	std::cout << ",\"counters\":{\"record_opens\":" << d.record_opens << ",\"table_bytes\":" << d.table_bytes
			  << ",\"segment_opens\":" << d.segment_opens << ",\"pages_verified\":" << d.pages_verified
			  << ",\"bytes_hashed\":" << d.bytes_hashed << ",\"namespaces_attached\":" << d.namespaces_attached << '}';
}
detent_reader *open(const std::string &store) {
	const detent_open_options options{sizeof options, {store.data(), store.size()}, nullptr, 0, std::uint32_t(::getuid())};
	detent_reader *reader = nullptr;
	if (const auto status = detent_open(&options, &reader); status != DETENT_OK)
		throw std::runtime_error(std::string("detent_open: ") + detent_status_name(status));
	return reader;
}
std::int64_t get(detent_reader *reader, const std::string &name, const std::string *hash = nullptr) {
	std::int64_t value = -1;
	const detent_str h = hash ? detent_str{hash->data(), hash->size()} : detent_str{};
	if (const auto status = detent_get(reader, {name.data(), name.size()}, h, {}, -1, &value); status != DETENT_OK)
		throw std::runtime_error("detent_get " + name + ": " + detent_status_name(status));
	return value;
}
void check(std::size_t i, std::int64_t value, bool hashed) {
	const auto low = std::int64_t(3 * i + 1);
	if (value != low && !(hashed && rollout(i) && value == low + 1))
		throw std::runtime_error("value differs for knob " + std::to_string(i));
}

int generate(const std::string &store, const Shape &s) {
	detent::Snapshot snapshot;
	snapshot.source_id = "last-mile-reads";
	detent::flat_map_builder<detent::KnobName, detent::KnobDef, std::less<>> builder(snapshot.knobs);
	builder.reserve(knobs + s.namespaces);
	for (std::size_t i = 0; i != knobs; ++i) {
		detent::KnobDef def;
		def.default_value = std::int64_t(3 * i + 1);
		if (rollout(i)) {
			def.rollout_pct = 50;
			def.rollout_value = def.default_value + 1;
		}
		builder.push(name(s, i), std::move(def));
	}
	for (std::size_t j = 0; j != s.namespaces; ++j)
		builder.push(space(s, j) + ":tick", detent::KnobDef{});
	if (builder.finish())
		throw std::logic_error("duplicate knob");
	const auto start = Clock::now();
	detent::testing::GenerationWriter writer(store, detent::testing::GenerationWriter::Layout::PerNamespace);
	const auto revision = writer.publish(snapshot);
	std::cout << "{\"revision\":" << revision << ",\"namespaces\":" << s.namespaces << ",\"knobs\":" << knobs
			  << ",\"publish_ns\":" << ns(start, Clock::now()) << "}\n";
	return 0;
}
std::vector<std::string> scope(const Shape &s) {
	std::vector<std::string> names;
	for (std::size_t j = 0; j != s.namespaces; ++j)
		names.push_back(space(s, j));
	std::sort(names.begin(), names.end());
	return names;
}
[[noreturn]] void publish(const std::string &store, const Shape &s, int period_ms) {
	detent::testing::GenerationWriter writer(store, detent::testing::GenerationWriter::Layout::PerNamespace);
	const auto names = scope(s);
	for (std::int64_t tick = 1;; ++tick) {
		const auto &target = names[std::size_t(tick) % names.size()];
		writer.publish_delta(names, target, {{target + ":tick", tick}}, {});
		if (tick == 1)
			std::cout << "publishing" << std::endl;
		if (tick % 16 == 0)
			writer.collect();
		std::this_thread::sleep_for(std::chrono::milliseconds(period_ms));
	}
}
// The oracle: ranges a cold read pulled in (from `resident`), each preread by its own thread.
struct Range {
	std::string path;
	off_t offset;
	std::size_t length;
};
std::vector<Range> ranges(const std::string &store, const char *file) {
	std::vector<Range> out;
	std::ifstream in(file);
	std::string name;
	long long offset = 0;
	std::size_t length = 0;
	while (in >> name >> offset >> length)
		out.push_back({store + "/" + name, off_t(offset), length});
	return out;
}
// One fresh-process first read: the open and the first get, each with its wall, CPU and faults.
int first(const std::string &store, const std::string &key, std::int64_t low, std::int64_t high, const char *hash) {
	const std::string h = hash ? hash : "";
	const char *prefetch = std::getenv("LMR_PREFETCH");
	const auto oracle = prefetch ? ranges(store, prefetch) : std::vector<Range>{};
	std::vector<std::thread> threads;
	std::atomic<std::int64_t> prefetched{0};
	marks_reset();
	const auto u0 = usage();
	const auto t0 = Clock::now();
	for (const auto &range : oracle)
		threads.emplace_back([&range, &prefetched, t0] {
			std::vector<char> buffer(range.length);
			const int fd = ::open(range.path.c_str(), O_RDONLY | O_CLOEXEC);
			if (fd < 0 || ::pread(fd, buffer.data(), range.length, range.offset) < 0)
				std::abort();
			::close(fd);
			const auto done = ns(t0, Clock::now());
			for (auto seen = prefetched.load(); seen < done && !prefetched.compare_exchange_weak(seen, done);) {
			}
		});
	auto *reader = open(store);
	const auto t1 = Clock::now();
	const auto u1 = usage();
	const auto value = get(reader, key, hash ? &h : nullptr);
	const auto t2 = Clock::now();
	const auto u2 = usage();
	for (auto &thread : threads)
		thread.join();
	if (value < low || value > high)
		throw std::runtime_error("first value differs");
	const auto phase = [](const char *label, std::int64_t wall, const Usage &a, const Usage &b) {
		std::cout << ",\"" << label << "_ns\":" << wall << ",\"" << label << "_user_us\":" << b.user_us - a.user_us
				  << ",\"" << label << "_system_us\":" << b.system_us - a.system_us << ",\"" << label
				  << "_minor\":" << b.minor - a.minor << ",\"" << label << "_major\":" << b.major - a.major << ",\""
				  << label << "_inblock\":" << b.inblock - a.inblock;
	};
	std::cout << "{\"total_ns\":" << ns(t0, t2);
	phase("open", ns(t0, t1), u0, u1);
	phase("get", ns(t1, t2), u1, u2);
	if (prefetch) {
		std::size_t bytes = 0;
		for (const auto &range : oracle)
			bytes += range.length;
		std::cout << ",\"prefetch_ns\":" << prefetched.load() << ",\"prefetch_ranges\":" << oracle.size()
				  << ",\"prefetch_bytes\":" << bytes;
	}
	marks_print();
	std::cout << "}\n";
	detent_close(reader);
	return 0;
}
void save(const std::string &path, std::vector<std::uint32_t> &samples) {
	std::ofstream out(path, std::ios::binary);
	out.write(reinterpret_cast<const char *>(samples.data()), std::streamsize(samples.size() * sizeof samples[0]));
	if (!out)
		throw std::runtime_error("cannot write " + path);
}
// Warm loops on one handle: every key read once before timing; one sample per call.
int warm(const std::string &store, const Shape &s, std::size_t calls, const std::string &out) {
	std::mt19937_64 random(0x4c4d52);
	std::vector<std::size_t> scattered(10'000), hashed(10'000);
	for (auto &i : scattered)
		i = random() % knobs;
	for (auto &i : hashed)
		i = (random() % (knobs / 10)) * 10 + 9;
	std::vector<std::string> names, hashes;
	auto *reader = open(store);
	const auto t0 = Clock::now();
	for (const auto *set : {&scattered, &hashed})
		for (const auto i : *set)
			check(i, get(reader, name(s, i)), false);
	for (std::size_t j = 0; j != hashed.size(); ++j)
		hashes.push_back("user-" + std::to_string(j));
	const auto warmup_ns = ns(t0, Clock::now());
	const std::size_t hot = 12'345;
	struct Case {
		const char *label;
		const std::vector<std::size_t> *keys;
		bool hashed;
	};
	const std::vector<std::size_t> hot_keys{hot};
	std::cout << "{\"warmup_ns\":" << warmup_ns;
	for (const Case c : {Case{"hot", &hot_keys, false}, Case{"scattered", &scattered, false}, Case{"hashed", &hashed, true}}) {
		std::vector<std::string> keys;
		for (const auto i : *c.keys)
			keys.push_back(name(s, i));
		std::vector<std::uint32_t> samples(calls);
		const auto start = Clock::now();
		for (std::size_t n = 0; n != calls; ++n) {
			const auto k = n % keys.size();
			const auto *h = c.hashed ? &hashes[k] : nullptr;
			const auto a = Clock::now();
			const auto value = get(reader, keys[k], h);
			const auto b = Clock::now();
			samples[n] = std::uint32_t(ns(a, b));
			check((*c.keys)[k], value, c.hashed);
		}
		std::cout << ",\"" << c.label << "_loop_ns\":" << ns(start, Clock::now());
		save(out + "." + c.label, samples);
	}
	std::cout << "}\n";
	detent_close(reader);
	return 0;
}
// A fixed CPU-bound loop: when it runs slow beside a slow read, the CPU is slow, not the read's path.
std::uint64_t calibrate() {
	std::uint64_t x = 0x9e3779b97f4a7c15ull;
	for (int k = 0; k != 20000; ++k)
		x ^= x << 13, x ^= x >> 7, x ^= x << 17;
	return x;
}
// C2: each sample publishes a one-knob delta to a namespace, then times the first read in it (the
// changed knob or an unchanged one, alternately) and a second read of the same key. Each record
// carries its publish index and whether the writer collected right before it.
int replace(const std::string &store, const Shape &s, std::size_t count) {
	const bool calibrating = std::getenv("LMR_CALIBRATE") != nullptr;
	volatile std::uint64_t sink = 0;
	detent::testing::GenerationWriter writer(store, detent::testing::GenerationWriter::Layout::PerNamespace);
	const auto names = scope(s);
	auto *reader = open(store);
	std::mt19937_64 random(0x43325f);
	for (std::size_t j = 0; j != s.namespaces; ++j)
		(void)get(reader, space(s, j) + ":tick");
	for (std::size_t n = 0; n != count; ++n) {
		const auto j = std::size_t(random() % s.namespaces);
		const auto tick = std::int64_t(writer.revision() + 1);
		const auto t0 = Clock::now();
		writer.publish_delta(names, space(s, j), {{space(s, j) + ":tick", tick}}, {});
		const auto publish_ns = ns(t0, Clock::now());
		const bool collected = (n + 1) % 16 == 0;
		if (collected)
			writer.collect();
		std::this_thread::sleep_for(std::chrono::milliseconds(2));
		const bool changed = n % 2 == 0;
		std::int64_t calibration_ns = 0;
		if (calibrating) {
			const auto k0 = Clock::now();
			sink = sink + calibrate();
			calibration_ns = ns(k0, Clock::now());
		}
		std::size_t i = (random() % (knobs / s.namespaces)) * s.namespaces + j;
		const auto key = changed ? space(s, j) + ":tick" : name(s, i);
		const auto u0 = usage();
		const auto k0 = counters::snapshot();
		marks_reset();
		const auto a = Clock::now();
		const auto value = get(reader, key);
		const auto b = Clock::now();
		const auto k1 = counters::snapshot();
		const auto u1 = usage();
		const std::size_t first_marks = std::size_t(frp_count());
		(void)get(reader, key);
		const auto c = Clock::now();
		if (changed ? value != tick : (check(i, value, false), false))
			throw std::runtime_error("replaced value differs");
		std::cout << "{\"kind\":\"" << (changed ? "changed" : "unchanged") << "\",\"first_ns\":" << ns(a, b)
				  << ",\"second_ns\":" << ns(b, c) << ",\"publish_ns\":" << publish_ns
				  << ",\"user_us\":" << u1.user_us - u0.user_us << ",\"system_us\":" << u1.system_us - u0.system_us
				  << ",\"minor\":" << u1.minor - u0.minor << ",\"major\":" << u1.major - u0.major << ",\"index\":" << n
				  << ",\"after_collect\":" << int(collected) << ",\"calibration_ns\":" << calibration_ns;
		counters_print(k1 - k0);
		marks_print(first_marks);
		std::cout << "}\n";
	}
	detent_close(reader);
	return 0;
}
// C4: attach every namespace, then the first read of each of COUNT distinct keys.
int touch(const std::string &store, const Shape &s, std::size_t count) {
	auto *reader = open(store);
	for (std::size_t j = 0; j != s.namespaces; ++j)
		(void)get(reader, space(s, j) + ":tick");
	std::mt19937_64 random(0x43345f);
	std::vector<std::size_t> keys(knobs);
	for (std::size_t i = 0; i != knobs; ++i)
		keys[i] = i;
	std::shuffle(keys.begin(), keys.end(), random);
	for (std::size_t n = 0; n != count; ++n) {
		const auto key = name(s, keys[n]);
		const auto u0 = usage();
		const auto a = Clock::now();
		const auto value = get(reader, key);
		const auto b = Clock::now();
		const auto u1 = usage();
		check(keys[n], value, false);
		std::cout << "{\"first_ns\":" << ns(a, b) << ",\"minor\":" << u1.minor - u0.minor << "}\n";
	}
	detent_close(reader);
	return 0;
}
// Spawn to exit of CMD, COUNT times, its output to /dev/null; samples to OUT.
int spawn(std::size_t count, const std::string &out, char **command) {
	posix_spawn_file_actions_t actions;
	posix_spawn_file_actions_init(&actions);
	posix_spawn_file_actions_addopen(&actions, 1, "/dev/null", O_WRONLY, 0);
	std::vector<std::uint32_t> samples(count);
	for (std::size_t n = 0; n != count; ++n) {
		pid_t pid = 0;
		const auto a = Clock::now();
		if (const int error = posix_spawn(&pid, command[0], &actions, nullptr, command, environ); error != 0)
			throw std::runtime_error(std::string("posix_spawn: ") + std::strerror(error));
		int status = 0;
		if (::waitpid(pid, &status, 0) != pid || !WIFEXITED(status) || WEXITSTATUS(status) != 0)
			throw std::runtime_error(std::string(command[0]) + " failed");
		samples[n] = std::uint32_t(ns(a, Clock::now()));
	}
	posix_spawn_file_actions_destroy(&actions);
	save(out, samples);
	return 0;
}
std::uint64_t now_ns() {
	mach_timebase_info_data_t base{};
	mach_timebase_info(&base);
	return mach_absolute_time() * base.numer / base.denom;
}
std::string line_after(const std::string &text, const std::string &tag) {
	const auto at = text.find(tag);
	if (at == std::string::npos)
		return "null";
	const auto from = at + tag.size();
	return text.substr(from, text.find('\n', from) - from);
}
// The hook (this file built with LMR_HOOK) reports its constructor and exit times; the child's FRP dump
// its marks; the parent its spawn and reap times and the child's rusage, all on mach_absolute_time.
int hook(std::size_t count, const std::string &library, char **command) {
	std::vector<std::string> variables{"DYLD_INSERT_LIBRARIES=" + library, "FRP=1"};
	for (char **e = environ; *e; ++e)
		variables.emplace_back(*e);
	std::vector<char *> env;
	for (auto &v : variables)
		env.push_back(v.data());
	env.push_back(nullptr);
	for (std::size_t n = 0; n != count; ++n) {
		int fds[2];
		if (::pipe(fds) != 0)
			throw std::runtime_error("pipe");
		posix_spawn_file_actions_t actions;
		posix_spawn_file_actions_init(&actions);
		posix_spawn_file_actions_addopen(&actions, 1, "/dev/null", O_WRONLY, 0);
		posix_spawn_file_actions_adddup2(&actions, fds[1], 2);
		posix_spawn_file_actions_addclose(&actions, fds[0]);
		posix_spawn_file_actions_addclose(&actions, fds[1]);
		pid_t pid = 0;
		const auto t0 = now_ns();
		if (const int error = posix_spawn(&pid, command[0], &actions, nullptr, command, env.data()); error != 0)
			throw std::runtime_error(std::string("posix_spawn: ") + std::strerror(error));
		::close(fds[1]);
		std::string err;
		char buffer[4096];
		for (ssize_t got; (got = ::read(fds[0], buffer, sizeof buffer)) > 0;)
			err.append(buffer, std::size_t(got));
		::close(fds[0]);
		int status = 0;
		rusage u{};
		if (::wait4(pid, &status, 0, &u) != pid || !WIFEXITED(status) || WEXITSTATUS(status) != 0)
			throw std::runtime_error(std::string(command[0]) + " failed: " + err);
		const auto t1 = now_ns();
		posix_spawn_file_actions_destroy(&actions);
		const auto times = line_after(err, "LMRHOOK ");
		if (times == "null")
			throw std::runtime_error("the hook did not run (DYLD_INSERT_LIBRARIES ignored?): " + err);
		const auto us = [](const timeval &t) { return std::int64_t(t.tv_sec) * 1000000 + t.tv_usec; };
		std::cout << "{\"t0\":" << t0 << ",\"t1\":" << t1 << ",\"user_us\":" << us(u.ru_utime)
				  << ",\"system_us\":" << us(u.ru_stime) << ",\"minor\":" << u.ru_minflt << ",\"major\":" << u.ru_majflt
				  << ",\"hook\":" << times << ",\"frp\":" << line_after(err, "LMRFRP ") << "}\n";
	}
	return 0;
}
std::size_t count(const char *text) { return std::stoull(text); }
} // namespace

// C3p: every file page of DIR dropped from the page cache (msync MS_INVALIDATE on a shared mapping,
// as vmtouch -e does on macOS) while the files' vnodes stay cached; mincore counts what stayed.
int pageout(const std::string &dir) {
	const auto page = std::size_t(::getpagesize());
	std::size_t files = 0, pages = 0, resident = 0, refused = 0;
	for (const auto &entry : std::filesystem::directory_iterator(dir)) {
		if (!entry.is_regular_file())
			continue;
		const int fd = ::open(entry.path().c_str(), O_RDONLY | O_CLOEXEC);
		struct stat info{};
		if (fd < 0 || ::fstat(fd, &info) != 0)
			throw std::runtime_error("cannot open " + entry.path().string());
		const auto length = std::size_t(info.st_size);
		if (length) {
			void *map = ::mmap(nullptr, length, PROT_READ, MAP_SHARED, fd, 0);
			if (map == MAP_FAILED)
				throw std::runtime_error("cannot map " + entry.path().string());
			if (::msync(map, length, MS_INVALIDATE) != 0)
				++refused; // pages wired by another process (`lock`); mincore counts what stayed
			std::vector<char> in((length + page - 1) / page);
			if (::mincore(map, length, in.data()) != 0)
				throw std::runtime_error("mincore " + entry.path().string());
			pages += in.size();
			resident += std::size_t(std::count_if(in.begin(), in.end(), [](char c) { return c & 1; }));
			::munmap(map, length);
		}
		::close(fd);
		++files;
	}
	std::cout << "{\"files\":" << files << ",\"pages\":" << pages << ",\"resident_after\":" << resident
			  << ",\"refused\":" << refused << "}\n";
	return 0;
}
// Residency: every file of DIR mapped and wired (mlock), as an agent holding its index would; the
// lock holds until stdin closes. Prints the files, bytes wired and the wall time the wiring took.
int lock(const std::string &dir) {
	const auto t0 = Clock::now();
	std::size_t files = 0, bytes = 0;
	std::vector<std::pair<void *, std::size_t>> maps;
	for (const auto &entry : std::filesystem::directory_iterator(dir)) {
		if (!entry.is_regular_file())
			continue;
		const int fd = ::open(entry.path().c_str(), O_RDONLY | O_CLOEXEC);
		struct stat info{};
		if (fd < 0 || ::fstat(fd, &info) != 0)
			throw std::runtime_error("cannot open " + entry.path().string());
		const auto length = std::size_t(info.st_size);
		if (length) {
			void *map = ::mmap(nullptr, length, PROT_READ, MAP_SHARED, fd, 0);
			if (map == MAP_FAILED || ::mlock(map, length) != 0)
				throw std::runtime_error("cannot lock " + entry.path().string() + ": " + std::strerror(errno));
			maps.emplace_back(map, length);
			bytes += length;
		}
		::close(fd);
		++files;
	}
	std::cout << "{\"files\":" << files << ",\"locked_bytes\":" << bytes << ",\"lock_ns\":" << ns(t0, Clock::now())
			  << "}" << std::endl;
	for (std::string line; std::getline(std::cin, line);) {
	}
	for (const auto &[map, length] : maps)
		::munmap(map, length);
	return 0;
}
// The page ranges resident in DIR's files (mincore on a fresh mapping faults nothing in).
int resident(const std::string &dir, const std::string &out) {
	const auto page = std::size_t(::getpagesize());
	std::ofstream list(out);
	std::size_t count = 0, bytes = 0;
	for (const auto &entry : std::filesystem::directory_iterator(dir)) {
		if (!entry.is_regular_file())
			continue;
		const int fd = ::open(entry.path().c_str(), O_RDONLY | O_CLOEXEC);
		struct stat info{};
		if (fd < 0 || ::fstat(fd, &info) != 0)
			throw std::runtime_error("cannot open " + entry.path().string());
		const auto length = std::size_t(info.st_size);
		if (length) {
			void *map = ::mmap(nullptr, length, PROT_READ, MAP_SHARED, fd, 0);
			std::vector<char> in((length + page - 1) / page);
			if (map == MAP_FAILED || ::mincore(map, length, in.data()) != 0)
				throw std::runtime_error("mincore " + entry.path().string());
			for (std::size_t i = 0; i != in.size();) {
				if (!(in[i] & 1)) {
					++i;
					continue;
				}
				auto j = i;
				while (j != in.size() && (in[j] & 1))
					++j;
				const auto size = std::min(j * page, length) - i * page;
				list << entry.path().filename().string() << ' ' << i * page << ' ' << size << '\n';
				++count;
				bytes += size;
				i = j;
			}
			::munmap(map, length);
		}
		::close(fd);
	}
	if (!list)
		throw std::runtime_error("cannot write " + out);
	std::cout << "{\"ranges\":" << count << ",\"bytes\":" << bytes << "}\n";
	return 0;
}
// The agent store over DIR with residency on, as the managed agent opens it; held until stdin closes.
int agent(const std::string &dir) {
#ifdef LMR_RESIDENCY
	namespace l = detent::local;
	namespace c = kronuz::io::completion;
	const auto t0 = Clock::now();
	l::AgentStore::Options options;
	options.residency = true;
	l::AgentStore store(std::make_shared<c::PosixIO>(dir, c::PosixIOOptions{c::FlushMode::full}, 0600), options);
	const auto r = store.residency();
	static constexpr const char *states[] = {"disabled", "on", "partial", "off"};
	std::cout << "{\"state\":\"" << states[int(r.state)] << "\",\"wanted_bytes\":" << r.wanted_bytes
			  << ",\"wanted_files\":" << r.wanted_files << ",\"wired_bytes\":" << r.wired_bytes
			  << ",\"wired_files\":" << r.wired_files << ",\"refusals\":" << r.refusals
			  << ",\"open_ns\":" << ns(t0, Clock::now()) << "}" << std::endl;
#else
	(void)dir;
	std::cout << "{\"state\":\"absent\"}" << std::endl;
#endif
	for (std::string line; std::getline(std::cin, line);) {
	}
	return 0;
}
int main(int argc, char **argv) try {
	const std::string mode = argc > 1 ? argv[1] : "";
	if (mode == "generate" && argc == 4) return generate(argv[2], shape(argv[3]));
	if (mode == "publish" && argc == 5) publish(argv[2], shape(argv[3]), int(count(argv[4])));
	if (mode == "first" && (argc == 6 || argc == 7))
		return first(argv[2], argv[3], std::stoll(argv[4]), std::stoll(argv[5]), argc == 7 ? argv[6] : nullptr);
	if (mode == "warm" && argc == 6) return warm(argv[2], shape(argv[3]), count(argv[4]), argv[5]);
	if (mode == "replace" && argc == 5) return replace(argv[2], shape(argv[3]), count(argv[4]));
	if (mode == "touch" && argc == 5) return touch(argv[2], shape(argv[3]), count(argv[4]));
	if (mode == "pageout" && argc == 3) return pageout(argv[2]);
	if (mode == "resident" && argc == 4) return resident(argv[2], argv[3]);
	if (mode == "lock" && argc == 3) return lock(argv[2]);
	if (mode == "agent" && argc == 3) return agent(argv[2]);
	if (mode == "spawn" && argc > 5 && std::string(argv[4]) == "--") return spawn(count(argv[2]), argv[3], argv + 5);
	if (mode == "hook" && argc > 5 && std::string(argv[4]) == "--") return hook(count(argv[2]), argv[3], argv + 5);
	throw std::invalid_argument("see the usage at the top of docs/perf/last-mile-reads-probe.cc");
} catch (const std::exception &e) {
	std::cerr << "lmr_probe: " << e.what() << '\n';
	return 1;
}
#endif

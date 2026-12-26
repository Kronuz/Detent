// User-path reads through the public C API (libdetent_reader), for benchmarks/user_paths/run.py.
//
//   detent_user_paths_read first STORE KNOBS INDEX
//       One fresh-process read: detent_open and the first detent_get of knob INDEX, timed in-process
//       (process launch and dynamic loading are outside the span). Prints one JSON line with the
//       open, get and total nanoseconds and the page faults the span took.
//   detent_user_paths_read warm STORE KNOBS CALLS
//       Steady-state lookups on one open handle: a hot case (one knob) and a scattered case (10,000
//       knobs drawn across the store), each warmed untimed, then CALLS lookups each timed with
//       steady_clock (the clock's own cost included). Prints one JSON line with p50 and p99 per case.
//
// UP_MAPPING_BYTES, when set, is detent_open's mapping_bytes. The corpus is run.py's: knob i is
// `n<i % 100>:k<i>` (three and seven digits) holding 3i + 1.
#include "detent/reader.h"

#include <algorithm>
#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <sys/resource.h>
#include <unistd.h>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;

std::string name(std::uint64_t i) {
	char text[32];
	std::snprintf(text, sizeof text, "n%03" PRIu64 ":k%07" PRIu64, i % 100, i);
	return text;
}
std::int64_t expected(std::uint64_t i) { return std::int64_t(3 * i + 1); }

// The scattered draw every API's probe shares: xorshift64 from 0x4c4d52, modulo the knob count.
std::vector<std::uint64_t> scattered(std::uint64_t knobs) {
	std::uint64_t state = 0x4c4d52;
	std::vector<std::uint64_t> keys(10'000);
	for (auto &key : keys) {
		state ^= state << 13;
		state ^= state >> 7;
		state ^= state << 17;
		key = state % knobs;
	}
	return keys;
}

[[noreturn]] void fail(const char *what, detent_status status) {
	std::fprintf(stderr, "FAIL %s: %s\n", what, detent_status_name(status));
	std::exit(1);
}

detent_reader *open(const char *store) {
	detent_open_options options{};
	options.size = sizeof options;
	options.store = {store, std::char_traits<char>::length(store)};
	options.publisher_uid = ::getuid();
	if (const char *cap = std::getenv("UP_MAPPING_BYTES")) // run.py's cap; unset is the 512 MiB default
		options.mapping_bytes = std::strtoull(cap, nullptr, 10);
	detent_reader *reader = nullptr;
	if (const auto status = detent_open(&options, &reader); status != DETENT_OK)
		fail("detent_open", status);
	return reader;
}

std::int64_t get(detent_reader *reader, const std::string &key) {
	std::int64_t value = 0;
	if (const auto status = detent_get(reader, {key.data(), key.size()}, {}, {}, -1, &value); status != DETENT_OK)
		fail(key.c_str(), status);
	return value;
}

int first(const char *store, std::uint64_t index) {
	const auto key = name(index);
	rusage before{}, after{};
	::getrusage(RUSAGE_SELF, &before);
	const auto t0 = Clock::now();
	auto *reader = open(store);
	const auto t1 = Clock::now();
	const auto value = get(reader, key);
	const auto t2 = Clock::now();
	::getrusage(RUSAGE_SELF, &after);
	if (value != expected(index)) {
		std::fprintf(stderr, "FAIL %s: %" PRId64 "\n", key.c_str(), value);
		return 1;
	}
	const auto ns = [](auto d) { return std::chrono::duration_cast<std::chrono::nanoseconds>(d).count(); };
	std::printf("{\"open_ns\":%lld,\"get_ns\":%lld,\"total_ns\":%lld,\"major_faults\":%ld,\"minor_faults\":%ld}\n",
				static_cast<long long>(ns(t1 - t0)), static_cast<long long>(ns(t2 - t1)),
				static_cast<long long>(ns(t2 - t0)), after.ru_majflt - before.ru_majflt,
				after.ru_minflt - before.ru_minflt);
	detent_close(reader);
	return 0;
}

int warm(const char *store, std::uint64_t knobs, std::size_t calls) {
	auto *reader = open(store);
	const std::vector<std::pair<const char *, std::vector<std::uint64_t>>> cases{
		{"hot", {12'345 % knobs}}, {"scattered", scattered(knobs)}};
	std::printf("{");
	const char *separator = "";
	for (const auto &[label, indexes] : cases) {
		std::vector<std::string> keys;
		for (const auto i : indexes)
			keys.push_back(name(i));
		for (std::size_t k = 0; k < keys.size(); ++k) // warm-up, and the values checked
			if (get(reader, keys[k]) != expected(indexes[k])) {
				std::fprintf(stderr, "FAIL %s\n", keys[k].c_str());
				return 1;
			}
		std::vector<std::uint32_t> samples(calls);
		std::int64_t sum = 0;
		for (std::size_t n = 0; n < calls; ++n) {
			const auto &key = keys[n % keys.size()];
			std::int64_t value = 0;
			const auto a = Clock::now();
			detent_get(reader, {key.data(), key.size()}, {}, {}, -1, &value);
			const auto b = Clock::now();
			samples[n] = std::uint32_t(std::chrono::duration_cast<std::chrono::nanoseconds>(b - a).count());
			sum += value;
		}
		std::sort(samples.begin(), samples.end());
		std::printf("%s\"%s\":{\"p50_ns\":%u,\"p99_ns\":%u,\"calls\":%zu,\"checksum\":%lld}", separator, label,
					samples[calls / 2], samples[calls * 99 / 100], calls, static_cast<long long>(sum));
		separator = ",";
	}
	std::printf("}\n");
	detent_close(reader);
	return 0;
}
} // namespace

int main(int argc, char **argv) {
	if (argc == 5 && std::string(argv[1]) == "first")
		return first(argv[2], std::strtoull(argv[4], nullptr, 10));
	if (argc == 5 && std::string(argv[1]) == "warm")
		return warm(argv[2], std::strtoull(argv[3], nullptr, 10), std::strtoull(argv[4], nullptr, 10));
	std::fprintf(stderr, "usage: %s first STORE KNOBS INDEX | warm STORE KNOBS CALLS\n", argv[0]);
	return 2;
}

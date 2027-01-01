// T5 at scale (reader.md): the reader core and a pinned ReadView::try_get answer the same value, or both
// refuse, on 1M keys sampled with seed 0x524541444552 from a 5M-record store. Correctness, not time.
//   get_identity_5m --store DIR --generate N [--namespaces M]   writes N plain and N rollout knobs over M
//                                                               namespaces (reader_bench's corpus) and DIR.keys
//   get_identity_5m --store DIR --keys FILE [--count N] [--seed S] [--namespaces M]
// Each sampled `ns:iK` (value K) is read with its rollout twin `ns:bK` (with and without a hash) and a
// missing `ns:zK`. Exits 1 unless every pair agrees and every plain key reads its value.
#include "detent/json_schema.hh"
#include "detent/reader.h"
#include "detent_testing/generation_writer.hh"
#include "prepared_reader.hh"
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <unistd.h>
#include <vector>

namespace x = detent::local::detail;
namespace {
struct Options {
	std::string store, keys;
	std::size_t generate = 0, namespaces = 64, count = 1'000'000;
	std::uint64_t seed = 0x524541444552;
};
Options parse(int argc, char **argv) {
	Options o;
	for (int i = 1; i + 1 < argc; i += 2) {
		const std::string flag = argv[i], value = argv[i + 1];
		if (flag == "--store") o.store = value;
		else if (flag == "--keys") o.keys = value;
		else if (flag == "--generate") o.generate = std::stoull(value);
		else if (flag == "--namespaces") o.namespaces = std::stoull(value);
		else if (flag == "--count") o.count = std::stoull(value);
		else if (flag == "--seed") o.seed = std::stoull(value, nullptr, 0);
		else throw std::invalid_argument("unknown flag " + flag);
	}
	if (o.store.empty())
		throw std::invalid_argument("--store is required");
	return o;
}
int generate(const Options &o) {
	detent::testing::GenerationWriter writer(o.store, detent::testing::GenerationWriter::Layout::PerNamespace);
	std::string json = R"({"schema_version":1,"knobs":{)";
	std::ofstream keys(o.store + ".keys");
	for (std::size_t i = 0; i != o.generate; ++i) {
		const auto n = std::to_string(i);
		const auto ns = "n" + std::to_string(i % o.namespaces);
		json += (i ? "," : "") + std::string("\"") + ns + ":i" + n + R"(":{"default":)" + n + "},\"" + ns + ":b" + n +
		        R"(":{"default":0,"rollout_pct":50,"rollout_value":1})";
		keys << ns << ":i" << n << '\n';
	}
	// The parser's defaults cap at 100K knobs and 16 MiB; the 5M store lifts both.
	auto parsed = detent::parse_defaults(json + "}}", "scale", 5'000'000, 1ull << 30);
	if (!parsed)
		throw std::runtime_error("invalid knob definitions");
	writer.publish(parsed.value());
	std::cout << "generated " << o.generate * 2 << " knobs\n";
	return 0;
}
// The seeded reservoir reader_bench and client-read-5m sample with.
std::vector<std::string> sample(const Options &o) {
	std::ifstream in(o.keys);
	if (!in)
		throw std::runtime_error("cannot read --keys " + o.keys);
	std::mt19937_64 random(o.seed);
	std::vector<std::string> chosen;
	std::size_t seen = 0;
	for (std::string line; std::getline(in, line); ++seen) {
		if (chosen.size() < o.count)
			chosen.push_back(line);
		else if (const auto j = random() % (seen + 1); j < o.count)
			chosen[j] = line;
	}
	if (chosen.empty())
		throw std::runtime_error("empty keys file");
	return chosen;
}
struct Tally {
	std::size_t ok = 0, refused = 0, differ = 0;
};
} // namespace

int main(int argc, char **argv) try {
	const auto o = parse(argc, argv);
	if (o.generate)
		return generate(o);
	const auto started = std::chrono::steady_clock::now();
	const auto names = sample(o);
	detent_reader *core = nullptr;
	const detent_open_options options{sizeof options, {o.store.data(), o.store.size()}, nullptr, 0, std::uint32_t(::getuid()),
	                                  6ull << 30};
	if (detent_open(&options, &core) != DETENT_OK)
		throw std::runtime_error("detent_open failed");
	std::map<std::string, x::PreparedGeneration> views;
	for (std::size_t n = 0; n != o.namespaces; ++n) {
		const auto ns = "n" + std::to_string(n);
		views.emplace(ns, x::PreparedReader::open(o.store, ::getuid(), detent::local::ViewLimits::prepared(), std::nullopt, ns));
	}
	std::map<std::string, Tally> tallies;
	std::size_t shown = 0, wrong_plain = 0;
	auto check = [&](const char *kind, const std::string &ns, const std::string &key, std::optional<std::string> hash,
	                 std::optional<std::int64_t> want) {
		const auto name = ns + ":" + key;
		const auto view_hash = hash ? std::optional<std::string_view>(*hash) : std::nullopt;
		std::int64_t core_value = 0;
		const auto status = detent_get(core, {name.data(), name.size()},
		                               hash ? detent_str{hash->data(), hash->size()} : detent_str{}, {}, -7, &core_value);
		const auto found = views.at(ns).view.try_get(ns, key, view_hash);
		const bool view_ok = found && found->has_value();
		auto &tally = tallies[kind];
		const bool core_ok = status == DETENT_OK;
		bool agree = core_ok == view_ok && (!core_ok || core_value == found->value());
		if (agree)
			(core_ok ? tally.ok : tally.refused)++;
		else {
			++tally.differ;
			if (shown++ < 20)
				std::cerr << kind << " " << name << ": core " << detent_status_name(status) << " " << core_value << ", view "
				          << (!found ? "missing" : found->has_value() ? std::to_string(found->value()) : "error") << "\n";
		}
		if (want && (!core_ok || core_value != *want))
			++wrong_plain;
	};
	for (const auto &name : names) {
		const auto colon = name.find(':');
		const auto ns = name.substr(0, colon), id = name.substr(colon + 2);
		check("plain", ns, "i" + id, std::nullopt, std::stoll(id));
		check("rollout", ns, "b" + id, std::nullopt, std::nullopt);
		check("rollout-hash", ns, "b" + id, "user-" + id, std::nullopt);
		check("missing", ns, "z" + id, std::nullopt, std::nullopt);
	}
	detent_close(core);
	std::size_t differ = 0;
	for (const auto &[kind, tally] : tallies) {
		std::cout << kind << ": ok " << tally.ok << ", both refused " << tally.refused << ", differ " << tally.differ << "\n";
		differ += tally.differ;
	}
	std::cout << names.size() << " keys sampled (seed " << o.seed << "), plain keys with the wrong value " << wrong_plain
	          << ", " << std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - started).count()
	          << " s\n";
	const bool all_plain = tallies["plain"].ok == names.size() && tallies["missing"].refused == names.size();
	std::cout << (differ == 0 && wrong_plain == 0 && all_plain ? "ok" : "FAIL") << "\n";
	return differ == 0 && wrong_plain == 0 && all_plain ? 0 : 1;
} catch (const std::exception &error) {
	std::cerr << "FAIL: " << error.what() << "\n";
	return 1;
}

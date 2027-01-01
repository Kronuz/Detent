// A seeded image (docs/mechanisms/seeded-image.md; namespace-delivery D9, T6): the writer's generation
// and segment files equal an agent store's full-copy build of the same frames and a second writer
// run, file by file; the image holds no host or process state; the reader core reads it by value.
//
//   test_local_seeded_image [--keys N] [--digests FILE | --write-digests FILE]
//
// N keys (10,000 by default) in 1 and in 10 namespaces. FILE holds the per-file SHA-256 of both
// cases, which every platform reproduces (T6 across platforms).
#include "detent/reader.h"
#include "detent_distribution/frame_input.hh"
#include "detent_distribution/history.hh"
#include "detent_distribution/retirement.hh"
#include "detent_distribution/session_frames.hh"
#include "detent_local/derived_ids.hh"
#include "detent_local/disk_store.hh"
#include "detent_local/seeded_image.hh"
#include "detent_local/store_table.hh"
#include "managed_recovery.hh"
#include "names.hh"
#include "paged_plan.hh"
#include "paged_snapshot_plan.hh"
#include "segment_names.hh"
#include <sha256.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <optional>
#include <source_location>
#include <sstream>
#include <string>
#include <spawn.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;
#include <vector>

namespace d = detent::distribution;
namespace l = detent::local;
namespace {
void check(bool value, const std::string &what = {}, std::source_location location = std::source_location::current()) {
	if (!value)
		throw std::runtime_error("seeded image check at line " + std::to_string(location.line()) +
								 (what.empty() ? "" : ": " + what));
}
d::Identity identity(char byte) {
	d::Identity out;
	out.fill(byte);
	return out;
}
const d::Identity cluster = identity('c');
const d::DirectoryCursor directory_at{cluster, 64}; // past one directory change per namespace

// The corpus: key i of namespace `ns` is "ns:k<i>", with a default, every 7th a group override and
// every 11th a full rollout.
std::string key_name(std::string_view ns, std::uint64_t i) {
	char digits[16];
	std::snprintf(digits, sizeof(digits), "%09llu", static_cast<unsigned long long>(i));
	return std::string(ns) + ":k" + digits;
}
detent::KnobDef definition(std::uint64_t i) {
	detent::KnobDef out;
	out.default_value = std::int64_t((i * 2654435761u) % 1000003) - 500000;
	if (i % 7 == 0)
		out.overrides.emplace("g-a", std::int64_t(i));
	if (i % 11 == 0) {
		out.rollout_pct = 100;
		out.rollout_value = -std::int64_t(i) - 1;
	}
	return out;
}
// What the reader answers for key i with hash "h" and switch "g-a".
std::int64_t expected(std::uint64_t i) {
	if (i % 7 == 0)
		return std::int64_t(i);
	if (i % 11 == 0)
		return -std::int64_t(i) - 1;
	return definition(i).default_value;
}
struct Space {
	std::string name;
	std::uint64_t first = 0, count = 0;
	d::NamespaceCursor head;
};
std::vector<Space> spaces(std::uint64_t keys, unsigned count) {
	std::vector<Space> out;
	for (unsigned n = 0; n < count; ++n) {
		Space space;
		char name[16];
		std::snprintf(name, sizeof(name), "ns%02u", n);
		space.name = count == 1 ? "app" : name;
		space.first = keys / count * n;
		space.count = n + 1 == count ? keys - space.first : keys / count;
		space.head = {cluster, identity(char('a' + n)), 1000 + n};
		out.push_back(space);
	}
	return out;
}
// A namespace's history whose ring is empty: every store gets its full copy.
class CopyHistory final : public d::NamespaceHistory {
  public:
	explicit CopyHistory(const Space &space) : space_(space) {}
	d::NamespaceCursor head() const noexcept override { return space_.head; }
	std::uint64_t cut() const noexcept override { return space_.head.position; }
	std::uint64_t ring_start() const noexcept override { return space_.head.position; }
	std::span<const d::HistorySpan> spans() const noexcept override { return {}; }
	std::unique_ptr<d::HistoryReader> read_span(std::size_t) const override { throw d::HistoryFailure("no spans"); }
	std::unique_ptr<d::HistoryReader> read_ring(std::uint64_t) const override { return std::make_unique<Rows>(space_, 0); }
	std::unique_ptr<d::HistoryReader> read_full_copy() const override {
		return std::make_unique<Rows>(space_, space_.count);
	}

  private:
	class Rows final : public d::HistoryReader {
	  public:
		Rows(const Space &space, std::uint64_t count) : space_(space), count_(count) {}
		const d::HistoryRecord *next() override {
			if (at_ == count_)
				return nullptr;
			const auto i = space_.first + at_++;
			key_ = key_name(space_.name, i);
			value_ = definition(i);
			record_ = {key_, 1 + i % space_.head.position, &value_};
			return &record_;
		}

	  private:
		const Space &space_;
		std::uint64_t count_, at_ = 0;
		std::string key_;
		detent::KnobDef value_;
		d::HistoryRecord record_;
	};
	const Space &space_;
};
// The session body an agent with no store receives for every namespace: the saved frames.
std::string body(const std::vector<Space> &all) {
	std::vector<CopyHistory> histories;
	histories.reserve(all.size());
	std::vector<d::NamespaceRequest> requests;
	d::DirectoryUpdate update{directory_at, 0, {}};
	for (const auto &space : all) {
		histories.emplace_back(space);
		update.entries.push_back({space.name, space.head.incarnation, true});
	}
	for (std::size_t i = 0; i < all.size(); ++i)
		requests.push_back({all[i].name, &histories[i], std::nullopt});
	return d::encode_session_frames(update, requests, std::make_shared<d::StorageLedger>(std::uint64_t{8} << 30));
}

using Digests = std::map<std::string, std::string>; // name -> SHA-256, hex
std::string hex(const unsigned char *bytes, std::size_t size) {
	static constexpr char digits[] = "0123456789abcdef";
	std::string out;
	for (std::size_t i = 0; i < size; ++i)
		out += {digits[bytes[i] >> 4], digits[bytes[i] & 15]};
	return out;
}
std::string file_digest(const std::filesystem::path &path) {
	std::ifstream in(path, std::ios::binary);
	check(bool(in), path.string());
	SHA256 hash;
	std::vector<char> chunk(1 << 20);
	while (in) {
		in.read(chunk.data(), std::streamsize(chunk.size()));
		hash.add(chunk.data(), std::size_t(in.gcount()));
	}
	unsigned char sum[32];
	hash.getHash(sum);
	return hex(sum, sizeof(sum));
}
// T6's files: every generation and segment file, `.lease` excluded (host and process state);
// with `state`, `selected` and `change` too (equal across writer runs, not against the agent's build).
Digests digests(const std::filesystem::path &directory, bool state = false) {
	Digests out;
	for (const auto &entry : std::filesystem::directory_iterator(directory)) {
		const auto name = entry.path().filename().string();
		if (state && (name == "selected" || name == "change")) {
			out[name] = file_digest(entry.path());
			continue;
		}
		const auto generation = l::detail::parse_generation_name(name);
		if ((generation && generation->kind != l::detail::GenerationFile::Lease) || l::detail::parse_segment_name(name))
			out[name] = file_digest(entry.path());
	}
	return out;
}
std::string slurp(const std::filesystem::path &path) {
	std::ifstream in(path, std::ios::binary);
	check(bool(in), path.string());
	return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

void drive(const std::shared_ptr<l::DiskStore> &store) {
	for (unsigned turns = 0;; ++turns) {
		check(turns < 1'000'000, "the store made no progress");
		store->advance();
		auto work = store->work();
		if (!work)
			break;
		work->run();
	}
	store->advance();
	if (auto error = store->error())
		std::rethrow_exception(error);
}
// The agent's build of a session response (coordinator.cc): each full-copy frame through
// PagedSnapshotPlanBuilder on an empty store, here one namespace per cycle, under the agent's
// default limits where the scale allows them. Its store keeps `owner.lock` and every `.lease`.
class Response final : public d::FrameSink {
  public:
	explicit Response(const d::Limits &limits) : limits_(limits) {}
	std::vector<std::unique_ptr<d::FrameInput>> frames;
	void frame(std::string_view name, d::FrameKind kind, std::uint64_t after, const d::NamespaceCursor &to) override {
		frames.push_back(std::make_unique<d::FrameInput>(name, kind, after, to, d::Profile{}, limits_));
	}
	void piece(d::PieceKind kind, std::uint64_t first, std::uint64_t last) override { frames.back()->piece(kind, first, last); }
	void record(std::string_view key, std::uint64_t revision, const detent::KnobDef *value) override {
		frames.back()->record(key, revision, value);
	}

  private:
	d::Limits limits_;
};
void agent_build(const std::filesystem::path &directory, const std::string &frames, std::uint64_t keys) {
	const bool large = keys > d::Limits{}.records;
	auto heap = std::make_shared<d::StorageLedger>(large ? std::uint64_t{8} << 30 : std::uint64_t{256} << 20);
	d::Limits limits;
	if (large)
		limits = l::SeededImageOptions::default_frame_limits();
	limits.storage_account = heap;
	Response response(limits);
	d::SessionFramesDecoder decoder(response, limits);
	std::span<const char> input(frames);
	while (!input.empty()) {
		std::size_t budget = 1 << 16;
		decoder.feed(input, budget);
	}
	decoder.finish();
	auto controls = std::make_shared<d::StorageLedger>(std::uint64_t{16} << 20);
	d::RetirementRuntime runtime(controls, 2);
	auto domain = runtime.domain(heap, 4096);
	std::filesystem::create_directory(directory);
	::chmod(directory.c_str(), 0700);
	l::DiskStoreOptions options;
	options.mode = l::StoreOpenMode::FreshEmpty;
	options.limits = {std::uint64_t{1} << 40, 1000000, 1024};
	options.recovery_limits = large ? l::ViewLimits::prepared() : l::ViewLimits{};
	options.recovery_limits.retirement_domain = &domain;
	options.recovery_limits.mapping_account = std::make_shared<d::StorageLedger>(large ? std::uint64_t{8} << 30 : std::uint64_t{512} << 20);
	{
		auto store = l::make_disk_store(domain, directory, std::make_shared<int>(1), options);
		drive(store);
		check(store->status() == l::StoreStatus::Ready);
		for (auto &frame : response.frames) {
			check(frame->kind() == d::FrameKind::FullCopy);
			l::detail::PagedSnapshotPlanBuilder builder(std::shared_ptr<const d::ValidatedSnapshot>(frame->snapshot()),
														std::nullopt, store->directory_identity(), domain.factory(), heap,
														options.recovery_limits);
			while (!builder.done()) {
				l::ValidationBudget budget;
				builder.step(budget);
			}
			std::vector<l::NamespacePublication> cycle;
			cycle.push_back({frame->name(), std::make_unique<l::detail::PagedPlan>(builder.take())});
			frame.reset();
			store->begin(std::move(cycle));
			drive(store);
			if (store->publication_error())
				std::rethrow_exception(store->publication_error());
			check(store->publication_status() == l::DiskPublicationStatus::Published);
			for (const auto &name : store->pending())
				store->confirm_recovered(name, l::detail::ManagedRecovery::recover(
												   directory, l::detail::ManagedRecovery::capture(*store, name)));
			drive(store);
		}
		store->close();
		drive(store);
	}
	domain.close().wait();
	check(std::filesystem::exists(directory / "owner.lock"));
}

// A4: only the layout's names, owned by `uid`, no group or other write, one link; the table at
// sequence 1 with every namespace's first full copy at ordinal 0 and the body's directory cursor.
void check_contents(const std::filesystem::path &directory, const std::vector<Space> &all, uid_t uid) {
	struct stat info{};
	check(::lstat(directory.c_str(), &info) == 0 && S_ISDIR(info.st_mode) && info.st_uid == uid &&
		  !(info.st_mode & 022), "the directory's owner and mode");
	std::size_t images = 0, lives = 0, packs = 0, owners = 0;
	for (const auto &entry : std::filesystem::directory_iterator(directory)) {
		const auto name = entry.path().filename().string();
		check(name != "owner.lock", "owner.lock");
		const auto generation = l::detail::parse_generation_name(name);
		const auto segment = l::detail::parse_segment_name(name);
		check(!generation || generation->kind != l::detail::GenerationFile::Lease, "a lease: " + name);
		check(name == "selected" || name == "change" || generation || segment, "a name outside the layout: " + name);
		images += generation && generation->kind == l::detail::GenerationFile::Image;
		lives += generation && generation->kind == l::detail::GenerationFile::Live;
		packs += segment && segment->kind == l::detail::SegmentFile::Payload;
		owners += segment && segment->kind == l::detail::SegmentFile::Owner;
		check(::lstat(entry.path().c_str(), &info) == 0 && S_ISREG(info.st_mode) && info.st_nlink == 1 &&
			  info.st_uid == uid && !(info.st_mode & 022), "owner, links and mode of " + name);
	}
	check(images == all.size() && lives == all.size() && packs && packs == owners, "the generation and segment files");
	const auto table = l::decode_table(slurp(directory / "selected"));
	check(table.sequence == 1 && table.directory == directory_at && table.entries.size() == all.size(), "the table");
	for (const auto &space : all) {
		const auto found = std::find_if(table.entries.begin(), table.entries.end(),
										[&](const auto &entry) { return entry.name == space.name; });
		check(found != table.entries.end() && found->cursor == space.head, "the entry of " + space.name);
		check(found->ordinal == 0, "build ordinal 0 for " + space.name);
		check(found->generation == l::derive_generation(d::Profile{}, space.head, {}, 0), "the derived id of " + space.name);
		check(std::filesystem::exists(directory / l::detail::GenerationName(found->generation, l::detail::GenerationFile::Image).view()));
	}
}
detent_reader *open_reader(const std::filesystem::path &directory, detent_status &status) {
	const auto path = directory.string();
	detent_open_options options{};
	options.size = sizeof(options);
	options.store = {path.data(), path.size()};
	options.publisher_uid = ::geteuid();
	options.mapping_bytes = std::uint64_t{8} << 30;
	detent_reader *reader = nullptr;
	status = detent_open(&options, &reader);
	return reader;
}
// A4: the reader core with no agent running. The bare image has no `.lease`, which a reader holds
// while it reads a generation and S9.2's adoption creates; with an empty one per entry it answers
// every key of the frames by value.
void check_reads(const std::filesystem::path &directory, const std::vector<Space> &all) {
	const detent_str hash{"h", 1}, group{"g-a", 3};
	{
		detent_status status;
		auto *reader = open_reader(directory, status);
		check(status == DETENT_OK, std::string("bare open: ") + detent_status_name(status));
		const auto name = key_name(all.front().name, all.front().first);
		std::int64_t value = 0;
		status = detent_get(reader, {name.data(), name.size()}, hash, group, -7, &value);
		check(status == DETENT_UNAVAILABLE && value == -7, std::string("bare read: ") + detent_status_name(status));
		detent_close(reader);
	}
	const auto table = l::decode_table(slurp(directory / "selected"));
	std::vector<std::filesystem::path> leases;
	for (const auto &entry : table.entries) {
		leases.push_back(directory / l::detail::GenerationName(entry.generation, l::detail::GenerationFile::Lease).view());
		const int fd = ::open(leases.back().c_str(), O_CREAT | O_EXCL | O_WRONLY | O_CLOEXEC, 0600);
		check(fd >= 0, leases.back().string());
		::close(fd);
	}
	detent_status status;
	auto *reader = open_reader(directory, status);
	check(status == DETENT_OK, std::string("open: ") + detent_status_name(status));
	for (const auto &space : all) {
		std::uint64_t revision = 0;
		check(detent_revision(reader, {space.name.data(), space.name.size()}, &revision) == DETENT_OK &&
				  revision == space.head.position, "revision of " + space.name);
		for (std::uint64_t i = space.first; i < space.first + space.count; ++i) {
			const auto name = key_name(space.name, i);
			std::int64_t value = 0;
			status = detent_get(reader, {name.data(), name.size()}, hash, group, -7, &value);
			check(status == DETENT_OK && value == expected(i), name + ": " + detent_status_name(status));
		}
		const auto absent = key_name(space.name, space.first + space.count + 1'000'000'000);
		std::int64_t value = 0;
		check(detent_get(reader, {absent.data(), absent.size()}, hash, group, -7, &value) == DETENT_MISSING && value == -7);
	}
	detent_close(reader);
	for (const auto &lease : leases)
		std::filesystem::remove(lease);
}
std::string describe(const Digests &a, const Digests &b) {
	for (const auto &[name, sum] : a)
		if (!b.contains(name))
			return name + " only on one side";
		else if (b.at(name) != sum)
			return name + " differs";
	for (const auto &[name, sum] : b)
		if (!a.contains(name))
			return name + " only on the other side";
	return "equal";
}

// One case: two writer runs and an agent's build of the same frames, compared file by file.
std::string self; // this program, for the second writer run
Digests run(std::uint64_t keys, unsigned count, const std::filesystem::path &scratch) {
	const auto all = spaces(keys, count);
	const auto frames = body(all);
	const auto image = scratch / "image", agent = scratch / "agent";
	std::filesystem::create_directories(scratch);
	l::SeededImageOptions options;
	const auto written = l::write_seeded_image(image, frames, options);
	check(written.sequence == 1 && written.namespaces.size() == all.size(), "the writer's result");
	check_contents(image, all, ::geteuid());
	check_reads(image, all);
	const auto first = digests(image, true);
	std::filesystem::remove_all(image);
	// The second run is another process, so no process state (a salt, an address) passes as identity.
	const auto keys_arg = std::to_string(keys), count_arg = std::to_string(count), image_arg = image.string();
	const char *child[] = {self.c_str(), "--write-image", image_arg.c_str(), "--keys", keys_arg.c_str(),
						   "--namespaces", count_arg.c_str(), nullptr};
	pid_t pid = -1;
	check(::posix_spawn(&pid, self.c_str(), nullptr, nullptr, const_cast<char *const *>(child), environ) == 0, "spawn");
	int status = 0;
	check(::waitpid(pid, &status, 0) == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0, "the second writer run");
	const auto second = digests(image, true);
	std::filesystem::remove_all(image);
	check(first == second, "two writer runs: " + describe(first, second));
	agent_build(agent, frames, keys);
	const auto built = digests(agent);
	std::filesystem::remove_all(agent);
	auto files = first;
	files.erase("selected");
	files.erase("change");
	check(files == built, "the writer and the agent's build: " + describe(files, built));
	std::cout << "seeded image: " << count << " x " << keys / count << " keys, " << first.size()
			  << " files equal across two writer runs and the agent's build\n";
	return first;
}
// The writer refuses what it cannot seed and leaves no partial image behind a refusal it checks first.
void refusals(const std::filesystem::path &scratch) {
	const auto all = spaces(100, 2);
	const auto frames = body(all);
	const auto refused = [&](const l::SeededImageOptions &options, const std::filesystem::path &where) {
		try {
			l::write_seeded_image(where, frames, options);
		} catch (const std::exception &) {
			return true;
		}
		return false;
	};
	l::SeededImageOptions missing;
	missing.namespaces = {"ns00", "absent"};
	check(refused(missing, scratch / "missing") && !std::filesystem::exists(scratch / "missing"), "a namespace without a frame");
	l::SeededImageOptions mode;
	mode.mode = 0666;
	check(refused(mode, scratch / "mode") && !std::filesystem::exists(scratch / "mode"), "a writable mode");
	std::filesystem::create_directory(scratch / "full");
	std::ofstream(scratch / "full" / "stray") << "x";
	check(refused({}, scratch / "full"), "a non-empty directory");
	// One namespace of two: the image holds it alone.
	l::SeededImageOptions one;
	one.namespaces = {"ns01"};
	const auto written = l::write_seeded_image(scratch / "one", frames, one);
	check(written.namespaces == std::vector<std::string>{"ns01"}, "the selected namespace");
	check_contents(scratch / "one", {all[1]}, ::geteuid());
}
// A write that throws at any step before it returns leaves `owner.lock` beside `selected` (D211).
struct FaultAt {
	unsigned at = 0, calls = 0;
};
void throw_at(void *context) {
	auto &fault = *static_cast<FaultAt *>(context);
	if (fault.calls++ == fault.at)
		throw std::runtime_error("injected fault");
}
void failed_writes(const std::filesystem::path &scratch) {
	const auto frames = body(spaces(100, 2));
	FaultAt fault;
	l::SeededImageTesting::install(throw_at, &fault);
	unsigned failures = 0;
	for (;; ++fault.at) {
		fault.calls = 0;
		const auto where = scratch / ("failed-" + std::to_string(fault.at));
		try {
			l::write_seeded_image(where, frames);
		} catch (const std::runtime_error &) {
			++failures;
			check(!std::filesystem::exists(where / "selected") || std::filesystem::exists(where / "owner.lock"),
				  "an adoptable image after the fault at step " + std::to_string(fault.at));
			continue;
		}
		check(!std::filesystem::exists(where / "owner.lock"), "the finished write keeps owner.lock");
		break;
	}
	l::SeededImageTesting::install(nullptr, nullptr);
	check(failures == 4, "a fault before each lease removal, the layout check and the owner.lock removal");
}
} // namespace

int main(int argc, char **argv) {
	std::uint64_t keys = 10000;
	unsigned count = 0;
	std::optional<std::filesystem::path> compare, write, image;
	self = std::filesystem::absolute(argv[0]).string();
	for (int i = 1; i < argc; ++i) {
		const std::string_view arg = argv[i];
		if (arg == "--keys" && i + 1 < argc)
			keys = std::stoull(argv[++i]);
		else if (arg == "--write-image" && i + 1 < argc) // run()'s second writer run
			image = argv[++i];
		else if (arg == "--namespaces" && i + 1 < argc)
			count = unsigned(std::stoul(argv[++i]));
		else if (arg == "--digests" && i + 1 < argc)
			compare = argv[++i];
		else if (arg == "--write-digests" && i + 1 < argc)
			write = argv[++i];
		else {
			std::cerr << "usage: " << argv[0] << " [--keys N] [--digests FILE | --write-digests FILE]\n";
			return 2;
		}
	}
	if (image) {
		try {
			l::write_seeded_image(*image, body(spaces(keys, count)));
			return 0;
		} catch (const std::exception &error) {
			std::cerr << error.what() << "\n";
			return 1;
		}
	}
	const auto scratch = std::filesystem::current_path() / ".scratch" / ("seeded-image-" + std::to_string(::getpid()));
	struct Cleanup {
		std::filesystem::path path;
		~Cleanup() { std::filesystem::remove_all(path); }
	} cleanup{scratch};
	std::filesystem::create_directories(scratch);
	try {
		refusals(scratch);
		failed_writes(scratch);
		std::ostringstream lines;
		for (const unsigned count : {1u, 10u}) {
			const auto label = std::to_string(count) + "x" + std::to_string(keys / count);
			for (const auto &[name, sum] : run(keys, count, scratch / label))
				lines << sum << "  " << label << "/" << name << "\n";
		}
		if (write)
			std::ofstream(*write) << lines.str();
		if (compare) {
			const auto committed = std::filesystem::exists(*compare) ? slurp(*compare) : std::string();
			check(committed == lines.str(), "the per-file SHA-256 differ from " + compare->string() + ":\n" + lines.str());
			std::cout << "seeded image: every file's SHA-256 equals " << compare->filename().string() << "\n";
		}
	} catch (const std::exception &error) {
		std::cerr << error.what() << "\n";
		return 1;
	}
	return 0;
}

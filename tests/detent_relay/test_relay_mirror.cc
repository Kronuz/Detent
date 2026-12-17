// The relay mirror (namespace-delivery D7): the table codec, the tiers, following the upstream's
// layout (cuts, squashes, policy, incarnations, drops), restart without re-fetching, repair by name,
// and a relay chain byte-identical at every hop.
#include "mirror_fixture.hh"
#include "detent_relay/namespace_relay.hh"
#include <csignal>
#include <cstdio>
#include <sys/resource.h>

using namespace fixture;
namespace {
using K = r::MirrorFile::Kind;

// Every file the table reaches, read through the mirror: its name and bytes.
std::vector<std::string> reads(r::MirrorStore &store, const r::MirrorFetch &fetch) {
	std::vector<std::string> out;
	for (const auto &layout : store.table().entries)
		for (const auto &f : layout.files)
			out.push_back(f.name + "=" + store.read(f, fetch));
	return out;
}
std::uint64_t bytes_of_new(const r::MirrorTable &before, const std::vector<r::NamespaceLayout> &after, std::uint64_t &files) {
	std::set<std::string> held;
	for (const auto &e : before.entries)
		for (const auto &f : e.files)
			held.insert(f.name);
	std::uint64_t bytes = 0;
	files = 0;
	for (const auto &e : after)
		for (const auto &f : e.files)
			if (!held.contains(f.name)) {
				bytes += f.size;
				++files;
			}
	return bytes;
}

void codec() {
	Upstream up;
	up.add("app/flags");
	up.add("beta");
	up.advance({{"app/flags", 3}, {"beta", 1}});
	up.roll_up("app/flags");
	up.advance({{"app/flags", 2}});
	up.histories.at("beta").copy = true;
	r::MirrorTable table{7, up.seal, up.layouts()};
	const auto bytes = r::encode_mirror_table(table);
	check(r::decode_mirror_table(bytes) == table);
	check(r::encode_mirror_table(r::decode_mirror_table(bytes)) == bytes);
	for (std::size_t size = 0; size < bytes.size(); ++size)
		refuses<r::MirrorRefused>([&] { r::decode_mirror_table(std::string_view(bytes).substr(0, size)); });
	for (std::size_t at = 0; at < bytes.size(); ++at) {
		auto flipped = bytes;
		flipped[at] ^= 0x10;
		refuses<r::MirrorRefused>([&] { r::decode_mirror_table(flipped); });
	}
	// Tiers: an optional base at the cut, contiguous blocks and sections, a copy at s and last, unique names.
	auto layout = up.layout("app/flags");
	r::check_layout(layout);
	auto baseless = layout;
	baseless.files.erase(baseless.files.begin()); // the namespace was empty at the cut
	r::check_layout(baseless);
	r::NamespaceLayout empty{"empty", identity('e'), 3, 3, 5, "policy-1", {}};
	r::check_layout(empty);
	check(empty.end() == 5);
	r::MirrorTable sparse{8, 3, {baseless, empty}};
	check(r::decode_mirror_table(r::encode_mirror_table(sparse)) == sparse);
	auto broken = [&](auto edit) {
		auto copy = layout;
		edit(copy);
		refuses<std::invalid_argument>([&] { r::check_layout(copy); });
	};
	broken([](r::NamespaceLayout &l) { l.files[0].last += 1; });
	broken([](r::NamespaceLayout &l) { l.cut += 1; });
	broken([](r::NamespaceLayout &l) { l.files.push_back(l.files[0]); });
	broken([](r::NamespaceLayout &l) { l.files[1].first += 1; });
	broken([](r::NamespaceLayout &l) { std::swap(l.files[1], l.files[2]); });
	broken([](r::NamespaceLayout &l) { l.files.push_back(l.files[1]); });
	broken([](r::NamespaceLayout &l) { l.files[2].name = l.files[1].name; });
	broken([](r::NamespaceLayout &l) { l.files.push_back(file(K::Copy, "copy", 0, l.end() - 1)); });
	broken([](r::NamespaceLayout &l) {
		l.files.push_back(file(K::Copy, "copy", 0, l.end()));
		l.files.push_back(file(K::Section, "late", l.end() + 1, l.end() + 1));
	});
	broken([](r::NamespaceLayout &l) { l.name.clear(); });
	broken([](r::NamespaceLayout &l) { l.files[0].first = 1; });
	// The mirror's names are flat and fixed.
	check(r::mirror_file_name("app/flags") == r::mirror_file_name("app/flags") &&
		  r::mirror_file_name("app/flags").size() == 34 && r::mirror_file_name("app/flags").find('/') == std::string::npos);
}

// s is the newest tier's last position, or the cut when there is none.
void tiers() {
	Upstream up;
	auto &h = up.add("n");
	h.cut = 10;
	check(up.layout("n").end() == 10);
	up.advance({{"n", 5}}); // [11, 15]
	up.roll_up("n");
	up.advance({{"n", 3}}); // [16, 18]
	up.roll_up("n");
	up.advance({{"n", 2}}); // section [19, 20]
	up.advance({{"n", 1}}); // section [21, 21]
	auto layout = up.layout("n");
	check(layout.cut == 10 && layout.end() == 21);
	up.histories.at("n").copy = true;
	layout = up.layout("n");
	check(layout.end() == 21 && layout.files.back().kind == K::Copy);
}

// The upstream's script: seals, roll-ups, squashes, cuts, a policy change, a cached copy, a new
// incarnation and a namespace dropped and another added.
struct Script {
	Upstream up;
	std::size_t step = 0;
	Script() {
		up.add("app/flags");
		up.add("beta");
		up.add("gamma");
	}
	// Moves the upstream one step; returns the namespaces dropped by it.
	std::vector<std::string> next() {
		const auto i = step++;
		std::vector<std::string> dropped;
		up.advance({{"app/flags", 1 + i % 3}, {"beta", 2}});
		if (i % 4 == 3) {
			up.roll_up("app/flags");
			up.roll_up("beta");
		}
		auto &flags = up.histories.at("app/flags");
		if (i % 8 == 7 && flags.blocks.size() >= 3)
			up.squash("app/flags");
		if (i % 12 == 11 && flags.blocks.size() >= 2)
			up.cut("app/flags");
		auto &beta = up.histories.at("beta");
		if (i % 6 == 5 && beta.blocks.size() >= 2)
			up.cut("beta");
		if (i == 9)
			up.policy = "policy-2";
		if (i == 10)
			up.histories.at("beta").copy = true;
		if (i == 13)
			up.reincarnate("beta", 'b', 0);
		if (i == 15) {
			up.histories.erase("gamma");
			dropped.push_back("gamma");
			up.add("delta");
		}
		return dropped;
	}
};

// A4: the mirror follows the upstream's cut, squashes, policy and incarnations, fetching exactly the
// names it lacks and collecting the ones no longer reached.
void follows(const std::filesystem::path &root) {
	prepare(root);
	Script script;
	r::MirrorStore store(io_at(root), {});
	auto fetch = script.up.fetch();
	bool cut_seen = false, squash_seen = false;
	for (int i = 0; i < 24; ++i) {
		const auto before = store.table();
		const auto dropped = script.next();
		const auto layouts = script.up.layouts();
		std::uint64_t files = 0;
		const auto expected = bytes_of_new(before, layouts, files);
		const auto fetched = script.up.fetched_bytes;
		const auto stats = store.adopt(script.up.seal, layouts, dropped, fetch);
		check(script.up.fetched_bytes - fetched == expected && stats.fetched_bytes == expected && stats.fetched_files == files);
		check(store.table().entries == layouts && store.table().sequence == before.sequence + 1);
		check(mirror_matches(root, store.table()));
		for (const auto &e : store.table().entries)
			check(e.policy == script.up.policy && e.seal == script.up.seal);
		for (const auto &e : before.entries)
			if (const auto *now = store.table().find(e.name)) {
				cut_seen = cut_seen || now->cut > e.cut;
				squash_seen = squash_seen || now->files.size() < e.files.size();
			}
		for (const auto &e : store.table().entries)
			check(e.cut == script.up.histories.at(e.name).cut);
	}
	check(cut_seen && squash_seen && !store.table().find("gamma") && store.table().find("delta"));
	check(store.table().find("beta")->incarnation == identity('b'));
}

// A2, the store half: a restart reads every file unchanged from disk and fetches nothing it holds.
void restart(const std::filesystem::path &root) {
	prepare(root);
	Script script;
	auto fetch = script.up.fetch();
	std::vector<std::string> before;
	{
		r::MirrorStore store(io_at(root), {});
		for (int i = 0; i < 20; ++i) {
			const auto dropped = script.next();
			store.adopt(script.up.seal, script.up.layouts(), dropped, fetch);
		}
		before = reads(store, fetch);
	}
	script.up.reachable = false;
	const auto fetched = script.up.fetched_bytes;
	{
		r::MirrorStore store(io_at(root), {});
		check(store.failed().empty() && mirror_matches(root, store.table()));
		check(reads(store, fetch) == before);
		// The same layout again: every file reused, nothing fetched.
		const auto stats = store.adopt(script.up.seal, script.up.layouts(), {}, fetch);
		check(stats.fetched_files == 0 && stats.reused_files > 0 && stats.collected_files == 0);
		check(script.up.fetched_bytes == fetched);
		std::fprintf(stderr, "restart: %zu files read unchanged, 0 bytes fetched, %llu files reused\n",
					 before.size(), static_cast<unsigned long long>(stats.reused_files));
		// The upstream's next seal: exactly the new names are fetched.
		script.up.reachable = true;
		const auto table = store.table();
		script.next();
		const auto layouts = script.up.layouts();
		std::uint64_t files = 0;
		const auto expected = bytes_of_new(table, layouts, files);
		const auto stats2 = store.adopt(script.up.seal, layouts, {}, fetch);
		check(stats2.fetched_bytes == expected && script.up.fetched_bytes - fetched == expected);
	}
}

// D6 Recovery on the relay: a missing file fails its namespace until adopted again, which fetches that
// file alone; a rotted file is fetched again by name at its first read.
void repair(const std::filesystem::path &root) {
	prepare(root);
	Script script;
	auto fetch = script.up.fetch();
	{
		r::MirrorStore store(io_at(root), {});
		for (int i = 0; i < 6; ++i) {
			const auto dropped = script.next();
			store.adopt(script.up.seal, script.up.layouts(), dropped, fetch);
		}
	}
	const auto table = r::decode_mirror_table(slurp(root / "mirror"));
	const auto &flags = *table.find("app/flags");
	const auto &rotted = flags.files[1];
	const auto &lost = table.find("beta")->files.back();
	auto bytes = slurp(root / r::mirror_file_name(rotted.name));
	bytes[bytes.size() / 2] ^= 1;
	write_file(root / r::mirror_file_name(rotted.name), bytes);
	std::filesystem::remove(root / r::mirror_file_name(lost.name));
	write_file(root / ".tmp-leftover", "x");
	write_file(root / "m-orphan", "y");
	r::MirrorStore store(io_at(root), {});
	check(store.failed().size() == 1 && store.failed()[0] == "beta");
	check(!std::filesystem::exists(root / ".tmp-leftover") && !std::filesystem::exists(root / "m-orphan"));
	auto files = script.up.fetched_files;
	check(store.read(rotted, fetch) == bytes_of(rotted.name) && script.up.fetched_files == files + 1);
	check(slurp(root / r::mirror_file_name(rotted.name)) == bytes_of(rotted.name));
	check(store.read(rotted, fetch) == bytes_of(rotted.name) && script.up.fetched_files == files + 1);
	files = script.up.fetched_files;
	const auto stats = store.adopt(script.up.seal, script.up.layouts(), {}, fetch);
	check(stats.fetched_files == 1 && stats.fetched_bytes == lost.size && script.up.fetched_files == files + 1);
	check(store.failed().empty() && mirror_matches(root, store.table()));
}

// A file missing at startup that the next layout no longer reaches is collected without error.
void collect_missing(const std::filesystem::path &root) {
	prepare(root);
	Script script;
	auto fetch = script.up.fetch();
	{
		r::MirrorStore store(io_at(root), {});
		const auto dropped = script.next();
		store.adopt(script.up.seal, script.up.layouts(), dropped, fetch);
	}
	const auto table = r::decode_mirror_table(slurp(root / "mirror"));
	std::filesystem::remove(root / r::mirror_file_name(table.find("gamma")->files.back().name));
	r::MirrorStore store(io_at(root), {});
	check(store.failed().size() == 1 && store.failed()[0] == "gamma");
	std::vector<std::string> dropped{"gamma"};
	const auto stats = store.adopt(script.up.seal, {}, dropped, fetch);
	check(stats.fetched_files == 0 && store.failed().empty() && !store.table().find("gamma"));
	check(mirror_matches(root, store.table()));
}

// `bytes` with its layout field set to `layout` and its digest recomputed: a whole table of another layout.
std::string relayout(std::string bytes, std::uint32_t layout) {
	for (int i = 0; i < 4; ++i)
		bytes[8 + i] = char((layout >> (8 * i)) & 0xff);
	const auto sum = sha(std::string_view(bytes).substr(0, bytes.size() - 32));
	std::copy(sum.begin(), sum.end(), bytes.end() - 32);
	return bytes;
}
// The layout is read before the digest and any size rule, and its refusal names both layouts.
void foreign_codec() {
	Script script;
	script.next();
	const auto bytes = r::encode_mirror_table({1, script.up.seal, script.up.layouts()});
	auto refused_as = [](std::string_view in) -> std::string {
		try {
			r::decode_mirror_table(in);
		} catch (const r::MirrorLayoutRefused &error) {
			return std::to_string(error.found) + ": " + error.what();
		}
		return "decoded";
	};
	check(refused_as(relayout(bytes, 2)) == "2: relay mirror table: layout 2, this build reads layout 1");
	check(refused_as(relayout(bytes, 0)) == "0: relay mirror table: layout 0, this build reads layout 1");
	auto unsummed = relayout(bytes, 7);
	unsummed.back() ^= 1;
	check(refused_as(unsummed) == "7: relay mirror table: layout 7, this build reads layout 1");
	check(refused_as(relayout(bytes, 3).substr(0, 12)) == "3: relay mirror table: layout 3, this build reads layout 1");
	check(refused_as(bytes) == "decoded");
}

// D5's relay rule: a table of another layout is refused once at startup, the mirror starts empty and
// removes every file, the relay rebuilds from upstream, and the next start adopts the rebuilt table.
unsigned layout_refusals = 0;
void count_refusals(void *, const char *what) noexcept {
	if (std::string_view(what) == "refuse layout")
		++layout_refusals;
}
void foreign_layout(const std::filesystem::path &root) {
	for (const std::uint32_t layout : {2u, 0u}) {
		prepare(root);
		Script script;
		auto fetch = script.up.fetch();
		std::vector<std::string> before;
		{
			r::MirrorStore store(io_at(root), {});
			for (int i = 0; i < 6; ++i) {
				const auto dropped = script.next();
				store.adopt(script.up.seal, script.up.layouts(), dropped, fetch);
			}
			before = reads(store, fetch);
		}
		write_file(root / "mirror", relayout(slurp(root / "mirror"), layout));
		layout_refusals = 0;
		r::MirrorTesting::install(&count_refusals, nullptr);
		{
			r::MirrorStore store(io_at(root), {});
			check(layout_refusals == 1 && store.table() == r::MirrorTable{} && store.failed().empty());
			check(listing(root) == std::vector<std::string>{"owner.lock"});
			std::uint64_t files = 0;
			const auto expected = bytes_of_new({}, script.up.layouts(), files);
			const auto fetched = script.up.fetched_bytes;
			const auto stats = store.adopt(script.up.seal, script.up.layouts(), {}, fetch);
			check(stats.fetched_files == files && stats.fetched_bytes == expected &&
				  script.up.fetched_bytes - fetched == expected && mirror_matches(root, store.table()));
		}
		script.up.reachable = false;
		{
			r::MirrorStore store(io_at(root), {});
			check(layout_refusals == 1 && store.table().entries == script.up.layouts() && store.failed().empty());
			check(reads(store, fetch) == before && mirror_matches(root, store.table()));
		}
		r::MirrorTesting::install(nullptr, nullptr);
	}
}

// A refused or failed fetch publishes nothing and leaves the mirror usable.
void refused(const std::filesystem::path &root) {
	prepare(root);
	Script script;
	auto fetch = script.up.fetch();
	r::MirrorStore store(io_at(root), {});
	const auto dropped = script.next();
	store.adopt(script.up.seal, script.up.layouts(), dropped, fetch);
	const auto table = store.table();
	script.next();
	const auto layouts = script.up.layouts();
	refuses<r::FetchRefused>([&] {
		store.adopt(script.up.seal, layouts, {}, [](std::string_view, const r::MirrorFile &f) { return bytes_of(f.name) + "!"; });
	});
	check(store.table() == table && mirror_matches(root, table));
	refuses<std::runtime_error>([&] {
		store.adopt(script.up.seal, layouts, {}, [](std::string_view, const r::MirrorFile &) -> std::string { throw std::runtime_error("down"); });
	});
	check(store.table() == table && mirror_matches(root, table));
	// An upstream that changes an immutable name's bytes is refused before anything is fetched.
	auto changed = table.entries;
	changed[0].files[0].digest[0] ^= 1;
	refuses<r::FetchRefused>([&] { store.adopt(script.up.seal, changed, {}, fetch); });
	check(store.table() == table);
	store.adopt(script.up.seal, layouts, {}, fetch);
	check(store.table().entries == layouts && store.table().seal == script.up.seal && mirror_matches(root, store.table()));
	// The table never goes back to an older upstream seal.
	const auto adopted = store.table();
	refuses<std::invalid_argument>([&] { store.adopt(script.up.seal - 1, {}, {}, fetch); });
	check(store.table() == adopted);
	// One writer per directory.
	refuses<std::exception>([&] { r::MirrorStore second(io_at(root), {}); });
}

// A staging I/O error (a file-size limit stands in for a full disk) fails that adoption or repair, removes
// its temporary files and leaves the mirror serving: reads work and the next attempt succeeds.
struct FileLimit {
	rlimit before{};
	FileLimit(rlim_t bytes) {
		check(::getrlimit(RLIMIT_FSIZE, &before) == 0);
		std::signal(SIGXFSZ, SIG_IGN);
		rlimit limit = before;
		limit.rlim_cur = bytes;
		check(::setrlimit(RLIMIT_FSIZE, &limit) == 0);
	}
	~FileLimit() { ::setrlimit(RLIMIT_FSIZE, &before); }
};
void staging_error(const std::filesystem::path &root) {
	prepare(root);
	Script script;
	auto fetch = script.up.fetch();
	r::MirrorTable table;
	{
		r::MirrorStore store(io_at(root), {});
		const auto dropped = script.next();
		store.adopt(script.up.seal, script.up.layouts(), dropped, fetch);
		table = store.table();
		const auto before = reads(store, fetch);
		script.next();
		{
			FileLimit full(8);
			refuses<std::system_error>([&] { store.adopt(script.up.seal, script.up.layouts(), {}, fetch); });
		}
		check(store.table() == table && mirror_matches(root, table));
		check(reads(store, fetch) == before);
	}
	// A repair that cannot stage leaves the rotted name and no temporary behind.
	const auto &rotted = table.entries.front().files.front();
	auto bytes = slurp(root / r::mirror_file_name(rotted.name));
	bytes[bytes.size() / 2] ^= 1;
	write_file(root / r::mirror_file_name(rotted.name), bytes);
	r::MirrorStore store(io_at(root), {});
	{
		FileLimit full(8);
		refuses<std::system_error>([&] { store.read(rotted, fetch); });
	}
	check(listing(root) == expected_listing(table));
	check(store.read(rotted, fetch) == bytes_of(rotted.name));
	const auto layouts = script.up.layouts();
	store.adopt(script.up.seal, layouts, {}, fetch);
	check(store.table().entries == layouts && mirror_matches(root, store.table()));
}

// A relay that read a newer upstream (voter V1) refuses an older one (a lagging V3, which HttpUpstream
// reads after it rotates): another incarnation, a dropped name, a name not created yet, and another
// layout at the same seal. Nothing is adopted, fetched or collected; the newer upstream still is.
struct Scripted final : r::Upstream {
	fixture::Upstream *at = nullptr;
	r::MirrorTable layouts(std::span<const std::string> names) override {
		r::MirrorTable out{0, at->seal, {}};
		for (const auto &name : names)
			if (at->histories.contains(name))
				out.entries.push_back(at->layout(name));
		return out;
	}
	std::string fetch(std::string_view name_space, const r::MirrorFile &file) override {
		return at->fetch()(name_space, file);
	}
	std::string frames(std::span<const r::Position>) override {
		return detent::distribution::encode_session_frames(std::nullopt, {});
	}
};
void refuses_older(const std::filesystem::path &root, Upstream &newer, Upstream &older,
				   const std::vector<std::string> &names, bool older_first = false) {
	prepare(root);
	Scripted up;
	r::MirrorTable held;
	std::vector<std::string> listed;
	for (int life = 0; life < 2; ++life) { // the table's seal survives a restart
		r::NamespaceRelay relay(io_at(root), identity('C'), up);
		if (!life) {
			if (older_first) {
				up.at = &older;
				relay.sync(names);
			}
			up.at = &newer;
			relay.sync(names);
			held = relay.mirror().table();
			listed = listing(root);
		}
		up.at = &older;
		const auto fetched = older.fetched_files;
		refuses<r::UpstreamBehind>([&] { relay.sync(names); });
		check(relay.mirror().table() == held && listing(root) == listed && older.fetched_files == fetched);
		up.at = &newer;
		const auto again = relay.sync(names);
		check(relay.mirror().table() == held && again.files.fetched_files == 0 && again.files.collected_files == 0);
	}
}
void behind(const std::filesystem::path &scratch) {
	auto lagging = [] {
		Upstream lag;
		lag.add("x");
		lag.add("y");
		lag.advance({{"x", 3}, {"y", 2}});
		return lag;
	};
	const std::vector<std::string> both{"x", "y"}, only_x{"x"}, only_y{"y"};
	std::size_t refused = 0;
	auto scenario = [&](const char *name, Upstream newer, Upstream older, const std::vector<std::string> &names,
						bool older_first = false) {
		refuses_older(scratch / name, newer, older, names, older_first);
		++refused;
	};
	{
		auto lag = lagging(), now = lag;
		now.advance({{"x", 2}, {"y", 1}});
		scenario("same-incarnation", now, lag, only_x);
	}
	{
		auto lag = lagging(), now = lag;
		now.reincarnate("x", 'b', 9);
		now.advance({{"x", 2}, {"y", 1}});
		scenario("incarnation-both", now, lag, both);
		scenario("incarnation-x", now, lag, only_x);
	}
	{
		auto lag = lagging(), now = lag;
		now.histories.erase("x");
		now.advance({{"y", 1}});
		scenario("dropped-x", now, lag, only_x, true);
	}
	{
		Upstream lag;
		lag.add("x");
		lag.advance({{"x", 3}});
		auto now = lag;
		now.add("y");
		now.advance({{"x", 1}, {"y", 2}});
		scenario("created-y", now, lag, only_y);
	}
	{
		auto lag = lagging(), now = lag;
		now.reincarnate("x", 'b', 9);
		scenario("same-seal", now, lag, both);
	}
	std::fprintf(stderr, "behind: %zu older upstreams refused, nothing adopted, fetched or collected\n", refused);
}

// A1, the relay half: a chain authority -> A -> B -> C. Each hop fetches from the one before by name,
// through that relay's own reads, and holds the same bytes under every name at every step.
void chain(const std::filesystem::path &scratch) {
	const auto ra = scratch / "relay-a", rb = scratch / "relay-b", rc = scratch / "relay-c";
	prepare(ra);
	prepare(rb);
	prepare(rc);
	Script script;
	auto authority = script.up.fetch();
	r::MirrorStore a(io_at(ra), {}), b(io_at(rb), {}), c(io_at(rc), {});
	std::uint64_t from_a = 0, from_b = 0;
	auto via = [](r::MirrorStore &store, const r::MirrorFetch &upstream, std::uint64_t &served) -> r::MirrorFetch {
		return [&store, upstream, &served](std::string_view, const r::MirrorFile &f) {
			auto bytes = store.read(f, upstream);
			served += bytes.size();
			return bytes;
		};
	};
	const auto fetch_b = via(a, authority, from_a), fetch_c = via(b, fetch_b, from_b);
	std::uint64_t compared = 0;
	for (int i = 0; i < 24; ++i) {
		const auto dropped = script.next();
		const auto layouts = script.up.layouts();
		a.adopt(script.up.seal, layouts, dropped, authority);
		const auto fetched = script.up.fetched_bytes;
		b.adopt(a.table().seal, a.table().entries, dropped, fetch_b);
		c.adopt(b.table().seal, b.table().entries, dropped, fetch_c);
		check(script.up.fetched_bytes == fetched); // B and C never reach past their upstream
		check(a.table().entries == layouts && b.table().entries == layouts && c.table().entries == layouts);
		for (const auto &e : layouts)
			for (const auto &f : e.files) {
				const auto name = r::mirror_file_name(f.name);
				const auto bytes = slurp(ra / name);
				check(bytes == bytes_of(f.name) && slurp(rb / name) == bytes && slurp(rc / name) == bytes);
				++compared;
			}
		check(listing(ra) == listing(rb) && listing(rb) == listing(rc));
	}
	std::fprintf(stderr, "chain: 3 hops, %llu file comparisons byte-identical, %llu bytes from A, %llu from B\n",
				 static_cast<unsigned long long>(compared), static_cast<unsigned long long>(from_a),
				 static_cast<unsigned long long>(from_b));
}
} // namespace

int main(int argc, char **argv) {
	check(argc == 2);
	const std::filesystem::path scratch = argv[1];
	std::filesystem::remove_all(scratch);
	std::filesystem::create_directories(scratch);
	try {
		codec();
		foreign_codec();
		tiers();
		follows(scratch / "follows");
		restart(scratch / "restart");
		repair(scratch / "repair");
		collect_missing(scratch / "collect-missing");
		foreign_layout(scratch / "foreign-layout");
		refused(scratch / "refused");
		staging_error(scratch / "staging-error");
		behind(scratch / "behind");
		chain(scratch);
	} catch (const std::exception &error) {
		std::fprintf(stderr, "FAIL test_relay_mirror: %s\n", error.what());
		return 1;
	}
	std::filesystem::remove_all(scratch);
	std::fprintf(stderr, "test_relay_mirror: ok\n");
	return 0;
}

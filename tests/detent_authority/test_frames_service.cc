// A1, A3 (namespace-s6-cutover): the authority's W5 session endpoint answers W6 from S5.2's history
// over TLS. A single voter enables positions on the first session that needs them, then takes
// writes, seals, rolls up and cuts under a small policy whose every seal writes the `layout`
// table. For every store cursor of a namespace (none, another incarnation, each R from 0 to h + 1)
// the HTTP body, defragmented, is byte for byte what an oracle built from the voter's own table,
// files and the producer's writes encodes; the tier follows the cut. Grants are W13 patterns:
// `d.*` reaches `d.x`, an exact grant does not, and `all` brings only granted names. Session
// errors keep version 1's statuses.
#include "detent_distribution/framing.hh"
#include "detent_distribution/session_frames.hh"
#include "history.hh"
#include "service.hh"
#include "consensus/transport/tls.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <http_asio_tls.h>
#include <iostream>
#include <logger.h>
#include <mutex>
#include <rapidjson/document.h>
#include <source_location>
#include <unistd.h>
namespace a = detent::authority;
namespace d = detent::distribution;
namespace h = detent::authority::history;
using namespace std::chrono_literals;
namespace {
void check(bool value, std::source_location where = std::source_location::current()) {
	if (!value)
		throw std::runtime_error("frames service invariant at " + std::to_string(where.line()));
}
std::string hex(std::span<const char> bytes) {
	std::string out;
	for (unsigned char byte : bytes) {
		out += "0123456789abcdef"[byte >> 4];
		out += "0123456789abcdef"[byte & 15];
	}
	return out;
}
struct Response {
	unsigned status;
	std::map<std::string, std::string> headers;
	std::string body;
};
Response request(asio::ip::tcp::endpoint endpoint, const std::filesystem::path &cert, std::string_view path,
				 const std::string &body, std::string_view token) {
	asio::io_context io;
	asio::ssl::context tls(asio::ssl::context::tls);
	reactor::tls::configure(tls, {"", "", (cert / "ca.pem").string()}, reactor::tls::Role::Client);
	asio::ssl::stream<asio::ip::tcp::socket> socket(io, tls);
	reactor::tls::bind_hostname(socket.native_handle(), "localhost");
	socket.next_layer().connect(endpoint);
	socket.handshake(asio::ssl::stream_base::client);
	const auto wire = "POST " + std::string(path) + " HTTP/1.1\r\nHost: localhost\r\nAuthorization: Bearer " +
					  std::string(token) + "\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: " +
					  std::to_string(body.size()) + "\r\n\r\n" + body;
	asio::write(socket, asio::buffer(wire));
	std::string received;
	std::array<char, 4096> scratch;
	asio::error_code error;
	while (!error) {
		auto n = socket.read_some(asio::buffer(scratch), error);
		received.append(scratch.data(), n);
	}
	const auto split = received.find("\r\n\r\n");
	check(split != std::string::npos);
	Response response{static_cast<unsigned>(std::stoul(received.substr(9, 3))), {}, {}};
	auto at = received.find("\r\n") + 2;
	while (at < split) {
		const auto end = received.find("\r\n", at), colon = received.find(':', at);
		response.headers.emplace(received.substr(at, colon - at), received.substr(colon + 2, end - colon - 2));
		at = end + 2;
	}
	if (response.headers.contains("Transfer-Encoding")) {
		at = split + 4;
		for (;;) {
			const auto end = received.find("\r\n", at);
			const auto n = std::stoull(received.substr(at, end - at), nullptr, 16);
			at = end + 2;
			response.body.append(received, at, n);
			at += n + 2;
			if (!n)
				break;
		}
	} else
		response.body = received.substr(split + 4);
	return response;
}
// The W6 body of a 200 next: the fragments' payloads, in order.
std::string frames_body(const Response &response, const std::string &session, bool compressed) {
	if (response.status != 200)
		std::cerr << "frames status " << response.status << ": " << response.body << '\n';
	check(response.status == 200 && response.headers.at("Content-Type") == "application/vnd.detent.frames" &&
		  response.headers.at("X-Detent-Session") == session &&
		  response.headers.at("X-Detent-Coding") == (compressed ? "zstd" : "raw") &&
		  !response.headers.contains("X-Detent-Kind") && !response.headers.contains("X-Detent-Revision"));
	d::FragmentDecoder decoder(d::UpdateKind::Frames, 256 * 1024 * 1024, compressed);
	auto input = std::span<const char>(response.body.data(), response.body.size());
	std::string bytes;
	while (!input.empty()) {
		d::WorkBudget work{4096, 2};
		decoder.feed(input, work);
		if (auto fragment = decoder.take())
			bytes.append(fragment->bytes());
	}
	decoder.finish();
	return bytes;
}
struct Seen final : d::FrameSink {
	std::vector<std::pair<std::string, d::NamespaceCursor>> frames;
	std::vector<std::tuple<d::PieceKind, std::uint64_t, std::uint64_t>> pieces;
	std::optional<d::DirectoryUpdate> update;
	void directory(const d::DirectoryUpdate &value) override { update = value; }
	void frame(std::string_view name, d::FrameKind, std::uint64_t, const d::NamespaceCursor &to) override {
		frames.emplace_back(std::string(name), to);
	}
	void piece(d::PieceKind kind, std::uint64_t first, std::uint64_t last) override {
		pieces.emplace_back(kind, first, last);
	}
	void record(std::string_view, std::uint64_t, const detent::KnobDef *) override {}
};
Seen decode(const std::string &bytes) {
	Seen seen;
	d::SessionFramesDecoder decoder(seen);
	std::span<const char> input(bytes.data(), bytes.size());
	std::size_t budget = bytes.size();
	decoder.feed(input, budget);
	decoder.finish();
	return seen;
}
// What the producer wrote at each position after the enabling entry.
using Entry = std::vector<std::pair<std::string, std::optional<detent::KnobDef>>>;
// The oracle: the voter's table and files on disk for the base, blocks and level-0 sections, the
// producer's writes for the ring.
class Rows final : public d::HistoryReader {
  public:
	explicit Rows(std::vector<std::tuple<std::string, std::uint64_t, std::optional<detent::KnobDef>>> rows)
		: rows_(std::move(rows)) {}
	const d::HistoryRecord *next() override {
		if (at_ == rows_.size())
			return nullptr;
		const auto &[key, revision, value] = rows_[at_++];
		record_ = {key, revision, value ? &*value : nullptr};
		return &record_;
	}

  private:
	std::vector<std::tuple<std::string, std::uint64_t, std::optional<detent::KnobDef>>> rows_;
	std::size_t at_ = 0;
	d::HistoryRecord record_;
};
class Oracle final : public d::NamespaceHistory {
  public:
	Oracle(d::Identity cluster, h::TableNamespace n, h::Files &files, std::map<std::uint64_t, Entry> ring,
		   std::uint64_t head)
		: cluster_(cluster), n_(std::move(n)), files_(files), ring_(std::move(ring)), head_(head) {
		for (const auto *list : {&n_.blocks, &n_.level0})
			for (const auto &block : *list) {
				tiers_.push_back(&block);
				spans_.push_back({block.first, block.last, list == &n_.blocks});
			}
	}
	d::NamespaceCursor head() const noexcept override { return {cluster_, n_.incarnation, head_}; }
	std::uint64_t cut() const noexcept override { return n_.base.last; }
	std::uint64_t ring_start() const noexcept override { return n_.position; }
	std::span<const d::HistorySpan> spans() const noexcept override { return spans_; }
	std::unique_ptr<d::HistoryReader> read_span(std::size_t i) const override {
		return rows(h::read_tier(n_, *tiers_.at(i), files_, {}));
	}
	std::unique_ptr<d::HistoryReader> read_ring(std::uint64_t after) const override {
		std::vector<std::tuple<std::string, std::uint64_t, std::optional<detent::KnobDef>>> out;
		for (auto it = ring_.upper_bound(after); it != ring_.end() && it->first <= head_; ++it) {
			auto entry = it->second;
			std::sort(entry.begin(), entry.end(), [](auto &x, auto &y) { return x.first < y.first; });
			for (auto &[key, value] : entry)
				out.emplace_back(key, it->first, value);
		}
		return std::make_unique<Rows>(std::move(out));
	}
	std::unique_ptr<d::HistoryReader> read_full_copy() const override {
		auto copy = h::read_tier(n_, n_.base, files_, {});
		for (const auto *tier : tiers_)
			copy = h::merge(copy, h::read_tier(n_, *tier, files_, {}), true);
		return rows(std::move(copy));
	}

  private:
	static std::unique_ptr<d::HistoryReader> rows(h::Changes changes) {
		std::vector<std::tuple<std::string, std::uint64_t, std::optional<detent::KnobDef>>> out;
		for (auto &c : changes)
			out.emplace_back(c.key, c.revision,
							 c.definition ? std::optional(a::decode_definition(*c.definition)) : std::nullopt);
		return std::make_unique<Rows>(std::move(out));
	}
	d::Identity cluster_;
	h::TableNamespace n_;
	h::Files &files_;
	std::map<std::uint64_t, Entry> ring_;
	std::uint64_t head_;
	std::vector<const h::TableBlock *> tiers_;
	std::vector<d::HistorySpan> spans_;
};
struct DiskFiles final : h::Files {
	std::filesystem::path root;
	std::string read(std::string_view name) override {
		std::ifstream in(root / std::string(name), std::ios::binary);
		check(static_cast<bool>(in));
		return {std::istreambuf_iterator<char>(in), {}};
	}
};
constexpr const char *kWriter = "0123456789abcdef0123456789abcdef", *kReader = "fedcba9876543210fedcba9876543210",
					 *kWatcher = "00112233445566778899aabbccddeeff";
// One voter, a layout whose every seal writes the `layout` table, and the test's three credentials.
a::ServiceOptions base_options(const std::filesystem::path &directory, std::size_t seal_transactions) {
	a::ServiceOptions options;
	options.directory = directory;
	options.requests = 8;
	// No D136 idle seal while the test walks the cursors: the oracle is the layout at one seal.
	options.seal_after = std::chrono::minutes(1);
	options.node.context.cluster[0] = 'c';
	options.node.context.group[0] = 'g';
	options.node.context.epoch[0] = 'e';
	options.node.configuration.cluster = options.node.context.cluster;
	options.node.configuration.configuration = options.node.context.group;
	options.node.configuration.local = 1;
	options.node.configuration.voters = {1};
	auto &policy = options.node.application.layout;
	policy.seal_transactions = seal_transactions;
	policy.period = 1; // Every seal writes the table the oracle reads.
	policy.carry_count = 0;
	policy.alpha_num = 1;
	policy.alpha_den = 2;
	options.credentials.push_back({kWriter, "writer", {"ns", "d.*"}});
	options.credentials.push_back({kReader, "reader", {"ns"}, {}, 1, false});
	options.credentials.push_back({kWatcher, "watcher", {"*"}, {}, 1, false});
	return options;
}
// The lines the logger emits, for the test to read by value.
struct Captured final : Logger {
	std::mutex mutex;
	std::vector<std::string> lines;
	void log(int, std::string_view text, bool, bool) override {
		std::lock_guard lock(mutex);
		lines.emplace_back(text);
	}
	std::vector<std::string> containing(std::string_view needle) {
		std::lock_guard lock(mutex);
		std::vector<std::string> found;
		for (const auto &line : lines)
			if (line.find(needle) != std::string::npos)
				found.push_back(line);
		return found;
	}
};
// A frames export stopped on the delivery bound (an injected 512 bytes) answers 503
// distribution_unavailable and the authority's log names the session, its producer and the bound,
// once.
void export_limit(const std::filesystem::path &cert) {
	auto capture = std::make_unique<Captured>();
	auto *lines = capture.get();
	Logging::config.log_level = LOG_DEBUG;
	Logging::add_handler(std::move(capture));
	const auto directory = std::filesystem::current_path() / ".scratch" / ("frames-limit-" + std::to_string(getpid()));
	auto options = base_options(directory, 3);
	options.delivery.bytes = 512;
	const auto context = options.node.context;
	const auto identity = "\"cluster\":\"" + hex(context.cluster) + "\",\"group\":\"" + hex(context.group) +
						  "\",\"epoch\":\"" + hex(context.epoch) + "\",";
	{
a::Service authority(options);
	auto tls = std::make_shared<asio::ssl::context>(asio::ssl::context::tls);
	reactor::tls::configure(*tls, {(cert / "one.pem").string(), (cert / "one.key").string(), (cert / "ca.pem").string()},
							reactor::tls::Role::Server);
	http::HttpAsioService server(
		authority, 1, http::Limits{.max_clients = 4, .max_in_flight = 4, .idle_timeout = 0ms, .header_timeout = 0ms, .inactivity_timeout = 0ms, .tls_handshake = 2s},
		http::Tls{tls});
	http::AsioBindOptions bind;
	bind.address = "127.0.0.1";
	server.set_bind_options(bind);
	server.start(0);
	const asio::ip::tcp::endpoint endpoint{asio::ip::address_v4::loopback(), server.port()};
	auto call = [&](std::string_view path, const std::string &fields) {
		return request(endpoint, cert, path, "{" + identity + fields + "}", kWriter);
	};
	Response open;
	for (auto deadline = std::chrono::steady_clock::now() + 5s; std::chrono::steady_clock::now() < deadline;) {
		open = call("/open", "\"expected_generation\":0,\"nonce\":\"6e000000000000000000000000000000\"");
		if (open.status == 200)
			break;
		std::this_thread::sleep_for(20ms);
	}
	check(open.status == 200);
	const auto generation = std::to_string(std::stoull(open.body.substr(open.body.find("\"generation\":") + 13)));
	// Sixty knobs: the namespace's full copy is well above 512 bytes.
	for (unsigned i = 0; i < 60; ++i) {
		const auto reply = call("/transactions", "\"generation\":" + generation + ",\"sequence\":" + std::to_string(i + 1) +
													 ",\"namespace\":\"ns\",\"operations\":[{\"key\":\"ns:k" +
													 std::to_string(i) + "\",\"value\":{\"default\":" + std::to_string(i) + "}}]");
		check(reply.status == 200);
	}
	const auto opened = request(endpoint, cert, "/distribution/session/open",
								"{\"profile\":1,\"coding\":\"raw\",\"namespaces\":[[\"ns\"]]}", kWriter);
	check(opened.status == 200);
	rapidjson::Document json;
	json.Parse(opened.body.c_str());
	const std::string id = json["session"].GetString();
	Response refused;
	for (unsigned attempts = 0; attempts < 200; ++attempts) {
		refused = request(endpoint, cert, "/distribution/session/next",
						  "{\"session\":\"" + id + "\",\"namespaces\":[[\"ns\"]],\"wait_ms\":50,\"seal\":18446744073709551615}",
						  kWriter);
		if (refused.status != 204)
			break;
	}
	check(refused.status == 503 && refused.body == "{\"error\":\"distribution_unavailable\"}");
	const auto expected = "frames export for session " + id +
						  " (producer writer) stopped at a limit: session answer above the delivery bound of 512 bytes; "
						  "answered 503 distribution_unavailable";
	std::vector<std::string> found;
	for (auto deadline = std::chrono::steady_clock::now() + 5s; found.empty() && std::chrono::steady_clock::now() < deadline;
		 std::this_thread::sleep_for(10ms))
		found = lines->containing("frames export for session");
	if (found.size() != 1 || found[0].find(expected) == std::string::npos) {
		std::cerr << "export limit log: " << found.size() << " lines, expected \"" << expected << "\"\n";
		for (const auto &line : found)
			std::cerr << "  got \"" << line << "\"\n";
		check(false);
	}
	server.stop();
	} // The service is gone before its directories are.
	std::filesystem::remove_all(directory);
	auto history = directory;
	history += ".history";
	std::filesystem::remove_all(history);
}
} // namespace

int main(int argc, char **argv) {
	try {
		check(argc == 2 || argc == 3);
		std::filesystem::path cert(argv[1]);
		const auto directory =
			std::filesystem::current_path() / ".scratch" / ("frames-service-" + std::to_string(getpid()));
		std::filesystem::create_directories(directory.parent_path());
		auto options = base_options(directory, argc == 3 ? std::stoul(argv[2]) : 3); // a larger one gives the Entries tier more answers
		const std::string writer = kWriter, reader = kReader, watcher = kWatcher;
		const auto context = options.node.context;
		const auto identity = "\"cluster\":\"" + hex(context.cluster) + "\",\"group\":\"" + hex(context.group) +
							  "\",\"epoch\":\"" + hex(context.epoch) + "\",";
		a::Service authority(options);
		auto tls = std::make_shared<asio::ssl::context>(asio::ssl::context::tls);
		reactor::tls::configure(
			*tls, {(cert / "one.pem").string(), (cert / "one.key").string(), (cert / "ca.pem").string()},
			reactor::tls::Role::Server);
		http::HttpAsioService server(
			authority, 1, http::Limits{.max_clients = 4, .max_in_flight = 4, .idle_timeout = 0ms, .header_timeout = 0ms, .inactivity_timeout = 0ms, .tls_handshake = 2s},
			http::Tls{tls});
		http::AsioBindOptions bind;
		bind.address = "127.0.0.1";
		server.set_bind_options(bind);
		server.start(0);
		const asio::ip::tcp::endpoint endpoint{asio::ip::address_v4::loopback(), server.port()};
		auto call = [&](std::string_view path, const std::string &fields) {
			return request(endpoint, cert, path, "{" + identity + fields + "}", writer);
		};
		Response open;
		for (auto deadline = std::chrono::steady_clock::now() + 5s; std::chrono::steady_clock::now() < deadline;) {
			open = call("/open", "\"expected_generation\":0,\"nonce\":\"6e000000000000000000000000000000\"");
			if (open.status == 200)
				break;
			std::this_thread::sleep_for(20ms);
		}
		check(open.status == 200);
		// The open's answer names the session's generation (D262).
		const auto generation = std::to_string(std::stoull(open.body.substr(open.body.find("\"generation\":") + 13)));
		std::uint64_t sequence = 0;
		std::map<std::string, std::map<std::uint64_t, Entry>> ring;
		auto write = [&](const std::string &name, Entry ops) {
			std::string operations;
			for (const auto &[key, value] : ops) {
				operations += (operations.empty() ? "" : ",") + std::string("{\"key\":\"") + key + "\",\"value\":";
				if (!value)
					operations += "null}";
				else {
					operations += "{\"default\":" + std::to_string(value->default_value);
					if (!value->overrides.empty())
						operations += ",\"overrides\":{\"g\":" + std::to_string(std::get<std::int64_t>(value->overrides.begin()->second)) + "}";
					operations += "}}";
				}
			}
			auto reply = call("/transactions", "\"generation\":" + generation + ",\"sequence\":" + std::to_string(++sequence) +
													  ",\"namespace\":\"" + name + "\",\"operations\":[" + operations + "]");
			check(reply.status == 200);
			rapidjson::Document json;
			json.Parse(reply.body.c_str());
			check(std::string(json["status"].GetString()) == "applied");
			ring[name][json["namespace_revision"].GetUint64()] = std::move(ops);
		};
		auto session = [&](std::string_view token, const std::string &follows) {
			auto opened = request(endpoint, cert, "/distribution/session/open",
								  "{\"profile\":1,\"coding\":\"raw\",\"namespaces\":" + follows + "}", token);
			check(opened.status == 200);
			rapidjson::Document json;
			json.Parse(opened.body.c_str());
			check(json.MemberCount() == 2 && json.HasMember("wait_ms"));
			return std::string(json["session"].GetString());
		};
		auto next = [&](std::string_view token, const std::string &id, const std::string &follows, unsigned wait,
						const std::string &extra = {}) {
			return request(endpoint, cert, "/distribution/session/next",
						   "{\"session\":\"" + id + "\",\"namespaces\":" + follows + extra +
							   ",\"wait_ms\":" + std::to_string(wait) + ",\"seal\":18446744073709551615}",
						   token);
		};
		const auto id = session(writer, "[[\"ns\"]]");
		// A body carrying the removed version field is refused on every session route.
		const std::string removed = ",\"version\":2";
		for (const auto &[route, body] : {
				 std::pair<const char *, std::string>{
					 "open", "{\"profile\":1,\"coding\":\"raw\",\"namespaces\":[[\"ns\"]]" + removed + "}"},
				 {"next", "{\"session\":\"" + id + "\",\"namespaces\":[[\"ns\"]],\"wait_ms\":0,\"seal\":0" + removed + "}"},
				 {"close", "{\"session\":\"" + id + "\"" + removed + "}"}}) {
			const auto refused = request(endpoint, cert, std::string("/distribution/session/") + route, body, writer);
			check(refused.status == 400);
			check(refused.body.find("invalid_request") != std::string::npos);
		}
		// The first next needs positions: the leader proposes the enabling entry; an answer comes
		// once a seal follows it.
		for (unsigned j = 0;; ++j) {
			check(j < 100);
			write("ns", {{"ns:boot" + std::to_string(j), detent::KnobDef{1}}});
			auto response = next(writer, id, "[[\"ns\"]]", 50);
			if (response.status == 200)
				break;
			check(response.status == 204);
		}
		for (unsigned i = 0; i < 40; ++i) {
			const auto k = "ns:k" + std::to_string(i % 7);
			std::optional<detent::KnobDef> value;
			if (i < 7 || i % 6 != 5) {
				value = detent::KnobDef{static_cast<std::int64_t>(i)};
				if (i % 4 == 0)
					value->overrides.emplace("g", std::int64_t{-static_cast<std::int64_t>(i)});
			}
			Entry ops{{k, value}};
			if (i % 5 == 0)
				ops.emplace_back("ns:z" + std::to_string(i), detent::KnobDef{7});
			write("ns", std::move(ops));
			if (i % 8 == 0)
				write("d.x", {{"d.x:k", detent::KnobDef{static_cast<std::int64_t>(i)}}});
		}
		// The head and the ring start from a full copy, then the table on disk at that seal. Where the
		// seals fall depends on how many writes the bootstrap took, so single-key writes follow until
		// every tier is there: a base, a span above the cut and a ring above it (0 < cut < s < head).
		std::uint64_t head = 0, s = 0, padding = 0, sealed = 0; // sealed: the seal of `table`.
		d::Identity incarnation{};
		h::TableNamespace table;
		DiskFiles files;
		files.root = directory;
		files.root += ".history";
		for (unsigned extra = 0;; ++extra) {
			auto copy = decode(frames_body(next(writer, id, "[[\"ns\"]]", 1000), id, false));
			head = copy.frames.at(0).second.position;
			incarnation = copy.frames.at(0).second.incarnation;
			s = std::get<2>(copy.pieces.at(0));
			for (auto deadline = std::chrono::steady_clock::now() + 10s; head > s; std::this_thread::sleep_for(10ms)) {
				check(std::chrono::steady_clock::now() < deadline);
				if (!std::filesystem::exists(files.root / "layout"))
					continue;
				auto decoded = h::decode_table(files.read("layout"), {});
				if (const auto *n = decoded.find("ns"); n && n->position == s) {
					table = *n;
					sealed = decoded.index;
					break;
				}
			}
			if (head > s && 0 < table.base.last && table.base.last < s)
				break;
			if (extra == 24) {
				std::cerr << "no layout with every tier: cut " << table.base.last << ", ring from " << s << ", head "
						  << head << '\n';
				check(false);
			}
			++padding;
			write("ns", {{"ns:pad" + std::to_string(extra), detent::KnobDef{static_cast<std::int64_t>(extra)}}});
		}
		check(table.incarnation == incarnation && head == ring["ns"].rbegin()->first);
		Oracle oracle(context.cluster, table, files, ring["ns"], head);
		// DETENT_FRAMES_SEAL_GAP stalls the walk as load does: up to 3 s (3x D136's default seal_after)
		// for a seal past the oracle's before the first request.
		if (std::getenv("DETENT_FRAMES_SEAL_GAP")) {
			const auto start = std::chrono::steady_clock::now();
			auto now = sealed;
			while (now == sealed && std::chrono::steady_clock::now() - start < 3s) {
				std::this_thread::sleep_for(10ms);
				now = h::decode_table(files.read("layout"), {}).index;
			}
			std::cerr << "seal gap: layout at seal " << now << " after the oracle's " << sealed << '\n';
		}
		// Every answer compared with the oracle comes from the seal it was built from (D165's
		// X-Detent-Seal), so a later seal shows as itself and not as a byte mismatch.
		auto pinned = [&](const Response &response, const std::string &where) {
			const auto stamp = response.headers.find("X-Detent-Seal");
			if (stamp != response.headers.end() && stamp->second == std::to_string(sealed))
				return;
			std::cerr << "cursor " << where << " answered at seal "
					  << (stamp == response.headers.end() ? "none" : stamp->second) << ", the oracle's is "
					  << sealed << '\n';
			check(false);
		};
		auto other = d::NamespaceCursor{context.cluster, incarnation, head};
		other.incarnation[0] ^= 1;
		std::vector<std::optional<d::NamespaceCursor>> stores{std::nullopt, other};
		for (std::uint64_t r = 0; r <= head + 1; ++r)
			stores.push_back(d::NamespaceCursor{context.cluster, incarnation, r});
		unsigned full = 0, blocks = 0, entries = 0, idle = 0;
		std::uint64_t bytes = 0;
		for (const auto &store : stores) {
			std::string follows = "[[\"ns\"";
			if (store)
				follows += ",\"" + hex(store->incarnation) + "\"," + std::to_string(store->position);
			follows += "]]";
			const auto cluster = ",\"cluster\":\"" + hex(context.cluster) + "\"";
			auto response = next(writer, id, follows, 0, store ? cluster : std::string{});
			const auto where = store ? std::to_string(store->position) + (store->incarnation == incarnation ? "" : "'")
									 : std::string("none");
			pinned(response, where);
			d::NamespaceRequest want{"ns", &oracle, store};
			const auto answer = d::select_answer(oracle, store);
			if (answer.kind == d::AnswerKind::Current || answer.kind == d::AnswerKind::Ahead) {
				check(response.status == 204);
				++idle;
				continue;
			}
			const auto body = frames_body(response, id, false);
			const auto expected = d::encode_session_frames(std::nullopt, {&want, 1});
			if (body != expected)
				std::cerr << "cursor " << where << ": answer " << static_cast<int>(answer.kind) << ", " << body.size()
						  << " bytes served, " << expected.size() << " expected; cut " << table.base.last
						  << ", ring from " << s << ", head " << head << '\n';
			check(body == expected); // Byte for byte.
			bytes += body.size();
			full += answer.kind == d::AnswerKind::FullCopy;
			blocks += answer.kind == d::AnswerKind::Blocks;
			entries += answer.kind == d::AnswerKind::Entries;
		}
		// The wide-seal run (argv[2]) serves the Entries tier more answers.
		if (!(full > 2 && blocks && entries >= (argc == 3 ? 4u : 1u) && idle == 2)) {
			std::cerr << full << " full, " << blocks << " blocks, " << entries << " entries, " << idle << " idle; cut "
					  << table.base.last << ", ring from " << s << ", head " << head << '\n';
			check(false);
		}
		// zstd: the same body.
		{
			auto zid = request(endpoint, cert, "/distribution/session/open",
							   "{\"profile\":1,\"coding\":\"zstd\",\"namespaces\":[[\"ns\"]]}", writer);
			rapidjson::Document json;
			json.Parse(zid.body.c_str());
			const std::string zs = json["session"].GetString();
			d::NamespaceRequest want{"ns", &oracle, std::nullopt};
			const auto response = next(writer, zs, "[[\"ns\"]]", 0);
			pinned(response, "none, zstd");
			check(frames_body(response, zs, true) == d::encode_session_frames(std::nullopt, {&want, 1}));
		}
		// W13: `d.*` grants d.x; an exact grant of ns does not; `*` follows the directory.
		auto granted = decode(frames_body(next(writer, id, "[[\"d.x\"],[\"ns\"]]", 0), id, false));
		check(granted.frames.size() == 2 && granted.frames[0].first == "d.x");
		const auto rid = session(reader, "[[\"ns\"]]");
		check(next(reader, rid, "[[\"d.x\"]]", 0).status == 403);
		check(request(endpoint, cert, "/distribution/session/open",
					  "{\"profile\":1,\"coding\":\"raw\",\"namespaces\":[[\"d.x\"]]}", reader)
				  .status == 403);
		const auto wid = session(watcher, "[]," "\"all\":0");
		auto all = decode(frames_body(next(watcher, wid, "[]", 0, ",\"all\":0"), wid, false));
		check(all.update && all.update->entries.size() == 2 && all.frames.size() == 2);
		const auto at = all.update->to.position;
		check(next(watcher, wid, "[]", 0, ",\"cluster\":\"" + hex(context.cluster) + "\",\"all\":" + std::to_string(at))
				  .status == 204);
		// `all` under a narrow grant: neither the directory nor a full copy names d.x.
		const auto nid = session(reader, "[]," "\"all\":0");
		auto narrow = decode(frames_body(next(reader, nid, "[]", 0, ",\"all\":0"), nid, false));
		check(narrow.update && narrow.update->entries.size() == 1 && narrow.update->entries[0].name == "ns" &&
			  narrow.frames.size() == 1 && narrow.frames[0].first == "ns" && narrow.update->to.position == at);
		// A directory change the credential is not granted still moves its `all` cursor, with no entry.
		write("d.zz", {{"d.zz:a", detent::KnobDef{1}}});
		const auto moved = next(reader, nid, "[]", 0, ",\"cluster\":\"" + hex(context.cluster) + "\",\"all\":" + std::to_string(at));
		check(moved.status == 200);
		const auto advanced = decode(frames_body(moved, nid, false));
		check(advanced.update && advanced.update->entries.empty() && advanced.update->to.position > at &&
			  advanced.frames.empty());
		// Sessions: another principal's is forbidden, a closed one has expired.
		check(next(reader, id, "[[\"ns\"]]", 0).status == 403);
		check(request(endpoint, cert, "/distribution/session/close", "{\"session\":\"" + id + "\"}",
					  writer)
				  .status == 204);
		check(next(writer, id, "[[\"ns\"]]", 0).status == 410);
		server.stop();
		std::filesystem::remove_all(directory);
		auto history = directory;
		history += ".history";
		std::filesystem::remove_all(history);
		export_limit(cert);
		std::cout << stores.size() << " cursors over HTTP byte for byte against the voter's history (" << bytes
				  << " bytes): " << full << " full copies, " << blocks << " blocks, " << entries << " entries, "
				  << idle << " idle; cut " << table.base.last << ", ring from " << s << ", head " << head << " after "
				  << padding << " padding writes\n";
	} catch (const std::exception &error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}

#include "detent/scope.hh"
#include "service.hh"
#ifdef DETENT_TEST_MANAGED_DELIVERY
#include "detent_delivery/namespace_session.hh"
#include "detent_transport/await_io.hh"
#endif
#include "consensus/transport/tls.h"
#include <filesystem>
#include <http_asio_tls.h>
#include <iostream>
#include <source_location>
#include <unistd.h>
namespace a = detent::authority;
namespace d = detent::distribution;
using namespace std::chrono_literals;
namespace {
void check(bool value, std::source_location where = std::source_location::current()) {
	if (!value)
		throw std::runtime_error("distribution service invariant at " + std::to_string(where.line()));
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
	reactor::tls::configure(tls, {"", "", (cert / "ca.pem").string()},
									 reactor::tls::Role::Client);
	asio::ssl::stream<asio::ip::tcp::socket> socket(io, tls);
	reactor::tls::bind_hostname(socket.native_handle(), "localhost");
	socket.next_layer().connect(endpoint);
	socket.handshake(asio::ssl::stream_base::client);
	const auto wire = "POST " + std::string(path) + " HTTP/1.1\r\nHost: localhost\r\nAuthorization: Bearer " +
					  std::string(token) +
					  "\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: " +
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
		check(colon < end &&
			  response.headers
				  .emplace(received.substr(at, colon - at), received.substr(colon + 2, end - colon - 2))
				  .second);
		at = end + 2;
	}
	if (response.headers.contains("Transfer-Encoding")) {
		check(response.headers.at("Transfer-Encoding") == "chunked");
		at = split + 4;
		for (;;) {
			const auto end = received.find("\r\n", at);
			check(end != std::string::npos);
			const auto n = std::stoull(received.substr(at, end - at), nullptr, 16);
			at = end + 2;
			check(n <= received.size() - at && received.substr(at + n, 2) == "\r\n");
			response.body.append(received, at, n);
			at += n + 2;
			if (!n) {
				check(at == received.size());
				break;
			}
		}
	} else
		response.body = received.substr(split + 4);
	return response;
}
} // namespace
int main(int argc, char **argv) {
	try {
		check(argc == 2);
		std::filesystem::path cert(argv[1]);
		const auto directory = std::filesystem::current_path() / ".scratch" /
							   ("distribution-service-" + std::to_string(getpid()));
		std::filesystem::create_directories(directory.parent_path());
		a::ServiceOptions options;
		options.directory = directory;
		options.requests = 8;
		options.node.context.cluster[0] = 'c';
		options.node.context.group[0] = 'g';
		options.node.context.epoch[0] = 'e';
		options.node.configuration.cluster = options.node.context.cluster;
		options.node.configuration.configuration = options.node.context.group;
		options.node.configuration.local = 1;
		options.node.configuration.voters = {1};
		const std::string token = "0123456789abcdef0123456789abcdef";
		options.credentials.push_back({token, "writer", {"ns", "secret"}});
		const auto context = options.node.context;
		const auto identity = "\"cluster\":\"" + hex(context.cluster) + "\",\"group\":\"" +
							  hex(context.group) + "\",\"epoch\":\"" + hex(context.epoch) + "\",";
		for (unsigned run = 0; run < 2; ++run) {
			a::Service authority(options);
			auto tls = std::make_shared<asio::ssl::context>(asio::ssl::context::tls);
			reactor::tls::configure(
				*tls, {(cert / "one.pem").string(), (cert / "one.key").string(), (cert / "ca.pem").string()},
				reactor::tls::Role::Server);
			asio::io_context io;
			http::HttpAsioService server(
				authority, 1, http::Limits{.max_clients = 4, .max_in_flight = 4, .idle_timeout = 0ms, .header_timeout = 0ms, .inactivity_timeout = 0ms, .tls_handshake = 2s},
				http::Tls{tls});
			http::AsioBindOptions bind;
			bind.address = "127.0.0.1";
			server.set_bind_options(bind);
			server.start(0);
	const asio::ip::tcp::endpoint endpoint{asio::ip::address_v4::loopback(), server.port()};
			auto call = [&](std::string_view path, const std::string &fields) {
				return request(endpoint, cert, path, "{" + identity + fields + "}", token);
			};
			if (!run) {
				Response open;
				const auto deadline = std::chrono::steady_clock::now() + 5s;
				while (std::chrono::steady_clock::now() < deadline) {
					open = call("/open",
								"\"expected_generation\":0,\"nonce\":\"6e000000000000000000000000000000\"");
					if (open.status == 200)
						break;
					std::this_thread::sleep_for(20ms);
				}
				check(open.status == 200);
				// The open's answer names the session's generation (D262).
				const auto generation = std::to_string(std::stoull(open.body.substr(open.body.find("\"generation\":") + 13)));
				check(call("/transactions",
						   "\"generation\":" + generation + ",\"sequence\":1,\"namespace\":\"ns\",\"operations\":[{\"key\":"
						   "\"ns:a\",\"value\":{\"default\":7}}]")
						  .status == 200);
			} else {
				// Storage recovery precedes election. Wait for a quorum boundary
				// rather than assuming construction makes this node a leader.
				bool elected = false;
				const auto deadline = std::chrono::steady_clock::now() + 5s;
				while (std::chrono::steady_clock::now() < deadline) {
					if (call("/read", "\"namespace\":\"ns\",\"keys\":[]").status == 200) {
						elected = true;
						break;
					}
					std::this_thread::sleep_for(20ms);
				}
				check(elected);
			}
#ifdef DETENT_TEST_MANAGED_DELIVERY
			// W5 first: its next answers once the leader enabled positions, so the v1 requests below
			// never race the enabling entry.
			auto client_tls = std::make_shared<asio::ssl::context>(asio::ssl::context::tls);
			reactor::tls::configure(*client_tls, {"", "", (cert / "ca.pem").string()},
											 reactor::tls::Role::Client);
			for (bool compressed : {false, true}) {
				auto account = std::make_shared<d::StorageLedger>(4 * 1024 * 1024);
				{
					asio::io_context client_io;
					task::asio_scheduler client_scheduler(client_io.get_executor());
					detent::delivery::ClientOptions receive_options;
					receive_options.scheduler = &client_scheduler;
					receive_options.endpoint = endpoint;
					receive_options.hostname = "localhost";
					receive_options.token = token;
					receive_options.tls_context = client_tls;
					receive_options.compression = compressed;
					receive_options.limits.storage_account = account;
					// W5/W6: a first open and next for `ns` is one full copy at the authority's head.
					struct Copy final : detent::delivery::FramePreparer {
						std::vector<std::string> keys;
						std::optional<d::NamespaceCursor> at;
						struct Frame final : Prepared {
							Copy &owner;
							d::NamespaceCursor to;
							std::vector<std::string> keys;
							Frame(Copy &copy, const d::NamespaceCursor &cursor) : owner(copy), to(cursor) {}
							void piece(d::PieceKind, std::uint64_t, std::uint64_t) override {}
							void record(std::string_view key, std::uint64_t, const detent::KnobDef *value) override {
								if (value)
									keys.emplace_back(key);
							}
							std::size_t bytes() const noexcept override { return 64 * (keys.size() + 1); }
							void publish() override {
								owner.keys = std::move(keys);
								owner.at = to;
							}
						};
						std::unique_ptr<Prepared> prepare(std::string_view, d::FrameKind kind, std::uint64_t,
														  const d::NamespaceCursor &to) override {
							check(kind == d::FrameKind::FullCopy);
							return std::make_unique<Frame>(*this, to);
						}
					} copy;
					const detent::delivery::Following following{{{"ns", {}}}, {}};
					auto session = detent::transport::run_until_done(
						client_io, client_scheduler, detent::delivery::open_namespace_session(receive_options, following));
					// The history answers once the write is sealed: idle until then.
					auto outcome = detent::delivery::FramesOutcome::Idle;
					for (int attempt = 0; attempt < 50 && outcome == detent::delivery::FramesOutcome::Idle; ++attempt) {
						client_io.restart();
						outcome = detent::transport::run_until_done(
							client_io, client_scheduler,
							detent::delivery::next_namespace_session(receive_options, session, following, 200ms, copy));
					}
					check(outcome == detent::delivery::FramesOutcome::Frames);
					check(copy.at && copy.at->cluster == context.cluster);
					check(copy.keys == std::vector<std::string>{"ns:a"});
					client_io.restart();
					detent::transport::run_until_done(
						client_io, client_scheduler, detent::delivery::close_namespace_session(receive_options, session));
				}
				check(account->used() == 0);
			}
#endif
			// The one-shot route is gone: sessions are the only delivery.
			check(request(endpoint, cert, "/distribution", "{" + identity + "\"profile\":1}", token).status == 404);
			server.stop();
		}
		std::filesystem::remove_all(directory);
		std::cout << "authenticated TLS distribution passed\n";
	} catch (const std::exception &error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}

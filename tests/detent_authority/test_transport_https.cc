#include "transport/https_client.hh"
#include "consensus/transport/tls.h"
#include <cassert>
#include <condition_variable>
#include <filesystem>
#include <http_asio_tls.h>
#include <iostream>
#include <thread>

using namespace std::chrono_literals;
struct App : http::HttpHandler {
	std::mutex mutex;
	std::condition_variable ready;
	http::OwnedStreamCapability pending;
	std::condition_variable writable_ready;
	bool writable = false;
	task::task<void> handle(http::Request &request, http::ResponseWriter &writer) override {
		if (request.path == "/health") {
			writer.send(200, "healthy");
			co_return;
		}
		if (request.path == "/fast") {
			writer.send(200, "fast");
			co_return;
		}
		// The reply leaves later, through the owned stream: the connection keeps reading meanwhile.
		http::StreamOptions options;
		options.reply.deadline = std::chrono::steady_clock::now() + 3s;
		options.on_writable = [this] {
			{
				std::lock_guard lock(mutex);
				writable = true;
			}
			writable_ready.notify_one();
		};
		std::lock_guard lock(mutex);
		pending = writer.stream(std::move(options));
		ready.notify_one();
	}
	std::unique_ptr<http::RequestExtension> create_extension(const http::Request &request) override {
		if (request.path == "/reject") {
			throw http::RequestRejected(503, "{\"error\":\"admission_full\"}", http::RejectionContent::Json);
		}
		return {};
	}
	http::OwnedStreamCapability take() {
		std::unique_lock lock(mutex);
		assert(ready.wait_for(lock, 2s, [&] { return bool(pending); }));
		return std::move(pending);
	}
	// A chunk is accepted once the header write has settled; until then publish() answers Busy.
	void wait_writable() {
		std::unique_lock lock(mutex);
		assert(writable_ready.wait_for(lock, 2s, [&] { return writable; }));
		writable = false;
	}
};
int main(int argc, char **argv) {
	assert(argc == 2);
	std::filesystem::path cert(argv[1]);
	App app;
	auto context = std::make_shared<asio::ssl::context>(asio::ssl::context::tls);
	reactor::tls::configure(
		*context, {(cert / "one.pem").string(), (cert / "one.key").string(), (cert / "ca.pem").string()},
		reactor::tls::Role::Server);
	asio::io_context io;
	http::HttpAsioService service(
		app, 1, http::Limits{.max_clients = 4, .max_in_flight = 16, .idle_timeout = 0ms, .header_timeout = 0ms, .inactivity_timeout = 0ms, .tls_handshake = 100ms},
		http::Tls{context});
	http::AsioBindOptions bind;
	bind.address = "127.0.0.1";
	service.set_bind_options(bind);
	service.start(0);
	const asio::ip::tcp::endpoint endpoint{asio::ip::address_v4::loopback(), service.port()};
	asio::ssl::context client_context(asio::ssl::context::tls);
	reactor::tls::configure(client_context, {"", "", (cert / "ca.pem").string()},
									 reactor::tls::Role::Client);
	asio::ssl::stream<asio::ip::tcp::socket> client(io, client_context);
	reactor::tls::bind_hostname(client.native_handle(), "localhost");
	client.next_layer().connect(endpoint);
	client.handshake(asio::ssl::stream_base::client);
	asio::write(client, asio::buffer(std::string("GET /defer HTTP/1.1\r\nHost: localhost\r\n\r\n")));
	auto reply = app.take();
	// The monitor consumes this byte while the deferred response is pending.
	asio::write(client, asio::buffer("G", 1));
	std::this_thread::sleep_for(20ms);
	http::Response response;
	response.content_type = "text/plain";
	auto deferred = std::make_shared<const std::string>("deferred");
	assert(reply->start(response, deferred->size(), true) == http::StreamSubmit::Accepted);
	app.wait_writable();
	assert(reply->publish({deferred, std::string_view(*deferred)}) == http::StreamSubmit::Accepted);
	assert(reply->finish() == http::StreamSubmit::Accepted);
	asio::write(client, asio::buffer(std::string(
							"ET /fast HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\n\r\n")));
	std::string wire;
	std::array<char, 4096> bytes;
	asio::error_code error;
	for (;;) {
		auto size = client.read_some(asio::buffer(bytes), error);
		wire.append(bytes.data(), size);
		if (error)
			break;
	}
	assert(wire.find("deferred") != std::string::npos);
	assert(wire.find("fast") != std::string::npos);
	assert(wire.find("HTTP/1.1 200", wire.find("HTTP/1.1 200") + 1) != std::string::npos);
	const reactor::tls::Options client_options{"", "", (cert / "ca.pem").string()};
	assert(detent::transport::https_health(client_options, endpoint, "localhost") == "healthy");
	for (const auto &[hostname, bound] :
		 std::vector<std::pair<std::string, std::size_t>>{{"wrong.example", 65536}, {"localhost", 16}}) {
		bool rejected = false;
		try {
			detent::transport::https_health(client_options, endpoint, hostname, 2s, bound);
		} catch (const std::exception &) {
			rejected = true;
		}
		assert(rejected);
	}
	asio::ip::tcp::acceptor silent(io, {asio::ip::address_v4::loopback(), 0});
	bool timed_out = false;
	const auto began = std::chrono::steady_clock::now();
	try {
		detent::transport::https_health(client_options, silent.local_endpoint(), "localhost", 20ms);
	} catch (const std::exception &) {
		timed_out = true;
	}
	assert(timed_out && std::chrono::steady_clock::now() - began < 500ms);
	// The plain probe reads one 200 body, and rejects other statuses, oversized bodies and silent peers.
	const auto plain = [](const std::string &reply, std::size_t bound) {
		asio::io_context server_io;
		asio::ip::tcp::acceptor acceptor(server_io, {asio::ip::address_v4::loopback(), 0});
		std::thread server([&] {
			asio::ip::tcp::socket socket(server_io);
			acceptor.accept(socket);
			asio::streambuf request;
			asio::read_until(socket, request, "\r\n\r\n");
			asio::error_code ignored;
			asio::write(socket, asio::buffer(reply), ignored);
		});
		struct Join {
			std::thread &thread;
			~Join() { thread.join(); }
		} join{server};
		return detent::transport::http_health(acceptor.local_endpoint(), "localhost", 2s, bound);
	};
	assert(plain("HTTP/1.1 200 OK\r\nContent-Length: 7\r\nConnection: close\r\n\r\nhealthy", 65536) == "healthy");
	for (const auto &[reply, bound] : std::vector<std::pair<std::string, std::size_t>>{
			 {"HTTP/1.1 503 Unavailable\r\nContent-Length: 2\r\nConnection: close\r\n\r\nno", 65536},
			 {"HTTP/1.1 200 OK\r\nContent-Length: 100\r\nConnection: close\r\n\r\n" + std::string(100, 'x'), 16}}) {
		bool rejected = false;
		try {
			plain(reply, bound);
		} catch (const std::exception &) {
			rejected = true;
		}
		assert(rejected);
	}
	timed_out = false;
	const auto plain_began = std::chrono::steady_clock::now();
	try {
		detent::transport::http_health(silent.local_endpoint(), "localhost", 20ms);
	} catch (const std::exception &) {
		timed_out = true;
	}
	assert(timed_out && std::chrono::steady_clock::now() - plain_began < 500ms);
	service.stop();
	asio::ip::tcp::acceptor expired_accept(io, {asio::ip::address_v4::loopback(), 0});
	asio::ip::tcp::socket expired_client(io);
	expired_client.connect(expired_accept.local_endpoint());
	auto expired_socket = expired_accept.accept();
	reactor::Reactor expired_owner;
	http::detail::ServiceState expired_state(http::Limits{.tls_handshake = 100ms}, http::Tls{context}, 1);
	bool expired_retired = false;
	std::exception_ptr expired_failure;
	task::spawn(task::scheduler_ref::of(expired_owner.scheduler()),
				http::detail::serve_tls_connection(std::move(expired_socket), &app, &expired_owner, &expired_state,
												   reactor::SessionContext{std::chrono::steady_clock::now() - 200ms, {}}),
				[&](std::exception_ptr failure) {
					expired_failure = failure;
					expired_retired = true;
				});
	expired_owner.run();
	expired_owner.scheduler().close();
	expired_owner.scheduler().destroy_roots();
	assert(expired_retired && !expired_failure);
	char unexpected_tls_byte = 0;
	auto expired_bytes = expired_client.read_some(asio::buffer(&unexpected_tls_byte, 1), error);
	assert(expired_bytes == 0 && error && "queue delay expires before TLS handshake allocation or output");
	http::HttpAsioService capped(app, 1,
								  http::Limits{.max_clients = 1, .max_in_flight = 16, .idle_timeout = 0ms, .header_timeout = 0ms, .inactivity_timeout = 0ms,
											   .tls_handshake = 100ms, .tls_handshakes = 1},
								  http::Tls{context});
	capped.set_bind_options(bind);
	capped.start(0);
	const asio::ip::tcp::endpoint capped_endpoint{asio::ip::address_v4::loopback(), capped.port()};
	asio::ssl::stream<asio::ip::tcp::socket> held(io, client_context);
	reactor::tls::bind_hostname(held.native_handle(), "localhost");
	held.next_layer().connect(capped_endpoint, error);
	assert(!error);
	held.handshake(asio::ssl::stream_base::client);
	bool full = false;
	try {
		detent::transport::https_health(client_options, capped_endpoint, "localhost");
	} catch (const std::exception &) {
		full = true;
	}
	assert(full && "idle authenticated connections must consume admission");
	held.next_layer().close();
	bool refunded = false;
	for (unsigned attempt = 0; attempt != 100 && !refunded; ++attempt) {
		try {
			refunded =
				detent::transport::https_health(client_options, capped_endpoint, "localhost") == "healthy";
		} catch (const std::exception &) {
		}
		std::this_thread::sleep_for(1ms);
	}
	assert(refunded);
	capped.stop();
	http::HttpAsioService timed(app, 1,
								http::Limits{.max_clients = 1, .max_in_flight = 16, .idle_timeout = 0ms, .header_timeout = 0ms, .inactivity_timeout = 0ms,
											 .request_timeout = 40ms, .tls_handshake = 100ms},
								http::Tls{context});
	timed.set_bind_options(bind);
	timed.start(0);
	const asio::ip::tcp::endpoint timed_endpoint{asio::ip::address_v4::loopback(), timed.port()};
	for (const auto &prefix : std::vector<std::string>{
			 "", "GET /fast HTTP/1.1\r\nH",
			 "POST /fast HTTP/1.1\r\nHost: localhost\r\nContent-Length: 1000\r\n\r\nx"}) {
		asio::ssl::stream<asio::ip::tcp::socket> slow(io, client_context);
		reactor::tls::bind_hostname(slow.native_handle(), "localhost");
		slow.next_layer().connect(timed_endpoint);
		slow.handshake(asio::ssl::stream_base::client);
		const auto started = std::chrono::steady_clock::now();
		// A stalled client outlives the request deadline: the server may close before the write.
		std::this_thread::sleep_for(100ms);
		if (!prefix.empty()) {
			asio::write(slow, asio::buffer(prefix));
		}
		char byte = 0;
		auto size = slow.read_some(asio::buffer(&byte, 1), error);
		assert(!size && error && std::chrono::steady_clock::now() - started < 500ms);
		for (unsigned attempt = 0; attempt < 100 && timed.connection_stats().active; ++attempt) {
			std::this_thread::sleep_for(1ms);
		}
		assert(timed.connection_stats().active == 0 &&
			   "incomplete headers and bodies refund original transport leases");
		assert(detent::transport::https_health(client_options, timed_endpoint, "localhost") == "healthy");
		for (unsigned attempt = 0; attempt < 100 && timed.connection_stats().active; ++attempt) {
			std::this_thread::sleep_for(1ms);
		}
	}
	{
		asio::ssl::stream<asio::ip::tcp::socket> rejected(io, client_context);
		reactor::tls::bind_hostname(rejected.native_handle(), "localhost");
		rejected.next_layer().connect(timed_endpoint);
		rejected.handshake(asio::ssl::stream_base::client);
		asio::write(rejected,
					asio::buffer(std::string(
						"POST /reject HTTP/1.1\r\nHost: localhost\r\nContent-Length: 1000000\r\n\r\n")));
		std::string rejected_wire;
		for (;;) {
			auto size = rejected.read_some(asio::buffer(bytes), error);
			rejected_wire.append(bytes.data(), size);
			if (error) {
				break;
			}
		}
		assert(rejected_wire.find("HTTP/1.1 503") == 0 &&
			   rejected_wire.find("admission_full") != std::string::npos);
	}
	timed.stop();
	assert(timed.connection_stats().active == 0);
	std::cout << "HTTPS owned-stream reply preserves pipelined plaintext input\n";
}

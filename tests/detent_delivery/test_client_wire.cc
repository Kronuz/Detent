// The delivery session's and the health probe's requests on the wire, and how their failures are
// classified, against a TLS server that records every request's bytes and answers from a script.
// wire: the open request's bytes, one-shot (Connection: close) and pooled (keep-alive, reused), and
// the health request's, are the bytes Detent's own clients wrote before http's client.
// errors: a cut response and an expired deadline are SourceUnavailableError, bytes after the response
// and malformed HTTP std::invalid_argument, a wrong name SourceTrustError, a fully leased pool
// SourceUnavailableError; the probe's framing, bound, status and deadline keep their messages.
//    test_client_wire CERTIFICATES
// A failed check prints "FAIL <what>".
#include "detent_delivery/namespace_session.hh"
#include "detent_transport/await_io.hh"
#include "detent_transport/https_client.hh"
#include <asio/buffers_iterator.hpp>
#include <asio/read.hpp>
#include <asio/read_until.hpp>
#include <asio/streambuf.hpp>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <mutex>
#include <thread>

namespace t = detent::delivery;
namespace d = detent::distribution;
using namespace std::chrono_literals;
namespace {
int failures = 0;
void check(bool ok, const char *what) {
	std::printf("%s %s\n", ok ? "ok" : "FAIL", what);
	failures += !ok;
}
// What Detent's session client wrote before it moved to http's client.
std::string old_session_wire(std::string_view path, std::string_view hostname, std::string_view token, bool pooled,
							 std::string_view body) {
	return "POST " + std::string(path) + " HTTP/1.1\r\nHost: " + std::string(hostname) + "\r\nAuthorization: Bearer " +
		   std::string(token) + "\r\nContent-Type: application/json\r\nConnection: " + (pooled ? "keep-alive" : "close") +
		   "\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + std::string(body);
}
const std::string opening = "{\"session\":\"000102030405060708090a0b0c0d0e0f\",\"version\":2,\"wait_ms\":1000}";
std::string json_reply(std::string_view status, std::string_view body, bool close) {
	return "HTTP/1.1 " + std::string(status) + "\r\nContent-Type: application/json\r\n" +
		   (close ? "Connection: close\r\n" : "") + "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n" +
		   std::string(body);
}

// One connection at a time; each request is recorded and answered with the next scripted reply. A
// reply marked `close` closes the connection after it; `hold` answers nothing until release().
class Recorder {
  public:
	struct Reply {
		std::string bytes;
		bool close = true, hold = false;
	};
	explicit Recorder(std::shared_ptr<asio::ssl::context> tls) : tls_(std::move(tls)) {
		acceptor_.non_blocking(true);
		thread_ = std::jthread([this] { serve(); });
	}
	~Recorder() {
		release();
		stop_ = true;
	}
	asio::ip::tcp::endpoint endpoint() const { return acceptor_.local_endpoint(); }
	void script(std::vector<Reply> replies) {
		std::lock_guard lock(mutex_);
		replies_.assign(replies.begin(), replies.end());
		requests_.clear();
		connections_ = 0;
		held_ = false;
	}
	std::vector<std::string> requests() {
		std::lock_guard lock(mutex_);
		return requests_;
	}
	unsigned connections() {
		std::lock_guard lock(mutex_);
		return connections_;
	}
	void release() {
		std::lock_guard lock(mutex_);
		held_ = true;
		changed_.notify_all();
	}

  private:
	void serve() {
		while (!stop_) {
			asio::ip::tcp::socket accepted(io_);
			asio::error_code error;
			acceptor_.accept(accepted, error);
			if (error) {
				std::this_thread::sleep_for(1ms);
				continue;
			}
			{
				std::lock_guard lock(mutex_);
				++connections_;
			}
			handle(std::move(accepted));
		}
	}
	void handle(asio::ip::tcp::socket accepted) {
		asio::ssl::stream<asio::ip::tcp::socket> socket(std::move(accepted), *tls_);
		asio::error_code error;
		socket.handshake(asio::ssl::stream_base::server, error);
		asio::streambuf input;
		while (!error) {
			asio::read_until(socket, input, "\r\n\r\n", error);
			if (error)
				break;
			auto text = [&] { return std::string(asio::buffers_begin(input.data()), asio::buffers_end(input.data())); };
			const auto head = text().substr(0, text().find("\r\n\r\n") + 4);
			const auto at = head.find("Content-Length: ");
			const std::size_t length = at == std::string::npos ? 0 : std::stoul(head.substr(at + 16));
			if (input.size() < head.size() + length)
				asio::read(socket, input, asio::transfer_exactly(head.size() + length - input.size()), error);
			const auto request = text().substr(0, head.size() + length);
			input.consume(request.size());
			Reply reply{"", true, false};
			{
				std::unique_lock lock(mutex_);
				requests_.push_back(request);
				if (!replies_.empty()) {
					reply = replies_.front();
					replies_.pop_front();
				}
				if (reply.hold)
					changed_.wait(lock, [&] { return held_; });
			}
			if (!reply.bytes.empty())
				asio::write(socket, asio::buffer(reply.bytes), error);
			if (reply.close)
				break;
		}
		socket.lowest_layer().shutdown(asio::ip::tcp::socket::shutdown_both, error);
	}

	std::shared_ptr<asio::ssl::context> tls_;
	asio::io_context io_;
	asio::ip::tcp::acceptor acceptor_{io_, {asio::ip::address_v4::loopback(), 0}};
	std::mutex mutex_;
	std::condition_variable changed_;
	std::deque<Reply> replies_;
	std::vector<std::string> requests_;
	unsigned connections_ = 0;
	bool held_ = false;
	std::atomic<bool> stop_{false};
	std::jthread thread_;
};

template <class Error, class Work> bool fails(asio::io_context &io, task::asio_scheduler &scheduler, Work work) {
	try {
		io.restart();
		detent::transport::run_until_done(io, scheduler, std::move(work));
	} catch (const Error &) {
		return true;
	} catch (const std::exception &error) {
		std::printf("  threw another error: %s\n", error.what());
	}
	return false;
}
template <class Call> std::string message_of(Call call) {
	try {
		call();
	} catch (const std::exception &error) {
		return error.what();
	}
	return "<none>";
}
} // namespace

int main(int argc, char **argv) {
	if (argc < 2) {
		std::fprintf(stderr, "usage: test_client_wire CERTIFICATES\n");
		return 2;
	}
	const std::filesystem::path certificates(argv[1]);
	auto server_tls = std::make_shared<asio::ssl::context>(asio::ssl::context::tls);
	reactor::tls::configure(*server_tls,
							{(certificates / "one.pem").string(), (certificates / "one.key").string(),
							 (certificates / "ca.pem").string()},
							reactor::tls::Role::Server);
	auto client_tls = std::make_shared<asio::ssl::context>(asio::ssl::context::tls);
	reactor::tls::configure(*client_tls, {"", "", (certificates / "ca.pem").string()}, reactor::tls::Role::Client);
	Recorder server(server_tls);
	asio::io_context io;
	task::asio_scheduler scheduler(io.get_executor());
	t::ClientOptions options;
	options.scheduler = &scheduler;
	options.endpoint = server.endpoint();
	options.hostname = "localhost";
	options.token = "0123456789abcdef0123456789abcdef";
	options.tls_context = client_tls;
	options.compression = false;
	options.timeout = 5s;
	const t::Following following{{{"app", {}}}, {}};
	const auto body = t::namespace_session_body(t::SessionResponsePurpose::Open, following, false);
	const std::string path = "/v2/distribution/session/open";
	auto open = [&](const t::ClientOptions &with) {
		io.restart();
		return detent::transport::run_until_done(io, scheduler, t::open_namespace_session(with, following));
	};

	// wire
	server.script({{json_reply("200 OK", opening, true)}});
	check(open(options).maximum_wait == 1000ms, "wire: a one-shot open is answered");
	check(server.requests() == std::vector{old_session_wire(path, "localhost", options.token, false, body)},
		  "wire: the one-shot open's bytes are Detent's, Connection: close");
	{
		auto pooled = options;
		auto account = std::make_shared<d::StorageLedger>(1 << 20);
		pooled.connections = t::ConnectionPool::make(io.get_executor(), 1, d::StorageAllocator<std::byte>(account));
		server.script({{json_reply("200 OK", opening, false), false}, {json_reply("200 OK", opening, false), false}});
		open(pooled);
		open(pooled);
		const auto keep = old_session_wire(path, "localhost", options.token, true, body);
		check(server.requests() == std::vector{keep, keep}, "wire: the pooled opens' bytes are Detent's, keep-alive");
		check(server.connections() == 1 && pooled.connections->stats().reuses == 1,
			  "wire: the second pooled open reuses the connection");
		pooled.connections->close();
	}
	const reactor::tls::Options probe{"", "", (certificates / "ca.pem").string()};
	server.script({{"HTTP/1.1 200 OK\r\nContent-Length: 7\r\nConnection: close\r\n\r\nhealthy"}});
	check(detent::transport::https_health(probe, server.endpoint(), "localhost") == "healthy",
		  "wire: the health probe is answered");
	check(server.requests() == std::vector<std::string>{"GET /v1/health HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\n\r\n"},
		  "wire: the health request's bytes are Detent's");

	// errors
	server.script({{"HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: 100\r\n\r\n{\"session\""}});
	check(fails<t::SourceUnavailableError>(io, scheduler, t::open_namespace_session(options, following)),
		  "errors: a response cut short is SourceUnavailableError");
	server.script({{json_reply("200 OK", opening, true) + "X"}});
	check(fails<std::invalid_argument>(io, scheduler, t::open_namespace_session(options, following)),
		  "errors: a byte after the response is std::invalid_argument");
	server.script({{"HTTX/1.1 200 OK\r\nContent-Length: 0\r\n\r\n"}});
	check(fails<std::invalid_argument>(io, scheduler, t::open_namespace_session(options, following)),
		  "errors: malformed HTTP is std::invalid_argument");
	{
		auto wrong = options;
		wrong.hostname = "wrong.example";
		server.script({});
		check(fails<t::SourceTrustError>(io, scheduler, t::open_namespace_session(wrong, following)),
			  "errors: a name the certificate does not carry is SourceTrustError");
	}
	{
		auto quick = options;
		quick.timeout = 200ms;
		server.script({{"", true, true}});
		check(fails<t::SourceUnavailableError>(io, scheduler, t::open_namespace_session(quick, following)),
			  "errors: an expired deadline is SourceUnavailableError");
		server.release();
	}
	{
		auto pooled = options;
		auto account = std::make_shared<d::StorageLedger>(1 << 20);
		pooled.connections = t::ConnectionPool::make(io.get_executor(), 1, d::StorageAllocator<std::byte>(account));
		pooled.timeout = 2s;
		server.script({{json_reply("200 OK", opening, false), false, true}});
		std::exception_ptr first, second;
		int done = 0;
		io.restart();
		task::spawn(task::scheduler_ref::of(scheduler), t::open_namespace_session(pooled, following),
					[&](std::exception_ptr error, std::optional<t::NamespaceSession>) { first = error, ++done; });
		task::spawn(task::scheduler_ref::of(scheduler), t::open_namespace_session(pooled, following),
					[&](std::exception_ptr error, std::optional<t::NamespaceSession>) {
						second = error, ++done;
						server.release();
					});
		while (done < 2)
			io.run_one();
		bool pressure = false;
		try {
			if (second)
				std::rethrow_exception(second);
		} catch (const t::SourceUnavailableError &) {
			pressure = true;
		} catch (...) {
		}
		check(!first && pressure, "errors: a fully leased pool is SourceUnavailableError");
		pooled.connections->close();
	}
	auto probe_message = [&](Recorder::Reply reply, std::size_t bound = 65536, std::chrono::milliseconds timeout = 2s) {
		server.script({reply});
		auto message = message_of([&] { detent::transport::https_health(probe, server.endpoint(), "localhost", timeout, bound); });
		server.release();
		return message;
	};
	check(probe_message({"HTTX/1.1 200 OK\r\n\r\n"}) == "health response framing", "errors: the probe's framing");
	check(probe_message({"HTTP/1.1 200 OK\r\nContent-Length: 100\r\nConnection: close\r\n\r\n" + std::string(100, 'x')}, 64) ==
			  "health response bound",
		  "errors: the probe's bound");
	check(probe_message({"HTTP/1.1 503 Unavailable\r\nContent-Length: 2\r\nConnection: close\r\n\r\nno"}) ==
			  "health endpoint failed",
		  "errors: the probe's status");
	check(probe_message({"", true, true}, 65536, 100ms) == "health deadline", "errors: the probe's deadline");
	std::printf("%s\n", failures ? "FAILED" : "PASSED");
	return failures ? 1 : 0;
}

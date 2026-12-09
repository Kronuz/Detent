// Caller cost of Detent's three HTTP client paths (http-client-adoption A6, A13): CPU on the calling
// thread, its allocations and the connections it opens, per operation, against a server on another
// thread that replays canned answers (so its CPU is not the caller's).
//    bench_client_paths CERTIFICATES WORKLOAD COUNT
// open: a session open over a warm pooled TLS connection; next-raw, next-zstd: an open and a next
// answered with one namespace's 100K-record full copy, pooled; relay: the relay's blocking upstream
// fetching a 1 MiB file, a TLS connection per request; health-tls, health-plain: the CLI probe.
// Prints one JSON line; ledger_peak is the admitted peak of the session ledger. It builds against Detent main's client too, for the A/B baseline.
#include "namespace_server_fixture.hh"
#include "detent_delivery/namespace_session.hh"
#include "detent_transport/await_io.hh"
#include "detent_transport/https_client.hh"
#if DETENT_BENCH_RELAY
#include "detent_relay/http_upstream.hh"
#include "detent_relay/layout.hh"
#endif
#include <sys/resource.h>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <new>
#include <time.h>
#if __APPLE__
#include <execinfo.h>
#include <mach-o/dyld.h>
#endif

namespace t = detent::delivery;
using namespace namespace_server;

namespace {
thread_local bool counting = false, tracing = false;
std::uint64_t allocations = 0, allocated = 0;
// Prints an allocation's size and its callers' unslid addresses (for atos) to stderr.
void trace(std::size_t size) {
#if __APPLE__
	tracing = false;
	void *frames[10];
	const int depth = backtrace(frames, 10);
	std::fprintf(stderr, "alloc %zu", size);
	for (int i = 1; i < depth; ++i)
		std::fprintf(stderr, " 0x%lx", reinterpret_cast<std::uintptr_t>(frames[i]) - _dyld_get_image_vmaddr_slide(0));
	std::fprintf(stderr, "\n");
	tracing = true;
#endif
}
} // namespace
void *operator new(std::size_t size) {
	if (counting)
		++allocations, allocated += size;
	if (tracing)
		trace(size);
	if (void *p = std::malloc(size ? size : 1))
		return p;
	throw std::bad_alloc();
}
void operator delete(void *p) noexcept { std::free(p); }
void operator delete(void *p, std::size_t) noexcept { std::free(p); }

namespace {
std::int64_t thread_cpu() {
	timespec now{};
	clock_gettime(CLOCK_THREAD_CPUTIME_ID, &now);
	return now.tv_sec * 1000000000LL + now.tv_nsec;
}
// Answers every request on a connection with answer(head), plain or over TLS, keeping the
// connection while the answer does not say Connection: close.
class Replay {
  public:
	Replay(std::shared_ptr<asio::ssl::context> tls, std::function<std::string(std::string_view)> answer)
		: tls_(std::move(tls)), answer_(std::move(answer)) {
		acceptor_.non_blocking(true);
		thread_ = std::jthread([this] { serve(); });
	}
	~Replay() { stop_ = true; }
	asio::ip::tcp::endpoint endpoint() const { return acceptor_.local_endpoint(); }
	std::atomic<unsigned> connections{0};

  private:
	template <class Socket> void exchange(Socket &socket) {
		asio::streambuf input;
		asio::error_code error;
		while (!error) {
			asio::read_until(socket, input, "\r\n\r\n", error);
			if (error)
				return;
			const std::string text(asio::buffers_begin(input.data()), asio::buffers_end(input.data()));
			const auto head = text.substr(0, text.find("\r\n\r\n") + 4);
			const auto at = head.find("Content-Length: ");
			const std::size_t length = at == std::string::npos ? 0 : std::stoul(head.substr(at + 16));
			if (input.size() < head.size() + length)
				asio::read(socket, input, asio::transfer_exactly(head.size() + length - input.size()), error);
			input.consume(head.size() + length);
			const auto out = answer_(head);
			asio::write(socket, asio::buffer(out), error);
			if (out.find("Connection: close\r\n") != std::string::npos)
				return;
		}
	}
	void serve() {
		while (!stop_) {
			asio::ip::tcp::socket accepted(io_);
			asio::error_code error;
			acceptor_.accept(accepted, error);
			if (error) {
				std::this_thread::sleep_for(std::chrono::microseconds(200));
				continue;
			}
			++connections;
			accepted.set_option(asio::ip::tcp::no_delay(true), error);
			if (tls_) {
				asio::ssl::stream<asio::ip::tcp::socket> socket(std::move(accepted), *tls_);
				socket.handshake(asio::ssl::stream_base::server, error);
				if (!error)
					exchange(socket);
				socket.lowest_layer().shutdown(asio::ip::tcp::socket::shutdown_both, error);
			} else {
				exchange(accepted);
				accepted.shutdown(asio::ip::tcp::socket::shutdown_both, error);
			}
		}
	}
	std::shared_ptr<asio::ssl::context> tls_;
	std::function<std::string(std::string_view)> answer_;
	asio::io_context io_;
	asio::ip::tcp::acceptor acceptor_{io_, {asio::ip::address_v4::loopback(), 0}};
	std::atomic<bool> stop_{false};
	std::jthread thread_;
};
std::string kept(std::string reply) {
	if (const auto at = reply.find("Connection: close\r\n"); at != std::string::npos)
		reply.erase(at, 19);
	return reply;
}
// Takes every frame and record and keeps nothing.
struct Discard final : t::FramePreparer {
	std::uint64_t records = 0;
	struct Frame final : Prepared {
		Discard &owner;
		explicit Frame(Discard &d) : owner(d) {}
		void piece(d::PieceKind, std::uint64_t, std::uint64_t) override {}
		void record(std::string_view, std::uint64_t, const KnobDef *) override { ++owner.records; }
		std::size_t bytes() const noexcept override { return 64; }
		void publish() override {}
	};
	std::unique_ptr<Prepared> prepare(std::string_view, d::FrameKind, std::uint64_t, const d::NamespaceCursor &) override {
		return std::make_unique<Frame>(*this);
	}
};
} // namespace

int main(int argc, char **argv) {
	if (argc != 4) {
		std::fprintf(stderr, "usage: bench_client_paths CERTIFICATES WORKLOAD COUNT\n");
		return 2;
	}
	const std::filesystem::path certificates(argv[1]);
	const std::string workload = argv[2];
	const int count = std::atoi(argv[3]);
	auto server_tls = std::make_shared<asio::ssl::context>(asio::ssl::context::tls);
	reactor::tls::configure(*server_tls,
							{(certificates / "one.pem").string(), (certificates / "one.key").string(),
							 (certificates / "ca.pem").string()},
							reactor::tls::Role::Server);
	auto client_tls = std::make_shared<asio::ssl::context>(asio::ssl::context::tls);
	reactor::tls::configure(*client_tls, {"", "", (certificates / "ca.pem").string()}, reactor::tls::Role::Client);
	const reactor::tls::Options probe{"", "", (certificates / "ca.pem").string()};

	asio::io_context io;
	task::asio_scheduler scheduler(io.get_executor());
	auto ledger = std::make_shared<d::StorageLedger>(std::size_t(1) << 32);
	t::ClientOptions options;
	options.scheduler = &scheduler;
	options.hostname = "localhost";
	options.token = "0123456789abcdef0123456789abcdef";
	options.tls_context = client_tls;
	options.timeout = std::chrono::seconds(30);
	options.limits.storage_account = ledger;
#if __has_include(<http_client_tls.h>)
	options.connections = t::ConnectionPool::make(io.get_executor(), 1, d::StorageAllocator<std::byte>(ledger));
#else
	options.connections = t::make_connection_cache(io.get_executor(), 1, ledger);
#endif
	t::Following following;
	following.namespaces.push_back({"bench", {}});
	std::string open_reply, next_reply;
	std::size_t response_bytes = 0;
	{
		// The 100K-record full copy as the session server encodes it, taken once.
		Server source(server_tls, {"bench"});
		source.compressed = workload == "next-zstd";
		options.compression = source.compressed;
		Transaction all;
		for (int i = 0; i < 100000; ++i) {
			char key[48];
			std::snprintf(key, sizeof key, "bench:feature_%08d", i);
			all.push_back({key, def(i, i % 3)});
		}
		source.served = {{"bench", id('b'), 1, {all}}};
		open_reply = kept(source.answer(h::RequestKind::Open,
										t::namespace_session_body(t::SessionResponsePurpose::Open, following, source.compressed)));
		if (workload.starts_with("next"))
			next_reply = kept(source.answer(h::RequestKind::Next,
											t::namespace_session_body(t::SessionResponsePurpose::Next, following,
																	  source.compressed, session_id(), std::chrono::milliseconds(0))));
		response_bytes = next_reply.size();
	}
	const std::string file(1 << 20, 'f');
	const std::string healthy = "HTTP/1.1 200 OK\r\nContent-Length: 7\r\nConnection: close\r\n\r\nhealthy";
	Replay server(workload == "health-plain" ? nullptr : server_tls, [&](std::string_view head) {
		if (head.starts_with("POST /v2/distribution/session/open "))
			return open_reply;
		if (head.starts_with("POST /v2/distribution/session/next "))
			return next_reply;
		if (head.starts_with("POST /v2/history/file "))
			return "HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nConnection: close\r\nContent-Length: " +
				   std::to_string(file.size()) + "\r\n\r\n" + file;
		return healthy;
	});
	options.endpoint = server.endpoint();
	std::function<void()> op;
	Discard store;
	if (workload == "open") {
		op = [&] {
			io.restart();
			detent::transport::run_until_done(io, scheduler, t::open_namespace_session(options, following));
		};
	} else if (workload.starts_with("next")) {
		op = [&] {
			io.restart();
			auto session = detent::transport::run_until_done(io, scheduler, t::open_namespace_session(options, following));
			io.restart();
			if (detent::transport::run_until_done(io, scheduler,
												  t::next_namespace_session(options, session, following,
																			std::chrono::milliseconds(0), store)) !=
				t::FramesOutcome::Frames)
				throw std::runtime_error("next answered no frames");
		};
	} else if (workload == "health-tls") {
		op = [&] { detent::transport::https_health(probe, server.endpoint(), "localhost"); };
	} else if (workload == "health-plain") {
		op = [&] { detent::transport::http_health(server.endpoint(), "localhost"); };
#if DETENT_BENCH_RELAY
	} else if (workload == "relay") {
		detent::relay::HttpUpstreamOptions upstream;
		upstream.endpoints.push_back(server.endpoint());
		upstream.hostname = "localhost";
		upstream.token = "token";
		upstream.tls = client_tls;
		upstream.timeout = std::chrono::seconds(30);
		upstream.range_bytes = file.size();
		static detent::relay::HttpUpstream relay(std::move(upstream));
		const detent::relay::MirrorFile mirrored{detent::relay::MirrorFile::Kind::Base, "ns/base-1", 0, 10, file.size(),
												  detent::relay::digest_of(file)};
		op = [&, mirrored] {
			if (relay.fetch("ns", mirrored).size() != file.size())
				throw std::runtime_error("relay fetched another size");
		};
		response_bytes = file.size();
#endif
	} else {
		std::fprintf(stderr, "unknown workload %s\n", workload.c_str());
		return 2;
	}
	op(); // warm: the pool's connection, OpenSSL's tables, the frame pool
	const unsigned warm_connections = server.connections;
	allocations = allocated = 0;
	counting = true;
	const auto began = thread_cpu();
	for (int i = 0; i < count; ++i)
		op();
	const auto cpu = thread_cpu() - began;
	counting = false;
	rusage usage{};
	getrusage(RUSAGE_SELF, &usage);
	std::printf("{\"workload\":\"%s\",\"count\":%d,\"caller_cpu_ns_per_op\":%.0f,\"allocations_per_op\":%.1f,"
				"\"allocated_bytes_per_op\":%.0f,\"connections_per_op\":%.3f,\"response_bytes\":%zu,\"records\":%llu,"
				"\"max_rss\":%ld,\"ledger_peak\":%zu}\n",
				workload.c_str(), count, double(cpu) / count, double(allocations) / count, double(allocated) / count,
				double(server.connections - warm_connections) / count, response_bytes,
				static_cast<unsigned long long>(store.records), static_cast<long>(usage.ru_maxrss), ledger->peak());
	std::fflush(stdout);
	if (std::getenv("BENCH_TRACE_ALLOCATIONS")) { // one more operation, its allocations on stderr
		tracing = true;
		op();
		tracing = false;
	}
	// Closes the pooled connection first, so the server's blocking read ends and ~Replay's join returns.
	options.connections = {};
	return 0;
}

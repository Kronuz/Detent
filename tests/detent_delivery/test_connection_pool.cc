// The delivery client's use of http::client::Pool: its key partitions connections by endpoint, TLS
// context, hostname and token; the pool's entries are charged to the client's ledger and refunded;
// an acquire from another executor is refused, and a fully leased pool answers pressure. The pool's
// lifecycle over real connections is http's test (test/client_tls_test.cc). A failed check prints
// "FAIL <what>".
#include "../../src/detent_delivery/session_control_internal.hh"
#include <asio/io_context.hpp>
#include <cstdio>

namespace t = detent::delivery;
namespace d = detent::distribution;
namespace {
int failures = 0;
void check(bool ok, const char *what) {
	std::printf("%s %s\n", ok ? "ok" : "FAIL", what);
	failures += !ok;
}
t::ClientOptions options() {
	t::ClientOptions o;
	o.endpoint = {asio::ip::address_v4::loopback(), 4631};
	o.hostname = "localhost";
	o.token = "0123456789abcdef0123456789abcdef";
	o.tls_context = std::make_shared<asio::ssl::context>(asio::ssl::context::tls_client);
	return o;
}
bool same(const t::ClientOptions &a, const t::ClientOptions &b) {
	return t::detail::connection_key(a).same(t::detail::connection_key(b));
}
} // namespace
int main() {
	const auto base = options();
	auto later = base;
	later.timeout = std::chrono::milliseconds(1234);
	check(same(base, later), "key: options that do not authenticate share a connection");
	auto other = base;
	other.token += "different";
	check(!same(base, other), "key: another token is another connection");
	other = base;
	other.hostname = "elsewhere.localhost";
	check(!same(base, other), "key: another hostname is another connection");
	other = base;
	other.endpoint.port(4632);
	check(!same(base, other), "key: another endpoint is another connection");
	other = base;
	other.tls_context = std::shared_ptr<asio::ssl::context>(base.tls_context.get(), [](auto *) {});
	check(!same(base, other), "key: another owner of the same TLS context is another connection");
	auto shifted = base;
	shifted.hostname = "localhos";
	shifted.token = "t" + base.token;
	check(!same(base, shifted), "key: the hostname and token are length-prefixed in the binding");

	auto account = std::make_shared<d::StorageLedger>(1024 * 1024);
	{
		asio::io_context io, elsewhere;
		auto pool = t::ConnectionPool::make(io.get_executor(), 1, d::StorageAllocator<std::byte>(account));
		check(account->used() > 0, "ledger: the pool's entries are charged to the client's ledger");
		bool wrong = false;
		try {
			(void)pool->acquire(t::detail::connection_key(base), elsewhere.get_executor());
		} catch (const std::invalid_argument &) {
			wrong = true;
		}
		const auto none = pool->stats();
		check(wrong && none.leased == 0 && none.live == 0 && none.pressure == 0,
			  "executor: an acquire from another executor throws and counts nothing");
		{
			auto lease = pool->acquire(t::detail::connection_key(base), io.get_executor());
			bool pressure = false;
			try {
				(void)pool->acquire(t::detail::connection_key(base), io.get_executor());
			} catch (const http::client::Error &error) {
				pressure = error.failure() == http::client::Failure::pressure;
			}
			check(pressure && pool->stats().leased == 1 && pool->stats().pressure == 1,
				  "pressure: a fully leased pool answers pressure");
		}
		check(pool->stats().live == 0 && pool->stats().retirements == 1, "release: a lease that never connected retires");
		pool->close();
	}
	check(account->used() == 0, "ledger: everything is refunded once the pool is gone");
	bool unaccounted = false;
	try {
		asio::io_context io;
		(void)t::ConnectionPool::make(io.get_executor(), 1, d::StorageAllocator<std::byte>(nullptr));
	} catch (const std::invalid_argument &) {
		unaccounted = true;
	}
	check(unaccounted, "ledger: a pool without a ledger is refused");
	std::printf("%s\n", failures ? "FAILED" : "PASSED");
	return failures ? 1 : 0;
}

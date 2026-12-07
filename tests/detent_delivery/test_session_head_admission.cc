// The session decoder charges a response head to its ledger as the head arrives: a 60,000-byte
// header trickled one byte per read against a ledger with 4 KiB of room is refused by the ledger
// within that room, never buffered whole first (docs/design/client.md in http, Limit 2). A failed
// check prints "FAIL <what>".
#include "detent_delivery/namespace_session.hh"
#include <cstdio>
#include <string>

namespace t = detent::delivery;
namespace d = detent::distribution;
namespace {
int failures = 0;
void check(bool ok, const char *what) {
	std::printf("%s %s\n", ok ? "ok" : "FAIL", what);
	failures += !ok;
}
d::Limits limits(std::shared_ptr<d::StorageLedger> account) {
	d::Limits l;
	l.storage_account = std::move(account);
	return l;
}
} // namespace
int main() {
	std::size_t base = 0;
	{
		auto probe = std::make_shared<d::StorageLedger>(std::size_t(1) << 30);
		t::FramesResponseDecoder decoder(t::SessionResponsePurpose::Open, {}, false, nullptr, limits(probe));
		base = probe->used();
	}
	constexpr std::size_t room = 4096;
	auto account = std::make_shared<d::StorageLedger>(base + room);
	t::FramesResponseDecoder decoder(t::SessionResponsePurpose::Open, {}, false, nullptr, limits(account));
	const std::string head = "HTTP/1.1 200 OK\r\nX-Big: " + std::string(60000, 'b') + "\r\n\r\n";
	std::size_t fed = 0;
	bool pressure = false, other = false;
	try {
		for (; fed < head.size(); ++fed)
			decoder.feed({head.data() + fed, 1});
	} catch (const d::StoragePressure &) {
		pressure = true;
	} catch (const std::exception &) {
		other = true;
	}
	check(pressure && !other, "admission: the ledger refuses the trickled head");
	check(fed <= room + 32, "admission: refused within the ledger's room, not after the head is whole");
	check(account->peak() <= base + room, "admission: the ledger's peak stays within its bound");
	std::printf("%s\n", failures ? "FAILED" : "PASSED");
	return failures ? 1 : 0;
}

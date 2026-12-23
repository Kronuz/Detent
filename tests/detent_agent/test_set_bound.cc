// detent set's own bound is the authority's default request_bytes (producer.hh, kRequestBytes).
#include "../../src/detent_agent/producer.hh"
#include "state.hh"

#include <cstdio>

int main() {
	const auto want = detent::authority::Limits{}.request_bytes;
	if (detent_agent::producer::kRequestBytes != want) {
		std::printf("FAIL detent set's bound %zu is not the authority's default request_bytes %zu\n",
			detent_agent::producer::kRequestBytes, want);
		return 1;
	}
	std::printf("PASS detent set's bound is the authority's default request_bytes (%zu)\n", want);
	return 0;
}

// The peer profile release 1's voters compare at the hello (review F1): the fingerprint's input bytes
// for a fixed three-voter group at the default limits, against tests/release/fixtures/release-1/
// peer-profile.hex. A voter whose bytes differ refuses its peers with a refusal that names neither
// side, so a default limit, a semantic_profile field or a consensus limit that moves fails here.
// Peers' hello, DTHL0001 and its 120 bytes, is frozen too: another version or size is refused by name.
//   test_peer_profile GOLDEN [--record]
#include "peers.hh"
#include <consensus/transport/profile.h>
#include <journal/codec.h>
#include <openssl/evp.h>
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {
std::string hex(std::string_view bytes) {
	static constexpr char digits[] = "0123456789abcdef";
	std::string out;
	for (unsigned char byte : bytes) {
		out.push_back(digits[byte >> 4]);
		out.push_back(digits[byte & 15]);
	}
	return out;
}
// The bytes profile_fingerprint hashes, in its order: the magic, the application profile, the group's
// identities, the sorted voters and the consensus limits.
std::string profile_input(const std::string &application, const kronuz::consensus::FixedConfiguration &configuration,
						  const kronuz::consensus::Limits &consensus) {
	using kronuz::journal::put64;
	auto voters = configuration.voters;
	std::sort(voters.begin(), voters.end());
	std::string bytes("DTPROF01", 8);
	bytes += application;
	for (auto id : {configuration.cluster, configuration.configuration})
		bytes.append(id.data(), id.size());
	put64(bytes, voters.size());
	for (auto voter : voters)
		put64(bytes, voter);
	for (auto limit : {consensus.voters, consensus.command_bytes, consensus.log_bytes, consensus.log_entries,
					   consensus.control_entries, consensus.rpc_bytes, consensus.rpc_entries, consensus.reads,
					   consensus.uncommitted_entries})
		put64(bytes, limit);
	return bytes;
}
// Peers' decoder refuses a DTHL0002 hello and a 121-byte DTHL0001 one, each by the text it names.
bool hello_refusals() {
	using namespace kronuz::consensus::transport;
	Hello hello;
	hello.node = 3;
	for (auto *id : {&hello.cluster, &hello.group, &hello.epoch, &hello.connection})
		id->fill('h');
	const auto bytes = encode_hello(hello);
	bool ok = true;
	if (bytes.size() != 120 || bytes.compare(0, 8, "DTHL0001") != 0) {
		std::cout << "FAIL peer hello: " << bytes.size() << " bytes, magic " << bytes.substr(0, 8)
				  << ", froze DTHL0001 and 120\n";
		ok = false;
	}
	auto refused = [&](const std::string &what, const std::string &sent, const std::string &want) {
		std::string found = "accepted";
		try {
			decode_hello(sent);
		} catch (const std::exception &error) {
			found = error.what();
		}
		if (found != want) {
			std::cout << "FAIL peer hello " << what << ": " << found << ", wanted " << want << "\n";
			ok = false;
		} else {
			std::cout << "peer hello " << what << " refused: " << found << "\n";
		}
	};
	refused("DTHL0002", "DTHL0002" + bytes.substr(8), "unsupported DTHL0002: this build reads DTHL0001 through DTHL0001");
	refused("of 121 bytes", bytes + '\0', "peer hello: 121 bytes, DTHL0001 is 120");
	return ok;
}
} // namespace

int main(int argc, char **argv) {
	if (argc < 2) {
		std::cerr << "usage: test_peer_profile GOLDEN [--record]\n";
		return 2;
	}
	detent::authority::NodeOptions options;
	options.configuration.cluster.fill('c');
	options.configuration.configuration.fill('g');
	options.configuration.local = 1;
	options.configuration.voters = {1, 2, 3};
	const auto application = detent::authority::semantic_profile(options.application);
	const auto input = profile_input(application, options.configuration, options.consensus);
	const auto fingerprint =
		kronuz::consensus::transport::profile_fingerprint(application, options.configuration, options.consensus);
	unsigned char digest[EVP_MAX_MD_SIZE];
	unsigned length = 0;
	if (EVP_Digest(input.data(), input.size(), digest, &length, EVP_sha256(), nullptr) != 1 ||
		std::string_view(reinterpret_cast<const char *>(digest), length) !=
			std::string_view(reinterpret_cast<const char *>(fingerprint.data()), fingerprint.size())) {
		std::cout << "FAIL the replicated profile input does not hash to profile_fingerprint\n";
		return 1;
	}
	const auto line = hex(input) + "\n";
	if (!hello_refusals())
		return 1;
	if (argc > 2 && std::string(argv[2]) == "--record") {
		std::ofstream(argv[1], std::ios::binary | std::ios::trunc) << line;
		std::cout << "recorded " << argv[1] << ": " << input.size() << " bytes\n";
		return 0;
	}
	std::ifstream file(argv[1], std::ios::binary);
	std::stringstream golden;
	golden << file.rdbuf();
	if (!file || golden.str() != line) {
		std::cout << "FAIL peer profile input differs from " << argv[1] << "\n  golden " << golden.str()
				  << "  found  " << line;
		return 1;
	}
	std::cout << "peer profile input holds: " << input.size() << " bytes, fingerprint " << hex(std::string_view(
		reinterpret_cast<const char *>(fingerprint.data()), fingerprint.size())) << "\n";
	return 0;
}

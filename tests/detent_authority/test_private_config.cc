// D175 for the authority: detent-authority.json, its secrets file and both TLS keys, through load_service_options.
#include "service.hh"
#include "test_private_config.hh"

#include <fstream>
#include <iostream>
#include <unistd.h>

using namespace detent::authority;

int main(int argc, char **argv) {
	try {
		private_config::require(argc == 2, "usage: test_authority_private_config TLS_FIXTURE");
		const auto tls = std::filesystem::absolute(argv[1]);
		const auto directory =
			std::filesystem::current_path() / ".scratch" / ("authority-private-config-" + std::to_string(::getpid()));
		std::filesystem::remove_all(directory);
		std::filesystem::create_directories(directory);
		std::filesystem::permissions(directory, std::filesystem::perms::owner_all);
		// Each key is a copy, so changing its mode leaves the shared fixture alone.
		const auto peer_key = directory / "peer.key", publisher_key = directory / "publisher.key";
		for (const auto &key : {peer_key, publisher_key}) {
			std::filesystem::copy_file(tls / "one.key", key);
			std::filesystem::permissions(key, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
										 std::filesystem::perm_options::replace);
		}
		auto tls_object = [&](const std::filesystem::path &key) {
			return R"({"certificate":")" + (tls / "one.pem").string() + R"(","key":")" + key.string() +
				   R"(","ca":")" + (tls / "ca.pem").string() + R"("})";
		};
		const auto fingerprint = std::string(64, 'a');
		const auto config = directory / "detent-authority.json", secrets = directory / "authority-secrets.json";
		{
			std::ofstream file(config);
			file << R"({"cluster":"63000000000000000000000000000000","group":"67000000000000000000000000000000",)"
				 << R"("epoch":"65000000000000000000000000000000","directory":"state","secrets":"authority-secrets.json",)"
				 << R"("node":1,"voters":[)";
			for (int id = 1; id <= 3; ++id)
				file << (id > 1 ? "," : "") << R"({"id":)" << id << R"(,"host":"127.0.0.1","port":)" << 7000 + id
					 << R"(,"certificate_sha256":")" << fingerprint << R"("})";
			file << R"(],"peer_tls":)" << tls_object(peer_key) << R"(,"publisher_tls":)" << tls_object(publisher_key)
				 << "}";
		}
		{
			std::ofstream file(secrets);
			file << R"({"credentials":[{"token":"0123456789abcdef0123456789abcdef","producer":"agent",)"
				 << R"("namespaces":["ns"]}]})";
		}
		std::filesystem::permissions(secrets, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
									 std::filesystem::perm_options::replace);
		auto load = [&]() -> std::string {
			try {
				const auto options = load_service_options(config);
				private_config::require(options.credentials.size() == 1 &&
											options.credentials.front().token == "0123456789abcdef0123456789abcdef",
										"the credentials loaded");
				private_config::require(options.peers && options.peers->tls.private_key == peer_key.string() &&
											options.publisher_tls &&
											options.publisher_tls->private_key == publisher_key.string(),
										"the TLS keys loaded");
				return {};
			} catch (const std::invalid_argument &error) {
				return error.what();
			}
		};
		using private_config::Kind;
		private_config::check(Kind::Main, config, load, "authority configuration: ");
		private_config::check(Kind::Secret, secrets, load, "authority secrets: ");
		private_config::check(Kind::Secret, peer_key, load, "authority TLS key: ");
		private_config::check(Kind::Secret, publisher_key, load, "authority TLS key: ");
		std::filesystem::remove_all(directory);
		std::cout << "authority private files: main, secrets, peer and publisher keys hold the rule\n";
		return 0;
	} catch (const std::exception &error) {
		std::cerr << "test_authority_private_config: " << error.what() << '\n';
		return 1;
	}
}

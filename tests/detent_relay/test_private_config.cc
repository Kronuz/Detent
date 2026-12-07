// D175 for the relay: detent-relay.json, its secrets file and its TLS key, through load_host_options.
#include "../detent_authority/test_private_config.hh"
#include "detent_relay/configuration.hh"

#include <fstream>
#include <iostream>
#include <unistd.h>

int main(int argc, char **argv) {
	try {
		private_config::require(argc == 2, "usage: test_relay_private_config TLS_FIXTURE");
		const auto tls = std::filesystem::absolute(argv[1]);
		const auto directory =
			std::filesystem::current_path() / ".scratch" / ("relay-private-config-" + std::to_string(::getpid()));
		std::filesystem::remove_all(directory);
		std::filesystem::create_directories(directory);
		std::filesystem::permissions(directory, std::filesystem::perms::owner_all);
		const auto owner_only = std::filesystem::perms::owner_read | std::filesystem::perms::owner_write;
		// The key is a copy, so changing its mode leaves the shared fixture alone.
		const auto key = directory / "relay.key";
		std::filesystem::copy_file(tls / "one.key", key);
		std::filesystem::permissions(key, owner_only, std::filesystem::perm_options::replace);
		const auto config = directory / "detent-relay.json", secrets = directory / "secrets.json";
		{
			std::ofstream file(config);
			file << R"({"mirror":{"directory":"mirror","cluster":"63636363636363636363636363636363",)"
				 << R"("namespaces":["app"],"upstreams":[{"address":"127.0.0.1","port":8317}]},)"
				 << R"("secrets":"secrets.json","certificate":")" << (tls / "one.pem").string()
				 << R"(","private_key":")" << key.string() << R"(","ca":")" << (tls / "ca.pem").string() << R"("})";
		}
		{
			std::ofstream file(secrets);
			file << R"({"upstream_token":"upstream-token-0123456789abcdef0123456789",)"
				 << R"("credentials":[{"token":"downstream-token-0123456789abcdef0123456789","principal":"reader",)"
				 << R"("namespaces":["app.*"]}]})";
		}
		std::filesystem::permissions(secrets, owner_only, std::filesystem::perm_options::replace);
		auto load = [&]() -> std::string {
			try {
				const auto options = detent::relay::load_host_options(config);
				private_config::require(options.credentials.size() == 1 && options.tls_context &&
											options.mirror.service.namespaces == std::vector<std::string>{"app"},
										"the relay options loaded");
				return {};
			} catch (const std::invalid_argument &error) {
				return error.what();
			}
		};
		using private_config::Kind;
		private_config::check(Kind::Main, config, load, "relay configuration ownership, permissions or size");
		private_config::check(Kind::Secret, secrets, load, "relay secrets ownership, permissions or size");
		private_config::check(Kind::Secret, key, load, "relay TLS key ownership, permissions or size");
		std::filesystem::remove_all(directory);
		std::cout << "relay private files: main, secrets and key hold the rule\n";
		return 0;
	} catch (const std::exception &error) {
		std::cerr << "test_relay_private_config: " << error.what() << '\n';
		return 1;
	}
}

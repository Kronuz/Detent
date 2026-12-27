// D175 for the agent: detent-agent.json through load_config, for a field that was never trusted, and managed.json
// (its secrets file) through load_managed_options.
#include "../../src/detent_agent/config.hh"
#include "../../src/detent_agent/managed_config.hh"
#include "../../src/detent_cli/testing.hh"
#include "../detent_authority/test_private_config.hh"

#include <fstream>
#include <iostream>
#include <unistd.h>

int main(int argc, char **argv) {
	try {
		private_config::require(argc == 2, "usage: test_agent_private_config TLS_FIXTURE");
		const auto tls = std::filesystem::absolute(argv[1]);
		const auto directory =
			std::filesystem::current_path() / ".scratch" / ("agent-private-config-" + std::to_string(::getpid()));
		std::filesystem::remove_all(directory);
		std::filesystem::create_directories(directory);
		std::filesystem::permissions(directory, std::filesystem::perms::owner_all);
		const auto config = directory / "detent-agent.json", managed = directory / "managed.json";
		std::ofstream(config) << R"({"verbosity":1})";
		std::ofstream(managed) << R"({"cluster":"63636363636363636363636363636363","namespaces":["app"],)"
							   << R"("token":"0123456789abcdef0123456789abcdef","ca":")" << (tls / "ca.pem").string()
							   << R"("})";
		std::filesystem::permissions(managed,
									 std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
									 std::filesystem::perm_options::replace);
		auto load_main = [&]() -> std::string {
			try {
				const auto settings = detent_agent::load_config(detent_cli::Host{"/", 0, {}}, detent_cli::testing::args<detent_cli::ConfigInputs>({"--config", config.string()}));
				private_config::require(settings.at("--verbosity") == "1", "the agent settings loaded");
				return {};
			} catch (const std::runtime_error &error) {
				return error.what();
			}
		};
		auto load_managed = [&]() -> std::string {
			try {
				const auto options = detent_agent::load_managed_options(
					managed, directory / "state", detent::local::StoreOpenMode::ExistingManaged, false);
				private_config::require(options.coordinator.namespaces == std::vector<std::string>{"app"},
										"the managed options loaded");
				return {};
			} catch (const std::invalid_argument &error) {
				return error.what();
			}
		};
		using private_config::Kind;
		private_config::check(Kind::Main, config, load_main, "config " + config.string() + ": ");
		private_config::check(Kind::Secret, managed, load_managed, "managed secrets " + managed.string() + ": ");
		std::filesystem::remove_all(directory);
		std::cout << "agent private files: detent-agent.json and managed.json hold the rule\n";
		return 0;
	} catch (const std::exception &error) {
		std::cerr << "test_agent_private_config: " << error.what() << '\n';
		return 1;
	}
}

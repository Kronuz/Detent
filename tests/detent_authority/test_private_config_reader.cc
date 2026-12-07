// D175 and D179 at the one reader itself: a main file and a secret, each through read_private_configuration with
// its kind's mode bits. It needs only the header, so it also runs alone on a host without the daemons' build.
#include "detent/config_trust_internal.hh"
#include "test_private_config.hh"

#include <fstream>
#include <iostream>
#include <unistd.h>

int main() {
	try {
		const auto directory =
			std::filesystem::current_path() / ".scratch" / ("private-config-reader-" + std::to_string(::getpid()));
		std::filesystem::remove_all(directory);
		std::filesystem::create_directories(directory);
		std::filesystem::permissions(directory, std::filesystem::perms::owner_all);
		using private_config::Kind;
		for (const auto &[kind, name, bits] : {std::tuple{Kind::Main, "main.json", detent::internal::main_file},
											   std::tuple{Kind::Secret, "secrets.json", detent::internal::secret_file}}) {
			const auto file = directory / name;
			std::ofstream(file) << R"({"verbosity":1})";
			auto load = [&]() -> std::string {
				try {
					private_config::require(detent::internal::read_private_configuration(file, bits) ==
												R"({"verbosity":1})",
											"the bytes read");
					return {};
				} catch (const std::invalid_argument &error) {
					return error.what();
				}
			};
			private_config::check(kind, file, load, "private configuration");
		}
		std::filesystem::remove_all(directory);
		std::cout << "private configuration reader: a main file and a secret hold the rule\n";
		return 0;
	} catch (const std::exception &error) {
		std::cerr << "test_private_config_reader: " << error.what() << '\n';
		return 1;
	}
}

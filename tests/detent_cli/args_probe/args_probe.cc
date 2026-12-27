// A1's probes (docs/mechanisms/operator-input-freeze.md, "Args"): SHAPE 0 is the control, which
// parses its table and refuses an unknown word; each other SHAPE is a reader outside the table and
// must not compile. args_probes.sh compiles each and checks the first error is inside its block.
#include "detent_cli/args.hh"
#include "detent_cli/host.hh"

#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

struct Probe {
	using E = detent_cli::Entry<Probe>;
	using Refusal = std::runtime_error;
	static constexpr std::string_view kValueRule = "--", kUnknown = "unknown argument: ";
	static constexpr E system{"--system", detent_cli::Kind::mode}, config{"--config", detent_cli::Kind::value};
	static constexpr const E* all[]{&system, &config};
};
// A command with positionals: NAME, then flags in any order.
struct Command {
	using E = detent_cli::Entry<Command>;
	using Refusal = std::runtime_error;
	static constexpr std::string_view kValueRule = "--", kUnknown = "unknown argument: ";
	static constexpr E system{"--system", detent_cli::Kind::mode};
	static constexpr const E* all[]{&system};
	static constexpr E name{"NAME", detent_cli::Kind::positional};
	static constexpr const E* positionals[]{&name};
};

int main() {
	detent_cli::Args<Probe> args{"--config", "file.json", "--system"};
#if SHAPE == 0
	bool system = false;
	std::string config;
	args.check([&](const Probe::E& entry, const std::string* value) {
		if (&entry == &Probe::system) system = true;
		if (&entry == &Probe::config) config = *value;
	});
	if (!system || config != "file.json" || !args.present(Probe::system) || args.first(Probe::config) != "file.json") {
		std::puts("FAIL control: the table's words read wrong");
		return 1;
	}
	try {
		detent_cli::Args<Probe>{"--system", "--bogus"}.check([](const Probe::E&, const std::string*) {});
		std::puts("FAIL control: --bogus was accepted");
		return 1;
	} catch (const std::runtime_error& refused) {
		if (std::string(refused.what()) != "unknown argument: --bogus") {
			std::printf("FAIL control: refusal %s\n", refused.what());
			return 1;
		}
	}
	const auto split = detent_cli::Args<Command>{"--system", "app:k"}.split();
	if (split.positional(Command::name) != "app:k" || !split.flags.present(Command::system)) {
		std::puts("FAIL control: the positional reads wrong");
		return 1;
	}
	try {
		detent_cli::Args<Command>{"app:k", "more"}.split().check_positionals();
		std::puts("FAIL control: a word past the positionals was accepted");
		return 1;
	} catch (const std::runtime_error& refused) {
		if (std::string(refused.what()) != "unknown argument: more") {
			std::printf("FAIL control: refusal %s\n", refused.what());
			return 1;
		}
	}
	std::puts("PASS control: the tables parse, a positional reads by its entry, --bogus and a word more are refused");
	return 0;
#elif SHAPE == 1 // X1 a compared word
	for (const std::string& word : args)
		if (word == "--system") return 1;
#elif SHAPE == 2 // X2 an index
	return args[0] == "--system";
#elif SHAPE == 3 // X3 a character matcher
	return args.any([](const std::string& word) { return word.size() > 1 && word[0] == '-' && word[1] == 'v'; });
#elif SHAPE == 4 // X4 a computed name
	return args.first(std::string("--con") + "fig").has_value();
#elif SHAPE == 5 // an entry made beside the table
	static constexpr Probe::E beside{"--beside", detent_cli::Kind::mode};
	return args.present(beside);
#elif SHAPE == 6 // an entry copied out of the table (readers know an entry by its address)
	static constexpr Probe::E copy = Probe::system;
	return args.present(copy);
#elif SHAPE == 7 // X1 through split(), in a table with no positionals
	return args.split().flags.empty();
#elif SHAPE == 8 // X1 through split()'s words, compared
	for (const std::string& word : detent_cli::Args<Command>{"app:k"}.split().positionals)
		if (word == "app:k") return 1;
#elif SHAPE == 9 // X2 through split()'s words, bound and indexed
	auto [words, flags] = detent_cli::Args<Command>{"app:k"}.split();
	return words[0] == "app:k";
#elif SHAPE == 10 // X1 through a forwarded argv, compared whole
	return args.forward({}) == std::vector<std::string>{"--config", "file.json", "--system"};
#elif SHAPE == 11 // argv[0] through the host
	return detent_cli::Host{}.executable.empty();
#endif
	return 0;
}

// A1's probes (docs/mechanisms/operator-input-freeze.md, "Args"): SHAPE 0 is the control, which
// parses its table and refuses an unknown word; each other SHAPE is a reader outside the table and
// must not compile. args_probes.sh compiles each and checks the first error is inside one of its
// blocks (a shape may have one at namespace scope and one in main).
#include "detent_cli/args.hh"
#include "detent_cli/host.hh"

#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

struct Command;
struct Probe {
	using E = detent_cli::Entry<Probe>;
	using Refusal = std::runtime_error;
	using hands_to = detent_cli::Tables<Command>;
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
// A table Probe does not hand its words to, with positionals.
struct Spy {
	using E = detent_cli::Entry<Spy>;
	using Refusal = std::runtime_error;
	static constexpr std::string_view kValueRule = "--", kUnknown = "";
	static constexpr E any{"--any", detent_cli::Kind::mode};
	static constexpr const E* all[]{&any};
	static constexpr E p0{"P0", detent_cli::Kind::positional};
	static constexpr const E* positionals[]{&p0};
};

#if SHAPE == 13 // a table's entry spelled at run time
struct Named {
	using E = detent_cli::Entry<Named>;
	using Refusal = std::runtime_error;
	static constexpr std::string_view kValueRule = "--", kUnknown = "";
	static constexpr E config{"--config", detent_cli::Kind::value};
	static constexpr const E* all[]{&config};
	static const E& named(std::string_view flag) {
		static const E made{flag, detent_cli::Kind::value};
		return made;
	}
};
#elif SHAPE == 14 // an explicit specialization of Args, reading a forwarded argv as Forwarded's friend
struct Friend {};
template <> class detent_cli::Args<Friend> {
  public:
	static std::vector<std::string> words(const detent_cli::Forwarded& forwarded) { return forwarded.words_; }
};
#endif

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
	if (!args.as<Command>().present(Command::system)) {
		std::puts("FAIL control: the words under a listed table read wrong");
		return 1;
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
	std::puts("PASS control: the tables parse, a listed table reads the words, a positional reads by its entry, "
			  "--bogus and a word more are refused");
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
#elif SHAPE == 12 // X2 an index, through a table Probe does not list
	return args.as<Spy>().split().positional(Spy::p0).has_value();
#elif SHAPE == 13 // X4 a computed name, through a table's run-time entry
	return detent_cli::Args<Named>{"--config", "file.json"}.first(Named::named(std::string("--con") + "fig")).has_value();
#elif SHAPE == 14 // a forwarded argv read whole, through the specialization
	return detent_cli::Args<Friend>::words(args.forward({})).size() == 3;
#endif
	return 0;
}

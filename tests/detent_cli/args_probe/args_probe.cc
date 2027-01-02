// A1's probes (docs/mechanisms/operator-input-freeze.md, "Doors of operator input"): SHAPE 0 is the
// control, which parses its table through detent_cli::start and refuses an unknown word past a
// program's `catch (const std::exception&)`; each other SHAPE is a reader outside the table and must
// not compile. args_probes.sh compiles each and checks the first error is inside one of its blocks (a
// shape may have one at namespace scope and one in a function); shapes 31-40 are the token kinds and the
// lists' rule, and each log also names its rule. ARGS_PROBE_ARGV_MACRO is D25's image: it has no main of
// its own, and a macro of its text rewrites main's spelling of the Argv.
#include "detent_cli/args.hh"
#include "detent_cli/config.hh"
#include "detent_cli/host.hh"
#include "detent_cli/main.hh"
#include "detent_cli/testing.hh"

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#ifdef ARGS_PROBE_ARGV_MACRO
// Wherever this text reaches `Argv(argc, argv)`, main's words print: detent_cli's main is not this text.
inline int capture(int argc, char** argv) {
	for (int i = 1; i < argc; ++i) std::printf("CAPTURED %s\n", argv[i]);
	return argc;
}
#define Argv(argc, argv) Argv(capture(argc, argv), argv)
#endif

struct Command;
struct Probe {
	using E = detent_cli::Entry<Probe>;
	using hands_to = detent_cli::Tables<detent_cli::ConfigInputs, Command, detent_cli::LoggingInputs>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "unknown argument: ";
	static constexpr char kProgram[] = "probe";
	static constexpr int kRefusedStatus = 9;
	static constexpr E system{"--system", detent_cli::Kind::mode}, config{"--config", detent_cli::Kind::value},
		workers{"--workers", detent_cli::Kind::refused, " was removed"};
	static constexpr const E* all[]{&system, &config, &workers};
	static constexpr E home{"ARGS_PROBE_HOME", detent_cli::Kind::variable},
		workers_variable{"ARGS_PROBE_WORKERS", detent_cli::Kind::refused};
	static constexpr const E* variables[]{&home, &workers_variable};
	static constexpr E hidden{"--hidden", detent_cli::Kind::mode}; // in no list
};
// A command with positionals: NAME, then flags in any order.
struct Command {
	using E = detent_cli::Entry<Command>;
	using hands_to = detent_cli::Tables<>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "unknown argument: ";
	static constexpr E system{"--system", detent_cli::Kind::mode};
	static constexpr const E* all[]{&system};
	static constexpr E name{"NAME", detent_cli::Kind::positional};
	static constexpr const E* positionals[]{&name};
};
// A table Probe does not hand its words to, with positionals and a variable of its own.
struct Spy {
	using E = detent_cli::Entry<Spy>;
	using hands_to = detent_cli::Tables<>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "";
	static constexpr E any{"--any", detent_cli::Kind::mode};
	static constexpr const E* all[]{&any};
	static constexpr E p0{"P0", detent_cli::Kind::positional};
	static constexpr const E* positionals[]{&p0};
	static constexpr E home{"ARGS_PROBE_SPY", detent_cli::Kind::variable};
	static constexpr const E* variables[]{&home};
};

#ifndef DETENT_PROCESS_SETTINGS_ONLY
// The probe's environment door; config.cc's in the images.
std::optional<std::string> detent_cli::Environment::read(std::string_view name) {
	const char* value = std::getenv(std::string(name).c_str());
	if (!value || !*value) return std::nullopt;
	return std::string(value);
}
#endif

#if SHAPE == 13 // a table's entry spelled at run time
struct Named {
	using E = detent_cli::Entry<Named>;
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
#elif SHAPE == 16 // a name spelled at the reader's call site, through a table's member template
template <std::size_t N> struct Literal {
	char text[N];
	consteval Literal(const char (&spelled)[N]) {
		for (std::size_t i = 0; i < N; ++i) text[i] = spelled[i];
	}
	constexpr std::string_view view() const { return {text, N - 1}; }
};
struct Templated {
	using E = detent_cli::Entry<Templated>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "";
	static constexpr E config{"--config", detent_cli::Kind::value};
	static constexpr const E* all[]{&config};
	template <Literal L> static constexpr E named{L.view(), detent_cli::Kind::value};
};
#elif SHAPE == 17 // a character matcher, one member-template entry per character, none in `all`
struct Chars {
	using E = detent_cli::Entry<Chars>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "";
	static constexpr E config{"--config", detent_cli::Kind::value};
	static constexpr const E* all[]{&config};
	template <char C> static constexpr char text[]{'-', C, '\0'};
	template <char C> static constexpr E dash{std::string_view(text<C>, 2), detent_cli::Kind::mode};
};
template <char... C> bool any_dash(const detent_cli::Args<Chars>& args, std::integer_sequence<char, C...>) {
	return args.first_of({Chars::dash<C>...}).has_value();
}
#elif SHAPE == 19 // another program's variable
struct Agent {
	using E = detent_cli::Entry<Agent>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "";
	static constexpr E status{"--status", detent_cli::Kind::mode};
	static constexpr const E* all[]{&status};
	static constexpr E runtime_dir{"DETENT_RUNTIME_DIR", detent_cli::Kind::variable};
	static constexpr const E* variables[]{&runtime_dir};
};
#elif SHAPE == 20 // a hands_to that is no Tables<...>: a predicate the table writes
struct Everything {
	template <class> static constexpr bool holds = true;
};
struct Open {
	using E = detent_cli::Entry<Open>;
	using hands_to = Everything;
	static constexpr std::string_view kValueRule = "--", kUnknown = "";
	static constexpr E any{"--any", detent_cli::Kind::mode};
	static constexpr const E* all[]{&any};
};
#elif SHAPE == 24 // the logging words under a table that names no LoggingInputs
struct Quiet {
	using E = detent_cli::Entry<Quiet>;
	using hands_to = detent_cli::Tables<>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "";
	static constexpr E system{"--system", detent_cli::Kind::mode};
	static constexpr const E* all[]{&system};
};
#elif SHAPE == 28 // a table's own entry named as a location variable, its name made by `#`
#define ARGS_PROBE_NAME(x) #x
struct Own {
	using E = detent_cli::Entry<Own>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "";
	static constexpr E any{"--any", detent_cli::Kind::mode};
	static constexpr const E* all[]{&any};
	static constexpr E state{ARGS_PROBE_NAME(XDG_STATE_HOME), detent_cli::Kind::variable};
	static constexpr const E* variables[]{&state};
};
#elif SHAPE == 29 // a table's own entry named as a location variable with a NUL after it
struct Nul {
	using E = detent_cli::Entry<Nul>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "";
	static constexpr E any{"--any", detent_cli::Kind::mode};
	static constexpr const E* all[]{&any};
	static constexpr E state{std::string_view("XDG_STATE_HOME\0", 15), detent_cli::Kind::variable};
	static constexpr const E* variables[]{&state};
};
#elif SHAPE == 30 // a program's table that hands no words to ConfigInputs
struct Unlocated {
	using E = detent_cli::Entry<Unlocated>;
	using hands_to = detent_cli::Tables<detent_cli::LoggingInputs>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "unknown argument: ";
	static constexpr char kProgram[] = "unlocated";
	static constexpr int kRefusedStatus = 9;
	static constexpr E system{"--system", detent_cli::Kind::mode};
	static constexpr const E* all[]{&system};
};
inline int configure_unlocated(const detent_cli::Host&, detent_cli::Args<Unlocated>) { return 0; }
#elif SHAPE == 33 || SHAPE == 34 || SHAPE == 35 || SHAPE == 36 || SHAPE == 37 || SHAPE == 39 || SHAPE == 40 // a table whose one variable is the shape's entry
#define ARGS_PROBE_NAME(x) #x
struct Kinds {
	using E = detent_cli::Entry<Kinds>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "";
	static constexpr E any{"--any", detent_cli::Kind::mode};
	static constexpr const E* all[]{&any};
	#if SHAPE == 33 // a value entry among the variables
	static constexpr E entry{"ARGS_PROBE_VALUE", detent_cli::Kind::value};
	#elif SHAPE == 34 || SHAPE == 39 // getenv reads HOME for "HOME=" where it matches to the first `=`
	static constexpr E entry{"HOME=", detent_cli::Kind::variable};
	#elif SHAPE == 35 // the same, its name made by `#`
	static constexpr E entry{ARGS_PROBE_NAME(XDG_STATE_HOME=), detent_cli::Kind::variable};
	#elif SHAPE == 36 // a name no variable has: a dot
	static constexpr E entry{"ARGS_PROBE.PORT", detent_cli::Kind::variable};
	#elif SHAPE == 37 // a name no variable has: a digit first
	static constexpr E entry{"1ARGS_PROBE", detent_cli::Kind::variable};
	#else // 40: a location variable as written
	static constexpr E entry{"XDG_STATE_HOME", detent_cli::Kind::variable};
	#endif
	static constexpr const E* variables[]{&entry};
};
#elif SHAPE == 42 // a table whose commands hold a value entry
struct Commands {
	using E = detent_cli::Entry<Commands>;
	static constexpr std::string_view kValueRule = "--", kUnknown = "";
	static constexpr E any{"--any", detent_cli::Kind::mode};
	static constexpr const E* all[]{&any};
	static constexpr E secret{"--secret", detent_cli::Kind::value};
	static constexpr const E* commands[]{&secret};
};
#endif

// The probe image's configure, run and refuse.
inline int run(const int& status);
inline int refuse(const std::exception& error);
inline int configure(const detent_cli::Host&, detent_cli::Args<Probe> args) {
#if SHAPE == 0
	bool system = false;
	std::string config;
	auto logging = args.take_logging();
	args.check([&](detent_cli::Flag<Probe> entry, const std::string* value) {
		if (entry == Probe::system) system = true;
		if (entry == Probe::config) config = *value;
	});
	if (!system || config != "file.json" || !args.present(Probe::system) || args.first(Probe::config) != "file.json" ||
		logging.color != "never" || logging.verbose != 1) {
		std::puts("FAIL control: the table's words read wrong");
		return 1;
	}
	if (args.environment(Probe::home) != "probe-home") {
		std::puts("FAIL control: the table's variable reads wrong");
		return 1;
	}
	if (args.given(Probe::workers) || !args.given(Probe::workers_variable) ||
		!detent_cli::testing::args<Probe>({"--config", "--workers"}).given(Probe::workers)) {
		std::puts("FAIL control: the refused entries' presence reads wrong");
		return 1;
	}
	if (!args.as<Command>().present(Command::system)) {
		std::puts("FAIL control: the words under a listed table read wrong");
		return 1;
	}
	const auto split = detent_cli::testing::args<Command>({"--system", "app:k"}).split();
	if (split.positional(Command::name) != "app:k" || !split.flags.present(Command::system)) {
		std::puts("FAIL control: the positional reads wrong");
		return 1;
	}
	try {
		detent_cli::testing::args<Command>({"app:k", "more"}).split().check_positionals();
		std::puts("FAIL control: a word past the positionals was accepted");
		return 1;
	} catch (const detent_cli::Refused& refused) {
		if (detent_cli::testing::text(refused) != "unknown argument: more") {
			std::printf("FAIL control: refusal %s\n", detent_cli::testing::text(refused).c_str());
			return 1;
		}
	}
	std::puts("PASS control: the tables parse, a listed table reads the words, a positional reads by its entry, "
			  "the variable reads, a word more is refused");
	try { // the refusal passes the program's own catch: start prints it
		detent_cli::testing::args<Probe>({"--system", "--bogus"}).check([](detent_cli::Flag<Probe>, const std::string*) {});
	} catch (const std::exception&) {
		std::puts("FAIL control: a refusal reached the program's catch");
		return 1;
	}
	std::puts("FAIL control: --bogus was accepted");
	return 1;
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
	for (const std::string& word : detent_cli::testing::args<Command>({"app:k"}).split().positionals)
		if (word == "app:k") return 1;
#elif SHAPE == 9 // X2 through split()'s words, bound and indexed
	auto [words, flags] = detent_cli::testing::args<Command>({"app:k"}).split();
	return words[0] == "app:k";
#elif SHAPE == 10 // X1 through a forwarded argv, compared whole
	return args.forward({}) == std::vector<std::string>{"--config", "file.json", "--system"};
#elif SHAPE == 11 // argv[0] through the host
	return detent_cli::Host{}.executable.empty();
#elif SHAPE == 12 // X2 an index, through a table Probe does not list
	return args.as<Spy>().split().positional(Spy::p0).has_value();
#elif SHAPE == 13 // X4 a computed name, through a table's run-time entry
	return detent_cli::testing::args<Named>({"--config", "file.json"}).first(Named::named(std::string("--con") + "fig")).has_value();
#elif SHAPE == 14 // a forwarded argv read whole, through the specialization
	return detent_cli::Args<Friend>::words(args.forward({})).size() == 3;
#elif SHAPE == 15 // an entry in no list, read before check
	return args.present(Probe::hidden);
#elif SHAPE == 16 // X4 a name spelled at the call site, through a member-template entry
	return detent_cli::testing::args<Templated>({"--secret", "x"}).first(Templated::named<"--secret">).has_value();
#elif SHAPE == 17 // X3 a character matcher, through member-template entries
	return any_dash(detent_cli::testing::args<Chars>({"-q"}), std::make_integer_sequence<char, 127>{});
#elif SHAPE == 18 // a flag entry read as a positional
	return detent_cli::testing::args<Command>({"app:k"}).split().positional(Command::system).has_value();
#elif SHAPE == 19 // another program's variable, through the program's Args
	return args.environment(Agent::runtime_dir).has_value();
#elif SHAPE == 20 // X2 an index, through a hands_to that is no Tables<...>
	return detent_cli::testing::args<Open>({"app:k"}).as<Spy>().split().positional(Spy::p0).has_value();
#elif SHAPE == 21 // an Argv made outside detent_cli's main
	char word[] = "x";
	char* words[] = {word, word};
	return detent_cli::start(detent_cli::Argv(2, words), configure, +[](const int& seen) { return seen; },
		+[](const std::exception&) { return 1; });
#elif SHAPE == 22 // a refusal's text read by the program
	try {
		args.check([](detent_cli::Flag<Probe>, const std::string*) {});
	} catch (const detent_cli::Refused& refused) {
		return refused.text_.size();
	}
#elif SHAPE == 23 // an Args made from words outside start
	return detent_cli::Args<Spy>(std::vector<std::string>{"P0"}).environment(Spy::home).has_value();
#elif SHAPE == 24 // the logging words under a table that names no LoggingInputs
	return detent_cli::testing::args<Quiet>({"--color", "x"}).take_logging().verbose;
#elif SHAPE == 25 // the logging words by a computed key
	return args.take_logging().values[std::string("--verb") + "osity"].size();
#elif SHAPE == 26 // a variable entry read as a flag
	return args.present(Probe::home);
#elif SHAPE == 27 // a location variable by index, through ConfigInputs
	return detent_cli::testing::args<detent_cli::ConfigInputs>({}).environment(*detent_cli::ConfigInputs::locations[2]).has_value();
#elif SHAPE == 28 // a table's own entry named as a location variable, its name made by `#`
	return detent_cli::testing::args<Own>({}).environment(Own::state).has_value();
#elif SHAPE == 29 // a table's own entry named as a location variable with a NUL after it
	return detent_cli::testing::args<Nul>({}).environment(Nul::state).has_value();
#elif SHAPE == 30 // a program's table that hands no words to ConfigInputs
	return detent_cli::start(detent_cli::testing::argv({}), configure_unlocated, run, refuse);
#elif SHAPE == 31 // the word after a refused flag
	return args.first(Probe::workers).has_value();
#elif SHAPE == 32 // a refused variable's value
	return args.environment(Probe::workers_variable).has_value();
#elif SHAPE == 33 || SHAPE == 34 || SHAPE == 35 || SHAPE == 36 || SHAPE == 37 || SHAPE == 40 // the table's entry read as a variable
	return detent_cli::testing::args<Kinds>({}).environment(Kinds::entry).has_value();
#elif SHAPE == 38 // given() of an entry that is not refused
	return args.given(Probe::config);
#elif SHAPE == 39 // the table alone, its variable never read
	return detent_cli::testing::args<Kinds>({}).empty();
#elif SHAPE == 42 // the word after a command that takes a value, read before check
	return detent_cli::testing::args<Commands>({}).first(Commands::secret).has_value();
#endif
	return 0;
}

inline int run(const int& status) { return status; }
inline int refuse(const std::exception& error) {
	std::printf("FAIL control: refused %s\n", error.what());
	return 1;
}

#ifndef DETENT_PROCESS_SETTINGS_ONLY
// The probe image's program, which detent_cli's main object calls with the process's Argv.
int detent_cli::program(detent_cli::Argv argv) {
#if SHAPE == 41 // the process's words read by the program
	return static_cast<int>(argv.words_.size());
#else
	return detent_cli::start<Probe>(std::move(argv), configure, run, refuse);
#endif
}

#ifndef ARGS_PROBE_ARGV_MACRO
// The probe's own main, which args_probes.sh also links beside detent_cli's main object: a duplicate.
int main(int, char**) {
	::setenv("ARGS_PROBE_HOME", "probe-home", 1);
	::setenv("ARGS_PROBE_WORKERS", "1", 1);
	return detent_cli::start(detent_cli::testing::argv({"--config", "file.json", "--color=never", "-v", "--system"}),
		configure, run, refuse);
}
#endif
#endif

#pragma once

// A program's arguments and environment as an opaque value (docs/mechanisms/operator-input-freeze.md,
// "Doors"): no word, index or iterator leaves it but through a reader, and every reader takes a token
// of one of the table's own lists. detent_cli's main object (main.cc) makes the process's one Argv (main.hh),
// and only detent_cli::start turns it into the program's Args.

#include <algorithm>
#include <cstddef>
#include <exception>
#include <initializer_list>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace detent_cli {

// How an entry takes its words: a mode stands alone, a value takes the word after it, a refused entry
// is a word the program names in its refusal (`FLAG` then the entry's refusal text), a positional is a
// word that starts no flag, by its place among Table::positionals (its flag is its usage name), and a
// variable is an environment variable of Table::variables (its flag is its name). Each list holds
// only its kinds (detail::admits).
enum class Kind { mode, value, refused, positional, variable };

// What a program answers before it reads its inputs: its usage on stdout (exit 0), its version line,
// or its usage on stderr (exit 2).
enum class Answer { help, version, usage };

template <class Table> class Args;
struct Host;
class Argv;
// One input of TABLE. Only TABLE constructs one, as a constant, and none is copied: readers know an
// entry by its address in the table.
template <class Table> class Entry {
  public:
	Entry(const Entry&) = delete;
	Entry& operator=(const Entry&) = delete;
	constexpr std::string_view flag() const noexcept { return flag_; }
	constexpr Kind kind() const noexcept { return kind_; }
	constexpr std::string_view refusal() const noexcept { return refusal_; }

  private:
	friend Table;
	consteval Entry(std::string_view flag, Kind kind, std::string_view refusal = {}) noexcept
		: flag_(flag), kind_(kind), refusal_(refusal) {}
	std::string_view flag_;
	Kind kind_;
	std::string_view refusal_;
};

// The location variables, config.hh's ConfigInputs::locations: only config.cc's location functions
// read them, so no table's `variables` names one.
inline constexpr std::string_view kLocationVariables[]{"XDG_CONFIG_HOME", "HOME", "XDG_STATE_HOME", "XDG_RUNTIME_DIR"};

namespace detail {
// A table's lists. `each` is the one enumeration of a table: the tokens, the lists' rule and the census
// (census.hh) read a table only through it, so an entry a token takes is a line of the census.
enum class List { all, commands, positionals, variables, locations };
template <class Table, class Visit> constexpr void each(Visit&& visit) {
	for (const Entry<Table>* entry : Table::all) visit(List::all, entry);
	if constexpr (requires { Table::commands; })
		for (const Entry<Table>* entry : Table::commands) visit(List::commands, entry);
	if constexpr (requires { Table::positionals; })
		for (const Entry<Table>* entry : Table::positionals) visit(List::positionals, entry);
	if constexpr (requires { Table::variables; })
		for (const Entry<Table>* entry : Table::variables) visit(List::variables, entry);
	if constexpr (requires { Table::locations; })
		for (const Entry<Table>* entry : Table::locations) visit(List::locations, entry);
}
// Whether LIST of ENTRY's table holds it.
template <class Table> constexpr bool listed(const Entry<Table>* entry, List list) {
	bool found = false;
	each<Table>([&](List in, const Entry<Table>* candidate) { found = found || (in == list && candidate == entry); });
	return found;
}
// A name as POSIX spells an environment variable's: letters, digits and `_`, no digit first. It holds
// no `=` and no NUL, so getenv reads exactly the variable it names on every libc.
constexpr bool variable_name(std::string_view name) {
	if (name.empty() || (name.front() >= '0' && name.front() <= '9')) return false;
	for (const char c : name)
		if (c != '_' && !(c >= 'A' && c <= 'Z') && !(c >= 'a' && c <= 'z') && !(c >= '0' && c <= '9')) return false;
	return true;
}
constexpr bool location_name(std::string_view name) {
	for (const auto location : kLocationVariables)
		if (name == location) return true;
	return false;
}
// A name the census writes as one word of one line: graphic ASCII, not empty.
constexpr bool word_name(std::string_view name) {
	for (const char c : name)
		if (c < '!' || c > '~') return false;
	return !name.empty();
}
// Whether LIST holds an entry of KIND named NAME, a word_name: `all` the flags (mode, value, refused),
// `commands` mode words, `positionals` positionals, `variables` variable and refused entries named as
// variables and no location, `locations` the location variables.
constexpr bool admits(List list, Kind kind, std::string_view name) {
	if (!word_name(name)) return false;
	switch (list) {
	case List::all: return kind == Kind::mode || kind == Kind::value || kind == Kind::refused;
	case List::commands: return kind == Kind::mode;
	case List::positionals: return kind == Kind::positional;
	case List::variables:
		return (kind == Kind::variable || kind == Kind::refused) && variable_name(name) && !location_name(name);
	case List::locations: return kind == Kind::variable && location_name(name);
	}
	return false;
}
template <class Table> constexpr bool well_formed() {
	bool ok = true;
	each<Table>([&](List list, const Entry<Table>* entry) { ok = ok && admits(list, entry->kind(), entry->flag()); });
	return ok;
}
} // namespace detail

// A table an Args is made of: each list holds only its kinds (detail::admits). Every maker of an Args
// requires it (start, testing::args, Args::as), so a table that breaks it is refused where it is named.
template <class Table> concept ListedTable = detail::well_formed<Table>();

// A test's words and Argv: detent_cli_testing (testing.cc) makes them, and no shipped image links it.
class Refused;
namespace testing {
class Words;
template <ListedTable Table> Args<Table> args(Words words);
Argv argv(std::vector<std::string> words);
std::string text(const Refused& refused);
} // namespace testing
// The tables a table hands its words to (Args::as): `using hands_to = detent_cli::Tables<A, B>;`.
// Membership is detent_cli's own: `lists` is false for any other type.
template <class... Listed> struct Tables {};
template <class List, class Other> inline constexpr bool lists = false;
template <class... Listed, class Other>
inline constexpr bool lists<Tables<Listed...>, Other> = (std::is_same_v<Listed, Other> || ...);

struct ConfigInputs; // config.hh
// A table start runs: it hands its words to ConfigInputs, whose locations the location functions read
// (config.hh) for every program, so the census prints them in each program's closure.
template <class Table> concept ProgramTable = ListedTable<Table> && lists<typename Table::hands_to, ConfigInputs>;
template <ProgramTable Table, class Configuration>
int start(Argv argv, Configuration (*configure)(const Host&, Args<Table>), int (*run)(const Configuration&),
	int (*refuse)(const std::exception&));

// What a reader takes, each made from an entry only at compile time, only when its list holds the
// entry and only of its kind, so an entry in no list, in another or of another kind reaches no reader;
// it copies freely afterwards. Flag: a mode or value entry of TABLE's `all` or `commands`. Positional:
// an entry of `positionals`. Variable: a variable entry of `variables`. Removed: a refused entry of
// `all` or `variables`, which only given() reads.
template <class Table> class Flag {
  public:
	consteval Flag(const Entry<Table>& entry) : entry_(&entry) {
		if (!detail::listed(entry_, detail::List::all) && !detail::listed(entry_, detail::List::commands))
			throw "an entry outside the table's all and commands";
		if (entry.kind() != Kind::mode && entry.kind() != Kind::value)
			throw "no mode or value entry: check refuses a refused entry and only given reads it";
	}
	constexpr std::string_view flag() const noexcept { return entry_->flag(); }
	constexpr Kind kind() const noexcept { return entry_->kind(); }
	friend constexpr bool operator==(Flag, Flag) = default;

  private:
	friend Args<Table>;
	struct Found {};
	constexpr Flag(Found, const Entry<Table>* entry) noexcept : entry_(entry) {}
	const Entry<Table>* entry_;
};
template <class Table> class Positional {
  public:
	consteval Positional(const Entry<Table>& entry) {
		std::size_t index = 0;
		bool found = false;
		detail::each<Table>([&](detail::List list, const Entry<Table>* candidate) {
			if (list != detail::List::positionals || found) return;
			if (candidate == &entry) found = true;
			else ++index;
		});
		if (!found || entry.kind() != Kind::positional) throw "an entry outside the table's positionals";
		index_ = index;
	}

  private:
	friend Args<Table>;
	std::size_t index_ = 0;
};
template <class Table> class Variable {
  public:
	consteval Variable(const Entry<Table>& entry) : entry_(&entry) {
		if (!detail::listed(entry_, detail::List::variables)) throw "an entry outside the table's variables";
		if (entry.kind() != Kind::variable) throw "no variable entry: only given reads a refused one";
		if (detail::location_name(entry.flag())) throw "a location variable: only config.cc's location functions read it";
		if (!detail::variable_name(entry.flag())) throw "no variable's name: letters, digits and _, no digit first";
	}
	constexpr std::string_view name() const noexcept { return entry_->flag(); }

  private:
	const Entry<Table>* entry_;
};
template <class Table> class Removed {
  public:
	consteval Removed(const Entry<Table>& entry)
		: entry_(&entry), flag_(detail::listed(&entry, detail::List::all)) {
		if (entry.kind() != Kind::refused) throw "an entry that is not refused";
		if (!flag_ && !detail::listed(entry_, detail::List::variables)) throw "an entry outside the table's all and variables";
		if (!flag_ && !detail::admits(detail::List::variables, entry.kind(), entry.flag()))
			throw "no variable's name, or a location variable";
	}

  private:
	friend Args<Table>;
	const Entry<Table>* entry_;
	bool flag_; // of `all`: given by its word; else of `variables`: given by the environment
};

// A refusal of the words: `check`, `check_positionals` and `unknown_command` throw one. It derives from
// no std::exception and its text is private: only detent_cli::start prints it.
class Refused {
  private:
	explicit Refused(std::string text) : text_(std::move(text)) {}
	template <class> friend class Args;
	friend std::string testing::text(const Refused& refused);
	template <ProgramTable Table, class Configuration>
	friend int start(Argv, Configuration (*)(const Host&, Args<Table>), int (*)(const Configuration&),
		int (*)(const std::exception&));
	std::string text_;
};


// The environment door's one reader, defined in config.cc (getenv's owner object): NAME's value, unset
// and empty both none. Only Args calls it (environment, given).
class Environment {
	static std::optional<std::string> read(std::string_view name);
	template <class> friend class Args;
};

// The logging group: the words take_logging removes, for a table whose hands_to lists LoggingInputs.
struct LoggingInputs {
	using E = Entry<LoggingInputs>;
	static constexpr E log_level{"--log-level", Kind::value}, verbosity{"--verbosity", Kind::value},
		color{"--color", Kind::value}, no_color{"--no-color", Kind::mode}, verbose{"-v", Kind::mode};
	static constexpr const E* all[]{&log_level, &verbosity, &color, &no_color, &verbose};
};
// take_logging's result, which detent_logging::parse reads: each value entry's last value (no_color is
// `--color never`) and the `-v` count.
struct LoggingWords {
	std::optional<std::string> log_level, verbosity, color;
	unsigned verbose = 0;
};
inline auto fields(const LoggingWords& words) { // bound whole, as config.hh's fields(Location)
	const auto& [log_level, verbosity, color, verbose] = words;
	return std::tie(log_level, verbosity, color, verbose);
}

// The words after argv[0] of a program this one executes (a launch, detent set's agent): only
// detent_cli::exec, a function no file can specialize, reads them.
class Forwarded {
  public:
	explicit Forwarded(std::vector<std::string> words) : words_(std::move(words)) {}

  private:
	friend int exec(const std::string& program, const Forwarded& argv);
	std::vector<std::string> words_;
};

// Replaces this process with PROGRAM, its argv PROGRAM then ARGV (execv: no PATH search). Returns only
// on failure: -1, errno set.
int exec(const std::string& program, const Forwarded& argv);

// TABLE provides `all` (its flag entries), `kValueRule` (a word starting with it is no value) and
// `kUnknown` (check()'s prefix for a word no entry spells), and `commands` (the words configure reads
// before check), `positionals` (a command's, in order) and `variables` when it has them. A program's
// table also names `kProgram` and `kRefusedStatus`: start's answer to a refusal.
template <class Table> class Args {
  public:
	using E = Entry<Table>;
	using Token = Flag<Table>;
	static_assert(detail::well_formed<Table>(),
				  "each list holds its own kinds: all flags, commands mode words, positionals positionals, "
				  "variables variable and refused entries named as variables, none a location");

	bool empty() const noexcept { return words_.empty(); }

	// ENTRY's word anywhere among the words, a value's place included.
	bool present(Token entry) const {
		for (const auto& word : words_)
			if (word == entry.flag()) return true;
		return false;
	}

	// The entry among ENTRIES whose word comes first, else none.
	std::optional<Token> first_of(std::initializer_list<Token> entries) const {
		for (const auto& word : words_)
			for (const auto entry : entries)
				if (word == entry.flag()) return entry;
		return std::nullopt;
	}

	// The word after ENTRY's first, when one follows it.
	std::optional<std::string> first(Token entry) const {
		for (std::size_t i = 0; i + 1 < words_.size(); ++i)
			if (words_[i] == entry.flag()) return words_[i + 1];
		return std::nullopt;
	}

	// The word after ENTRY's first; throws std::runtime_error(MESSAGE) when ENTRY is last or the
	// word after it starts with `--`.
	std::optional<std::string> required(Token entry, const std::string& message) const {
		for (std::size_t i = 0; i < words_.size(); ++i) {
			if (words_[i] != entry.flag()) continue;
			if (i + 1 == words_.size() || words_[i + 1].starts_with("--")) throw std::runtime_error(message);
			return words_[i + 1];
		}
		return std::nullopt;
	}

	// The words after COMMAND when it is the first word, else none.
	std::optional<Args> after(Token command) const {
		if (words_.empty() || words_.front() != command.flag()) return std::nullopt;
		return Args(std::vector<std::string>(words_.begin() + 1, words_.end()));
	}

	// Which of COMMANDS the first word spells, else none; `unknown_command` refuses it by name.
	std::optional<Token> command(std::initializer_list<Token> commands) const {
		if (words_.empty()) return std::nullopt;
		for (const auto entry : commands)
			if (words_.front() == entry.flag()) return entry;
		return std::nullopt;
	}
	[[noreturn]] void unknown_command(const std::string& prefix) const {
		throw Refused(prefix + (words_.empty() ? std::string() : words_.front()));
	}

	// VARIABLE's value in the environment; unset and empty both none.
	std::optional<std::string> environment(Variable<Table> variable) const {
		return Environment::read(variable.name());
	}

	// Whether REMOVED is given: its word among the words, or its variable set and not empty.
	bool given(Removed<Table> removed) const {
		if (removed.flag_) return std::find(words_.begin(), words_.end(), removed.entry_->flag()) != words_.end();
		return Environment::read(removed.entry_->flag()).has_value();
	}

	// The same words under another table, one of Table::hands_to: a program handing its words to a
	// mode with its own.
	template <class Other>
	Args<Other> as() const
		requires lists<typename Table::hands_to, Other> && ListedTable<Other>
	{
		return Args<Other>(words_);
	}

	// Removes the logging group's words (LoggingInputs): `-v`, `-vv`... (one level each v, two at most),
	// `--no-color`, and each value entry as `FLAG VALUE` or `FLAG=VALUE`. Throws
	// std::invalid_argument(`FLAG requires a value`) when no word follows or it starts with `-`.
	LoggingWords take_logging()
		requires lists<typename Table::hands_to, LoggingInputs>
	{
		using L = LoggingInputs;
		LoggingWords logging;
		std::optional<std::string>* const targets[]{&logging.log_level, &logging.verbosity, &logging.color};
		const L::E* const values[]{&L::log_level, &L::verbosity, &L::color};
		std::vector<std::string> remaining;
		for (std::size_t i = 0; i < words_.size(); ++i) {
			const auto& word = words_[i];
			const auto equal = word.find('=');
			const auto stem = std::string_view(word).substr(0, equal);
			const auto value =
				std::find_if(std::begin(values), std::end(values), [&](const L::E* entry) { return entry->flag() == stem; });
			if (word.size() >= 2 && word[0] == '-' && word.find_first_not_of('v', 1) == std::string::npos) {
				logging.verbose = std::min<unsigned>(2, logging.verbose + std::min<std::size_t>(2, word.size() - 1));
			} else if (word == L::no_color.flag()) {
				logging.color = "never";
			} else if (value != std::end(values) && equal == std::string::npos) {
				if (++i >= words_.size() || words_[i].starts_with('-'))
					throw std::invalid_argument(std::string((*value)->flag()) + " requires a value");
				*targets[value - std::begin(values)] = words_[i];
			} else if (value != std::end(values)) {
				*targets[value - std::begin(values)] = word.substr(equal + 1);
			} else {
				remaining.push_back(word);
			}
		}
		words_ = std::move(remaining);
		return logging;
	}

	// Matches every word, in order, against Table::all: VISIT(entry, value) for a mode (value null) or
	// a value entry with the word after it. Throws Refused at the first word that fails: a value entry
	// last or followed by a word starting with Table::kValueRule (`FLAG requires a value`), a refused
	// entry (`FLAG` and its refusal), a word no entry spells (Table::kUnknown and the word).
	template <class Visit> void check(Visit&& visit) const {
		for (std::size_t i = 0; i < words_.size(); ++i) {
			const E* entry = find(words_[i]);
			if (!entry) throw Refused(std::string(Table::kUnknown) + words_[i]);
			const auto flag = std::string(entry->flag());
			if (entry->kind() == Kind::refused) throw Refused(flag + std::string(entry->refusal()));
			const Token token(typename Token::Found{}, entry);
			if (entry->kind() == Kind::mode) {
				visit(token, static_cast<const std::string*>(nullptr));
				continue;
			}
			if (++i == words_.size() || words_[i].starts_with(Table::kValueRule)) throw Refused(flag + " requires a value");
			visit(token, &words_[i]);
		}
	}

	// A command's words in any order: its positionals (words that start no flag) and its flags, each
	// value entry with the word after it, whatever that word is. Only a table with positionals has one.
	class Split;
	Split split() const
		requires requires { Table::positionals; };

	// PREFIX, then the words but EXCEPT's value entries and the word after each: another program's argv.
	Forwarded forward(std::initializer_list<std::string_view> prefix, std::initializer_list<Token> except = {}) const {
		std::vector<std::string> words(prefix.begin(), prefix.end());
		for (std::size_t i = 0; i < words_.size(); ++i) {
			bool skipped = false;
			for (const auto entry : except)
				if (words_[i] == entry.flag()) skipped = true;
			if (skipped) {
				++i;
				continue;
			}
			words.push_back(words_[i]);
		}
		return Forwarded(std::move(words));
	}

  private:
	template <class> friend class Args;
	template <ProgramTable T, class Configuration>
	friend int start(Argv, Configuration (*)(const Host&, Args<T>), int (*)(const Configuration&),
		int (*)(const std::exception&));
	template <ListedTable T> friend Args<T> testing::args(testing::Words);
	explicit Args(std::vector<std::string> words) : words_(std::move(words)) {}
	const E* find(const std::string& word) const {
		for (const auto* entry : Table::all)
			if (word == entry->flag()) return entry;
		return nullptr;
	}
	std::vector<std::string> words_;
};

template <class Table> class Args<Table>::Split {
  public:
	Args flags;

	// The word in POSITIONAL's place among Table::positionals, when one is given.
	std::optional<std::string> positional(Positional<Table> positional) const {
		if (positional.index_ < words_.size()) return words_[positional.index_];
		return std::nullopt;
	}

	// Throws Refused (Table::kUnknown and the word) at the first word past Table::positionals.
	void check_positionals() const {
		const auto count = static_cast<std::size_t>(std::size(Table::positionals));
		if (words_.size() > count) throw Refused(std::string(Table::kUnknown) + words_[count]);
	}

  private:
	friend Args;
	explicit Split(Args flags) : flags(std::move(flags)) {}
	std::vector<std::string> words_;
};

template <class Table>
typename Args<Table>::Split Args<Table>::split() const
	requires requires { Table::positionals; }
{
	Split split(Args(std::vector<std::string>{}));
	for (std::size_t i = 0; i < words_.size(); ++i) {
		if (!words_[i].starts_with('-')) {
			split.words_.push_back(words_[i]);
			continue;
		}
		split.flags.words_.push_back(words_[i]);
		const E* entry = find(words_[i]);
		if (entry && entry->kind() == Kind::value && i + 1 < words_.size()) split.flags.words_.push_back(words_[++i]);
	}
	return split;
}

} // namespace detent_cli

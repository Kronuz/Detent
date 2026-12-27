#pragma once

// A program's arguments as an opaque value (docs/mechanisms/operator-input-freeze.md, "Doors"): no
// word, index or iterator leaves it but through a reader. Every reader takes an entry of the program's
// table, only the table makes entries, each a constant, and the words reach only the tables it names,
// so a reader outside them does not compile. detent_cli::main builds the one Args of a process from argv.

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace detent_cli {

// How an entry takes its words: a mode stands alone, a value takes the word after it, a refused entry
// is a word the program names in its refusal (`FLAG` then the entry's refusal text), and a positional
// is a word that starts no flag, by its place among Table::positionals (its flag is its usage name).
enum class Kind { mode, value, refused, positional };

// What a program answers before it reads its inputs: its usage on stdout (exit 0), its version line,
// or its usage on stderr (exit 2).
enum class Answer { help, version, usage };

template <class Table> class Args;

// The tables a table hands its words to (Args::as): `using hands_to = detent_cli::Tables<A, B>;`.
template <class... Listed> struct Tables {
	template <class Other> static constexpr bool holds = (std::is_same_v<Other, Listed> || ...);
};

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

// The logging group's words, as detent_logging::parse reads them: the last value of each of kValues
// by flag (kNoColor is `--color never`), and the `-v` count. Args::take_logging matches these spellings.
struct LoggingWords {
	static constexpr std::string_view kValues[]{"--log-level", "--verbosity", "--color"}, kNoColor = "--no-color";
	std::map<std::string, std::string> values;
	unsigned verbose = 0;
};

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

// TABLE provides `all` (its flag entries), `Refusal` (what check() throws), `kValueRule` (a word
// starting with it is no value) and `kUnknown` (check()'s prefix for a word no entry spells); a table
// whose command takes positionals lists them, in order, in `positionals`.
template <class Table> class Args {
  public:
	using E = Entry<Table>;
	static_assert(std::none_of(std::begin(Table::all), std::end(Table::all),
							   [](const E* entry) { return entry->kind() == Kind::positional; }),
				  "Table::all holds flags; positionals are Table::positionals'");

	explicit Args(std::vector<std::string> words) : words_(std::move(words)) {}
	Args(std::initializer_list<std::string> words) : words_(words) {}

	bool empty() const noexcept { return words_.empty(); }

	// ENTRY's word anywhere among the words, a value's place included.
	bool present(const E& entry) const {
		for (const auto& word : words_)
			if (word == entry.flag()) return true;
		return false;
	}

	// The entry among ENTRIES whose word comes first, else nullptr.
	const E* first_of(std::initializer_list<const E*> entries) const {
		for (const auto& word : words_)
			for (const auto* entry : entries)
				if (word == entry->flag()) return entry;
		return nullptr;
	}

	// The word after ENTRY's first, when one follows it.
	std::optional<std::string> first(const E& entry) const {
		for (std::size_t i = 0; i + 1 < words_.size(); ++i)
			if (words_[i] == entry.flag()) return words_[i + 1];
		return std::nullopt;
	}

	// The word after ENTRY's first; throws std::runtime_error(MESSAGE) when ENTRY is last or the
	// word after it starts with `--`.
	std::optional<std::string> required(const E& entry, const std::string& message) const {
		for (std::size_t i = 0; i < words_.size(); ++i) {
			if (words_[i] != entry.flag()) continue;
			if (i + 1 == words_.size() || words_[i + 1].starts_with("--")) throw std::runtime_error(message);
			return words_[i + 1];
		}
		return std::nullopt;
	}

	// The words after COMMAND when it is the first word, else none.
	std::optional<Args> after(const E& command) const {
		if (words_.empty() || words_.front() != command.flag()) return std::nullopt;
		return Args(std::vector<std::string>(words_.begin() + 1, words_.end()));
	}

	// Which of COMMANDS the first word spells, else nullptr; `unknown_command` refuses it by name.
	const E* command(std::initializer_list<const E*> commands) const {
		if (words_.empty()) return nullptr;
		for (const auto* entry : commands)
			if (words_.front() == entry->flag()) return entry;
		return nullptr;
	}
	[[noreturn]] void unknown_command(const std::string& prefix) const {
		throw std::runtime_error(prefix + (words_.empty() ? std::string() : words_.front()));
	}

	// The same words under another table, one of Table::hands_to: a program handing its words to a
	// mode with its own.
	template <class Other>
	Args<Other> as() const
		requires Table::hands_to::template holds<Other>
	{
		return Args<Other>(words_);
	}

	// Removes the logging group's words: `-v`, `-vv`... (one level each v, two at most),
	// LoggingWords::kNoColor, and each of LoggingWords::kValues as `FLAG VALUE` or `FLAG=VALUE`.
	// Throws std::invalid_argument(`FLAG requires a value`) when no word follows or it starts with `-`.
	LoggingWords take_logging() {
		const auto& value_flags = LoggingWords::kValues;
		LoggingWords logging;
		std::vector<std::string> remaining;
		for (std::size_t i = 0; i < words_.size(); ++i) {
			const auto& word = words_[i];
			const auto equal = word.find('=');
			const auto stem = std::string_view(word).substr(0, equal);
			const bool value_flag = std::find(std::begin(value_flags), std::end(value_flags), stem) != std::end(value_flags);
			if (word.size() >= 2 && word[0] == '-' && word.find_first_not_of('v', 1) == std::string::npos) {
				logging.verbose = std::min<unsigned>(2, logging.verbose + std::min<std::size_t>(2, word.size() - 1));
			} else if (word == LoggingWords::kNoColor) {
				logging.values["--color"] = "never";
			} else if (value_flag && equal == std::string::npos) {
				if (++i >= words_.size() || words_[i].starts_with('-')) throw std::invalid_argument(word + " requires a value");
				logging.values[word] = words_[i];
			} else if (value_flag) {
				logging.values[std::string(stem)] = word.substr(equal + 1);
			} else {
				remaining.push_back(word);
			}
		}
		words_ = std::move(remaining);
		return logging;
	}

	// Matches every word, in order, against Table::all: VISIT(entry, value) for a mode (value null) or
	// a value entry with the word after it. Throws Table::Refusal at the first word that fails: a value
	// entry last or followed by a word starting with Table::kValueRule (`FLAG requires a value`), a
	// refused entry (`FLAG` and its refusal), a word no entry spells (Table::kUnknown and the word).
	template <class Visit> void check(Visit&& visit) const {
		using Refusal = typename Table::Refusal;
		for (std::size_t i = 0; i < words_.size(); ++i) {
			const auto& word = words_[i];
			const E* entry = find(word);
			if (!entry) throw Refusal(std::string(Table::kUnknown) + word);
			if (entry->kind() == Kind::refused) throw Refusal(word + std::string(entry->refusal()));
			if (entry->kind() == Kind::mode) {
				visit(*entry, static_cast<const std::string*>(nullptr));
				continue;
			}
			if (++i == words_.size() || words_[i].starts_with(Table::kValueRule)) throw Refusal(word + " requires a value");
			visit(*entry, &words_[i]);
		}
	}

	// A command's words in any order: its positionals (words that start no flag) and its flags, each
	// value entry with the word after it, whatever that word is. Only a table with positionals has one.
	class Split;
	Split split() const
		requires requires { Table::positionals; };

	// PREFIX, then the words but EXCEPT's value entries and the word after each: another program's argv.
	Forwarded forward(std::initializer_list<std::string_view> prefix, std::initializer_list<const E*> except = {}) const {
		std::vector<std::string> words(prefix.begin(), prefix.end());
		for (std::size_t i = 0; i < words_.size(); ++i) {
			bool skipped = false;
			for (const auto* entry : except)
				if (words_[i] == entry->flag()) skipped = true;
			if (skipped) {
				++i;
				continue;
			}
			words.push_back(words_[i]);
		}
		return Forwarded(std::move(words));
	}

  private:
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

	// The word in POSITIONAL's place, one of Table::positionals, when one is given.
	std::optional<std::string> positional(const E& positional) const {
		const auto& places = Table::positionals;
		const auto place = std::find(std::begin(places), std::end(places), &positional);
		if (place == std::end(places)) throw std::logic_error("not a positional of the table");
		const auto index = static_cast<std::size_t>(place - std::begin(places));
		if (index < words_.size()) return words_[index];
		return std::nullopt;
	}

	// Throws Table::Refusal (Table::kUnknown and the word) at the first word past Table::positionals.
	void check_positionals() const {
		const auto count = static_cast<std::size_t>(std::size(Table::positionals));
		if (words_.size() > count) throw typename Table::Refusal(std::string(Table::kUnknown) + words_[count]);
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

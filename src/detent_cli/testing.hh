#pragma once

// A test's Args, Argv and a refusal's text (detent_cli_testing): testing::words, testing::argv and
// testing::text are defined in testing.cc, which no shipped image links, so an image that calls one
// does not link.
#include "args.hh"

#include <string>
#include <utility>
#include <vector>

namespace detent_cli::testing {

class Words {
  public:
	Words(Words&&) noexcept = default;
	Words(const Words&) = delete;

  private:
	friend Words words(std::vector<std::string> words);
	template <ListedTable Table> friend Args<Table> args(Words words);
	explicit Words(std::vector<std::string> words) : words_(std::move(words)) {}
	std::vector<std::string> words_;
};
Words words(std::vector<std::string> words);
// REFUSED's text, as start prints it after the program's name.
std::string text(const Refused& refused);

// WORDS as TABLE's Args, as start builds a program's.
template <ListedTable Table> Args<Table> args(Words words) { return Args<Table>(std::move(words.words_)); }
template <ListedTable Table> Args<Table> args(std::vector<std::string> list) { return args<Table>(words(std::move(list))); }

} // namespace detent_cli::testing

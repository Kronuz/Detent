#include "testing.hh"
#include "main.hh"

namespace detent_cli::testing {

Words words(std::vector<std::string> words) { return Words(std::move(words)); }
Argv argv(std::vector<std::string> words) { return Argv(std::move(words)); }
std::string text(const Refused& refused) { return refused.text_; }

} // namespace detent_cli::testing

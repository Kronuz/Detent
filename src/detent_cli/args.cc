#include "args.hh"

#include <unistd.h>

namespace detent_cli {

int exec(const std::string& program, const Forwarded& argv) {
	std::vector<char*> words{const_cast<char*>(program.c_str())};
	for (const auto& word : argv.words_) words.push_back(const_cast<char*>(word.c_str()));
	words.push_back(nullptr);
	return ::execv(program.c_str(), words.data());
}

} // namespace detent_cli

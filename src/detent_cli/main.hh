#pragma once

#include "args.hh"
#include "census.hh"
#include "host.hh"

#include <cstdio>
#include <exception>
#include <string>
#include <utility>
#include <vector>

int main(int argc, char** argv); // detent_cli's main object (main.cc) defines it: the process's Argv

namespace detent_cli {

// The words after argv[0] (none for argc 0). detent_cli's main makes the process's one and only start
// reads it; testing::argv makes a test's. Opaque and move-only to every other holder, program included.
class Argv {
  public:
	Argv(Argv&&) noexcept = default;
	Argv& operator=(Argv&&) noexcept = default;
	Argv(const Argv&) = delete;
	Argv& operator=(const Argv&) = delete;

  private:
	friend int ::main(int, char**);
	friend Argv testing::argv(std::vector<std::string> words);
	template <ProgramTable Table, class Configuration>
	friend int start(Argv, Configuration (*)(const Host&, Args<Table>), int (*)(const Configuration&),
		int (*)(const std::exception&));
	Argv(int argc, char** argv) : words_(argc > 1 ? argv + 1 : argv, argc > 1 ? argv + argc : argv) {}
	explicit Argv(std::vector<std::string> words) : words_(std::move(words)) {}
	std::vector<std::string> words_;
};

// The one reader of the Argv: CONFIGURE alone receives the program's Args (its table, Table, is
// configure's) with the live host; RUN receives only its result. A refusal of the words prints as
// `Table::kProgram: TEXT` on stderr and exits Table::kRefusedStatus; REFUSE answers what else either
// throws. Each image's program calls it with the image's table, whose census (census.hh) it leaves in
// the image: the code reference keeps the record through a link that drops what nothing references.
template <ProgramTable Table, class Configuration>
int start(Argv argv, Configuration (*configure)(const Host&, Args<Table>), int (*run)(const Configuration&),
	int (*refuse)(const std::exception&)) {
	asm volatile("" : : "r"(&Census<Table>::record));
#if defined(__GNUC__) && !defined(__clang__) && __GNUC__ >= 13
	static const auto v1 __attribute__((used, section(".detent_v1"))) = census<Table>();
	static auto v5 __attribute__((used, section(".detent_v5"))) = census<Table>();
	asm volatile("" : : "r"(&v1), "r"(&v5), "r"(&CensusV2<Table>::record), "r"(&census_v3<Table>),
		"r"(&census_v4<Table>));
#endif
	const auto host = Host::live();
	try {
		return run(configure(host, Args<Table>(std::move(argv.words_))));
	} catch (const Refused& refused) {
		std::fprintf(stderr, "%s: %s\n", Table::kProgram, refused.text_.c_str());
		return Table::kRefusedStatus;
	} catch (const std::exception& error) {
		return refuse(error);
	}
}

// The image's entry, which detent_cli's main calls with the process's Argv: each image's main.cc
// defines it, below its settings, as start<its table>(std::move(argv), configure, run, refuse).
int program(Argv argv);

// ASKED's answer: USAGE on stdout or stderr, or VERSION_LINE on stdout; its exit status.
inline int answer(Answer asked, const char* usage, const std::string& version_line) {
	switch (asked) {
	case Answer::help: std::fputs(usage, stdout); return 0;
	case Answer::version: std::fputs(version_line.c_str(), stdout); return 0;
	case Answer::usage: std::fputs(usage, stderr); return 2;
	}
	return 2;
}

} // namespace detent_cli

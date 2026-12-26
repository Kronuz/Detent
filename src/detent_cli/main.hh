#pragma once

#include "args.hh"
#include "host.hh"

#include <cstdio>
#include <exception>
#include <string>
#include <utility>
#include <vector>

namespace detent_cli {

// The one reader of argv: a program's main() is
// `return detent_cli::main<Inputs>(argc, argv, configure, run, refuse)`. CONFIGURE alone receives the
// program's Args (the words after argv[0]) with the live host; RUN receives only its result; REFUSE
// answers what either throws.
template <class Table, class Configuration>
int main(int argc, char** argv, Configuration (*configure)(const Host&, Args<Table>), int (*run)(const Configuration&),
	int (*refuse)(const std::exception&)) {
	const auto host = Host::live(argv[0]);
	Args<Table> args(std::vector<std::string>(argv + 1, argv + argc));
	try {
		return run(configure(host, std::move(args)));
	} catch (const std::exception& error) {
		return refuse(error);
	}
}

// Round 3's interim form for the agent and the authority until each is run(configure(host, args)):
// RUN gets the live host and the program's Args.
template <class Table> int main(int argc, char** argv, int (*run)(const Host&, Args<Table>)) {
	return run(Host::live(argv[0]), Args<Table>(std::vector<std::string>(argv + 1, argv + argc)));
}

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

#pragma once

#include "args.hh"
#include "host.hh"

#include <string>
#include <vector>

namespace detent_cli {

// The one reader of argv: a program's main() is `return detent_cli::main<Inputs>(argc, argv, run)`,
// and RUN gets the live host and the words after argv[0] as the program's Args.
template <class Table> int main(int argc, char** argv, int (*run)(const Host&, Args<Table>)) {
	return run(Host::live(argv[0]), Args<Table>(std::vector<std::string>(argv + 1, argv + argc)));
}

} // namespace detent_cli

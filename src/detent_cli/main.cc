// The process's one main (docs/mechanisms/operator-input-freeze.md, "Args"), compiled once, with no
// image's text or definition (src/CMakeLists.txt's detent_cli_main): it hands the process's Argv to the
// image's program. A program's own main is a duplicate symbol, and the import list's `defines main`
// names this object in every image.
#include "main.hh"

int main(int argc, char** argv) { return detent_cli::program(detent_cli::Argv(argc, argv)); }

// The process's one main (docs/mechanisms/operator-input-freeze.md, "Args"): every image links this
// object whole, so a program's own main is a duplicate symbol at link time.
#include "main.hh"

int main(int argc, char** argv) { return detent_cli::program(detent_cli::Argv(argc, argv)); }

// The process's one main (docs/mechanisms/operator-input-freeze.md, "Args"), compiled into each image by
// detent_cli_main (src/CMakeLists.txt): it starts the image's table, DETENT_IMAGE_TABLE, with the
// configure, run and refuse of its namespace, DETENT_IMAGE, from the process part of the image's
// main.cc, DETENT_IMAGE_SOURCE. A program's own main is a duplicate symbol, and the import list's
// `defines main` names this object in each image. A4's dumper prints the same table for the image's role.
#include "main.hh"

#define DETENT_PROCESS_SETTINGS_ONLY 1
#include DETENT_IMAGE_SOURCE

int main(int argc, char** argv) {
	return detent_cli::start<DETENT_IMAGE_TABLE>(detent_cli::Argv(argc, argv), DETENT_IMAGE::configure,
		DETENT_IMAGE::run, DETENT_IMAGE::refuse);
}

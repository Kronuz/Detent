# shellcheck shell=bash
# scratch_root NAME: a new private directory ./.scratch/NAME.XXXXXX, printed by its physical path
# (`pwd -P`), the name the programs' own resolution (getcwd, absolute()) gives it. Every harness root
# in tests/release comes from here: a logical $PWD through a symlink is a second name a shipped binary
# refuses (`detent_open: untrusted`) or prints resolved. An exported CDPATH is not searched. Sourced;
# no other side effect.
scratch_root() {
	local made
	mkdir -p .scratch && made=$(mktemp -d ".scratch/$1.XXXXXX") && (CDPATH='' cd "$made" && pwd -P)
}

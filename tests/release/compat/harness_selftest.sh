#!/usr/bin/env bash
# shellcheck source-path=SCRIPTDIR
# The release harness's own verdicts. A setup failure is never a kill: each script mutant.sh scores,
# run so its setup fails (no C compiler for launch.sh's recorder, a missing golden or binary, no
# logger sources, a carry edit that matches nothing), prints FAIL lines that are all setup ones, and
# fail_verdict (verdict.sh, mutant.sh's rule) reads any setup line as no verdict. scratch_root prints one physical path with CDPATH exported. With GOLDEN_DIR,
# CORPUS, DUMPER and BINDIR the scripts run whole; without them, the rule and scratch_root only.
#   harness_selftest.sh [GOLDEN_DIR CORPUS DUMPER BINDIR]
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/../services/scratch.sh"
. "$here/verdict.sh"
failures=0
fail() { echo "FAIL harness-selftest: $*"; failures=$((failures + 1)); }
pass() { echo "PASS harness-selftest: $*"; }
root=$(scratch_root harness-selftest)
trap 'rm -rf "$root"' EXIT

# scratch_root under an exported CDPATH that holds `.`: one line, a directory.
out=$(cd "$root" && CDPATH=. bash -c '. "$1" && scratch_root cdpath' bash "$here/../services/scratch.sh" 2>&1)
if [ "$(printf '%s\n' "$out" | wc -l | tr -d ' ')" = 1 ] && [ -d "$out" ]; then
	pass "scratch_root with CDPATH=. prints one directory"
else
	fail "scratch_root with CDPATH=. printed: $(printf '%s' "$out" | tr '\n' '|')"
fi

# fail_verdict on outputs whose verdict is known.
verdict_case() { # WHAT EXPECTED OUTPUT
	local got
	got=$(printf '%s\n' "$3" | fail_verdict)
	if [ "$got" = "$2" ]; then pass "fail_verdict: $1: $got"; else fail "fail_verdict: $1: '$got', expected '$2'"; fi
}
verdict_case "a value line" "named FAIL operator: a value" "PASS x
FAIL operator: a value"
verdict_case "a setup line after a value line" "setup FAIL launch: setup: no recorder" "FAIL operator: a value
FAIL launch: setup: no recorder"
verdict_case "a setup line with no leg" "setup FAIL setup: no recorder" "FAIL setup: no recorder"
verdict_case "an indented FAIL line" none "  FAIL launch: a value
PASS x"
verdict_case "no FAIL line" none "PASS x"

# SCRIPT run in ROOT with its setup failing: exits nonzero, prints FAIL lines, each a setup one.
setup_only() { # WHAT ENV... -- SCRIPT ARGS...
	local what=$1 out status=0 lines other envs=()
	shift
	while [ "$1" != -- ]; do envs+=("$1") && shift; done
	shift
	out=$(cd "$root" && env ${envs[@]+"${envs[@]}"} bash "$@" 2>&1) || status=$?
	lines=$(printf '%s\n' "$out" | grep '^FAIL' || true)
	other=$(printf '%s\n' "$lines" | grep -v -E "$SETUP_LINE" || true)
	if [ "$status" = 0 ] || [ -z "$lines" ] || [ -n "$other" ]; then
		fail "$what: exit $status; its FAIL lines must all be setup ones; not: ${other:-(none printed)}"
		printf '%s\n' "$lines" | head -n 6 | sed 's/^/  | /'
	elif [ "$(printf '%s\n' "$out" | fail_verdict | cut -d' ' -f1)" != setup ]; then
		fail "$what: fail_verdict does not read setup: $(printf '%s\n' "$out" | fail_verdict)"
	else
		pass "$what: exit $status, only setup lines ($(printf '%s\n' "$lines" | head -n 1))"
	fi
}
if [ $# -ge 4 ]; then
	golden=$1 corpus=$2 dumper=$3 bin=$4
	# shellcheck disable=SC2016 # the wrapper's own $0 and $@
	printf '#!/bin/sh\n# cc for its first call only\n[ ! -e "$0.used" ] || exit 1\n: >"$0.used"\nexec cc "$@"\n' >"$root/cc-once"
	chmod 0755 "$root/cc-once"
	setup_only "launch.sh without a C compiler" CC=false -- "$here/launch.sh" "$bin" "$golden/operator/detent-launch.txt"
	setup_only "operator.sh's first launch without a C compiler" CC=false -- "$here/operator.sh" "$bin" "$golden/operator"
	setup_only "operator.sh's launch beside the store without a C compiler" CC="$root/cc-once" -- \
		"$here/operator.sh" "$bin" "$golden/operator"
	[ -e "$root/cc-once.used" ] || fail "operator.sh's first launch did not compile with cc-once"
	setup_only "config_selftest.sh's launch cases without a C compiler" CC=false -- "$here/config_selftest.sh" "$corpus" \
		"$golden/config-effective.txt" "$dumper" "$bin"
	setup_only "config_selftest.sh with a missing golden" -- "$here/config_selftest.sh" "$corpus" "$root/absent.txt"
	cp -R "$corpus" "$root/corpus-noop"
	sed -i.bak 's/"keys": 500000, /"keys":  500000, /' "$root/corpus-noop/detent-authority.json"
	rm "$root/corpus-noop/detent-authority.json.bak"
	setup_only "config_selftest.sh with a carry edit that matches nothing" -- "$here/config_selftest.sh" \
		"$root/corpus-noop" "$golden/config-effective.txt"
	for sources in "" "$root/absent" "$here/mutants"; do
		setup_only "config_dump.sh with LOGGER_SOURCES='${sources#"$root"/}'" "LOGGER_SOURCES=$sources" -- \
			"$here/config_dump.sh" "$dumper" "$corpus" "$golden/config-effective.txt"
	done
	mkdir "$root/empty-bin"
	setup_only "cli_flags.sh without binaries" -- "$here/cli_flags.sh" "$golden/cli" "$root/empty-bin"
fi
[ "$failures" = 0 ] || { echo "harness-selftest: $failures checks failed"; exit 1; }
pass "a setup failure is no verdict"

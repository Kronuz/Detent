#!/usr/bin/env bash
# config_dump.py's own checks, without a dumper: `carry` refuses a later corpus that drops a row, an
# exclusion or a key of release 1's, changes a row's inputs, or adds a key to a minimal/ file. With
# `dumper DUMPER`: the dumper links no user-database reader (D4: only Host::live resolves accounts,
# and no object of the dumper holds it) and starts no process (the launch is launch.sh's record of the
# shipped detent), and each role refuses to run without RELEASE_DUMP_ROOT. With DUMPER and BINDIR beside
# CORPUS GOLDEN: from a start directory reached through a symlink, the golden check (config_dump.sh) and
# the launch cases (launch.sh, GOLDEN's operator/detent-launch.txt) still pass: every harness root is
# its physical path (scratch_root).
#   config_selftest.sh CORPUS GOLDEN [DUMPER BINDIR] | config_selftest.sh dumper DUMPER
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/../services/scratch.sh"
python=${PYTHON:-python3}
failures=0
fail() { echo "FAIL config-selftest: $*"; failures=$((failures + 1)); }
pass() { echo "PASS config-selftest: $*"; }

if [ "${1:-}" = dumper ]; then
	dumper=${2:?usage: config_selftest.sh dumper DUMPER}
	[ -x "$dumper" ] || { echo "FAIL config-selftest: setup: $dumper is missing"; exit 1; }
	imports=$(nm -u "$dumper") || { echo "FAIL config-selftest: setup: nm -u $dumper"; exit 1; }
	found=$(printf '%s\n' "$imports" | grep -E 'getpw|getgr' || true)
	found="$found $(printf '%s\n' "$imports" | awk '{print $NF}' | grep -E '^_?(fork|vfork|execv[a-z]*|posix_spawn[a-z]*)(@|$)' || true)"
	[ -z "${found// /}" ] || { echo "FAIL config-selftest: the dumper imports $(echo $found)"; exit 1; }
	pass "the dumper imports no getpw*, getgr*, fork, execv* or posix_spawn* ($(printf '%s\n' "$imports" | wc -l | tr -d ' ') imports)"
	# Each role's dump refuses to run without its root: a host root `/` would read the host's files.
	for role in authority relay agent get managed; do
		status=0
		out=$(env -u RELEASE_DUMP_ROOT "$dumper" "$role" - 2>&1) || status=$?
		if [ "$status" = 1 ] && printf '%s\n' "$out" | grep -qF "release_config_dump $role: RELEASE_DUMP_ROOT is unset"; then
			pass "$role refuses an unset RELEASE_DUMP_ROOT"
		else
			fail "$role without RELEASE_DUMP_ROOT: exit $status: $out"
		fi
	done
	[ "$failures" = 0 ] || exit 1
	exit 0
fi
corpus=$(cd "${1:?usage: config_selftest.sh CORPUS GOLDEN [DUMPER BINDIR]}" && pwd)
golden=${2:?usage: config_selftest.sh CORPUS GOLDEN [DUMPER BINDIR]}
dumper=${3:-} bin=${4:-}
[ -f "$golden" ] || fail "setup: $golden is missing"

scratch=$(scratch_root config-selftest)
trap 'rm -rf "$scratch"' EXIT
carry_case() { # NAME EXPECTED EDIT...: a copy of CORPUS with EDIT run in it; EXPECTED pass or a FAIL text
	local name=$1 expected=$2 out status=0
	shift 2
	rm -rf "$scratch/head" && cp -R "$corpus" "$scratch/head"
	(cd "$scratch/head" && "$@")
	find "$scratch/head" -name '*.bak' -exec rm -f {} +
	# An EDIT other than `true` must change the copy: one that matches nothing in CORPUS is a setup failure.
	if [ "$1" != true ] && diff -r -q "$corpus" "$scratch/head" >/dev/null; then
		echo "FAIL config-selftest: setup: carry $name: the edit changes nothing in $corpus"
		failures=$((failures + 1))
		return
	fi
	out=$("$python" -I "$here/config_dump.py" carry "$corpus" "$scratch/head") || status=$?
	if [ "$expected" = pass ]; then
		[ "$status" = 0 ] && pass "carry $name" || fail "carry $name: $out"
	elif [ "$status" != 0 ] && printf '%s\n' "$out" | grep -qF -- "$expected"; then
		pass "carry $name: refused ($expected)"
	else
		fail "carry $name: expected a refusal naming '$expected', got exit $status: $out"
	fi
}
drop() { grep -v -- "$1" inputs.txt >inputs.new && mv inputs.new inputs.txt; }
add_row() { printf '%s\n' 'authority/new | full/detent-authority.json | --port 40031 | process.port | x' >>inputs.txt; }
carry_case unchanged pass true
carry_case "a row added" pass add_row
carry_case "the TMPDIR rows dropped" "row authority/env:TMPDIR" drop '/env:TMPDIR |'
carry_case "an exclusion dropped" "exclude get flag --hash" drop '^exclude get flag --hash:'
carry_case "a row's input changed" "row authority/--port changed" sed -i.bak 's/^authority\/--port | \(.*\) | --port 40022 |/authority\/--port | \1 | --port 40025 |/' inputs.txt
carry_case "a corpus key dropped" "lost key application_limits.keys" sed -i.bak 's/"keys": 500000, //' detent-authority.json
carry_case "a minimal/ key added" "minimal/detent-relay.json gained key mirror.interval_ms" sed -i.bak \
	's/"mirror": {/"mirror": { "interval_ms": 250,/' minimal/detent-relay.json
[ "$failures" = 0 ] || { echo "config-selftest: $failures checks failed"; exit 1; }
pass "carry"
if [ -n "$dumper" ]; then
	mkdir "$scratch/real"
	ln -s real "$scratch/link"
	symlinked() { # WHAT SCRIPT ARGS...: SCRIPT run from $scratch/link passes; else its own FAIL lines
		local what=$1 out status=0
		shift
		out=$(cd "$scratch/link" && bash "$@" 2>&1) || status=$?
		if [ "$status" = 0 ]; then
			pass "$what from the symlinked start directory $scratch/link"
		else
			echo "config-selftest: $what from the symlinked start directory $scratch/link: exit $status"
			printf '%s\n' "$out" | grep -E '^FAIL' || printf '%s\n' "$out" | tail -n 5 | sed 's/^/  /'
			failures=$((failures + 1))
		fi
	}
	symlinked "the golden check" "$here/config_dump.sh" "$dumper" "$corpus" "$golden"
	symlinked "the launch cases" "$here/launch.sh" "${bin:?usage: config_selftest.sh CORPUS GOLDEN DUMPER BINDIR}" \
		"$(dirname "$golden")/operator/detent-launch.txt"
	[ "$failures" = 0 ] || { echo "config-selftest: $failures checks failed"; exit 1; }
fi

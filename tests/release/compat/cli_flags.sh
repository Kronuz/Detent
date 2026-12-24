#!/usr/bin/env bash
# D5's CLI rule (D210): a release may add flags and never removes or renames one. For each of detent,
# detent-agent, detent-authority and detent-relay: every flag PREV's --help names, HEAD's --help names
# too; both print one --version line "<binary> <MAJOR.MINOR.PATCH> (<commit>)" and exit 0; and the
# exit codes of --help, -h (and detent's `help`), an unknown flag and --status with no daemon are PREV's.
#   cli_flags.sh PREV HEAD_BINDIR     PREV: a directory of binaries, or of a release's goldens
#   cli_flags.sh --record GOLDEN_DIR BINDIR   writes BINDIR's goldens: <binary>.flags, <binary>.exits
# Bash 3.2 compatible. Prints PASS or FAIL lines; exits 1 on any FAIL.
set -uo pipefail
. "$(dirname "${BASH_SOURCE[0]}")/../services/scratch.sh"
binaries='detent detent-agent detent-authority detent-relay'
record=
if [ "${1:-}" = --record ]; then
	record=$(mkdir -p "${2:?usage: cli_flags.sh --record GOLDEN_DIR BINDIR}" && cd "$2" && pwd)
	shift 2
	set -- "${1:?usage: cli_flags.sh --record GOLDEN_DIR BINDIR}" "$1"
fi
prev=$(cd "${1:?usage: cli_flags.sh PREV HEAD_BINDIR}" && pwd)
head=$(cd "${2:?usage: cli_flags.sh PREV HEAD_BINDIR}" && pwd)
golden=0
[ ! -f "$prev/detent.flags" ] || golden=1
failures=0
fail() { printf 'FAIL cli: %s\n' "$*"; failures=$((failures + 1)); }
pass() { printf 'PASS cli: %s\n' "$*"; }

scratch=$(scratch_root cli-flags)
trap 'rm -rf "$scratch"' EXIT

flags() { # BINARY: the flags its --help names, one per line, sorted
	"$1" --help 2>/dev/null | grep -oE -- '(^|[^A-Za-z0-9_-])--?[A-Za-z][A-Za-z0-9-]*' |
		sed -E 's/^[^-]*//' | sort -u
}

exit_of() { # BINARY ARGS...: the exit status, with HOME and XDG_CONFIG_HOME in the scratch directory
	HOME=$scratch XDG_CONFIG_HOME=$scratch/config "$@" >/dev/null 2>&1 </dev/null
	echo $?
}

version_line() { # BINARY NAME
	local out status lines
	out=$("$1" --version 2>&1)
	status=$?
	lines=$(printf '%s\n' "$out" | wc -l | tr -d ' ')
	if [ "$status" = 0 ] && [ "$lines" = 1 ] &&
		printf '%s\n' "$out" | grep -Eq "^$2 [0-9]+\.[0-9]+\.[0-9]+ \([0-9a-f]{7,40}\)\$"; then
		pass "$1 --version: $out"
	else
		fail "$1 --version exited $status with '$out', not one line '$2 <MAJOR.MINOR.PATCH> (<commit>)'"
	fi
}

cases_of() { # BINARY: the exit-code cases, one per line
	printf '%s\n' --help -h --no-such-flag
	if [ "$1" = detent ]; then printf '%s\n' help; else printf '%s\n' --status; fi
}
if [ -n "$record" ]; then
	for binary in $binaries; do
		flags "$head/$binary" >"$record/$binary.flags"
		: >"$record/$binary.exits"
		for args in $(cases_of "$binary"); do
			printf '%s %s\n' "$args" "$(exit_of "$head/$binary" $args)" >>"$record/$binary.exits"
		done
		pass "recorded $record/$binary.flags ($(wc -l <"$record/$binary.flags" | tr -d ' ') flags) and $binary.exits"
	done
	exit 0
fi
prev_exit() { # BINARY ARGS: PREV's exit status for ARGS
	if [ "$golden" = 1 ]; then
		sed -n "s/^$2 //p" "$prev/$1.exits"
	else
		exit_of "$prev/$1" $2
	fi
}

for binary in $binaries; do
	[ -x "$head/$binary" ] || { fail "setup: $head/$binary is missing"; continue; }
	if [ "$golden" = 1 ]; then
		[ -f "$prev/$binary.flags" ] || { fail "setup: $prev/$binary.flags is missing"; continue; }
		cp "$prev/$binary.flags" "$scratch/$binary.prev"
	else
		[ -x "$prev/$binary" ] || { fail "setup: $prev/$binary is missing"; continue; }
		flags "$prev/$binary" >"$scratch/$binary.prev"
	fi
	flags "$head/$binary" >"$scratch/$binary.head"
	count=$(wc -l <"$scratch/$binary.prev" | tr -d ' ')
	[ "$count" -gt 0 ] || fail "$binary: PREV's --help names no flag"
	missing=$(comm -23 "$scratch/$binary.prev" "$scratch/$binary.head" | tr '\n' ' ')
	if [ -n "$missing" ]; then
		fail "$binary: HEAD's --help drops PREV's flags: $missing"
	else
		pass "$binary: PREV's $count flags are a subset of HEAD's $(wc -l <"$scratch/$binary.head" | tr -d ' ')"
	fi
	[ "$golden" = 1 ] || [ "$prev" = "$head" ] || version_line "$prev/$binary" "$binary"
	version_line "$head/$binary" "$binary"
	for args in $(cases_of "$binary"); do
		before=$(prev_exit "$binary" "$args")
		after=$(exit_of "$head/$binary" $args)
		if [ "$before" = "$after" ]; then
			pass "$binary $args exits $after, as PREV's"
		else
			fail "$binary $args exits $after; PREV's exits $before"
		fi
	done
	[ "$(exit_of "$head/$binary" --help)" = 0 ] || fail "$binary --help does not exit 0"
done

if [ "$failures" -ne 0 ]; then
	printf 'cli: %d checks failed\n' "$failures"
	exit 1
fi
pass "CLI flags, --version and exit codes hold PREV's"

#!/usr/bin/env bash
# D5's CLI rule (D210): a release may add flags and never removes or renames one. For each of detent,
# detent-agent, detent-authority and detent-relay: every flag PREV's --help names, HEAD's --help names
# too; both print one --version line "<binary> <MAJOR.MINOR.PATCH> (<commit>)" and exit 0; and the
# exit codes of --help, an unknown flag and --status with no daemon are PREV's.
#   cli_flags.sh PREV_BINDIR HEAD_BINDIR
# Bash 3.2 compatible. Prints PASS or FAIL lines; exits 1 on any FAIL.
set -uo pipefail
prev=$(cd "${1:?usage: cli_flags.sh PREV_BINDIR HEAD_BINDIR}" && pwd)
head=$(cd "${2:?usage: cli_flags.sh PREV_BINDIR HEAD_BINDIR}" && pwd)
failures=0
fail() { printf 'FAIL cli: %s\n' "$*"; failures=$((failures + 1)); }
pass() { printf 'PASS cli: %s\n' "$*"; }

mkdir -p .scratch
scratch=$(mktemp -d "$PWD/.scratch/cli-flags.XXXXXX")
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

for binary in detent detent-agent detent-authority detent-relay; do
	for dir in "$prev" "$head"; do
		[ -x "$dir/$binary" ] || { fail "$dir/$binary is missing"; continue 2; }
	done
	flags "$prev/$binary" >"$scratch/$binary.prev"
	flags "$head/$binary" >"$scratch/$binary.head"
	count=$(wc -l <"$scratch/$binary.prev" | tr -d ' ')
	[ "$count" -gt 0 ] || fail "$binary: PREV's --help names no flag"
	missing=$(comm -23 "$scratch/$binary.prev" "$scratch/$binary.head" | tr '\n' ' ')
	if [ -n "$missing" ]; then
		fail "$binary: HEAD's --help drops PREV's flags: $missing"
	else
		pass "$binary: PREV's $count flags are a subset of HEAD's $(wc -l <"$scratch/$binary.head" | tr -d ' ')"
	fi
	version_line "$prev/$binary" "$binary"
	[ "$prev" = "$head" ] || version_line "$head/$binary" "$binary"
	cases='--help|--no-such-flag'
	[ "$binary" = detent ] || cases="$cases|--status"
	old_ifs=$IFS
	IFS='|'
	for args in $cases; do
		IFS=$old_ifs
		before=$(exit_of "$prev/$binary" $args)
		after=$(exit_of "$head/$binary" $args)
		if [ "$before" = "$after" ]; then
			pass "$binary $args exits $after, as PREV's"
		else
			fail "$binary $args exits $after; PREV's exits $before"
		fi
	done
	IFS=$old_ifs
	[ "$(exit_of "$head/$binary" --help)" = 0 ] || fail "$binary --help does not exit 0"
done

if [ "$failures" -ne 0 ]; then
	printf 'FAIL cli: %d checks\n' "$failures"
	exit 1
fi
pass "CLI flags, --version and exit codes hold PREV's"

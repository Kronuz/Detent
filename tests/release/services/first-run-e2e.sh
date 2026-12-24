#!/usr/bin/env bash
# The first run as a user types it: the commands on stdin (each indented line `detent...`, as the
# formula's caveats print them; the prose lines are not indented) run in order, as the caller (never root), in HOME with no XDG_*
# variable, PREFIX/bin first on PATH. Every command exits 0, the last prints EXPECTED, and the
# authority founded HOME's state directory. Then it stops the authority and the agent the run
# started. One PASS or FAIL line per check, each command's output after it; exit 1 on a FAIL, 2 on
# a setup error.
#   first-run-e2e.sh PREFIX HOME EXPECTED < COMMANDS
set -uo pipefail
test $# -eq 3 || { echo "setup: usage: $0 PREFIX HOME EXPECTED < COMMANDS"; exit 2; }
prefix=$1 home=$2 expected=$3
status=0
pass() { echo "PASS $*"; }
fail() { echo "FAIL $*"; status=1; }
[ "$(id -u)" != 0 ] || { echo "setup: the first run is a user's, not root's"; exit 2; }
mkdir -p "$home/tmp" || { echo "setup: $home"; exit 2; }
case $(uname -s) in
Darwin) state="$home/Library/Application Support/Detent/state" ;;
*) state="$home/.local/state/detent" ;;
esac

commands=()
while IFS= read -r line; do
	command=${line#"${line%%[![:space:]]*}"}
	[ "$command" != "$line" ] || continue
	case $command in detent-* | "detent "*) commands+=("$command") ;; esac
done
[ ${#commands[@]} -gt 0 ] || { echo "setup: no command on stdin"; exit 2; }

user() { env -i HOME="$home" PATH="$prefix/bin:/usr/bin:/bin" TMPDIR="$home/tmp" LANG=C "$@"; }
bounded() { # SECONDS CMD...: CMD, killed after SECONDS
	local seconds=$1 pid watchdog rc
	shift
	"$@" &
	pid=$!
	(sleep "$seconds" && kill "$pid") >/dev/null 2>&1 &
	watchdog=$!
	wait "$pid"
	rc=$?
	kill "$watchdog" 2>/dev/null
	wait "$watchdog" 2>/dev/null
	return "$rc"
}

# Output goes to a file: a daemon the command starts may keep a pipe open.
for command in "${commands[@]}"; do
	bounded 120 user bash -c "$command" >"$home/out" 2>&1 </dev/null
	rc=$?
	if [ "$rc" = 0 ]; then pass "$command"; else fail "$command exits $rc"; fi
	sed 's/^/    /' "$home/out"
done
last=$(tail -n 1 "$home/out")
if [ "$last" = "$expected" ]; then pass "the last command prints $expected"; else fail "the last command prints '$last', expected '$expected'"; fi
if [ -f "$state/founded/managed.json" ] && [ -f "$state/founded/producer.json" ]; then
	pass "founded $state/founded"
else
	fail "no $state/founded/managed.json and producer.json"
fi

for program in detent-agent detent-authority; do
	pid=$(user "$prefix/bin/$program" --status 2>/dev/null | sed -n 's/^running (pid \([0-9]*\)).*/\1/p')
	[ -n "$pid" ] || continue
	kill "$pid" 2>/dev/null
	for _ in $(seq 100); do kill -0 "$pid" 2>/dev/null || break; sleep 0.1; done
	kill -0 "$pid" 2>/dev/null && fail "$program (pid $pid) still runs 10 s after SIGTERM"
done
exit $status

#!/usr/bin/env bash
# shellcheck source-path=SCRIPTDIR
# The release checks reject what they claim to: each case runs a check against a fixture that
# violates it and passes only when the check prints FAIL. A "control" case runs the same fixture
# without the violation and must pass, so a check that fails everything does not pass here.
#   checks_test.sh   (run from anywhere; needs bash, git and a POSIX userland, not root)
#   lifecycle.sh (rc.d adapters, a fake daemon under a fake supervisor):
#     N1 SIGTERM must end in the daemon's own shutdown line
#     N2 directories are re-checked after the manager restart and after the crash restart
#     N3 the crash restart's residency reads only lines the new process wrote
#   check_routes.sh: N7 a split prefix.   smoke-test.sh: N8 a missing ldd.
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
repository=$(cd "$here/../../.." && pwd)
cd "$repository"
. "$here/scratch.sh"
T=$(scratch_root checks-test)
trap 'pkill -f "$T/" 2>/dev/null; rm -rf "$T"' EXIT
failed=0

expect() { # WHAT PATTERN OUTPUT: OUTPUT carries the check's FAIL line matching PATTERN
	if grep -q "^FAIL.*$2" <<<"$3"; then echo "PASS $1"; else echo "FAIL checks_test: $1: no FAIL matching '$2' in: $3"; failed=1; fi
}
expect_pass() { # WHAT OUTPUT: no FAIL line
	if grep -q '^FAIL' <<<"$2"; then echo "FAIL checks_test: $1 (control): $2"; failed=1; else echo "PASS $1"; fi
}

# --- lifecycle.sh -------------------------------------------------------------------------------

cat >"$T/daemon.sh" <<'DAEMON'
#!/usr/bin/env bash
# daemon.sh DIR NAME: MODE=drain logs its shutdown line on SIGTERM; otherwise SIGTERM kills it.
echo $$ >"$1/pid"
[ -z "${RESIDENCY:-}" ] || echo 'residency on: 4096 bytes in 3 files wired, 0 skipped' >>"$1/logs/$2.log"
[ "${MODE:-}" != drain ] || trap 'echo "$SHUTDOWN" >>"$1/logs/$2.log"; exit 0' TERM
while :; do sleep 0.1; done
DAEMON
cat >"$T/supervisor.sh" <<'SUPERVISOR'
#!/usr/bin/env bash
# supervisor.sh DIR NAME: runs the daemon again a second after each exit, as daemon(8) -r does.
while :; do bash "$1/daemon.sh" "$1" "$2"; sleep 1; done
SUPERVISOR

# The fake daemon NAME running under the fake supervisor, with the fixture's logs and pid in $T.
fake_up() { # NAME [VAR=VALUE...]
	local name=$1
	shift
	mkdir -p "$T/logs"
	rm -f "$T/pid"
	: >"$T/logs/$name.log"
	env "$@" bash "$T/supervisor.sh" "$T" "$name" >/dev/null 2>&1 &
	until [ -s "$T/pid" ]; do sleep 0.1; done
}
fake_down() { pkill -f "$T/" 2>/dev/null; sleep 0.3; rm -f "$T/pid"; }

# lifecycle.sh's functions under the rc.d adapters; the fixture replaces what touches a host.
lifecycle_fixture() { # NAME: sources lifecycle.sh with the rc.d paths in $T
	LIFECYCLE_SOURCE_ONLY=1 . "$here/lifecycle.sh" rcd "$1"
	LOGS=$T/logs RUNTIME=$T/run STATE=$T/state AGENT_STATE=$T/agent-state
	ACCOUNT=$(id -un)
	READY_SECONDS=3
	STOP_SECONDS=10
	pid_of() { local pid; pid=$(cat "$T/pid" 2>/dev/null) || true; if [ -n "$pid" ] && kill -0 "$pid" 2>/dev/null; then printf '%s' "$pid"; fi; }
	daemon_log_file() { printf '%s/logs/%s.log' "$T" "$1"; }
	await_ready() { :; }
	check_status() { :; }
	mkdir -p "$RUNTIME" "$STATE/authority" "$AGENT_STATE" "$LOGS"
	touch "$RUNTIME/agent.pid"
	chmod 755 "$RUNTIME" "$AGENT_STATE"
	chmod 644 "$RUNTIME/agent.pid"
	chmod 700 "$STATE" "$STATE/authority"
	chmod 750 "$LOGS"
}

# N1: the SIGTERM step.
sigterm_case() { # MODE
	(
		lifecycle_fixture authority
		trap '' ERR
		fake_up authority MODE="$1" SHUTDOWN='detent-authority: shutting down'
		sigterm authority
	) 2>&1
}
expect_pass "N1 control: a daemon that logs its shutdown line passes the SIGTERM step" "$(sigterm_case drain)"
fake_down
expect "N1: a daemon killed by SIGTERM's default action fails the SIGTERM step" "logs 'detent-authority: shutting down'" "$(sigterm_case die)"
fake_down

# N2: directories after the manager restart and after the crash restart.
restart_case() { # BREAK: the step that removes a directory, or none
	(
		lifecycle_fixture authority
		trap '' ERR
		if [ "$1" = restart ]; then start() { rm -rf "$STATE/authority"; }; else start() { :; }; fi
		restarted_by_manager authority
	) 2>&1
}
expect_pass "N2 control: directories intact after the manager restart pass" "$(restart_case none)"
expect "N2: a directory missing after the manager restart fails" "directories: $T/state/authority is missing" "$(restart_case restart)"
crash_case() { # BREAK: crash, or none
	(
		lifecycle_fixture authority
		trap '' ERR
		fake_up authority
		if [ "$1" = crash ]; then await_ready() { rm -rf "$STATE/authority"; }; fi
		crash_restart authority
	) 2>&1
}
expect_pass "N2 control: directories intact after the crash restart pass" "$(crash_case none)"
fake_down
expect "N2: a directory missing after the crash restart fails" "directories: $T/state/authority is missing" "$(crash_case crash)"
fake_down

# N3: the old process writes a residency line after the mark a pre-kill reading would take; the new
# process writes none, so its residency check must not read the old one's.
stale_case() { # NEW_RESIDENCY: set when the new process writes its own line
	(
		lifecycle_fixture agent
		trap '' ERR
		fake_up agent
		kill() { if [ "${1:-}" = -KILL ]; then echo 'residency on: 4096 bytes in 3 files wired, 0 skipped' >>"$T/logs/agent.log"; fi; builtin kill "$@"; }
		if [ -n "$1" ]; then (sleep 0.5; echo 'residency on: 4096 bytes in 3 files wired, 0 skipped' >>"$T/logs/agent.log") & fi
		crash_restart agent
		check_residency daemon_log agent "$(pid_of agent)" "$CRASH_MARK"
	) 2>&1
}
expect_pass "N3 control: a residency line the new process wrote passes" "$(stale_case 1)"
fake_down
expect "N3: a residency line the killed process wrote is not the new process's" "residency: the agent logs no residency line" "$(stale_case '')"
fake_down

# --- check_routes.sh (N7) -----------------------------------------------------------------------

routes_case() { # BODY: a repository whose scripts hold BODY
	local r="$T/routes"
	rm -rf "$r"
	mkdir -p "$r/tests/release/services"
	git -C "$r" init -q
	printf "ROUTES='open=/v2/open'\n" >"$r/tests/release/services/lib.sh"
	printf '%s\n' "$1" >"$r/tests/release/services/leg.sh"
	git -C "$r" add -A
	"$here/check_routes.sh" "$r" 2>&1 || true
}
expect_pass "N7 control: a script with no route prefix passes" "$(routes_case 'echo hi')"
# shellcheck disable=SC2016 # the fixture holds a literal $P
expect "N7: a split prefix (P=/v2, then \"\$P/open\") fails" "route literal" "$(routes_case 'P=/v2
curl "$P/open"')"
expect "N7: a quoted prefix fails" "route literal" "$(routes_case 'P="/v2"')"

# --- smoke-test.sh (N8) -------------------------------------------------------------------------

smoke_bin="$T/smoke-bin"
mkdir -p "$smoke_bin"
for tool in tr grep sleep; do ln -s "$(command -v $tool)" "$smoke_bin/$tool"; done
for stub in dnf id; do printf '#!/bin/sh\nexit 0\n' >"$smoke_bin/$stub"; done
cat >"$smoke_bin/rpm" <<'RPM'
#!/bin/sh
case $* in *'-qc'*) echo /etc/detent/x ;; *) echo detent-1.0.0-1.x86_64 ;; esac
RPM
cat >"$smoke_bin/stat" <<'STAT'
#!/bin/sh
case $* in *'%a %U:%G'*) echo '640 root:detent' ;; *) echo '755 root' ;; esac
STAT
chmod +x "$smoke_bin"/*
smoke_case() { # [ldd]: runs the script with ldd resolving or absent
	if [ "${1:-}" = ldd ]; then printf '#!/bin/sh\nexit 0\n' >"$smoke_bin/ldd"; chmod +x "$smoke_bin/ldd"; else rm -f "$smoke_bin/ldd"; fi
	PATH="$smoke_bin" "$(command -v sh)" "$repository/packaging/rpm/smoke-test.sh" /w/detent.rpm 2>&1 || true
}
expect "N8: a distribution without ldd fails the smoke test" "ldd is missing" "$(smoke_case)"
out=$(smoke_case ldd)
if grep -q 'ldd is missing' <<<"$out"; then echo "FAIL checks_test: N8 control: $out"; failed=1; else echo "PASS N8 control: with ldd the check passes ldd's presence"; fi

exit $failed

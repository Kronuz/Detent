#!/usr/bin/env bash
# --daemonize startup, every point it can end: a SIGTERM at each phase before ready reaches the parent as
# "stopped before startup completed", one after the ready decision is a clean stop, and a runtime failure
# reaches it as its cause, all well before the 30 s startup timeout. The leader wait's three exits are test_authority_leader_wait's.
# Usage: test_daemon_stop.sh DETENT_AUTHORITY STOP_HOOKED_TWIN
set -euo pipefail
binary=$1
hooked=$2
mkdir -p .scratch
root=$(mktemp -d "$PWD/.scratch/authority-stop.XXXXXX")
cleanup() {
    pkill -KILL -f "$root/" 2>/dev/null || true
    chmod -R u+rwx "$root" 2>/dev/null || true
    rm -rf "$root"
}
trap cleanup EXIT
source "$(dirname "$0")/../support/bound_port.sh"
identity='"cluster":"63000000000000000000000000000000","group":"67000000000000000000000000000000","epoch":"65000000000000000000000000000000"'
token=authority-test-token-000000000000000000000000
config() { # NAME [DATA]: a private authority configuration; its data directory is DATA's, by default its own
    printf '{%s,"directory":"%s-data","secrets":"%s-secrets.json"}\n' "$identity" "$root/${2:-$1}" "$1" > "$root/$1.json"
    printf '{"credentials":[{"token":"%s","producer":"writer","namespaces":["ns"]}]}\n' "$token" > "$root/$1-secrets.json"
    chmod 600 "$root/$1.json" "$root/$1-secrets.json"
}
# start NAME [pid]: --daemonize in the background; sets parent, daemon (the pid in the pidfile) once it
# listens, or with "pid" as soon as the pidfile has it (a lone voter elects itself within ms of listening).
start() {
    config "$1"
    "$binary" --config "$root/$1.json" --port 0 --runtime-dir "$root/$1-runtime" --reactors 1 --daemonize \
        > "$root/$1.out" 2> "$root/$1.err" &
    parent=$!
    if [[ "${2:-}" == pid ]]; then
        until [[ -s "$root/$1-runtime/detent-authority-0.pid" ]]; do kill -0 "$parent" 2>/dev/null || break; sleep 0.001; done
    else
        until [[ -e "$root/$1-runtime/detent-authority-0.log" ]]; do kill -0 "$parent" 2>/dev/null || break; sleep 0.02; done
        bound_port "$root/$1-runtime/detent-authority-0.log" "$parent" > /dev/null
    fi
    daemon=$(cat "$root/$1-runtime/detent-authority-0.pid")
}
# finish NAME: the parent's exit status, which must come well before the 30 s startup timeout.
finish() {
    local deadline=$((SECONDS + 20))
    while state=$(ps -o stat= -p "$parent" 2>/dev/null) && [[ -n "$state" && "$state" != Z* ]]; do
        if ((SECONDS >= deadline)); then echo "STARTUP: $1: the parent was still waiting after 20 s: $(cat "$root/$1.err")" >&2; exit 1; fi
        sleep 0.05
    done
    status=0; wait "$parent" || status=$?
}

# Each phase, exact: the twin sends itself SIGTERM there and, once its handlers exist, waits until the
# stop is requested. "fork" is before the handlers: the signal must stay pending until they take it.
# Every phase runs; each wrong one prints its line, then the test fails.
wrong=0
for phase in fork handlers pidfile service authority listening leader ready; do
    config "$phase"
    DETENT_AUTHORITY_STOP_AT=$phase "$hooked" --config "$root/$phase.json" --port 0 --runtime-dir "$root/$phase-runtime" \
        --reactors 1 --daemonize > "$root/$phase.out" 2> "$root/$phase.err" &
    parent=$!
    finish "$phase"
    log="$root/$phase-runtime/detent-authority-0.log"
    if ! grep -q "test hook: SIGTERM at $phase\$" "$log"; then
        echo "STARTUP: phase $phase: the hook never ran (status $status): $(cat "$root/$phase.err")" >&2; wrong=1; continue
    fi
    if [[ "$phase" != ready ]]; then
        if [[ "$status" == 0 ]] || ! grep -qx 'detent-authority: stopped before startup completed' "$root/$phase.err"; then
            echo "STARTUP: phase $phase: a SIGTERM was not reported as a stop (status $status): $(cat "$root/$phase.err")" >&2
            wrong=1
        fi
        continue
    fi
    if [[ "$status" != 0 ]]; then
        echo "STARTUP: phase ready: the parent did not report ready (status $status): $(cat "$root/$phase.err")" >&2; wrong=1; continue
    fi
    daemon=$(cat "$root/$phase-runtime/detent-authority-0.pid")
    deadline=$((SECONDS + 20))
    while kill -0 "$daemon" 2>/dev/null && ((SECONDS < deadline)); do sleep 0.02; done
    if kill -0 "$daemon" 2>/dev/null || ! grep -q 'detent-authority: shutting down' "$log"; then
        echo "STARTUP: phase ready: the daemon did not stop cleanly within 20 s" >&2; wrong=1
    fi
done
if ((wrong)); then exit 1; fi

# The shipped binary end to end: a SIGTERM right at the pidfile (held stopped until the signal is pending).
for ((attempt=1; attempt<=5; attempt++)); do
    start "stop$attempt" pid
    kill -STOP "$daemon"; kill -TERM "$daemon"; kill -CONT "$daemon"
    finish "stop$attempt"
    if [[ "$status" != 0 ]]; then break; fi
done
if ((attempt > 5)); then attempt=5; fi
if [[ "$status" == 0 ]] || ! grep -qx 'detent-authority: stopped before startup completed' "$root/stop$attempt.err"; then
    echo "STARTUP: a SIGTERM at the pidfile was not reported as a stop (status $status): $(cat "$root/stop$attempt.err")" >&2
    exit 1
fi

# A6: a runtime failure after admission and before a leader is reported to the parent with its cause. The
# node restarts on its own journal with the directory read-only: the journal opens, and the worker fences on
# its first write there (the manifest's rename), before it can elect itself.
start failure
finish failure
if [[ "$status" != 0 ]]; then echo "STARTUP: the first start failed (status $status): $(cat "$root/failure.err")" >&2; exit 1; fi
kill -TERM "$daemon"
deadline=$((SECONDS + 20))
while kill -0 "$daemon" 2>/dev/null; do
    if ((SECONDS >= deadline)); then echo "STARTUP: the first daemon was still running after 20 s" >&2; exit 1; fi
    sleep 0.02
done
chmod 500 "$root/failure-data"
config restart failure
"$binary" --config "$root/restart.json" --port 0 --runtime-dir "$root/restart-runtime" --reactors 1 --daemonize \
    > "$root/restart.out" 2> "$root/restart.err" &
parent=$!
finish restart
if [[ "$status" == 0 ]] || ! grep -q 'authority stopped before a leader was elected' "$root/restart.err"; then
    echo "STARTUP: a runtime failure did not reach the parent (status $status): $(cat "$root/restart.err")" >&2
    exit 1
fi
printf 'detent-authority --daemonize: a SIGTERM at every startup phase and a runtime failure in the leader wait are reported\n'

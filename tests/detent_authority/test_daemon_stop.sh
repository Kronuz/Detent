#!/usr/bin/env bash
# While --daemonize waits for the node's own leader, a SIGTERM must not signal ready to the parent,
# and a runtime failure must reach the parent as its cause, well before the 30 s startup timeout.
# The leader wait's three exits are test_authority_leader_wait's; this is the process end to end.
set -euo pipefail
binary=$1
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

# A6: a SIGTERM right at the pidfile (held stopped until the signal is pending) is not "ready".
for ((attempt=1; attempt<=5; attempt++)); do
    start "stop$attempt" pid
    kill -STOP "$daemon"; kill -TERM "$daemon"; kill -CONT "$daemon"
    finish "stop$attempt"
    if [[ "$status" != 0 ]]; then break; fi
done
if ((attempt > 5)); then attempt=5; fi
if [[ "$status" == 0 ]] || ! grep -q 'stopped before startup completed' "$root/stop$attempt.err"; then
    echo "STARTUP: --daemonize reported ready after a SIGTERM (status $status): $(cat "$root/stop$attempt.err")" >&2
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
printf 'detent-authority --daemonize: SIGTERM and a runtime failure during the leader wait are reported, not ready\n'

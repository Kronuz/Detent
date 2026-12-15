#!/usr/bin/env bash
# --daemonize startup, every point it can end: a SIGTERM at each phase before ready, and a SIGINT at the fork,
# reach the parent as "stopped before startup completed", one after the ready decision is a clean stop, and a
# storage failure before a leader reaches it with its cause, all well before the 30 s startup timeout. The
# leader wait's three exits are test_authority_leader_wait's.
# Usage: test_daemon_stop.sh DETENT_AUTHORITY STOP_HOOKED_TWIN PYTHON
set -euo pipefail
binary=$1
hooked=$2
python=$3
mkdir -p .scratch
root=$(mktemp -d "$PWD/.scratch/authority-stop.XXXXXX")
cleanup() {
    pkill -KILL -f "$root/" 2>/dev/null || true
    chmod -R u+rwx "$root" 2>/dev/null || true
    rm -rf "$root"
}
trap cleanup EXIT
source "$(dirname "$0")/../support/on_failure.sh"
source "$(dirname "$0")/../support/bound_port.sh"
identity='"cluster":"63000000000000000000000000000000","group":"67000000000000000000000000000000","epoch":"65000000000000000000000000000000"'
token=authority-test-token-000000000000000000000000
config() { # NAME [DATA [FIELDS]]: a private authority configuration; its data directory is DATA's, by default its own
    printf '{%s,"directory":"%s-data","secrets":"%s-secrets.json"%s}\n' "$identity" "$root/${2:-$1}" "$1" "${3:+,$3}" > "$root/$1.json"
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

# Each row, exact: the twin sends itself the signal at the phase and, once its handlers exist, waits until
# the stop is requested. "fork" is before the handlers: the signal must stay pending until they take it.
# The twin starts with SIGINT at its default action (a script's `&` starts it ignored), as from a terminal.
# Every row runs; each wrong one prints its line, then the test fails.
wrong=0
for row in fork handlers pidfile service authority listening leader ready fork:INT; do
    phase=${row%%:*}; signal=TERM; name=$phase; label="phase $phase"
    if [[ "$row" == *:* ]]; then signal=${row#*:}; name=$phase-$signal; label="phase $phase (SIG$signal)"; fi
    config "$name"
    DETENT_AUTHORITY_STOP_AT=$phase DETENT_AUTHORITY_STOP_SIGNAL=$signal "$python" -c \
        'import os, signal, sys; signal.signal(signal.SIGINT, signal.SIG_DFL); os.execv(sys.argv[1], sys.argv[1:])' \
        "$hooked" --config "$root/$name.json" --port 0 --runtime-dir "$root/$name-runtime" \
        --reactors 1 --daemonize > "$root/$name.out" 2> "$root/$name.err" &
    parent=$!
    finish "$name"
    log="$root/$name-runtime/detent-authority-0.log"
    # The parent may return before the hook writes its line (a wrong early ready): wait for it, bounded.
    hook="test hook: SIG$signal at $phase\$"
    deadline=$((SECONDS + 20))
    until grep -q "$hook" "$log" 2>/dev/null || ! pgrep -f "$root/$name.json" > /dev/null || ((SECONDS >= deadline)); do
        sleep 0.02
    done
    if ! grep -q "$hook" "$log" 2>/dev/null; then
        echo "STARTUP: $label: the hook never ran (status $status): $(cat "$root/$name.err")" >&2; wrong=1; continue
    fi
    if [[ "$phase" != ready ]]; then
        if [[ "$status" == 0 ]] || ! grep -qx 'detent-authority: stopped before startup completed' "$root/$name.err"; then
            echo "STARTUP: $label: a SIG$signal was not reported as a stop (status $status): $(cat "$root/$name.err")" >&2
            wrong=1
        fi
        continue
    fi
    if [[ "$status" != 0 ]]; then
        echo "STARTUP: $label: the parent did not report ready (status $status): $(cat "$root/$name.err")" >&2; wrong=1; continue
    fi
    daemon=$(cat "$root/$name-runtime/detent-authority-0.pid")
    deadline=$((SECONDS + 20))
    while kill -0 "$daemon" 2>/dev/null && ((SECONDS < deadline)); do sleep 0.02; done
    if kill -0 "$daemon" 2>/dev/null || ! grep -q 'detent-authority: shutting down' "$log"; then
        echo "STARTUP: $label: the daemon did not stop cleanly within 20 s" >&2; wrong=1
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

# A6: a storage failure before a leader is reported to the parent with its cause. The node restarts on its
# own journal with no file allowed past the journal's data file size (SIGXFSZ ignored, so such a write fails
# with EFBIG): the journal opens and recovers within that size, and the worker fences on its first append,
# the election's, which grows the file, before it can elect itself. A lone voter's election is due at once
# at its start, so that append runs beside the startup's replay: as the I/O falls, the replay's check reports
# the fence, or the leader wait once the node is admitted; each names the storage fence. The restart runs
# the fallback backend, whose worker thread the limit binds: FreeBSD's AIO daemons never see it.
start failure
finish failure
if [[ "$status" != 0 ]]; then echo "STARTUP: the first start failed (status $status): $(cat "$root/failure.err")" >&2; exit 1; fi
kill -TERM "$daemon"
deadline=$((SECONDS + 20))
while kill -0 "$daemon" 2>/dev/null; do
    if ((SECONDS >= deadline)); then echo "STARTUP: the first daemon was still running after 20 s" >&2; exit 1; fi
    sleep 0.02
done
# The journal's data file: journal-<16 hex> for a version 1 frontier, generation-<32 hex> for version 2.
shopt -s nullglob
data=("$root"/failure-data/journal-???????????????? "$root"/failure-data/generation-????????????????????????????????)
shopt -u nullglob
if ((${#data[@]} != 1)) || [[ ! -f "${data[0]}" ]]; then
    echo "STARTUP: the first start left ${#data[@]} journal data files: $(ls "$root/failure-data")" >&2; exit 1
fi
limit=$(wc -c < "${data[0]}")
config restart failure '"storage_backend":"fallback"'
"$python" -c 'import os, resource, signal, sys
signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
resource.setrlimit(resource.RLIMIT_FSIZE, (int(sys.argv[1]),) * 2)
os.execv(sys.argv[2], sys.argv[2:])' "$limit" \
    "$binary" --config "$root/restart.json" --port 0 --runtime-dir "$root/restart-runtime" --reactors 1 --daemonize \
    > "$root/restart.out" 2> "$root/restart.err" &
parent=$!
finish restart
fenced='storage fenced outside worker'
if [[ "$status" == 0 ]] || ! grep -qxE "detent-authority: authority (recovery application fenced|stopped before a leader was elected: authority worker fenced): $fenced" "$root/restart.err"; then
    echo "STARTUP: the election's failed append did not reach the parent with its cause (status $status): $(cat "$root/restart.err")" >&2
    exit 1
fi
printf 'detent-authority --daemonize: a SIGTERM at every startup phase, a SIGINT at the fork and a storage failure before a leader are reported\n'

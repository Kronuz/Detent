#!/usr/bin/env bash
set -euo pipefail
binary=$1
interpreter=$2
mkdir -p .scratch
root=$(mktemp -d "$PWD/.scratch/authority-daemon.XXXXXX")
pid=
cleanup() {
    if [[ -n "$pid" ]]; then kill "$pid" 2>/dev/null || true; wait "$pid" 2>/dev/null || true; fi
    rm -rf "$root"
}
trap cleanup EXIT
source "$(dirname "$0")/../support/on_failure.sh"
source "$(dirname "$0")/../support/bound_port.sh"
# The daemon binds port 0 and reports its port; a restart reuses it.
port=0
identity='"cluster":"63000000000000000000000000000000","group":"67000000000000000000000000000000","epoch":"65000000000000000000000000000000"'
token=authority-test-token-000000000000000000000000
printf '{%s,"directory":"data","secrets":"secrets.json"}\n' "$identity" > "$root/config.json"
printf '{"credentials":[{"token":"%s","producer":"writer","namespaces":["ns"]}]}\n' "$token" > "$root/secrets.json"
chmod 600 "$root/config.json" "$root/secrets.json"
start() {
    "$binary" --config "$root/config.json" --port "$port" --runtime-dir "$root/runtime" --reactors 1 > "$root/daemon.log" 2>&1 &
    pid=$!
    port=$(bound_port "$root/daemon.log" "$pid")
    for ((i=0;i<200;i++)); do
        if curl -fsS --max-time 1 "http://127.0.0.1:$port/health" > "$root/health.json" 2>/dev/null; then return; fi
        if ! kill -0 "$pid" 2>/dev/null; then cat "$root/daemon.log"; return 1; fi
        sleep 0.05
    done
    cat "$root/daemon.log"; return 1
}
post() {
    curl -fsS --max-time 10 -H "Authorization: Bearer $token" -H 'Content-Type: application/json' --data "$2" "http://127.0.0.1:$port$1"
}
# A secrets file with group or other access is refused, naming it, and the daemon exits nonzero.
chmod 640 "$root/secrets.json"
if "$binary" --config "$root/config.json" --port 0 --runtime-dir "$root/refused" --reactors 1 > "$root/refused.log" 2>&1; then
    echo "a group-readable secrets file was accepted" >&2; exit 1
fi
grep -q 'authority secrets: private configuration ownership, permissions or size' "$root/refused.log"
chmod 600 "$root/secrets.json"
# The descriptor budget (max_clients plus a reserve of 32, 4 a reactor and 4 a peer): an explicit --max-clients
# the open files limit cannot hold exits EX_CONFIG (78); the default shrinks to fit and says so.
(ulimit -n 100; exec "$binary" --config "$root/config.json" --port 0 --runtime-dir "$root/limit" --reactors 1 --max-clients 1024) > "$root/limit.log" 2>&1 &
pid=$!
for ((i=0;i<100;i++)); do kill -0 "$pid" 2>/dev/null || break; sleep 0.1; done
if kill -0 "$pid" 2>/dev/null; then
    echo "an unfittable --max-clients was not refused within 10 s: expected exit 78 (EX_CONFIG), the daemon is still running" >&2
    cat "$root/limit.log" >&2; exit 1
fi
status=0; wait "$pid" || status=$?; pid=
[[ $status -eq 78 ]] || { echo "an unfittable --max-clients exited $status, expected 78 (EX_CONFIG)" >&2; cat "$root/limit.log" >&2; exit 1; }
grep -q 'open files limit' "$root/limit.log" || { echo "the refusal does not name the open files limit" >&2; cat "$root/limit.log" >&2; exit 1; }
(ulimit -n 200; exec "$binary" --config "$root/config.json" --port 0 --runtime-dir "$root/shrink" --reactors 1) > "$root/shrink.log" 2>&1 &
pid=$!
bound_port "$root/shrink.log" "$pid" > /dev/null
for ((i=0;i<100;i++)); do grep -q 'max_clients lowered to 164' "$root/shrink.log" && break; sleep 0.1; done
grep -q 'max_clients lowered to 164' "$root/shrink.log" || { echo "the default --max-clients was not lowered to 164 under ulimit -n 200 (expected a warning, got none within 10 s)" >&2; cat "$root/shrink.log" >&2; exit 1; }
kill "$pid"; wait "$pid" || true; pid=
start
for ((i=0;i<200;i++)); do
    if post /open "{$identity,\"expected_generation\":0,\"nonce\":\"61000000000000000000000000000000\"}" > "$root/open.json" 2>/dev/null && grep -Eq '"status":"applied"' "$root/open.json"; then break; fi
    sleep 0.05
done
grep -Eq '"generation":1' "$root/open.json" # a founded authority's first session
generation=$(sed -nE 's/.*"generation":([0-9]+).*/\1/p' "$root/open.json") # the open's answer names it (D262)
transaction="{$identity,\"generation\":$generation,\"sequence\":1,\"namespace\":\"ns\",\"operations\":[{\"key\":\"ns:feature\",\"value\":{\"default\":42},\"expected_revision\":0,\"absent_namespace_revision\":0}]}"
post /transactions "$transaction" > "$root/ack.json"
grep -Eq '"status":"applied"' "$root/ack.json"
"$binary" --status --port "$port" --runtime-dir "$root/runtime" > "$root/status.txt"
grep -Eq 'authority|revision' "$root/status.txt"
kill -KILL "$pid"
wait "$pid" 2>/dev/null || true
pid=
start
for ((i=0;i<200;i++)); do
    if post /transactions "$transaction" > "$root/retry.json" 2>/dev/null && grep -Eq '"status":"applied"' "$root/retry.json"; then break; fi
    sleep 0.05
done
cmp "$root/ack.json" "$root/retry.json"
post /read "{$identity,\"namespace\":\"ns\",\"keys\":[\"ns:feature\"]}" > "$root/read.json"
grep -Eq '"default":42' "$root/read.json"
foreign=${identity/65000000000000000000000000000000/66000000000000000000000000000000}
code=$(curl -sS --max-time 10 -o "$root/foreign.json" -w '%{http_code}' -H "Authorization: Bearer $token" --data "{$foreign,\"generation\":$generation,\"sequence\":1,\"digest\":\"$(printf '%064d' 0)\"}" "http://127.0.0.1:$port/result")
[[ "$code" == 400 ]]
grep -q 'foreign request authority' "$root/foreign.json"
printf 'Authority daemon secrets mode, ACK, kill, recovery, retry, read, status and epoch fencing passed\n'

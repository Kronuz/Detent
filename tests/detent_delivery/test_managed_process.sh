#!/usr/bin/env bash
set -Eeuo pipefail
source "$(dirname "$0")/../support/bound_port.sh"
trap 'printf "Managed fixture failed at line %s\n" "$LINENO" >&2' ERR
authority=$1
agent=$2
reader=$3
interpreter=$4
certificates=$5
check_format() {
    "$interpreter" "$(dirname "$0")/verify_local_format.py" "$@"
}
mkdir -p .scratch
root=$(mktemp -d "$PWD/.scratch/managed-delivery.XXXXXX")
authority_pid=
agent_pid=
cleanup() {
	local result=$?
    for process in "$agent_pid" "$authority_pid"; do
        if [[ -n "$process" ]]; then kill "$process" 2>/dev/null || true; wait "$process" 2>/dev/null || true; fi
    done
    if [[ "$result" != 0 ]]; then
        printf 'Managed fixture exit=%s at line %s\n' "$result" "${1:-unknown}" >&2
        for logfile in "$root"/*.log "$root"/*.txt; do
            [[ -f "$logfile" ]] || continue
            printf '=== %s ===\n' "${logfile##*/}" >&2
            tail -n 80 "$logfile" >&2 || true
        done
        printf 'Failed managed fixture retained at %s\n' "$root" >&2
    else
        rm -rf "$root"
    fi
}
trap 'cleanup "$LINENO"' EXIT
identity='"cluster":"63000000000000000000000000000000","group":"67000000000000000000000000000000","epoch":"65000000000000000000000000000000"'
writer_token=managed-writer-test-000000000000000000000000
reader_token=managed-reader-test-000000000000000000000000
first_token=managed-first-test-0000000000000000000000000
printf '{%s,"directory":"authority-data","publisher_tls":{"certificate":"%s/one.pem","key":"%s/one.key","ca":"%s/ca.pem"},"secrets":"authority-secrets.json"}\n' \
    "$identity" "$certificates" "$certificates" "$certificates" > "$root/detent-authority.json"
printf '{"credentials":[{"token":"%s","producer":"writer","namespaces":["ns","other"]},{"token":"%s","producer":"first","namespaces":["ns","other"]},{"token":"%s","producer":"agent","principal":"agent-reader","publish":false,"namespaces":["ns"]}]}\n' \
    "$writer_token" "$first_token" "$reader_token" > "$root/authority-secrets.json"
printf '{"cluster":"63000000000000000000000000000000","namespaces":["ns"],"token":"%s","port":0,"ca":"%s/ca.pem","retry_interval_ms":10}\n' \
    "$reader_token" "$certificates" > "$root/managed.json"
chmod 600 "$root/detent-authority.json" "$root/authority-secrets.json" "$root/managed.json"
printf '{"managed_path":"managed.json","generation_dir":"generations","runtime_dir":"run"}\n' > "$root/detent-agent.json"
# The test's agent publishes as this user; --system reads trust it, not the service account.
"$interpreter" -c 'import json,os,sys; p=sys.argv[1]; data=json.load(open(p)); data["publisher_user"]=str(os.geteuid()); open(p,"w").write(json.dumps(data))' "$root/detent-agent.json"
set_port() {
    local value=$1 name
    shift
    for name in "$@"; do
        if [[ -f "$root/$name" ]]; then
            "$interpreter" -c 'import json,sys; p=sys.argv[1]; data=json.load(open(p)); data["port"]=int(sys.argv[2]); open(p,"w").write(json.dumps(data))' "$root/$name" "$value"
        fi
    done
}
# wait_until WHAT CMD...: polls CMD for 30 s; on timeout says what it waited for and the processes' state.
wait_until() {
    local what=$1 limit=$((SECONDS + 30)) status=0
    shift
    while ((SECONDS < limit)); do
        if "$@"; then return; fi
        sleep 0.02
    done
    printf 'Timed out after 30 s waiting for %s\n' "$what" >&2
    for process in agent_pid authority_pid; do
        if [[ -n "${!process}" ]] && kill -0 "${!process}" 2>/dev/null; then
            printf '%s %s is running\n' "${process%_pid}" "${!process}" >&2
        else
            printf '%s is not running\n' "${process%_pid}" >&2
        fi
    done
    "$agent" --status --config "$root/detent-agent.json" >&2 2>&1 || status=$?
    printf 'agent --status exit=%s\n' "$status" >&2
    return 1
}
process_exited() { ! kill -0 "$1" 2>/dev/null; }
agent_status_has() { "$agent" --status --config "$root/detent-agent.json" > "$root/$1" 2>&1 && grep -q "$2" "$root/$1"; }
# open_generation NONCE NAME [TOKEN]: opens TOKEN's session (the writer's by default).
open_generation() {
    token=${3:-$writer_token} post /open "{$identity,\"expected_generation\":0,\"nonce\":\"$1\"}" > "$root/$2.json" 2> "$root/$2-post.log"
}
# open_both PREFIX FIRST-NONCE WRITER-NONCE: a second producer opens first, so the writer's generation
# is not 1; it is the one its own open answered (D262).
open_both() {
    wait_until "the authority to open the first producer's generation" open_generation "$2" "$1-first" "$first_token"
    grep -q '"generation":1' "$root/$1-first.json"
    wait_until "the authority to open the writer's generation" open_generation "$3" "$1-open"
    generation=$("$interpreter" -c 'import json,sys; print(json.load(open(sys.argv[1]))["generation"])' "$root/$1-open.json")
    [[ $generation -gt 1 ]]
}
post() {
    curl -fsS --max-time 10 --cacert "$certificates/ca.pem" --resolve "localhost:$port:127.0.0.1" \
        -H "Authorization: Bearer ${token:-$writer_token}" -H 'Content-Type: application/json' --data "$2" "https://localhost:$port$1"
}
"$authority" --config "$root/detent-authority.json" --port 0 --runtime-dir "$root/authority-run" > "$root/authority.log" 2>&1 &
authority_pid=$!
port=$(bound_port "$root/authority.log" "$authority_pid")
set_port "$port" managed.json
open_both initial 60000000000000000000000000000000 61000000000000000000000000000000
post /transactions "{$identity,\"generation\":$generation,\"sequence\":1,\"namespace\":\"ns\",\"operations\":[{\"key\":\"ns:feature\",\"value\":{\"default\":42},\"expected_revision\":0,\"absent_namespace_revision\":0}]}" > "$root/first.json"
first_revision=$("$interpreter" -c 'import json,sys; print(json.load(open(sys.argv[1]))["revision"])' "$root/first.json")
"$agent" --config "$root/detent-agent.json" --initialize-managed > "$root/agent.log" 2>&1 &
agent_pid=$!
wait_value() {
    local actual=
    deadline=$((SECONDS + 30)); while (( SECONDS < deadline )); do
        if actual=$("$reader" get ns:feature --default 7 --system --config "$root/detent-agent.json" 2>"$root/reader-get.log"); then
            if [[ "$actual" == "$1" ]]; then return; fi
        fi
        if ! kill -0 "$agent_pid" 2>/dev/null; then cat "$root/agent.log"; return 1; fi
        sleep 0.02
    done
    printf 'Reader expected=%s actual=%s\n' "$1" "$actual" >&2
    "$agent" --status --config "$root/detent-agent.json" >&2 || true
    cat "$root/reader-get.log" "$root/agent.log" >&2
    return 1
}
wait_ready() {
    deadline=$((SECONDS + 30)); while (( SECONDS < deadline )); do
        if grep -q 'managed local store ready' "$1"; then return; fi
        sleep 0.02
    done
    cat "$1" >&2
    return 1
}
wait_agent_failure() {
    local status=0
    wait "$1" || status=$?
    if [[ "$status" != 1 ]]; then
        printf 'Expected agent error exit=1, observed=%s\n' "$status" >&2
        return 1
    fi
    grep -q '^detent: ' "$2"
}
wait_value 42
# Reader limits are independent of private delivery credentials.
# detent get caps the reader's mapped bytes (D148): flag over variable over config, by value.
"$interpreter" -c 'import json,sys; d=json.load(open(sys.argv[1])); d.pop("managed_path",None); d["reader_mapping_bytes"]=1; open(sys.argv[2],"w").write(json.dumps(d))' "$root/detent-agent.json" "$root/reader-limits.json"
chmod 644 "$root/reader-limits.json"
! "$reader" get ns:feature --default 7 --system --config "$root/reader-limits.json" 2> "$root/reader-limits.log"
grep -q 'detent_open: invalid_argument' "$root/reader-limits.log"
[[ $(DETENT_READER_MAPPING_BYTES=1055136 "$reader" get ns:feature --default 7 --system --config "$root/reader-limits.json") == 42 ]]
[[ $(DETENT_READER_MAPPING_BYTES=1 "$reader" get ns:feature --default 7 --system --config "$root/reader-limits.json" --reader-mapping-bytes 1055136) == 42 ]]
check_format "$root/generations" root
check_format "$root/generations" mark > "$root/storage-before"
post /transactions "{$identity,\"generation\":$generation,\"sequence\":2,\"namespace\":\"other\",\"operations\":[{\"key\":\"other:hidden\",\"value\":{\"default\":99},\"expected_revision\":0,\"absent_namespace_revision\":0}]}" > "$root/progress.json"
# A namespace the agent does not follow gets no entry and moves none.
"$agent" --status --config "$root/detent-agent.json" > "$root/progress-status.txt"
grep -q "knob_count=1 namespace=ns$" "$root/progress-status.txt"
! grep -q 'namespace=other' "$root/progress-status.txt"
[[ $("$reader" get other:hidden --system --config "$root/detent-agent.json" --default absent) == absent ]]
post /transactions "{$identity,\"generation\":$generation,\"sequence\":3,\"namespace\":\"ns\",\"operations\":[{\"key\":\"ns:feature\",\"value\":null,\"expected_revision\":$first_revision}]}" > "$root/deleted.json"
# Positions are the namespace's own (W1), so the deletion is found by its effect.
wait_until "the agent to report the deleted knob (knob_count=0)" agent_status_has deleted-status.txt "knob_count=0 namespace=ns$"
wait_value 7
kill -KILL "$agent_pid"; wait "$agent_pid" 2>/dev/null || true; agent_pid=
[[ $("$reader" get ns:feature --default 7 --system --config "$root/detent-agent.json") == 7 ]]
if "$agent" --status --config "$root/detent-agent.json" > "$root/stopped.txt"; then exit 1; fi
grep -q 'durable revision=' "$root/stopped.txt"
if "$agent" --status --config "$root/detent-agent.json" --reader-image-bytes 1 > "$root/reader-low-status.txt"; then exit 1; fi
grep -q 'local generation unavailable:' "$root/reader-low-status.txt"
if "$agent" --status --config "$root/detent-agent.json" --reader-image-bytes 3221225472 > "$root/reader-high-status.txt"; then exit 1; fi
grep -q 'durable revision=' "$root/reader-high-status.txt"
"$agent" --config "$root/detent-agent.json" > "$root/agent-restart.log" 2>&1 &
agent_pid=$!
wait_ready "$root/agent-restart.log"
check_format "$root/generations" same-store "$root/storage-before"
check_format "$root/generations" root
kill -TERM "$agent_pid"; wait "$agent_pid"; agent_pid=
cp "$root/generations/selected" "$root/selected-before"
cp "$root/managed.json" "$root/managed-good.json"
"$interpreter" -c 'import json,sys; p=sys.argv[1]; data=json.load(open(p)); data["token"]="invalid-reader-token-000000000000000000000"; open(p,"w").write(json.dumps(data))' "$root/managed.json"
"$agent" --config "$root/detent-agent.json" > "$root/agent-unauthorized.log" 2>&1 &
agent_pid=$!
wait_until "the agent to log a delivery failure" grep -Eq 'managed delivery failures|distribution session reset' "$root/agent-unauthorized.log"
[[ $("$reader" get ns:feature --default 7 --system --config "$root/detent-agent.json") == 7 ]]
wait_until "the agent to exit on its rejected credential" process_exited "$agent_pid"
wait_agent_failure "$agent_pid" "$root/agent-unauthorized.log"
agent_pid=
cmp "$root/selected-before" "$root/generations/selected"
cp "$root/managed-good.json" "$root/managed.json"
# An authority restored empty is another cluster: its positions restart, so the agent configured
# for it replaces its entry with the new cluster's full copy (W7).
kill -TERM "$authority_pid"; wait "$authority_pid"; authority_pid=
identity=${identity/63000000000000000000000000000000/64000000000000000000000000000000}
"$interpreter" -c 'import json,sys; p=sys.argv[1]; data=json.load(open(p)); data["cluster"]="64000000000000000000000000000000"; data["directory"]="authority-data-reset"; open(p,"w").write(json.dumps(data))' "$root/detent-authority.json"
"$interpreter" -c 'import json,sys; p=sys.argv[1]; data=json.load(open(p)); data["cluster"]="64000000000000000000000000000000"; open(p,"w").write(json.dumps(data))' "$root/managed.json"
"$authority" --config "$root/detent-authority.json" --port "$port" --runtime-dir "$root/authority-run" > "$root/authority-reset.log" 2>&1 &
authority_pid=$!
open_both reset 5f000000000000000000000000000000 62000000000000000000000000000000
post /transactions "{$identity,\"generation\":$generation,\"sequence\":1,\"namespace\":\"ns\",\"operations\":[{\"key\":\"ns:feature\",\"value\":{\"default\":84},\"expected_revision\":0,\"absent_namespace_revision\":0}]}" > "$root/reset-value.json"
reset_revision=$("$interpreter" -c 'import json,sys; print(json.load(open(sys.argv[1]))["revision"])' "$root/reset-value.json")
"$agent" --config "$root/detent-agent.json" > "$root/agent-reset.log" 2>&1 &
agent_pid=$!
wait_ready "$root/agent-reset.log"
wait_value 84
check_format "$root/generations" same-store "$root/storage-before"
kill -TERM "$agent_pid"; wait "$agent_pid"; agent_pid=
[[ $("$reader" get ns:feature --default 7 --system --config "$root/detent-agent.json") == 84 ]]
"$agent" --config "$root/detent-agent.json" > "$root/agent-reset-restart.log" 2>&1 &
agent_pid=$!
wait_ready "$root/agent-reset-restart.log"
wait_value 84
check_format "$root/generations" same-store "$root/storage-before"
kill -TERM "$agent_pid"; wait "$agent_pid"; agent_pid=
# A terminal post-readiness recovery failure must reach the service manager.
"$agent" --config "$root/detent-agent.json" > "$root/agent-fatal.log" 2>&1 &
agent_pid=$!
wait_ready "$root/agent-fatal.log"
mv "$root/generations" "$root/displaced-generations"
mkdir "$root/generations"
chmod 700 "$root/generations"
post /transactions "{$identity,\"generation\":$generation,\"sequence\":2,\"namespace\":\"ns\",\"operations\":[{\"key\":\"ns:feature\",\"value\":{\"default\":100},\"expected_revision\":$reset_revision}]}" > "$root/fatal-progress.json"
wait_until "the agent to exit on its lost generation store" process_exited "$agent_pid"
wait_agent_failure "$agent_pid" "$root/agent-fatal.log"
agent_pid=
printf 'Authenticated delivery, followed namespaces, rejected credentials, deletion defaults, stopped reads, re-creation restart and fatal service exit passed\n'


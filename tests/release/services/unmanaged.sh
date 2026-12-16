#!/usr/bin/env bash
# shellcheck source-path=SCRIPTDIR
# The unmanaged leg: detent-authority, detent-agent and detent-relay as one user runs them, with
# --daemonize and no service manager. Each asserts start, ready, --status, its directories, SIGTERM
# stop and restart, the restarted agent's residency; then every binary's --version.
#   unmanaged.sh BINDIR   (BINDIR holds detent, detent-agent, detent-authority, detent-relay)
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/lib.sh"
LEG=unmanaged
bin=$(cd "${1:?usage: unmanaged.sh BINDIR}" && pwd)
DETENT=$bin/detent
for binary in detent detent-agent detent-authority detent-relay; do
	[ -x "$bin/$binary" ] || fail "setup: $bin/$binary is missing"
done
ACCOUNT=$(id -un)

mkdir -p .scratch
root=$(mktemp -d "$PWD/.scratch/services-unmanaged.XXXXXX")
holder=
cleanup() {
	local pid
	for pid in $(pgrep -f "$root/" 2>/dev/null); do kill -TERM "$pid" 2>/dev/null || true; done
	sleep 1
	for pid in $(pgrep -f "$root/" 2>/dev/null); do kill -KILL "$pid" 2>/dev/null || true; done
	[ -z "$holder" ] || kill "$holder" 2>/dev/null || true
	if [ "${keep:-0}" = 1 ]; then echo "kept $root"; else rm -rf "$root"; fi
}
keep=1
trap cleanup EXIT

# Two ports no other test process takes while this leg runs (tests/support/ports.py's lease).
python3 - "$here/../../support" "$root/ports" <<'EOF' &
import os, sys, time
sys.path.insert(0, sys.argv[1])
from ports import lease_ports
ports = lease_ports(2)
with open(sys.argv[2] + ".tmp", "w") as stream:
    stream.write(" ".join(map(str, ports)) + "\n")
os.rename(sys.argv[2] + ".tmp", sys.argv[2])
parent = os.getppid()
while os.getppid() == parent and os.path.exists(sys.argv[2]):
    time.sleep(0.5)
EOF
holder=$!
wait_until 30 "setup: port lease" test -s "$root/ports"
read -r port relay_port <"$root/ports"

config=$root/config
TLS=$root/tls
mkdir -m 0700 "$config" "$root/state" "$root/relay-state"
make_certificates "$TLS"
write_authority_config "$config" "$root/state" "$TLS" "$port"
write_agent_config "$config" "$TLS" "$port" ",\"generation_dir\":\"$root/agent-state\",\"runtime_dir\":\"$root/agent-run\""
write_relay_config "$config" "$root/relay-state" "$TLS" "$port" "$relay_port" ",\"runtime_dir\":\"$root/relay-run\""
authority=("$bin/detent-authority" --config "$config/detent-authority.json" --runtime-dir "$root/authority-run")
agent=("$bin/detent-agent" --config "$config/detent-agent.json")
relay=("$bin/detent-relay" --config "$config/detent-relay.json")
get=(--config "$config/detent-agent.json")

status_pid() { # STATUS_OUTPUT: the pid of its "running (pid N)" line
	sed -n 's/^running (pid \([0-9][0-9]*\)).*/\1/p' <<<"$1" | head -n 1
}

stop() { # NAME STATUS_CMD...: SIGTERM to the daemon --status names; it exits and --status says so
	local name=$1 out pid
	shift
	out=$("$@" 2>&1) || fail "$name: --status before the stop exited nonzero: $out"
	pid=$(status_pid "$out")
	[ -n "$pid" ] || fail "$name: --status names no pid: $out"
	kill -TERM "$pid"
	wait_until "$STOP_SECONDS" "$name: pid $pid exits after SIGTERM" gone "$pid"
	if out=$("$@" 2>&1); then fail "$name: --status after the stop exited 0: $out"; fi
	pass "$name: SIGTERM stopped pid $pid; --status reports it stopped"
}

# Authority.
"${authority[@]}" --daemonize >"$root/authority-start.txt" 2>&1 || fail "authority: --daemonize exited $?: $(cat "$root/authority-start.txt")"
pass "authority: --daemonize returned ready"
health_ready "$port" || fail "authority: health not ready after --daemonize"
out=$("${authority[@]}" --status 2>&1) || fail "authority: --status exited nonzero: $out"
grep -q '"ready":true' <<<"$out" && [ -n "$(status_pid "$out")" ] || fail "authority: --status: $out"
pass "authority: --status reports pid $(status_pid "$out") and ready"
check_path "$root/state/authority" 700 "$ACCOUNT"
check_path "$root/authority-run" 700 "$ACCOUNT"
publish "$config" "$port" 42
wait_until 30 "authority: read of $KNOB is 42" authority_reads "$config" "$port" 42
pass "authority: published and read $KNOB=42"

# Agent.
"${agent[@]}" --initialize-managed --daemonize >"$root/agent-start.txt" 2>&1 || fail "agent: --daemonize exited $?: $(cat "$root/agent-start.txt")"
pass "agent: --initialize-managed --daemonize returned"
wait_until "$READY_SECONDS" "agent: detent get $KNOB reads 42" reads 42 "${get[@]}"
pass "agent: ready, detent get $KNOB reads 42"
out=$("${agent[@]}" --status 2>&1) || fail "agent: --status exited nonzero: $out"
grep -q "durable revision=[0-9]* knob_count=1 namespace=$NAMESPACE" <<<"$out" && [ -n "$(status_pid "$out")" ] ||
	fail "agent: --status: $out"
pass "agent: --status reports pid $(status_pid "$out") and the durable revision"
check_path "$root/agent-state" 700 "$ACCOUNT"
check_path "$root/agent-run" 700 "$ACCOUNT"
# A user agent's pid file is 0600 in its 0700 runtime directory; only a system agent's is 0644.
check_path "$root/agent-run/agent.pid" 600 "$ACCOUNT"

# Relay.
"${relay[@]}" --daemonize >"$root/relay-start.txt" 2>&1 || fail "relay: --daemonize exited $?: $(cat "$root/relay-start.txt")"
pass "relay: --daemonize returned"
wait_until "$READY_SECONDS" "relay: health ready" health_ready "$relay_port"
out=$("${relay[@]}" --status 2>&1) || fail "relay: --status exited nonzero: $out"
grep -q '"ready":true' <<<"$out" && [ -n "$(status_pid "$out")" ] || fail "relay: --status: $out"
pass "relay: ready; --status reports pid $(status_pid "$out") and ready"
check_path "$root/relay-state/mirror" 700 "$ACCOUNT"
check_path "$root/relay-run" 700 "$ACCOUNT"

# SIGTERM stops and restarts, each with the other two running. A restarted agent opens its store and
# delivers what the authority publishes next; a restarted authority keeps what it acknowledged.
stop agent "${agent[@]}" --status
reads 42 "${get[@]}" || fail "agent: the durable generation does not read 42 with the agent stopped"
pass "agent: stopped, detent get $KNOB still reads 42 from the durable generation"
mark=$(wc -c <"$root/agent-run/agent.log")
"${agent[@]}" --daemonize >"$root/agent-restart.txt" 2>&1 || fail "agent: restart exited $?: $(cat "$root/agent-restart.txt")"
publish "$config" "$port" 43
wait_until "$READY_SECONDS" "agent: after restart detent get $KNOB reads 43" reads 43 "${get[@]}"
pass "agent: restarted on its store and delivered $KNOB=43"
# The restart opens a store with files to wire; its residency is on within the default cap (D7).
check_residency tail -c +$((mark + 1)) "$root/agent-run/agent.log"

stop authority "${authority[@]}" --status
"${authority[@]}" --daemonize >"$root/authority-restart.txt" 2>&1 || fail "authority: restart exited $?: $(cat "$root/authority-restart.txt")"
authority_reads "$config" "$port" 43 || fail "authority: after restart the read of $KNOB is not 43"
publish "$config" "$port" 44
wait_until "$READY_SECONDS" "authority: after its restart the agent reads 44" reads 44 "${get[@]}"
pass "authority: restarted with $KNOB=43 kept; the agent reconnected and delivered 44"

stop relay "${relay[@]}" --status
"${relay[@]}" --daemonize >"$root/relay-restart.txt" 2>&1 || fail "relay: restart exited $?: $(cat "$root/relay-restart.txt")"
wait_until "$READY_SECONDS" "relay: health ready after restart" health_ready "$relay_port"
pass "relay: restarted on its mirror and ready"

stop agent "${agent[@]}" --status
stop relay "${relay[@]}" --status
stop authority "${authority[@]}" --status

for binary in detent detent-agent detent-authority detent-relay; do check_version "$bin/$binary" "$binary"; done
keep=0
pass "unmanaged leg"

# shellcheck shell=bash
# Shared harness of make_fixtures.sh and check_fixtures.sh: one authority voter, one relay mirroring
# it and one managed agent following the relay, for one identity. Sourced, not run; bash 3.2
# compatible. Sources tests/release/services/lib.sh for its certificates, waits and PASS/FAIL lines.
here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
# shellcheck source=../services/lib.sh
. "$here/../services/lib.sh"
python=${PYTHON:-python3}
transcript() { "$python" -I "$here/transcript.py" "$@"; }
compare() { "$python" -I "$here/compare_fixtures.py" "$@"; }

# BINDIR KNOBS: the binaries and the knob corpus; sets the root scratch directory and a port lease.
fixture_setup() {
	bin=$(cd "$1" && pwd)
	KNOBS=$2
	DETENT=$bin/detent
	for binary in detent detent-agent detent-authority detent-relay; do
		[ -x "$bin/$binary" ] || fail "setup: $bin/$binary is missing"
	done
	ACCOUNT=$(id -un)
	mkdir -p .scratch
	root=$(mktemp -d "$PWD/.scratch/compat.XXXXXX")
	holder=
	keep=1
	trap fixture_cleanup EXIT
	# Two ports no other test process takes while this runs (tests/support/ports.py's lease).
	"$python" - "$here/../../support" "$root/ports" <<'EOF' &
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
	TLS=$root/tls
	make_certificates "$TLS"
}

fixture_cleanup() {
	local pid
	for pid in $(pgrep -f "$root/" 2>/dev/null); do kill -TERM "$pid" 2>/dev/null || true; done
	sleep 1
	for pid in $(pgrep -f "$root/" 2>/dev/null); do kill -KILL "$pid" 2>/dev/null || true; done
	[ -z "$holder" ] || kill "$holder" 2>/dev/null || true
	if [ "${keep:-0}" = 1 ]; then echo "kept $root"; else rm -rf "$root"; fi
}

# CASE IDENTITY: configurations under $root/CASE for IDENTITY (an identity.env, lib.sh's harness.env
# format); the authority's state is $root/CASE/state, the relay's $root/CASE/relay-state, the agent's
# store $root/CASE/agent-state.
fixture_configs() {
	local dir=$root/$1 names
	config=$dir/config
	mkdir -p -m 0700 "$dir" "$config"
	mkdir -p -m 0700 "$dir/state" "$dir/relay-state"
	cp "$2" "$config/harness.env"
	chmod 0600 "$config/harness.env"
	load_identity "$config"
	names=$("$python" -I -c 'import json, sys; print(json.dumps(json.load(open(sys.argv[1]))["namespaces"]))' "$KNOBS")
	cat >"$config/authority-secrets.json" <<EOF
{"credentials":[
 {"token":"$WRITER_TOKEN","producer":"writer","namespaces":$names},
 {"token":"$READER_TOKEN","producer":"reader","principal":"reader","publish":false,"namespaces":$names}]}
EOF
	chmod 0600 "$config/authority-secrets.json"
	cat >"$config/detent-authority.json" <<EOF
{$IDENTITY,"directory":"$dir/state/authority","port":$port,"secrets":"$config/authority-secrets.json",
 "publisher_tls":{"certificate":"$TLS/leaf.pem","key":"$TLS/leaf.key","ca":"$TLS/ca.pem"}}
EOF
	chmod 0640 "$config/detent-authority.json"
	cat >"$config/relay-secrets.json" <<EOF
{"upstream_token":"$READER_TOKEN",
 "credentials":[{"token":"$RELAY_TOKEN","principal":"reader","namespaces":$names}]}
EOF
	chmod 0600 "$config/relay-secrets.json"
	cat >"$config/detent-relay.json" <<EOF
{"address":"127.0.0.1","port":$relay_port,"hostname":"localhost","certificate":"$TLS/leaf.pem",
 "private_key":"$TLS/leaf.key","ca":"$TLS/ca.pem","secrets":"$config/relay-secrets.json",
 "runtime_dir":"$dir/relay-run",
 "mirror":{"directory":"$dir/relay-state/mirror","cluster":"$CLUSTER","namespaces":$names,
  "upstreams":[{"address":"127.0.0.1","port":$port}],"hostname":"localhost","interval_ms":100,
  "reconnect_maximum_ms":1000}}
EOF
	chmod 0640 "$config/detent-relay.json"
	# The agent follows the relay: one relay endpoint, the relay's credential.
	cat >"$config/managed.json" <<EOF
{"cluster":"$CLUSTER","namespaces":$names,"token":"$RELAY_TOKEN","address":"127.0.0.1",
 "port":$relay_port,"hostname":"localhost","ca":"$TLS/ca.pem","retry_interval_ms":100,"reconnect_maximum_ms":1000}
EOF
	chmod 0600 "$config/managed.json"
	printf '{"managed_path":"%s","generation_dir":"%s","runtime_dir":"%s"}\n' \
		"$config/managed.json" "$dir/agent-state" "$dir/agent-run" >"$config/detent-agent.json"
	# The SDK alone: the store and nothing that could start an agent.
	printf '{"generation_dir":"%s"}\n' "$dir/agent-state" >"$config/sdk.json"
	case_dir=$dir
	IDENTITY_FILE=$config/harness.env
	use_binaries "$bin"
}

# BINDIR [COMPONENT...]: the daemons (authority, relay, agent) and the SDK (sdk) the next starts and
# reads run from BINDIR; all four when none is named.
use_binaries() {
	local from=$1 component
	shift
	[ $# != 0 ] || set -- authority relay agent sdk
	for component in "$@"; do
		case $component in
		authority) authority=("$from/detent-authority" --config "$config/detent-authority.json" --runtime-dir "$case_dir/authority-run") ;;
		relay) relay=("$from/detent-relay" --config "$config/detent-relay.json") ;;
		agent) agent=("$from/detent-agent" --config "$config/detent-agent.json") ;;
		sdk) DETENT=$from/detent ;;
		esac
	done
}

status_pid() { sed -n 's/^running (pid \([0-9][0-9]*\)).*/\1/p' <<<"$1" | head -n 1; }

stop_daemon() { # NAME STATUS_CMD...: SIGTERM to the daemon --status names, until it exits
	local name=$1 out pid
	shift
	out=$("$@" 2>&1) || fail "$name: --status before the stop exited nonzero: $out"
	pid=$(status_pid "$out")
	[ -n "$pid" ] || fail "$name: --status names no pid: $out"
	kill -TERM "$pid"
	wait_until "$STOP_SECONDS" "$name: pid $pid exits after SIGTERM" gone "$pid"
}

# A start on a directory another build wrote is a comparison: `recovers WHAT start_X` names a refusal.
recovers() { # WHAT START_FN [ARGS...]
	local what=$1
	shift
	OPENS="$what" "$@"
}
start_authority() {
	"${authority[@]}" --daemonize >"$root/authority-start.txt" 2>&1 ||
		fail "${OPENS:+$OPENS: }authority: --daemonize exited $?: $(cat "$root/authority-start.txt")"
	wait_until "$READY_SECONDS" "authority: health ready" health_ready "$port"
}
start_relay() {
	"${relay[@]}" --daemonize >"$root/relay-start.txt" 2>&1 ||
		fail "${OPENS:+$OPENS: }relay: --daemonize exited $?: $(cat "$root/relay-start.txt")"
	wait_until "$READY_SECONDS" "relay: health ready" health_ready "$relay_port"
	wait_until "$READY_SECONDS" "relay: serves the authority's layouts" \
		transcript synced --port "$port" --relay-port "$relay_port" --ca "$TLS/ca.pem" --identity "$IDENTITY_FILE" --knobs "$KNOBS"
}
start_agent() { # [--initialize-managed]: a new store needs it
	"${agent[@]}" "$@" --daemonize >"$root/agent-start.txt" 2>&1 ||
		fail "${OPENS:+$OPENS: }agent: --daemonize exited $?: $(cat "$root/agent-start.txt")"
}

# The agent holds what the authority acknowledged: its --status names each namespace at the revision
# the authority's read answers.
agent_current() {
	local out name revision
	out=$("${agent[@]}" --status 2>&1) || return 1
	for name in $("$python" -I -c 'import json, sys; print(" ".join(json.load(open(sys.argv[1]))["namespaces"]))' "$KNOBS"); do
		revision=$(api_read_revision "$name") || return 1
		grep -q "durable revision=$revision .*namespace=$name\$" <<<"$out" || return 1
	done
}
api_read_revision() { # NAME: the authority's namespace_revision of NAME
	curl -fsS --max-time 10 --cacert "$TLS/ca.pem" --resolve "localhost:$port:127.0.0.1" \
		-H "Authorization: Bearer $WRITER_TOKEN" -H 'Content-Type: application/json' \
		--data "{$IDENTITY,\"namespace\":\"$1\",\"keys\":[\"$1:x\"]}" "https://localhost:$port$(route read)" |
		sed -n 's/.*"namespace_revision":\([0-9][0-9]*\).*/\1/p'
}

# Each running daemon's --status output and exit code, under $root/status (shaped by transcript.py).
capture_status() {
	local name code
	rm -rf "$root/status"
	mkdir -p "$root/status"
	for name in authority relay agent; do
		code=0
		case $name in
		authority) "${authority[@]}" --status >"$root/status/$name.out" 2>&1 || code=$? ;;
		relay) "${relay[@]}" --status >"$root/status/$name.out" 2>&1 || code=$? ;;
		agent) "${agent[@]}" --status >"$root/status/$name.out" 2>&1 || code=$? ;;
		esac
		echo "$code" >"$root/status/$name.code"
	done
}

collect_state() { # OUT [--sdk-only]
	local out=$1
	shift
	if [ "${1:-}" != --sdk-only ]; then
		capture_status
		set -- --status-dir "$root/status"
	fi
	transcript state "$out" --port "$port" --relay-port "$relay_port" --ca "$TLS/ca.pem" \
		--identity "$IDENTITY_FILE" --knobs "$KNOBS" --detent "$DETENT" --agent-config "$config/sdk.json" "$@"
}

stop_all() {
	stop_daemon agent "${agent[@]}" --status
	stop_daemon relay "${relay[@]}" --status
	stop_daemon authority "${authority[@]}" --status
}

# shellcheck shell=bash
# Shared setup of config_corpus.sh and config_strict.sh: a scratch root, four leased ports, a
# throwaway CA and leaf, a fresh identity, and render_corpus to fill the corpus templates for them.
# Sourced after tests/release/services/lib.sh. Bash 3.2 compatible.

compat=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
python=${PYTHON:-python3}

# corpus_setup NAME BINDIR: sets bin, root, config, TLS, the ports and the identity; cleans up on exit.
corpus_setup() {
	bin=$(cd "${2:?BINDIR}" && pwd)
	DETENT=$bin/detent
	for binary in detent detent-agent detent-authority detent-relay; do
		[ -x "$bin/$binary" ] || fail "setup: $bin/$binary is missing"
	done
	ACCOUNT=$(id -un)
	mkdir -p .scratch
	root=$(mktemp -d "$PWD/.scratch/$1.XXXXXX")
	keep=1
	trap corpus_cleanup EXIT
	"$python" -I - "$compat/../../support" "$root/ports" <<'EOF' &
import os, sys, time
sys.path.insert(0, sys.argv[1])
from ports import lease_ports
ports = lease_ports(4)
with open(sys.argv[2] + ".tmp", "w") as stream:
    stream.write(" ".join(map(str, ports)) + "\n")
os.rename(sys.argv[2] + ".tmp", sys.argv[2])
parent = os.getppid()
while os.getppid() == parent and os.path.exists(sys.argv[2]):
    time.sleep(0.5)
EOF
	holder=$!
	wait_until 30 "setup: port lease" test -s "$root/ports"
	read -r port relay_port voter_port peer_port <"$root/ports"
	config=$root/config
	TLS=$root/tls
	mkdir -m 0700 "$config" "$root/state" "$root/relay-state"
	make_certificates "$TLS"
	load_identity "$config"
	spki=$(openssl x509 -in "$TLS/leaf.pem" -noout -pubkey | openssl pkey -pubin -outform der | openssl dgst -sha256 | sed 's/^.*= *//')
}

daemons() { # the pids running from this root, but the port lease
	pgrep -f "$root/" 2>/dev/null | grep -vx "${holder:-0}" || true
}

corpus_cleanup() {
	local pid
	for pid in $(daemons); do kill -TERM "$pid" 2>/dev/null || true; done
	sleep 1
	for pid in $(daemons); do kill -KILL "$pid" 2>/dev/null || true; done
	[ -z "${holder:-}" ] || kill "$holder" 2>/dev/null || true
	if [ "${keep:-0}" = 1 ]; then echo "kept $root"; else rm -rf "$root"; fi
}

# render_corpus SRC OUT [--keys-of DIR]: the templates filled for this run, each file private.
render_corpus() {
	local src=$1 out=$2 file
	shift 2
	"$python" -I "$compat/corpus.py" render "$src" "$out" "$@" \
		"ROOT=$root" "CONFIG=$out" "TLS=$TLS" "PORT=$port" "RELAY_PORT=$relay_port" \
		"VOTER_PORT=$voter_port" "PEER_PORT=$peer_port" "SPKI=$spki" "UID=$(id -u)" \
		"CLUSTER=$CLUSTER" "GROUP=$GROUP" "EPOCH=$EPOCH" \
		"WRITER_TOKEN=$WRITER_TOKEN" "READER_TOKEN=$READER_TOKEN" "RELAY_TOKEN=$RELAY_TOKEN" ||
		fail "setup: render $src"
	for file in "$out"/*.json; do chmod 0600 "$file"; done
}

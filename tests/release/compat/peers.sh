#!/usr/bin/env bash
# shellcheck source-path=SCRIPTDIR
# D9's peer case: a fixed group of three voters, two of HEAD and one of PREV (voter 3), runs on one
# host. Each voter must become ready and the group must commit the same entries: after a run of
# transactions through the leader every voter's /health reports the same committed index, applied
# revision and knob count, and after a restart of all three the same again. A PREV voter that refuses
# HEAD's hello must name both version ranges and never fence or diverge (consensus-compat; at
# release 1 PREV is HEAD, so the group is uniform and must simply agree).
#   peers.sh PREV_BINDIR HEAD_BINDIR
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/../services/lib.sh"
. "$here/corpus_env.sh"
LEG=peers
prev=$(cd "${1:?usage: peers.sh PREV_BINDIR HEAD_BINDIR}" && pwd)
corpus_setup peers "${2:?usage: peers.sh PREV_BINDIR HEAD_BINDIR}"
[ -x "$prev/detent-authority" ] || fail "setup: $prev/detent-authority is missing"
read -r port _ <"$root/ports"
# Three more ports: each voter has a publisher port and a peer port.
"$python" -I - "$compat/../../support" "$root/ports2" <<'EOF' &
import os, sys, time
sys.path.insert(0, sys.argv[1])
from ports import lease_ports
ports = lease_ports(6)
with open(sys.argv[2] + ".tmp", "w") as stream:
    stream.write(" ".join(map(str, ports)) + "\n")
os.rename(sys.argv[2] + ".tmp", sys.argv[2])
parent = os.getppid()
while os.getppid() == parent and os.path.exists(sys.argv[2]):
    time.sleep(0.5)
EOF
holder2=$!
# A failed run prints each voter's log tail and whether it still runs: CI keeps no scratch directory.
diagnose() {
	local i
	for i in 1 2 3; do
		[ -f "$root/voter$i.log" ] || continue
		echo "voter$i (pid ${pids[$((i - 1))]:-none}, $(kill -0 "${pids[$((i - 1))]:-0}" 2>/dev/null && echo running || echo gone)):"
		tail -n 15 "$root/voter$i.log" | sed 's/^/  /'
	done
}
trap 'status=$?; [ "$status" = 0 ] || diagnose; kill "$holder2" 2>/dev/null || true; corpus_cleanup' EXIT
wait_until 30 "setup: port lease" test -s "$root/ports2"
read -r p1 p2 p3 q1 q2 q3 <"$root/ports2"
publisher=("$p1" "$p2" "$p3")
peer=("$q1" "$q2" "$q3")

# One leaf per voter under the run's CA: each voter pins the others' SPKI. The certificates carry
# lib.sh's key identifiers and minimal request configuration, which macOS's curl verifies.
leaf() { # NAME
	openssl req -config "$TLS/request.cnf" -sha256 -new -newkey rsa:2048 -nodes -subj /CN=localhost -keyout "$TLS/$1.key" \
		-out "$TLS/$1.csr" >/dev/null 2>&1 || fail "setup: $1 request"
	openssl x509 -sha256 -req -in "$TLS/$1.csr" -CA "$TLS/ca.pem" -CAkey "$TLS/ca.key" -CAcreateserial \
		-days 2 -extfile "$TLS/leaf.ext" -out "$TLS/$1.pem" >/dev/null 2>&1 || fail "setup: $1 certificate"
	chmod 0600 "$TLS/$1.key"
	openssl x509 -in "$TLS/$1.pem" -noout -pubkey | openssl pkey -pubin -outform der |
		openssl dgst -sha256 | sed 's/^.*= *//'
}
printf '[req]\ndistinguished_name=dn\n[dn]\n' >"$TLS/request.cnf"
openssl req -config "$TLS/request.cnf" -sha256 -x509 -newkey rsa:2048 -nodes -days 2 -subj /CN=Detent-Peers-CA \
	-keyout "$TLS/ca.key" -out "$TLS/ca.pem" -addext basicConstraints=critical,CA:TRUE \
	-addext keyUsage=critical,keyCertSign,cRLSign -addext subjectKeyIdentifier=hash >/dev/null 2>&1 || fail "setup: CA"
printf 'basicConstraints=critical,CA:FALSE\nkeyUsage=critical,digitalSignature,keyEncipherment\nextendedKeyUsage=serverAuth,clientAuth\nsubjectAltName=DNS:localhost,IP:127.0.0.1\nsubjectKeyIdentifier=hash\nauthorityKeyIdentifier=keyid,issuer\n' >"$TLS/leaf.ext"
pins=()
for i in 1 2 3; do pins+=("$(leaf "voter$i")"); done

cat >"$config/secrets.json" <<EOF
{"credentials":[{"token":"$WRITER_TOKEN","producer":"writer","namespaces":["$NAMESPACE"]}]}
EOF
chmod 0600 "$config/secrets.json"
voters="[{\"id\":1,\"host\":\"127.0.0.1\",\"port\":$q1,\"spki_sha256\":\"${pins[0]}\"},"
voters="$voters{\"id\":2,\"host\":\"127.0.0.1\",\"port\":$q2,\"spki_sha256\":\"${pins[1]}\"},"
voters="$voters{\"id\":3,\"host\":\"127.0.0.1\",\"port\":$q3,\"spki_sha256\":\"${pins[2]}\"}]"
for i in 1 2 3; do
	tls="{\"certificate\":\"$TLS/voter$i.pem\",\"key\":\"$TLS/voter$i.key\",\"ca\":\"$TLS/ca.pem\"}"
	cat >"$config/voter$i.json" <<EOF
{$IDENTITY,"directory":"$root/state/voter$i","secrets":"$config/secrets.json","node":$i,"voters":$voters,
 "peer_tls":$tls,"publisher_tls":$tls,"publisher_bind":"127.0.0.1","publisher_name":"localhost",
 "port":${publisher[$((i - 1))]},"runtime_dir":"$root/voter$i-run"}
EOF
	chmod 0600 "$config/voter$i.json"
done
binary() { if [ "$1" = 3 ]; then echo "$prev/detent-authority"; else echo "$bin/detent-authority"; fi; }

pids=()
start_all() {
	local i
	pids=()
	for i in 1 2 3; do
		"$(binary "$i")" --config "$config/voter$i.json" >>"$root/voter$i.log" 2>&1 &
		pids+=("$!")
	done
}
stop_all() {
	local pid
	for pid in "${pids[@]}"; do kill -TERM "$pid" 2>/dev/null || true; done
	for pid in "${pids[@]}"; do wait_until "$STOP_SECONDS" "voter pid $pid stops after SIGTERM" gone "$pid"; done
}
health() { # PORT
	curl -fsS --max-time 2 --cacert "$TLS/ca.pem" --resolve "localhost:$1:127.0.0.1" "https://localhost:$1/health"
}
field() { # NAME JSON: a top-level field of a health document
	"$python" -I -c 'import json, sys; print(json.loads(sys.argv[2]).get(sys.argv[1], ""))' "$1" "$2"
}
all_ready() { local p; for p in "${publisher[@]}"; do health "$p" | grep '"ready":true' >/dev/null || return 1; done; }
refused_hello() { grep -l 'version range' "$root"/voter*.log 2>/dev/null | head -n 1; }

# The group agrees: every voter at the same committed index, revision and knob count, at WANT knobs.
agreed() { # WANT
	local p doc first="" line
	for p in "${publisher[@]}"; do
		doc=$(health "$p") || return 1
		line="$(field committed "$doc") $(field revision "$doc") $(field knobs "$doc")"
		[ "$(field knobs "$doc")" = "$1" ] || return 1
		if [ -z "$first" ]; then first=$line; elif [ "$line" != "$first" ]; then return 1; fi
	done
	echo "$first"
}
# Waits up to 30 s for the group to agree on WANT knobs and keeps that agreement in $agreement: the
# leader keeps committing, so a second look may catch one voter an entry ahead.
agreement=""
settle() { # WANT WHAT
	local deadline=$(($(date +%s) + 30))
	until agreement=$(agreed "$1" 2>/dev/null); do
		[ "$(date +%s)" -lt "$deadline" ] || fail "$2 (not within 30 s)"
		sleep 0.5
	done
}

# 0 once every voter is ready; 2 as soon as a voter logs a hello refused for its version range.
ready_or_refused() {
	local deadline=$(($(date +%s) + READY_SECONDS))
	until all_ready; do
		[ -z "$(refused_hello)" ] || return 2
		[ "$(date +%s)" -lt "$deadline" ] || return 1
		sleep 0.5
	done
}
start_all
ready_or_refused && outcome=0 || outcome=$?
if [ "$outcome" = 2 ]; then
	line=$(grep -h 'version range' "$root"/voter*.log | head -n 1)
	case $line in
	*fenc*) fail "a voter fenced on the hello refusal: $line" ;;
	esac
	pass "PREV and HEAD refuse each other at the hello, naming both ranges: $line"
	stop_all
	keep=0
	exit 0
elif [ "$outcome" != 0 ]; then
	for i in 1 2 3; do note "voter$i: $(tail -n 3 "$root/voter$i.log" | tr '\n' ' ')"; done
	fail "the mixed group is not ready within $READY_SECONDS s"
fi
pass "voters 1 and 2 (HEAD) and 3 (PREV) are ready"

# Writes through whichever voter leads: open once, then one transaction per knob value.
leader_api() { # ROUTE BODY_FIELDS: the first voter that answers
	local p
	for p in "${publisher[@]}"; do
		if api "$config" "$p" "$@" 2>/dev/null; then return 0; fi
	done
	return 1
}
opened=$(leader_api open '"expected_generation":0,"nonce":"'"$(hex 16)"'"') || fail "publish: no voter answers the open"
grep -q '"generation":1' <<<"$opened" || fail "publish: open answered $opened"
for sequence in 1 2 3 4 5 6 7 8; do
	answer=$(leader_api transactions "\"generation\":1,\"sequence\":$sequence,\"namespace\":\"$NAMESPACE\",\"operations\":[{\"key\":\"$NAMESPACE:k$sequence\",\"value\":{\"default\":$sequence}}]") ||
		fail "publish: transaction $sequence found no leader"
	grep -q '"status":"applied"' <<<"$answer" || fail "publish: transaction $sequence answered $answer"
done
settle 8 "the three voters agree on 8 knobs"
before=$agreement
pass "the three voters commit the same entries: committed, revision, knobs = $before"

stop_all
start_all
wait_until "$READY_SECONDS" "the restarted group is ready" all_ready
settle 8 "the restarted voters agree on 8 knobs"
after=$agreement
[ "${after#* }" = "${before#* }" ] || fail "after a restart the group holds revision and knobs '${after#* }', not '${before#* }'"
pass "after a restart of all three: the same revision and knobs ($after)"
stop_all
for i in 1 2 3; do
	! grep -qi 'fenced' "$root/voter$i.log" || fail "voter$i logged a fence: $(grep -i fenced "$root/voter$i.log" | head -n 1)"
done
keep=0
pass "peers: two HEAD voters and one PREV voter agree"

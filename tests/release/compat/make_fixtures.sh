#!/usr/bin/env bash
# shellcheck source-path=SCRIPTDIR
# Writes a release's fixtures (tests/release/compat/README.md): one authority voter, one relay and one
# managed agent following it, run by BINDIR's binaries on a new identity; the knob corpus OUT/knobs.json
# published through the producer routes, every route's exchange recorded, then the three daemons
# stopped and their directories archived with their modes.
#   make_fixtures.sh [--record] BINDIR OUT   (OUT holds knobs.json; written: identity.env,
#       transcript.jsonl, state.json, voter.tar, relay.tar, agent.tar)
# The committed fixtures are a release's frozen bytes: OUT under tests/release/fixtures/ needs --record.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/fixture_lib.sh"
LEG=make_fixtures
record=0
if [ "${1:-}" = --record ]; then record=1; shift; fi
usage="usage: make_fixtures.sh [--record] BINDIR OUT"
out=$(cd "${2:?$usage}" && pwd -P)
# By identity, not text: a symlink or another letter case (APFS) names the same directory.
committed=$here/../fixtures
dir=$out
while [ "$record" = 0 ]; do
	[ ! "$dir" -ef "$committed" ] || fail "setup: $out holds committed fixtures; pass --record to rewrite them"
	[ "$dir" != / ] || break
	dir=$(dirname "$dir")
done
[ -f "$out/knobs.json" ] || fail "setup: $out/knobs.json is missing"
fixture_setup "${1:?$usage}" "$out/knobs.json"

{
	printf 'CLUSTER=%s\nGROUP=%s\nEPOCH=%s\n' "$(hex 16)" "$(hex 16)" "$(hex 16)"
	printf 'WRITER_TOKEN=%s\nREADER_TOKEN=%s\nRELAY_TOKEN=%s\n' "$(hex 24)" "$(hex 24)" "$(hex 24)"
} >"$root/identity.env"
fixture_configs run "$root/identity.env"
rm -f "$root/transcript.jsonl"

start_authority
pass "authority: ready"
transcript record authority "$root/transcript.jsonl" --port "$port" --ca "$TLS/ca.pem" --identity "$IDENTITY_FILE" --knobs "$KNOBS" ||
	fail "transcript: the authority phase"
pass "transcript: the authority phase recorded"
start_relay
pass "relay: ready and serving the authority's layouts"
transcript record relay "$root/transcript.jsonl" --port "$relay_port" --ca "$TLS/ca.pem" --identity "$IDENTITY_FILE" --knobs "$KNOBS" ||
	fail "transcript: the relay phase"
pass "transcript: the relay phase recorded"
start_agent --initialize-managed
wait_until "$READY_SECONDS" "agent: holds every namespace at the authority's revision" agent_current
pass "agent: holds every namespace at the authority's revision"
collect_state "$root/state.json"
pass "state: collected"
stop_all
pass "stopped the agent, the relay and the authority"
transcript store "$root/run/agent-state" "$root/state.json"
pass "state: the agent store's change words and leases"

# The archives keep modes: the store and the mirror refuse a group-writable directory.
tar -C "$root/run/state" -cpf "$root/voter.tar" .
tar -C "$root/run/relay-state" -cpf "$root/relay.tar" .
tar -C "$root/run/agent-state" -cpf "$root/agent.tar" .
cp "$root/identity.env" "$root/transcript.jsonl" "$root/state.json" "$root/voter.tar" "$root/relay.tar" "$root/agent.tar" "$out/"
keep=0
pass "fixtures written to $out"

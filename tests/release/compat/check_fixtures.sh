#!/usr/bin/env bash
# shellcheck source-path=SCRIPTDIR
# Runs BINDIR's binaries on a release's fixtures (tests/release/compat/README.md): the SDK reads the
# agent store first; then the authority recovers the voter directory, the relay starts on its mirror
# and the agent on its store, and their state must equal FIXTURES/state.json (a relay or agent that
# refuses its directory's layout once and rebuilds is reported and passes); one more publication, and
# the agent store BINDIR's agent wrote must follow the fixture's by value. Then a fresh authority and
# relay of the same identity answer FIXTURES/transcript.jsonl's requests with the recorded answers.
#   check_fixtures.sh BINDIR FIXTURES
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/fixture_lib.sh"
LEG=check_fixtures
fixtures=$(cd "${2:?usage: check_fixtures.sh BINDIR FIXTURES}" && pwd)
for file in identity.env knobs.json state.json transcript.jsonl voter.tar relay.tar agent.tar; do
	[ -f "$fixtures/$file" ] || fail "setup: $fixtures/$file is missing"
done
fixture_setup "${1:?usage: check_fixtures.sh BINDIR FIXTURES}" "$fixtures/knobs.json"
failures=0
check() { # WHAT CMD...: runs CMD, which prints its own PASS and FAIL lines; counts a failure
	local what=$1
	shift
	if "$@"; then pass "$what"; else printf 'FAIL %s: %s\n' "$LEG" "$what"; failures=$((failures + 1)); fi
}

# The fixture directories, with their modes.
fixture_configs fixtures "$fixtures/identity.env"
tar -C "$root/fixtures/state" -xpf "$fixtures/voter.tar"
tar -C "$root/fixtures/relay-state" -xpf "$fixtures/relay.tar"
mkdir -p "$root/fixtures/agent-state"
tar -C "$root/fixtures/agent-state" -xpf "$fixtures/agent.tar"

# The agent store as archived: its change words and leases by value; then the SDK reads it, with no
# daemon running.
transcript store "$root/fixtures/agent-state" "$root/store.json"
check "the agent store holds its change words and leases" compare state "$fixtures/state.json" "$root/store.json" --sections "agent store"
collect_state "$root/sdk.json" --sdk-only
check "the SDK reads every knob of the agent store by value" compare state "$fixtures/state.json" "$root/sdk.json" --sections sdk

recovers "voter directory: the authority recovers voter.tar" start_authority
pass "authority: recovered the voter directory and is ready"
recovers "relay directory: the relay opens relay.tar" start_relay
pass "relay: started on its mirror and serves the authority's layouts"
if grep -q 'relay mirror table: layout' "$root/fixtures/relay-run/relay.log" 2>/dev/null; then
	note "$(grep 'relay mirror table: layout' "$root/fixtures/relay-run/relay.log" | head -n 1)"
	pass "relay: refused its mirror's layout once and rebuilt from upstream"
fi
recovers "agent store: the agent opens agent.tar" start_agent
wait_until "$READY_SECONDS" "agent: holds every namespace at the authority's revision" agent_current
pass "agent: holds every namespace at the authority's revision"
agent_refused=0
if grep -q 'agent store table: layout' "$root/fixtures/agent-run/agent.log" 2>/dev/null; then
	note "$(grep 'agent store table: layout' "$root/fixtures/agent-run/agent.log" | head -n 1)"
	agent_refused=1
fi
collect_state "$root/state.json"
check "the recovered state equals the fixtures'" compare state "$fixtures/state.json" "$root/state.json" \
	--sections "authority read,authority layouts,relay layouts,sdk,status"
check "every history file the layouts list is served as archived" transcript files --voter-archive "$fixtures/voter.tar" --relay-archive "$fixtures/relay.tar" \
	--port "$port" --relay-port "$relay_port" --ca "$TLS/ca.pem" --identity "$IDENTITY_FILE" --knobs "$KNOBS"

# BINDIR's agent writes on the store it read: one more publication, then `selected` decoded by
# release 1's layout, the `change` words and the leases by value.
transcript publish "$root/written.jsonl" --expected-generation 1 --port "$port" --ca "$TLS/ca.pem" \
	--identity "$IDENTITY_FILE" --knobs "$KNOBS" || fail "the upgrade transactions on the recovered authority"
wait_until "$READY_SECONDS" "relay: serves the authority's layouts" \
	transcript synced --port "$port" --relay-port "$relay_port" --ca "$TLS/ca.pem" --identity "$IDENTITY_FILE" --knobs "$KNOBS"
wait_until "$READY_SECONDS" "agent: holds the publication" agent_current
stop_all
transcript store "$root/fixtures/agent-state" "$root/written.json"
if [ "$agent_refused" = 1 ]; then
	note "the agent refused its store and rebuilt it: no written-table comparison"
else
	check "the agent store it wrote follows the fixture's by value" compare written "$fixtures/state.json" "$root/written.json"
fi

# The transcript: a fresh authority and relay of the same identity answer the recorded requests.
fixture_configs replay "$fixtures/identity.env"
rm -f "$root/replayed.jsonl"
start_authority
transcript replay authority "$fixtures/transcript.jsonl" "$root/replayed.jsonl" --port "$port" --ca "$TLS/ca.pem" \
	--identity "$IDENTITY_FILE" --knobs "$KNOBS" || fail "transcript: the authority phase's replay"
start_relay
transcript replay relay "$fixtures/transcript.jsonl" "$root/replayed.jsonl" --port "$relay_port" --ca "$TLS/ca.pem" \
	--identity "$IDENTITY_FILE" --knobs "$KNOBS" || fail "transcript: the relay phase's replay"
check "every route answers the recorded requests as recorded" compare transcript "$fixtures/transcript.jsonl" "$root/replayed.jsonl"
stop_daemon relay "${relay[@]}" --status
stop_daemon authority "${authority[@]}" --status

if [ "$failures" != 0 ]; then
	fail "$failures checks failed (kept $root)"
fi
keep=0
pass "fixtures $fixtures hold under $bin"

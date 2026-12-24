#!/usr/bin/env bash
# shellcheck source-path=SCRIPTDIR
# An upgrade and a rollback on the same directories, in D5's order (docs/DEPENDENCY_UPGRADES.md):
# PREV's authority, relay, agent and SDK write KNOBS' corpus; the SDK, then the agent, the relay and
# the voter move to HEAD one at a time, each holding every acknowledged value; HEAD writes KNOBS'
# `upgrade` transactions; then the voter, the relay, the agent and the SDK move back to PREV one at a
# time, and PREV must read every acknowledged value, HEAD's writes included. The agent and the relay
# may instead refuse their directory once and rebuild, which the run reports. A lost acknowledged
# entry fails it.
#   fixture_roundtrip.sh PREV_BINDIR HEAD_BINDIR KNOBS
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/fixture_lib.sh"
LEG=roundtrip
usage="usage: fixture_roundtrip.sh PREV_BINDIR HEAD_BINDIR KNOBS"
prev_bin=$(cd "${1:?$usage}" && pwd)
head_bin=$(cd "${2:?$usage}" && pwd)
fixture_setup "$prev_bin" "$(cd "$(dirname "${3:?$usage}")" && pwd)/$(basename "$3")"
{
	printf 'CLUSTER=%s\nGROUP=%s\nEPOCH=%s\n' "$(hex 16)" "$(hex 16)" "$(hex 16)"
	printf 'WRITER_TOKEN=%s\nREADER_TOKEN=%s\nRELAY_TOKEN=%s\n' "$(hex 24)" "$(hex 24)" "$(hex 24)"
} >"$root/identity.env"
fixture_configs run "$root/identity.env"
sections="authority read,authority layouts,relay layouts,sdk"

settled() { # every daemon holds what the authority acknowledged
	wait_until "$READY_SECONDS" "relay: serves the authority's layouts" \
		transcript synced --port "$port" --relay-port "$relay_port" --ca "$TLS/ca.pem" --identity "$IDENTITY_FILE" --knobs "$KNOBS"
	wait_until "$READY_SECONDS" "agent: holds every namespace at the authority's revision" agent_current
}
holds() { # WHAT STATE: the running set's state equals STATE (a lost acknowledged entry differs)
	collect_state "$root/now.json"
	compare state "$2" "$root/now.json" --sections "$sections" >"$root/compare.txt" ||
		{ grep FAIL "$root/compare.txt"; fail "$1: an acknowledged value differs"; }
	pass "$1: every acknowledged value reads the same"
}
swap() { # COMPONENT BINDIR: restarts COMPONENT from BINDIR on its own directory
	local logs
	case $1 in
	sdk) use_binaries "$2" sdk ;;
	agent) stop_daemon agent "${agent[@]}" --status; use_binaries "$2" agent; recovers "agent store: ${2##*/}'s agent reopens it" start_agent ;;
	relay)
		stop_daemon relay "${relay[@]}" --status
		use_binaries "$2" relay
		logs=$(wc -c <"$case_dir/relay-run/relay.log")
		recovers "relay directory: ${2##*/}'s relay reopens it" start_relay
		if tail -c +$((logs + 1)) "$case_dir/relay-run/relay.log" | grep 'relay mirror table: layout' >/dev/null; then
			note "$(tail -c +$((logs + 1)) "$case_dir/relay-run/relay.log" | grep 'relay mirror table: layout' | head -n 1)"
			pass "relay: refused its mirror's layout once and rebuilt from upstream"
		fi
		;;
	authority) stop_daemon authority "${authority[@]}" --status; use_binaries "$2" authority; recovers "voter directory: ${2##*/}'s authority recovers it" start_authority ;;
	esac
	settled
}

# PREV writes the corpus.
start_authority
transcript record authority "$root/prev-writes.jsonl" --port "$port" --ca "$TLS/ca.pem" --identity "$IDENTITY_FILE" \
	--knobs "$KNOBS" >/dev/null || fail "PREV: the corpus"
start_relay
start_agent --initialize-managed
settled
collect_state "$root/prev.json"
pass "PREV wrote the corpus; the relay and the agent hold it"

# The upgrade, in D5's order.
for component in sdk agent relay authority; do
	swap "$component" "$head_bin"
	holds "upgrade: HEAD's $component with PREV's writes" "$root/prev.json"
done

# HEAD writes more.
transcript publish "$root/head-writes.jsonl" --expected-generation 1 --port "$port" --ca "$TLS/ca.pem" \
	--identity "$IDENTITY_FILE" --knobs "$KNOBS" || fail "HEAD: the upgrade transactions"
settled
collect_state "$root/head.json"
pass "HEAD wrote the upgrade transactions; the relay and the agent hold them"

# The rollback, in reverse.
for component in authority relay agent sdk; do
	swap "$component" "$prev_bin"
	holds "rollback: PREV's $component with every acknowledged value" "$root/head.json"
done
stop_all
keep=0
pass "round trip: PREV, HEAD and PREV again on the same directories lost no acknowledged value"

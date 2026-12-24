#!/usr/bin/env bash
# shellcheck source-path=SCRIPTDIR
# D5's configuration rule, by value: BINDIR's daemons load every file of a configuration corpus
# (tests/release/fixtures/config/: every key each loader accepts) and run on it. The authority, the
# relay and two agents (one endpoint, one pool) start and serve a published knob; the multi-voter
# authority file passes --status's strict parse. With KEYS_OF, each file keeps only the keys the same
# file under KEYS_OF has: a release's loader on the next release's corpus restricted to its own keys.
#   config_corpus.sh BINDIR CORPUS [KEYS_OF]
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/../services/lib.sh"
. "$here/corpus_env.sh"
LEG=config-corpus
corpus=$(cd "${2:?usage: config_corpus.sh BINDIR CORPUS [KEYS_OF]}" && pwd)
corpus_setup config-corpus "${1:?usage: config_corpus.sh BINDIR CORPUS [KEYS_OF]}"
if [ -n "${3:-}" ]; then
	render_corpus "$corpus" "$config" --keys-of "$(cd "$3" && pwd)"
	note "corpus $corpus restricted to the keys of $3"
else
	render_corpus "$corpus" "$config"
fi

authority=("$bin/detent-authority" --config "$config/detent-authority.json")
"${authority[@]}" --daemonize >"$root/authority.txt" 2>&1 ||
	fail "authority: detent-authority.json does not load: $(cat "$root/authority.txt")"
health_ready "$port" || fail "authority: not ready on detent-authority.json"
publish "$config" "$port" 7
wait_until 30 "authority: read of $KNOB is 7" authority_reads "$config" "$port" 7
pass "authority: detent-authority.json and authority-secrets.json load; it serves $KNOB=7"

out=$("$bin/detent-authority" --config "$config/detent-authority-voter.json" --status 2>&1) && status=0 || status=$?
case $out in
"not reachable: "*) pass "authority: detent-authority-voter.json passes the strict parse (--status: $out)" ;;
*) fail "authority: detent-authority-voter.json: --status exited $status: $out" ;;
esac

"$bin/detent-relay" --config "$config/detent-relay.json" --daemonize >"$root/relay.txt" 2>&1 ||
	fail "relay: detent-relay.json does not load: $(cat "$root/relay.txt")"
wait_until "$READY_SECONDS" "relay: health ready on detent-relay.json" health_ready "$relay_port"
pass "relay: detent-relay.json and relay-secrets.json load; it is ready"

for agent in detent-agent detent-agent-pool; do
	"$bin/detent-agent" --config "$config/$agent.json" --initialize-managed --daemonize >"$root/$agent.txt" 2>&1 ||
		fail "agent: $agent.json does not load: $(cat "$root/$agent.txt")"
	wait_until "$READY_SECONDS" "agent: $agent.json reads $KNOB=7" reads 7 --config "$config/$agent.json"
	pass "agent: $agent.json and its managed file load; detent get reads $KNOB=7"
done

keep=0
pass "configuration corpus loads"

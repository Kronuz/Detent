#!/usr/bin/env bash
# shellcheck source-path=SCRIPTDIR
# D5's configuration rule, by value: configuration stays strict. For every object of every file of the
# corpus (each top level, each nested object, each array member), the file with one unknown key added
# there is refused by BINDIR's loader with an error naming that key, and the daemon does not
# start. A main file is checked by --status's strict parse where it has one; a secrets or managed file
# by a start, which must fail; a producer credential by detent set, which reads it before it connects.
#   config_strict.sh BINDIR CORPUS
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/../services/lib.sh"
. "$here/corpus_env.sh"
LEG=config-strict
corpus=$(cd "${2:?usage: config_strict.sh BINDIR CORPUS}" && pwd)
corpus_setup config-strict "${1:?usage: config_strict.sh BINDIR CORPUS}"
render_corpus "$corpus" "$config"
clean=$root/clean
cp -Rp "$config" "$clean"

# The command that loads FILE (a corpus file name), with $config holding the variant.
load() { # FILE
	case $1 in
	detent-authority.json | detent-authority-voter.json)
		"$bin/detent-authority" --config "$config/$1" --status ;;
	authority-secrets.json)
		"$bin/detent-authority" --config "$config/detent-authority.json" --daemonize ;;
	detent-relay.json)
		"$bin/detent-relay" --config "$config/detent-relay.json" --status ;;
	relay-secrets.json)
		"$bin/detent-relay" --config "$config/detent-relay.json" --daemonize ;;
	detent-agent.json | detent-agent-pool.json)
		"$DETENT" get "$KNOB" --config "$config/$1" ;;
	managed.json)
		"$bin/detent-agent" --config "$config/detent-agent.json" --initialize-managed --daemonize ;;
	managed-pool.json)
		"$bin/detent-agent" --config "$config/detent-agent-pool.json" --initialize-managed --daemonize ;;
	producer.json)
		DETENT_PRODUCER_CONFIG="$config/producer.json" "$DETENT" set svc:feature '{"default":1}' ;;
	*) fail "harness: no loader for $1" ;;
	esac
}

checked=0
for path in "$config"/*.json; do
	file=${path##*/}
	paths=$("$python" -I "$compat/corpus.py" paths "$clean/$file") || fail "setup: paths of $file"
	while IFS= read -r where; do
		rm -rf "$config" "$root/state" "$root/relay-state" "$root"/*-run "$root"/*agent-state
		cp -Rp "$clean" "$config"
		mkdir -m 0700 "$root/state" "$root/relay-state"
		"$python" -I "$compat/corpus.py" inject "$clean/$file" "$where" "$config/$file" || fail "setup: inject $file at '$where'"
		chmod 0600 "$config/$file"
		out=$(load "$file" 2>&1) && status=0 || status=$?
		[ "$status" != 0 ] || fail "$file: an unknown key at '${where:-top}' loads (exit 0): $out"
		# The refusal names the key one way in every loader: `unknown field "KEY"` (json_fields_internal.hh).
		case $out in
		*"unknown field \"x_unknown_field\""*) ;;
		*) fail "$file: an unknown key at '${where:-top}' exits $status without naming x_unknown_field: $out" ;;
		esac
		[ -z "$(daemons)" ] || fail "$file: a daemon runs after the refusal at '${where:-top}': $(daemons)"
		checked=$((checked + 1))
		pass "$file: unknown key at '${where:-top}' refused: $(printf '%s' "$out" | tail -n 1)"
	done <<<"$paths"
done

keep=0
pass "configuration is strict: $checked objects, each refusing an unknown key"

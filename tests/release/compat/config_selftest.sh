#!/usr/bin/env bash
# config_dump.py's own checks, without a dumper: the UID placeholder rewrites no other number on any
# host (UIDs 0, 500, 501, 1000, 1001, 2002), and `carry` refuses a later corpus that drops a row, an
# exclusion or a key of release 1's, or changes a row's inputs.
#   config_selftest.sh CORPUS GOLDEN
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
corpus=$(cd "${1:?usage: config_selftest.sh CORPUS GOLDEN}" && pwd)
golden=${2:?usage: config_selftest.sh CORPUS GOLDEN}
python=${PYTHON:-python3}
failures=0
fail() { echo "FAIL config-selftest: $*"; failures=$((failures + 1)); }
pass() { echo "PASS config-selftest: $*"; }

# Each recorded all-digit value, as KEY=VALUE, besides the UID's own key.
numbers=()
while IFS= read -r line; do numbers+=("$line"); done < <(sed -n 's/^[^:]*: \([^=]*=[0-9][0-9]*\)$/\1/p' "$golden" |
	grep -v '^process.publisher_uid=' | sort -u)
[ "${#numbers[@]}" -gt 10 ] || fail "setup: $golden holds ${#numbers[@]} numbers"
for uid in 0 500 501 1000 1001 2002; do
	changed=$("$python" -I "$here/config_dump.py" placeholders "UID=$uid" -- "${numbers[@]}" "process.publisher_uid=$uid" |
		awk '{ split($1, kv, "="); if ($1 ~ /^process.publisher_uid=/) { if ($3 != "@UID@") print } else if ($3 != kv[2]) print }')
	if [ -n "$changed" ]; then
		fail "UID $uid: $(printf '%s; ' $changed)"
	else
		pass "UID $uid masks process.publisher_uid only (${#numbers[@]} numbers kept)"
	fi
done

mkdir -p .scratch
scratch=$(mktemp -d "$PWD/.scratch/config-selftest.XXXXXX")
trap 'rm -rf "$scratch"' EXIT
carry_case() { # NAME EXPECTED EDIT...: a copy of CORPUS with EDIT run in it; EXPECTED pass or a FAIL text
	local name=$1 expected=$2 out status=0
	shift 2
	rm -rf "$scratch/head" && cp -R "$corpus" "$scratch/head"
	(cd "$scratch/head" && "$@")
	out=$("$python" -I "$here/config_dump.py" carry "$corpus" "$scratch/head") || status=$?
	if [ "$expected" = pass ]; then
		[ "$status" = 0 ] && pass "carry $name" || fail "carry $name: $out"
	elif [ "$status" != 0 ] && printf '%s\n' "$out" | grep -qF -- "$expected"; then
		pass "carry $name: refused ($expected)"
	else
		fail "carry $name: expected a refusal naming '$expected', got exit $status: $out"
	fi
}
drop() { grep -v -- "$1" inputs.txt >inputs.new && mv inputs.new inputs.txt; }
add_row() { printf '%s\n' 'authority/new | full/detent-authority.json | --port 40031 | process.port | x' >>inputs.txt; }
carry_case unchanged pass true
carry_case "a row added" pass add_row
carry_case "the TMPDIR rows dropped" "row authority/env:TMPDIR" drop '/env:TMPDIR |'
carry_case "an exclusion dropped" "exclude get flag --hash" drop '^exclude get flag --hash:'
carry_case "a row's input changed" "row authority/--port changed" sed -i.bak 's/^authority\/--port | \(.*\) | --port 40022 |/authority\/--port | \1 | --port 40025 |/' inputs.txt
carry_case "a corpus key dropped" "lost key application_limits.keys" sed -i.bak 's/"keys": 500000, //' detent-authority.json
[ "$failures" = 0 ] || { echo "FAIL config-selftest: $failures checks"; exit 1; }
pass "placeholders and carry"

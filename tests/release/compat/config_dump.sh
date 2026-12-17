#!/usr/bin/env bash
# shellcheck source-path=SCRIPTDIR
# A4's effective configuration: DUMPER (release_config_dump, config_dump.cc) prints what each loader
# parsed from CORPUS's files and from CORPUS/minimal's (their required keys only, so every default
# shows), one `FILE: key=value` line each, the run's paths, ports, identity and tokens written back
# as their @NAME@ placeholders. Without GOLDEN it prints them; with GOLDEN every line of GOLDEN must
# appear unchanged (a later release may add keys, never change or drop one). Runs no daemon.
#   config_dump.sh DUMPER CORPUS [GOLDEN]
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/../services/lib.sh"
LEG='config-effective'
usage="usage: config_dump.sh DUMPER CORPUS [GOLDEN]"
dumper=$(cd "$(dirname "${1:?$usage}")" && pwd)/${1##*/}
corpus=$(cd "${2:?$usage}" && pwd)
golden=${3:-}
python=${PYTHON:-python3}
[ -x "$dumper" ] || fail "setup: $dumper is missing"
ACCOUNT=$(id -un)
mkdir -p .scratch
root=$(mktemp -d "$PWD/.scratch/config-effective.XXXXXX")
trap 'rm -rf "$root"' EXIT
TLS=$root/tls
make_certificates "$TLS"
mkdir -m 0700 "$root/full" "$root/minimal"
load_identity "$root/full"
spki=$(openssl x509 -in "$TLS/leaf.pem" -noout -pubkey | openssl pkey -pubin -outform der | openssl dgst -sha256 | sed 's/^.*= *//')
# Ports no daemon binds, distinct from every value the corpus holds.
values=("ROOT=$root" "TLS=$TLS" "PORT=40001" "RELAY_PORT=40002" "VOTER_PORT=40003" "PEER_PORT=40004"
	"SPKI=$spki" "UID=$(id -u)" "CLUSTER=$CLUSTER" "GROUP=$GROUP" "EPOCH=$EPOCH"
	"WRITER_TOKEN=$WRITER_TOKEN" "READER_TOKEN=$READER_TOKEN" "RELAY_TOKEN=$RELAY_TOKEN")
render() { # SRC OUT: the templates filled, each file private; the minimal ones name the full set's secrets
	"$python" -I "$here/corpus.py" render "$1" "$2" "${values[@]}" "CONFIG=$2" "FULL=$root/full" ||
		fail "setup: render $1"
	chmod 0600 "$2"/*.json
}
render "$corpus" "$root/full"
[ ! -d "$corpus/minimal" ] || render "$corpus/minimal" "$root/minimal"

# The dumper runs in an environment of its own: no DETENT_* override, and the default directories
# under ROOT.
dump() { # SET FILE ROLE [ARG]: DUMPER's lines for SET/FILE, each prefixed by SET/FILE
	local set=$1 file=$2 role=$3
	shift 3
	[ -f "$root/$set/$file" ] || return 0
	env -i PATH="$PATH" HOME="$root/home" XDG_RUNTIME_DIR="$root/run" XDG_STATE_HOME="$root/state" \
		"$dumper" "$role" "$root/$set/$file" "$@" >"$root/out.txt" 2>"$root/err.txt" ||
		fail "$set/$file does not load: $(cat "$root/err.txt")"
	sed "s|^|$set/$file: |" "$root/out.txt" >>"$root/raw.txt"
}
: >"$root/raw.txt"
for set in full minimal; do
	dump "$set" detent-authority.json authority
	dump "$set" detent-authority-voter.json authority
	dump "$set" detent-relay.json relay
	dump "$set" managed.json managed "$root/agent-state"
	dump "$set" managed-pool.json managed "$root/agent-state"
	dump "$set" detent-agent.json agent
	dump "$set" detent-agent-pool.json agent
done
# The run's values back to their placeholders: the longest first, so a path's prefix never wins. A
# token's SHA-256 (the relay keeps only that) is NAME_SHA256.
"$python" -I - "$root/raw.txt" "${values[@]}" "CONFIG=$root/full" "CONFIG=$root/minimal" >"$root/effective.txt" <<'EOF'
import hashlib, sys
lines = open(sys.argv[1], encoding="utf-8").read().splitlines()
pairs = [a.split("=", 1) for a in sys.argv[2:]]
pairs += [[n + "_SHA256", hashlib.sha256(v.encode()).hexdigest()] for n, v in pairs if n.endswith("_TOKEN")]
numeric = {v: n for n, v in pairs if v.isdigit()}
texts = sorted(((v, n) for n, v in pairs if not v.isdigit()), key=lambda p: -len(p[0]))
for line in lines:
    key, value = line.split("=", 1)
    if value in numeric:
        value = f"@{numeric[value]}@"
    else:
        for text, name in texts:
            value = value.replace(text, f"@{name}@")
    print(f"{key}={value}")
EOF
if [ -z "$golden" ]; then
	cat "$root/effective.txt"
	exit 0
fi
"$python" -I - "$golden" "$root/effective.txt" <<'EOF'
import sys
def table(path):
    out = {}
    for line in open(path, encoding="utf-8").read().splitlines():
        key, value = line.split("=", 1)
        out[key] = value
    return out
golden, now = table(sys.argv[1]), table(sys.argv[2])
failures = 0
for key, value in golden.items():
    if key not in now:
        print(f"FAIL config-effective: {key}: dropped (was {value})")
        failures += 1
    elif now[key] != value:
        print(f"FAIL config-effective: {key}: {value} became {now[key]}")
        failures += 1
added = sorted(set(now) - set(golden))
for key in added:
    print(f"NOTE config-effective: {key}={now[key]} is new")
if failures:
    sys.exit(1)
print(f"PASS config-effective: {len(golden)} effective values as recorded, {len(added)} new")
EOF

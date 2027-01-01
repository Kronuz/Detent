#!/usr/bin/env bash
# shellcheck source-path=SCRIPTDIR
# A4's effective configuration and operator inputs, by value: DUMPER (release_config_dump,
# config_dump.cc) prints what each loader parsed from CORPUS's files, from CORPUS/minimal's (their
# required keys only, so every default shows) and, for each row of CORPUS/inputs.txt, from a file,
# flags and variables with one input set to a value that is not its default; the run's paths, ports,
# identity, certificates and tokens are written back as their @NAME@ placeholders (config_dump.py).
# Without GOLDEN it prints them; with GOLDEN every recorded line must hold (a later release may add
# keys, never change or drop one); --record writes GOLDEN; --later checks a later release's DUMPER,
# whose inputs the table does not name yet are new, not gaps, and requires HEAD_CORPUS (the later
# release's) to keep CORPUS's rows, exclusions and keys. Each --image is a built program of ROLE
# (authority, relay, agent, get): the census it carries must equal the dumper's `inputs ROLE`. Runs
# no daemon.
#   config_dump.sh [--record] DUMPER CORPUS [GOLDEN] [--image ROLE=IMAGE]...
#   config_dump.sh --later DUMPER CORPUS GOLDEN HEAD_CORPUS
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/../services/lib.sh"
LEG='config-effective'
usage="usage: config_dump.sh [--record] DUMPER CORPUS [GOLDEN] [--image ROLE=IMAGE]... | --later DUMPER CORPUS GOLDEN HEAD_CORPUS"
images=()
words=()
while [ $# -gt 0 ]; do
	case $1 in
	--image) [ $# -ge 2 ] || fail "setup: $usage"
		images+=(--image "${2%%=*}=$(cd "$(dirname "${2#*=}")" && pwd)/${2##*/}") && shift 2 ;;
	*) words+=("$1") && shift ;;
	esac
done
set -- ${words[@]+"${words[@]}"}
mode=print
case ${1:-} in --record) mode=record && shift ;; --later) mode=later && shift ;; esac
dumper=$(cd "$(dirname "${1:?$usage}")" && pwd)/${1##*/}
corpus=$(cd "${2:?$usage}" && pwd)
golden=${3:-}
head_corpus=${4:-}
[ "$mode" != later ] || head_corpus=$(cd "${head_corpus:?$usage}" && pwd)
if [ -n "$golden" ] && [ "$mode" = print ]; then mode=check; fi
[ -n "$golden" ] || [ "$mode" = print ] || fail "setup: $usage"
python=${PYTHON:-python3}
[ -x "$dumper" ] || fail "setup: $dumper is missing"
ACCOUNT=$(id -un)
root=$(scratch_root config-effective)
trap 'rm -rf "$root"' EXIT
TLS=$root/tls
make_certificates "$TLS"
make_certificates "$root/tls2"
mkdir -m 0700 "$root/full" "$root/minimal" "$root/rows" "$root/tmp"
load_identity "$root/full"
sha256() { openssl dgst -sha256 | sed 's/^.*= *//'; }
spki() { openssl x509 -in "$1" -noout -pubkey | openssl pkey -pubin -outform der | sha256; }
der() { openssl x509 -in "$1" -outform der | sha256; }
case $(uname -s) in
Darwin) user_config="Library/Application Support/Detent" user_state="Library/Application Support/Detent/state"
	system_config="Library/Application Support/Detent" system_publisher=_detent ;;
FreeBSD) user_config=.config/detent user_state=.local/state/detent system_config=usr/local/etc/detent \
	system_publisher=detent ;;
*) user_config=.config/detent user_state=.local/state/detent system_config=etc/detent system_publisher=detent ;;
esac
case $(uname -s) in
Linux) system_run=run/detent system_state=var/lib/detent system_agent_state=var/lib/detent-agent ;;
*) system_run=var/run/detent system_state=var/db/detent system_agent_state=var/db/detent-agent ;;
esac
# The dumper's host (D4): its system locations under $root/system, its UID 60123 (config_dump.cc).
system=$root/system
# Ports no daemon binds, distinct from every value the corpus and the rows hold.
values=("ROOT=$root" "TLS=$TLS" "TLS2=$root/tls2" "ROWS=$root/rows" "PORT=40001" "RELAY_PORT=40002"
	"VOTER_PORT=40003" "PEER_PORT=40004" "SPKI=$(spki "$TLS/leaf.pem")" "SPKI2=$(spki "$root/tls2/leaf.pem")"
	"CA_SHA256=$(der "$TLS/ca.pem")" "LEAF_SHA256=$(der "$TLS/leaf.pem")" "CA2_SHA256=$(der "$root/tls2/ca.pem")"
	"LEAF2_SHA256=$(der "$root/tls2/leaf.pem")"
	"USER_CONFIG=$user_config" "USER_STATE=$user_state" "SYSTEM_RUN=$system/$system_run"
	"SYSTEM_STATE=$system/$system_state" "SYSTEM_AGENT_STATE=$system/$system_agent_state" "SYSTEM_CONFIG=$system/$system_config" "SYSTEM_PUBLISHER=$system_publisher" "CLUSTER=$CLUSTER" "GROUP=$GROUP" "EPOCH=$EPOCH"
	"WRITER_TOKEN=$WRITER_TOKEN" "READER_TOKEN=$READER_TOKEN" "RELAY_TOKEN=$RELAY_TOKEN")
render() { # SRC OUT: the templates filled, each file private; the minimal ones name the full set's secrets
	# The corpus's publisher_user is the dumper host's UID (60123), printed as itself.
	"$python" -I "$here/corpus.py" render "$1" "$2" "${values[@]}" "UID=60123" "CONFIG=$2" "FULL=$root/full" ||
		fail "setup: render $1"
	chmod 0600 "$2"/*.json
}
render "$corpus" "$root/full"
[ ! -d "$corpus/minimal" ] || render "$corpus/minimal" "$root/minimal"
[ ! -d "$corpus/rows" ] || render "$corpus/rows" "$root/rows"
# config_dump.py prints its own FAIL lines; its exit is this script's, with no harness line after them.
status=0
"$python" -I "$here/config_dump.py" "$mode" "$dumper" "$corpus" "$root" "$golden" "$head_corpus" "${values[@]}" \
	"CONFIG=$root/full" "CONFIG=$root/minimal" ${images[@]+"${images[@]}"} || status=$?
exit "$status"

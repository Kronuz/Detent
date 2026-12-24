# shellcheck shell=bash
# Shared harness of the service lifecycle legs (lifecycle.sh, unmanaged.sh).
# Sourced, not run. Bash 3.2 compatible (macOS /bin/bash). Every failed check prints one
# "FAIL <what>" line and exits 1; every passed one prints "PASS <what>".

# shellcheck source=scratch.sh
. "$(dirname "${BASH_SOURCE[0]}")/scratch.sh"

# The HTTP routes this harness calls, the one place it names them (api-unprefixed drops the prefixes).
ROUTES='health=/health open=/open transactions=/transactions read=/read'

route() { # NAME: the path of route NAME
	local entry
	for entry in $ROUTES; do
		if [ "${entry%%=*}" = "$1" ]; then printf '%s\n' "${entry#*=}"; return 0; fi
	done
	fail "harness: no route named $1"
}

LEG=${LEG:-}
fail() { printf 'FAIL %s%s\n' "${LEG:+$LEG: }" "$*"; exit 1; }
pass() { printf 'PASS %s%s\n' "${LEG:+$LEG: }" "$*"; }
note() { printf '  %s\n' "$*"; }

# A command that fails outside a check ends the run (set -e) with one FAIL line naming it; inside a
# command substitution's subshell the caller's check decides.
harness_error() { # STATUS SOURCE LINE COMMAND
	[ "$BASH_SUBSHELL" != 0 ] || fail "harness: ${2##*/}:$3: $4 exited $1"
}
set -E
trap 'harness_error $? "${BASH_SOURCE[0]}" "$LINENO" "$BASH_COMMAND"' ERR

# Seconds a daemon gets to become ready, and to stop after SIGTERM (its drain bound is 35 s).
READY_SECONDS=${READY_SECONDS:-120}
STOP_SECONDS=${STOP_SECONDS:-40}

wait_until() { # SECONDS WHAT CMD...: runs CMD every half second until it succeeds; else FAIL WHAT
	local seconds=$1 what=$2 deadline
	shift 2
	deadline=$(($(date +%s) + seconds))
	while :; do
		if "$@" >/dev/null 2>&1; then return 0; fi
		if [ "$(date +%s)" -ge "$deadline" ]; then fail "$what (not within $seconds s)"; fi
		sleep 0.5
	done
}

hex() { od -An -N"$1" -tx1 /dev/urandom | tr -d ' \n'; } # BYTES: 2*BYTES random hex digits

mode_owner() { # PATH: "<octal mode> <owner>"
	if stat -c '%a %U' / >/dev/null 2>&1; then stat -c '%a %U' "$1"; else stat -f '%Lp %Su' "$1"; fi
}

check_path() { # PATH MODE OWNER: PATH exists with that mode and owner
	local found
	found=$(mode_owner "$1" 2>/dev/null) || fail "directories: $1 is missing"
	[ "$found" = "$2 $3" ] || fail "directories: $1 is mode and owner '$found', expected '$2 $3'"
	pass "$1 is $2 $3"
}

# The --version contract (rc5-install): one line "<binary> <MAJOR.MINOR.PATCH> (<commit>)", exit 0.
# EXPECTED_VERSION, when set, is the MAJOR.MINOR.PATCH the line must carry.
check_version() { # BINARY NAME
	local out status=0 lines
	out=$("$1" --version 2>&1) || status=$?
	[ "$status" = 0 ] || fail "version: $2 --version exited $status: $out"
	lines=$(printf '%s\n' "$out" | wc -l | tr -d ' ')
	[ "$lines" = 1 ] || fail "version: $2 --version printed $lines lines: $out"
	printf '%s\n' "$out" | grep -Eq "^$2 [0-9]+\.[0-9]+\.[0-9]+ \([0-9a-f]{7,40}\)\$" ||
		fail "version: $2 --version printed '$out', not '$2 <MAJOR.MINOR.PATCH> (<commit>)'"
	if [ -n "${EXPECTED_VERSION:-}" ]; then
		printf '%s\n' "$out" | grep "^$2 $EXPECTED_VERSION (" >/dev/null ||
			fail "version: $2 --version printed '$out', expected version $EXPECTED_VERSION"
	fi
	pass "$out"
}

# Files: certificates, identities and configurations. CONFIG is the configuration directory; the
# caller chooses where state lives. AS_ROOT=1 gives files the owners the file permissions table
# names (root, or ACCOUNT); otherwise the caller owns them all.
ACCOUNT=${ACCOUNT:-detent}
AS_ROOT=${AS_ROOT:-0}
NAMESPACE=svc
KNOB=svc:feature

own() { # OWNER[:GROUP] MODE PATH
	if [ "$AS_ROOT" = 1 ]; then chown "$1" "$3"; fi
	chmod "$2" "$3"
}

make_certificates() { # DIR: a throwaway CA and one localhost leaf (DIR/ca.pem, DIR/leaf.pem, DIR/leaf.key)
	local dir=$1
	mkdir -p "$dir"
	printf '[req]\ndistinguished_name=dn\n[dn]\n' >"$dir/request.cnf"
	printf 'basicConstraints=critical,CA:FALSE\nkeyUsage=critical,digitalSignature,keyEncipherment\nextendedKeyUsage=serverAuth,clientAuth\nsubjectAltName=DNS:localhost\nsubjectKeyIdentifier=hash\nauthorityKeyIdentifier=keyid,issuer\n' >"$dir/leaf.ext"
	openssl req -config "$dir/request.cnf" -sha256 -x509 -newkey rsa:2048 -nodes -days 2 \
		-subj /CN=Detent-Services-CA -keyout "$dir/ca.key" -out "$dir/ca.pem" \
		-addext basicConstraints=critical,CA:TRUE -addext keyUsage=critical,keyCertSign,cRLSign \
		-addext subjectKeyIdentifier=hash >/dev/null 2>&1 || fail "setup: CA certificate"
	openssl req -config "$dir/request.cnf" -sha256 -new -newkey rsa:2048 -nodes -subj /CN=localhost \
		-keyout "$dir/leaf.key" -out "$dir/leaf.csr" >/dev/null 2>&1 || fail "setup: leaf request"
	openssl x509 -sha256 -req -in "$dir/leaf.csr" -CA "$dir/ca.pem" -CAkey "$dir/ca.key" -CAcreateserial \
		-days 2 -extfile "$dir/leaf.ext" -out "$dir/leaf.pem" >/dev/null 2>&1 || fail "setup: leaf certificate"
	rm -f "$dir/ca.key" "$dir/leaf.csr" "$dir/ca.srl" "$dir/request.cnf" "$dir/leaf.ext"
	own "root" 0644 "$dir/ca.pem"
	own "root" 0644 "$dir/leaf.pem"
	own "$ACCOUNT" 0600 "$dir/leaf.key"
}

# One identity and two tokens per run, kept in CONFIG/harness.env for every later step.
load_identity() { # CONFIG
	if [ ! -f "$1/harness.env" ]; then
		{
			printf 'CLUSTER=%s\nGROUP=%s\nEPOCH=%s\n' "$(hex 16)" "$(hex 16)" "$(hex 16)"
			printf 'WRITER_TOKEN=%s\nREADER_TOKEN=%s\nRELAY_TOKEN=%s\n' "$(hex 24)" "$(hex 24)" "$(hex 24)"
		} >"$1/harness.env"
		chmod 0600 "$1/harness.env"
	fi
	# shellcheck disable=SC1091
	. "$1/harness.env"
	IDENTITY="\"cluster\":\"$CLUSTER\",\"group\":\"$GROUP\",\"epoch\":\"$EPOCH\""
}

write_authority_config() { # CONFIG STATE TLS PORT: detent-authority.json and its secrets file
	local config=$1 state=$2 tls=$3 port=$4
	load_identity "$config"
	cat >"$config/authority-secrets.json" <<EOF
{"credentials":[
 {"token":"$WRITER_TOKEN","producer":"writer","namespaces":["$NAMESPACE"]},
 {"token":"$READER_TOKEN","producer":"reader","principal":"reader","publish":false,"namespaces":["$NAMESPACE"]}]}
EOF
	own "$ACCOUNT" 0600 "$config/authority-secrets.json"
	cat >"$config/detent-authority.json" <<EOF
{$IDENTITY,"directory":"$state/authority","port":$port,"secrets":"$config/authority-secrets.json",
 "publisher_tls":{"certificate":"$tls/leaf.pem","key":"$tls/leaf.key","ca":"$tls/ca.pem"}}
EOF
	own "root:$ACCOUNT" 0640 "$config/detent-authority.json"
}

write_agent_config() { # CONFIG TLS PORT [EXTRA_JSON_FIELDS]: detent-agent.json and managed.json
	local config=$1 tls=$2 port=$3 extra=${4:-}
	load_identity "$config"
	cat >"$config/managed.json" <<EOF
{"cluster":"$CLUSTER","namespaces":["$NAMESPACE"],"token":"$READER_TOKEN","address":"127.0.0.1",
 "port":$port,"hostname":"localhost","ca":"$tls/ca.pem","retry_interval_ms":100,"reconnect_maximum_ms":1000}
EOF
	own "$ACCOUNT" 0600 "$config/managed.json"
	printf '{"managed_path":"%s"%s}\n' "$config/managed.json" "$extra" >"$config/detent-agent.json"
	own "root" 0644 "$config/detent-agent.json"
}

write_relay_config() { # CONFIG STATE TLS UPSTREAM_PORT PORT [EXTRA_JSON_FIELDS]: detent-relay.json, its secrets
	local config=$1 state=$2 tls=$3 upstream=$4 port=$5 extra=${6:-}
	load_identity "$config"
	cat >"$config/relay-secrets.json" <<EOF
{"upstream_token":"$READER_TOKEN",
 "credentials":[{"token":"$RELAY_TOKEN","principal":"reader","namespaces":["$NAMESPACE"]}]}
EOF
	own "$ACCOUNT" 0600 "$config/relay-secrets.json"
	cat >"$config/detent-relay.json" <<EOF
{"address":"127.0.0.1","port":$port,"hostname":"localhost","certificate":"$tls/leaf.pem",
 "private_key":"$tls/leaf.key","ca":"$tls/ca.pem","secrets":"$config/relay-secrets.json",
 "mirror":{"directory":"$state/mirror","cluster":"$CLUSTER","namespaces":["$NAMESPACE"],
  "upstreams":[{"address":"127.0.0.1","port":$upstream}],"hostname":"localhost","interval_ms":100,
  "reconnect_maximum_ms":1000}$extra}
EOF
	own "root:$ACCOUNT" 0640 "$config/detent-relay.json"
}

# Publishing: one producer session per run; its sequence lives in CONFIG/sequence.
api() { # CONFIG PORT ROUTE BODY_FIELDS: POST to the authority with the writer's token, prints the answer
	load_identity "$1"
	curl -fsS --max-time 10 --cacert "$TLS/ca.pem" --resolve "localhost:$2:127.0.0.1" \
		-H "Authorization: Bearer $WRITER_TOKEN" -H 'Content-Type: application/json' \
		--data "{$IDENTITY${4:+,$4}}" "https://localhost:$2$(route "$3")"
}

open_session() { # CONFIG PORT: opens the writer's session once, keeping the generation its answer names (D262)
	[ -f "$1/sequence" ] && return 0
	local answer
	answer=$(api "$1" "$2" open '"expected_generation":0,"nonce":"'"$(hex 16)"'"') ||
		fail "publish: open at the authority failed"
	printf '%s\n' "$answer" | sed -nE 's/.*"generation":([0-9]+).*/\1/p' >"$1/generation"
	[ -s "$1/generation" ] || fail "publish: open answered $answer"
	echo 0 >"$1/sequence"
}

publish() { # CONFIG PORT VALUE: sets KNOB's default to VALUE
	local sequence answer
	open_session "$1" "$2"
	sequence=$(($(cat "$1/sequence") + 1))
	answer=$(api "$1" "$2" transactions "\"generation\":$(cat "$1/generation"),\"sequence\":$sequence,\"namespace\":\"$NAMESPACE\",\"operations\":[{\"key\":\"$KNOB\",\"value\":{\"default\":$3}}]") ||
		fail "publish: transaction $sequence failed"
	printf '%s\n' "$answer" | grep '"status":"applied"' >/dev/null || fail "publish: transaction $sequence answered $answer"
	echo "$sequence" >"$1/sequence"
}

authority_reads() { # CONFIG PORT VALUE: the authority's read of KNOB holds VALUE
	api "$1" "$2" read "\"namespace\":\"$NAMESPACE\",\"keys\":[\"$KNOB\"]" | grep "\"default\":$3" >/dev/null
}

health_ready() { # PORT: the daemon on PORT answers health with "ready":true
	curl -fsS --max-time 2 --cacert "$TLS/ca.pem" --resolve "localhost:$1:127.0.0.1" \
		"https://localhost:$1$(route health)" | grep '"ready":true' >/dev/null
}

reads() { # VALUE ARGS...: `detent get KNOB ARGS...` prints VALUE
	[ "$("$DETENT" get "$KNOB" "${@:2}" 2>/dev/null)" = "$1" ]
}

# The resource limit checks (D7): the agent's locked-memory limit is unlimited.
memlock_unlimited() { # PID
	case $(uname -s) in
	Linux) grep -Eq '^Max locked memory +unlimited +unlimited' "/proc/$1/limits" ;;
	FreeBSD) procstat -l "$1" | grep -Eq 'memorylocked +infinity +infinity' ;;
	Darwin) # launchctl procinfo's "resource limits": "memlock (soft) => (infinity)", then "(hard)".
		[ "$(launchctl procinfo "$1" 2>/dev/null | grep -Ec '^[[:space:]]*memlock \((soft|hard)\) => \(infinity\)$')" = 2 ] ;;
	*) return 1 ;;
	esac
}

check_memlock() { # PID
	if memlock_unlimited "$1"; then
		pass "the agent's locked-memory limit is unlimited"
	else
		case $(uname -s) in
		Linux) note "$(grep 'Max locked memory' "/proc/$1/limits")" ;;
		FreeBSD) note "$(procstat -l "$1" | grep memorylocked)" ;;
		Darwin) note "$(launchctl procinfo "$1" 2>&1 | grep -i -A2 memlock)" ;;
		esac
		fail "memlock: the agent's locked-memory limit is not unlimited"
	fi
}

# The agent's residency (D7): the last residency line its log holds says on, with at least one file
# wired and the wired bytes and files within the default cap (store_residency.hh's ResidencyCap).
RESIDENCY_CAP_BYTES=268435456
RESIDENCY_CAP_FILES=16000
last_residency() { # LOG_CMD...: the last residency line LOG_CMD prints
	local out
	out=$("$@" 2>/dev/null) || true
	grep -Eo 'residency (on|off|partial|disabled).*' <<<"$out" | tail -n 1
}
logged_residency() { [ -n "$(last_residency "$@")" ]; } # LOG_CMD...

check_residency() { # LOG_CMD...: the log of one agent process (after its start)
	local line bytes files
	wait_until "$READY_SECONDS" "residency: the agent logs no residency line" logged_residency "$@"
	line=$(last_residency "$@")
	case $line in
	"residency on: "*) ;;
	*) fail "residency: the agent logged '$line', expected 'residency on'" ;;
	esac
	bytes=$(sed -n 's/^residency on: \([0-9][0-9]*\) bytes in \([0-9][0-9]*\) files wired.*/\1/p' <<<"$line")
	files=$(sed -n 's/^residency on: \([0-9][0-9]*\) bytes in \([0-9][0-9]*\) files wired.*/\2/p' <<<"$line")
	[ -n "$bytes" ] && [ -n "$files" ] || fail "residency: unparsed line '$line'"
	[ "$files" -ge 1 ] || fail "residency: '$line' wires no file"
	[ "$bytes" -le "$RESIDENCY_CAP_BYTES" ] && [ "$files" -le "$RESIDENCY_CAP_FILES" ] ||
		fail "residency: '$line' is past the default cap ($RESIDENCY_CAP_BYTES bytes, $RESIDENCY_CAP_FILES files)"
	pass "residency on: $bytes bytes in $files files wired, within the default cap ($RESIDENCY_CAP_BYTES bytes, $RESIDENCY_CAP_FILES files)"
}

gone() { # PID: the process has exited
	! kill -0 "$1" 2>/dev/null || case $(ps -o stat= -p "$1" 2>/dev/null) in Z*) true ;; *) false ;; esac
}

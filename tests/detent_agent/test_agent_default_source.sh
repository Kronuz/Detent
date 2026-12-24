#!/usr/bin/env bash
# The agent's default source as one user (design C5; D3, D4, B9; ruling A2 of agent-default-source):
# D3's S/founded/managed.json through the door, the --system generation default, and D4's store
# created through the door's descriptor. HOOKED is detent-agent's test-only twin, which holds at a
# named phase (DETENT_AGENT_HOLD_AT) until the test releases it; it stands as detent's sibling, the
# agent detent get starts. Another user's S and root are test_agent_default_source_container.sh's.
# Prints one PASS or FAIL line per check and exits 1 on any FAIL; `setup:` lines are the harness's.
#   test_agent_default_source.sh DETENT DETENT_AGENT HOOKED CA_PEM
set -uo pipefail

absolute() { echo "$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"; }
for file in "$@"; do [ -e "$file" ] || { echo "setup: $file is missing"; exit 2; }; done
reader=$(absolute "$1") agent=$(absolute "$2") hooked=$(absolute "$3") ca=$(absolute "$4")
status=0
pass() { echo "PASS $*"; }
fail() { echo "FAIL $*"; status=1; }
setup() { echo "setup: $*"; exit 2; }

mkdir -p .scratch
root=$(mktemp -d "$PWD/.scratch/default-source.XXXXXX") || setup "scratch directory"
pids=()
cleanup() {
	for pid in "${pids[@]}"; do kill -KILL "$pid" 2>/dev/null; done
	for held in "$root"/hold-*.held; do [ -e "$held" ] && kill -KILL "$(cat "$held")" 2>/dev/null; done
	chmod -R u+rwx "$root" 2>/dev/null
	rm -rf "$root"
}
trap cleanup EXIT
bin=$root/bin
mkdir -p "$bin" "$root/config" "$root/home" || setup "directories"
cp "$reader" "$bin/detent" && cp "$hooked" "$bin/detent-agent" || setup "detent beside the twin" # copies: detent starts the sibling of its resolved path
hex() { od -An -tx1 -N"$1" /dev/urandom | tr -d ' \n'; }
managed=$root/managed.json
printf '{"cluster":"%s","namespaces":["svc"],"token":"%s","address":"127.0.0.1","port":1,"hostname":"localhost","ca":"%s","retry_interval_ms":100,"reconnect_maximum_ms":1000}\n' \
	"$(hex 16)" "$(hex 24)" "$ca" >"$managed" && chmod 0600 "$managed" || setup "managed.json"
nosource='detent: no source configured; pass --managed PRIVATE_CONFIG or --generation-dir PATH'
uid=$(id -u)

# run ENV... CMD...: CMD with only ENV, a private runtime directory and the test's config directory.
case_number=0
run() {
	env -i PATH=/usr/bin:/bin XDG_CONFIG_HOME="$root/config" DETENT_RUNTIME_DIR="$root/run$case_number" "$@"
}
# stat's GNU form (-c) or BSD form (-f), as this host's stat accepts it: path, owner, mode, type.
if stat -c %a / >/dev/null 2>&1; then
	mode_of() { stat -c %a "$1"; }
	entry=(-c '%n %U %a %F')
elif stat -f %Lp / >/dev/null 2>&1; then
	mode_of() { stat -f %Lp "$1"; }
	entry=(-f '%N %Su %Lp %HT')
else
	setup "stat takes neither -c nor -f"
fi
# snapshot DIR: every entry beneath it with its owner and mode, for "entry for entry as before". One
# without DIR's own line read nothing, which would compare equal to another: it fails the test.
snapshot() {
	local entries
	entries=$(find "$1" -exec stat "${entry[@]}" {} + 2>/dev/null | sort)
	if ! awk -v dir="$1 " 'index($0, dir) == 1 { found = 1 } END { exit !found }' <<<"$entries"; then
		echo "FAIL snapshot $1: its own entry is missing" >&2
		: >"$root/snapshot-failed"
	fi
	printf '%s\n' "$entries"
}
founded() { # S: S the caller's own, holding founded/managed.json
	mkdir -p "$1/founded" && chmod 0700 "$1" "$1/founded" && cp "$managed" "$1/founded/managed.json" &&
		chmod 0600 "$1/founded/managed.json" || setup "founded $1"
}
wait_file() { # FILE SECONDS: FILE exists within SECONDS
	local i=0
	until [ -e "$1" ]; do
		[ $((i++)) -ge $(($2 * 20)) ] && return 1
		sleep 0.05
	done
}
wait_exit() { # PID SECONDS: PID's exit status, or 124 after SECONDS, when it is killed
	local i=0
	while kill -0 "$1" 2>/dev/null; do
		if [ $((i++)) -ge $(($2 * 20)) ]; then
			kill -KILL "$1" 2>/dev/null
			wait "$1" 2>/dev/null
			return 124
		fi
		sleep 0.05
	done
	wait "$1"
}
# start NAME HOLD PHASE ENV... CMD...: CMD in the background, its twin holding at PHASE on HOLD;
# sets started (CMD's pid), out and err (its output files).
start() {
	local name=$1 hold=$2 phase=$3
	shift 3
	case_number=$((case_number + 1))
	out=$root/$name.out err=$root/$name.err
	run DETENT_AGENT_HOLD_AT="$phase" DETENT_AGENT_HOLD_FILE="$hold" "$@" >"$out" 2>"$err" &
	started=$!
	pids+=("$started")
}
held_pid() { cat "$1.held"; } # HOLD: the held twin's pid
release() { [ ! -e "$1.held" ] || kill -KILL "$(held_pid "$1")" 2>/dev/null; } # HOLD: stops a held twin

# expect NAME CODE STDOUT STDERR ENV... CMD...: the exit, stdout and stderr whole, within 60 s
# (124 after). Output goes to files, which an agent CMD starts cannot hold open.
expect() {
	local name=$1 code=$2 want_out=$3 want_err=$4
	shift 4
	case_number=$((case_number + 1))
	local got_out got_err rc
	run "$@" >"$root/stdout" 2>"$root/stderr" &
	wait_exit $! 60 && rc=0 || rc=$?
	got_out=$(cat "$root/stdout") got_err=$(cat "$root/stderr")
	if [ "$rc" != "$code" ]; then
		fail "$name: exit $rc, want $code (stdout: $got_out; stderr: $got_err)"
	elif [ "$got_out" != "$want_out" ]; then
		fail "$name: stdout \"$got_out\", want \"$want_out\""
	elif [ "$got_err" != "$want_err" ]; then
		fail "$name: stderr \"$got_err\", want \"$want_err\""
	else
		pass "$name"
	fi
}

# D3's gate: no managed default but from an S that opens as the caller's own.
expect "no source: HOME an empty directory" 1 "" "$nosource" HOME="$root/home" "$bin/detent" get svc:k
expect "no source: HOME and XDG_STATE_HOME unset" 1 "" "$nosource" "$bin/detent" get svc:k
for shape in 0000 0770 link; do
	states=$root/states-$shape
	mkdir -p "$states" || setup "$states"
	if [ "$shape" = link ]; then
		founded "$root/real-$shape"
		ln -s "$root/real-$shape" "$states/detent" || setup "link S"
	else
		founded "$states/detent"
		chmod "$shape" "$states/detent"
	fi
	before=$(snapshot "$states")
	hold=$root/hold-$shape
	expect "no source: S $shape holding founded/managed.json" 1 "" "$nosource" \
		XDG_STATE_HOME="$states" DETENT_AGENT_HOLD_AT=door DETENT_AGENT_HOLD_FILE="$hold" "$bin/detent" get svc:k
	[ "$before" = "$(snapshot "$states")" ] && [ ! -e "$hold.held" ] && pass "S $shape: nothing started or created" ||
		fail "S $shape: an agent started or S changed"
	release "$hold"
	chmod 0700 "$states/detent" 2>/dev/null
done

# --status gains the generation line from S/founded/managed.json and keeps its exit.
expect "--status, no founded file" 1 "not running" "" XDG_STATE_HOME="$root/status-parent" "$agent" --status
founded "$root/status-parent/detent"
case_number=$((case_number + 1))
got=$(run XDG_STATE_HOME="$root/status-parent" "$agent" --status 2>&1) && rc=0 || rc=$?
if [ "$rc" = 1 ] && [ "$(sed -n 1p <<<"$got")" = "not running" ] &&
	grep -q '^local generation unavailable: ' <<<"$(sed -n 2p <<<"$got")" && [ "$(wc -l <<<"$got")" -eq 2 ]; then
	pass "--status with S/founded/managed.json: not running, the generation line, exit 1"
else
	fail "--status with S/founded/managed.json: exit $rc: $got"
fi

# A named generation directory wins over D3: it starts nothing and answers at once.
states=$root/states-named
founded "$states/detent"
hold=$root/hold-named
expect "--generation-dir with S/founded/managed.json starts nothing" 1 "" \
	"ERR unavailable: svc:k (no durable local generation available)" \
	XDG_STATE_HOME="$states" DETENT_AGENT_HOLD_AT=door DETENT_AGENT_HOLD_FILE="$hold" \
	"$bin/detent" get svc:k --generation-dir "$root/missing"
[ ! -e "$hold.held" ] && [ ! -e "$states/detent/agent" ] && pass "--generation-dir: no agent, no S/agent" ||
	fail "--generation-dir: an agent started or S/agent was created"
release "$hold"

# Neither named: detent get starts the agent from S/founded/managed.json, which creates S/agent
# through the door (D4) and opens its store.
states=$root/states-found
founded "$states/detent"
hold=$root/hold-found
start found "$hold" opened XDG_STATE_HOME="$states" "$bin/detent" get svc:k --default 5
if wait_file "$hold.held" 20; then
	s_agent=$states/detent/agent
	[ -d "$s_agent" ] && [ "$(mode_of "$s_agent")" = 700 ] && [ -e "$s_agent/owner.lock" ] &&
		pass "neither named: the agent starts from S/founded/managed.json and opens S/agent (0700)" ||
		fail "neither named: S/agent is not a 0700 store: $(snapshot "$states")"
	kill -KILL "$(held_pid "$hold")"
	wait_exit "$started" 20 >/dev/null
	[ "$(cat "$out")" = 5 ] && pass "neither named: the failed start answers --default" ||
		fail "neither named: get printed \"$(cat "$out")\": $(cat "$err")"
else
	fail "neither named: no agent reached its store: $(cat "$err")"
fi

# D4 with S absent: the door creates S 0700 and its missing ancestors, then S/agent 0700.
states=$root/fresh/a/b
hold=$root/hold-fresh
start fresh "$hold" opened XDG_STATE_HOME="$states" "$hooked" --managed "$managed"
if wait_file "$hold.held" 20; then
	[ "$(mode_of "$states/detent")" = 700 ] && [ "$(mode_of "$states/detent/agent")" = 700 ] &&
		[ -e "$states/detent/agent/owner.lock" ] && pass "D4, S absent: S and S/agent created 0700, the store opened" ||
		fail "D4, S absent: $(snapshot "$root/fresh")"
	kill -KILL "$(held_pid "$hold")"
	wait_exit "$started" 20 >/dev/null
else
	fail "D4, S absent: the agent never opened its store: $(cat "$err")"
fi
existing=$states/detent # now holds a store, owner.lock and all

# R2 at D4's creation: an S planted between the door's read and its provisioning call is refused
# naming S, and nothing is created in it.
sticky=$root/sticky
mkdir -p "$sticky" && chmod 1777 "$sticky" || setup "sticky parent"
hold=$root/hold-planted
start planted "$hold" door XDG_STATE_HOME="$sticky" "$bin/detent" get svc:k --managed "$managed"
if wait_file "$hold.held" 20; then
	mkdir "$sticky/detent" && chmod 0777 "$sticky/detent" || setup "planted S"
	before=$(snapshot "$sticky")
	touch "$hold"
	wait_exit "$started" 30
	rc=$?
	want="state directory $sticky/detent is not the caller's own: group- or other-writable (mode 0777)"
	if [ "$rc" = 1 ] && grep -qF "$want" "$err" && [ "$before" = "$(snapshot "$sticky")" ]; then
		pass "planted S at D4's creation: refused naming S, S entry for entry as before"
	else
		fail "planted S at D4's creation: exit $rc, S: $(snapshot "$sticky"); stderr: $(cat "$err")"
	fi
else
	fail "planted S: the agent never reached the door: $(cat "$err")"
fi

# D4's identity check: S/agent, an existing empty directory, swapped after the door opened it.
states=$root/swap
mkdir -p "$states/detent/agent" && chmod 0700 "$states/detent" "$states/detent/agent" || setup "swap S"
hold=$root/hold-swap
start swap "$hold" store XDG_STATE_HOME="$states" "$hooked" --managed "$managed"
if wait_file "$hold.held" 20; then
	mv "$states/detent/agent" "$states/detent/agent.old" && mkdir -m 0700 "$states/detent/agent" || setup "swap"
	touch "$hold"
	wait_exit "$started" 30
	rc=$?
	[ "$rc" = 1 ] && grep -qF "managed store differs from provisioned root" "$err" &&
		pass "S/agent swapped after the door: refused, managed store differs from provisioned root" ||
		fail "S/agent swapped after the door: exit $rc: $(cat "$err")"
else
	fail "swap: the agent never provisioned its store: $(cat "$err")"
fi

# A2: an existing store that release 1 serves stays served under a group-writable or linked S;
# the door's check applies when D4 creates it.
for shape in 0770 link; do
	hold=$root/hold-served-$shape
	if [ "$shape" = link ]; then
		mkdir -p "$root/served-link" && ln -s "$existing" "$root/served-link/detent" || setup "link to the store's S"
		states=$root/served-link
	else
		chmod 0770 "$existing"
		states=$(dirname "$existing")
	fi
	start served-$shape "$hold" opened XDG_STATE_HOME="$states" "$hooked" --managed "$managed"
	if wait_file "$hold.held" 20; then
		pass "A2: the existing store under an S $shape is served"
		kill -KILL "$(held_pid "$hold")"
	else
		fail "A2: the existing store under an S $shape is refused: $(cat "$err")"
	fi
	wait_exit "$started" 20 >/dev/null
	chmod 0700 "$existing"
done
states=$root/creating
mkdir -p "$states/detent" && chmod 0770 "$states/detent" || setup "group-writable S"
before=$(snapshot "$states")
expect "A2: D4's creation under a group-writable S is refused naming S" 1 "" \
	"detent: state directory $states/detent is not the caller's own: group- or other-writable (mode 0770)" \
	XDG_STATE_HOME="$states" "$agent" --managed "$managed"
[ "$before" = "$(snapshot "$states")" ] && pass "A2: nothing created in the group-writable S" ||
	fail "A2: the group-writable S changed: $(snapshot "$states")"

# B9: under --system with nothing named the read is the system agent's store, never S, and starts
# nothing. The publisher is named: the system account may not exist on this host.
expect "--system, nothing named: --default answers" 0 7 "" HOME="$root/home" \
	"$bin/detent" get svc:k --system --publisher-user "$uid" --default 7
expect "--system, nothing named: the system store's answer" 1 "" \
	"ERR unavailable: svc:k (no durable local generation available)" HOME="$root/home" \
	"$bin/detent" get svc:k --system --publisher-user "$uid"
case_number=$((case_number + 1))
got=$(run HOME="$root/home" "$agent" --status --system --publisher-user "$uid" 2>&1) && rc=0 || rc=$?
[ "$rc" = 1 ] && [ "$(sed -n 1p <<<"$got")" = "not running" ] &&
	grep -q '^local generation unavailable: ' <<<"$(sed -n 2p <<<"$got")" &&
	pass "--status --system, nothing named: the generation line" ||
	fail "--status --system, nothing named: exit $rc: $got"

[ ! -e "$root/snapshot-failed" ] || fail "a snapshot read nothing of its directory"
exit $status

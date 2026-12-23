#!/usr/bin/env bash
# shellcheck source-path=SCRIPTDIR
# Release 1's operator surfaces, by value (A4): each environment variable a binary reads (the test
# hooks DETENT_AUTHORITY_STOP_AT, _STOP_SIGNAL, _HOLD_AT and _HOLD_FILE, and DETENT_AGENT_HOLD_AT and
# _HOLD_FILE, excluded by name), the configuration file locations, the precedence flags over
# environment over file, the removed names' refusals, and `detent get`'s output and exit codes
# against GOLDEN/detent-get.txt, `detent set`'s against GOLDEN/detent-set.txt, and the agent get starts
# (launch.sh: GOLDEN/detent-launch.txt, and beside the published store GOLDEN/detent-launch-store.txt).
# Run from PREV's checkout against HEAD's binaries, every variable and case PREV knows must hold at
# HEAD: PREV's set is a subset.
#   operator.sh BINDIR GOLDEN_DIR [--record]   (--record writes GOLDEN_DIR's goldens instead)
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/../services/lib.sh"
. "$here/corpus_env.sh"
LEG=operator
golden=${2:?usage: operator.sh BINDIR GOLDEN_DIR [--record]}
record=${3:-}
corpus_setup operator "${1:?usage: operator.sh BINDIR GOLDEN_DIR [--record]}"
write_authority_config "$config" "$root/state" "$TLS" "$port"
write_agent_config "$config" "$TLS" "$port" ",\"generation_dir\":\"$root/agent-state\",\"runtime_dir\":\"$root/agent-run\""
chmod 0600 "$config/detent-authority.json" "$config/detent-agent.json"
# The agent detent get starts, with no store: the record of what crosses exec. launch.sh's own FAIL
# line is the verdict, a setup one included.
bash "$here/launch.sh" "$bin" "$golden/detent-launch.txt" ${record:+"$record"} || exit 1
authority=("$bin/detent-authority" --config "$config/detent-authority.json" --runtime-dir "$root/authority-run")
empty=$root/home
mkdir -p "$empty"
# Every run sees only the variables a case sets: no inherited DETENT_*, XDG_* or HOME.
clean() { env -i PATH="$PATH" HOME="$empty" "$@"; }

serving() { # PORT: an authority answers health on PORT
	health_ready "$1"
}
stop_status() { # STATUS_CMD...: SIGTERM the daemon --status names and wait for it
	local out pid
	out=$("$@" 2>&1) || fail "--status before a stop: $out"
	pid=$(sed -n 's/^running (pid \([0-9][0-9]*\)).*/\1/p' <<<"$out" | head -n 1)
	[ -n "$pid" ] || fail "--status names no pid: $out"
	kill -TERM "$pid"
	wait_until "$STOP_SECONDS" "pid $pid stops after SIGTERM" gone "$pid"
}

# The authority: file, then DETENT_AUTHORITY_PORT and _RUNTIME_DIR over the file, then --port over both.
envport=$voter_port
flagport=$peer_port
clean "${authority[@]}" --daemonize >"$root/start1.txt" 2>&1 || fail "authority: start: $(cat "$root/start1.txt")"
serving "$port" || fail "authority: the file's port $port does not serve"
pass "authority: the configuration file's port $port serves"
clean "${authority[@]}" --status >/dev/null 2>&1 || fail "authority: --status"
stop_status clean "${authority[@]}" --status
clean DETENT_AUTHORITY_PORT="$envport" DETENT_AUTHORITY_RUNTIME_DIR="$root/env-run" \
	"$bin/detent-authority" --config "$config/detent-authority.json" --daemonize >"$root/start2.txt" 2>&1 ||
	fail "authority: start with DETENT_AUTHORITY_PORT: $(cat "$root/start2.txt")"
serving "$envport" || fail "authority: DETENT_AUTHORITY_PORT=$envport does not serve over the file's port"
[ -f "$root/env-run/detent-authority-$envport.pid" ] || fail "authority: DETENT_AUTHORITY_RUNTIME_DIR holds no pid file"
pass "authority: DETENT_AUTHORITY_PORT and DETENT_AUTHORITY_RUNTIME_DIR override the file"
stop_status clean DETENT_AUTHORITY_PORT="$envport" DETENT_AUTHORITY_RUNTIME_DIR="$root/env-run" \
	"$bin/detent-authority" --config "$config/detent-authority.json" --status
clean DETENT_AUTHORITY_PORT="$envport" "${authority[@]}" --port "$flagport" --daemonize >"$root/start3.txt" 2>&1 ||
	fail "authority: start with --port: $(cat "$root/start3.txt")"
serving "$flagport" || fail "authority: --port $flagport does not serve over DETENT_AUTHORITY_PORT"
pass "authority: --port overrides DETENT_AUTHORITY_PORT"
stop_status clean "${authority[@]}" --port "$flagport" --status
for case in "DETENT_AUTHORITY_REACTORS=0|reactors" "DETENT_AUTHORITY_WORKERS=4|DETENT_AUTHORITY_WORKERS was removed"; do
	assignment=${case%%|*} expected=${case#*|}
	out=$(clean "$assignment" "${authority[@]}" --daemonize 2>&1) && fail "authority: $assignment starts: $out"
	grep -q -- "$expected" <<<"$out" || fail "authority: $assignment refused without naming '$expected': $out"
	[ -z "$(daemons)" ] || fail "authority: a daemon runs after $assignment"
	pass "authority: $assignment is read and refused: $out"
done

# Locations: with no --config, the user file under XDG_CONFIG_HOME, else under HOME.
case $(uname -s) in Darwin) home_dir="Library/Application Support/Detent" ;; *) home_dir=".config/detent" ;; esac
clean "${authority[@]}" --daemonize >"$root/start4.txt" 2>&1 || fail "authority: restart: $(cat "$root/start4.txt")"
for where in "xdg|$root/xdg/detent" "home|$root/home-located/$home_dir"; do
	name=${where%%|*} dir=${where#*|}
	mkdir -p "$dir"
	cp -p "$config/detent-authority.json" "$dir/detent-authority.json"
	if [ "$name" = xdg ]; then
		out=$(clean XDG_CONFIG_HOME="$root/xdg" "$bin/detent-authority" --status 2>&1) || fail "location: XDG_CONFIG_HOME: $out"
	else
		out=$(env -i PATH="$PATH" HOME="$root/home-located" "$bin/detent-authority" --status 2>&1) ||
			fail "location: HOME/$home_dir: $out"
	fi
	grep -q '"ready":true' <<<"$out" || fail "location: $dir/detent-authority.json was not read: $out"
	pass "location: detent-authority.json is found in $dir"
done

# The agent and `detent get`: the file, DETENT_GENERATION_DIR over the file, the flag over both.
agent=("$bin/detent-agent" --config "$config/detent-agent.json")
publish "$config" "$port" 42
# A knob each per-read flag changes: its default 1, the employees switch 7, a full rollout 9 for any hash.
ramp='{"key":"svc:ramp","value":{"default":1,"overrides":{"employees":7},"rollout_pct":100,"rollout_value":9}}'
sequence=$(($(cat "$config/sequence") + 1))
api "$config" "$port" transactions "\"generation\":$(cat "$config/generation"),\"sequence\":$sequence,\"namespace\":\"$NAMESPACE\",\"operations\":[$ramp]" |
	grep '"status":"applied"' >/dev/null || fail "publish: svc:ramp was not applied"
echo "$sequence" >"$config/sequence"
clean "${agent[@]}" --initialize-managed --daemonize >"$root/agent.txt" 2>&1 || fail "agent: start: $(cat "$root/agent.txt")"
wait_until "$READY_SECONDS" "agent: detent get reads 42" reads 42 --config "$config/detent-agent.json"
ramp_reads() { [ "$("$DETENT" get svc:ramp --config "$config/detent-agent.json" 2>/dev/null)" = 1 ]; }
wait_until "$READY_SECONDS" "agent: detent get reads svc:ramp" ramp_reads
printf '{"generation_dir":"%s","runtime_dir":"%s"}\n' "$root/agent-state" "$root/agent-run" >"$config/get.json"
chmod 0600 "$config/get.json"
check_get() { # WHAT EXPECTED ARGS...
	local what=$1 expected=$2 out
	shift 2
	out=$(clean "$@" 2>/dev/null) || true
	[ "$out" = "$expected" ] || fail "get: $what printed '$out', expected '$expected'"
	pass "get: $what reads '$expected'"
}
check_get "the file's generation_dir" 42 "$DETENT" get "$KNOB" --config "$config/get.json"
check_get "DETENT_GENERATION_DIR over the file's" "" DETENT_GENERATION_DIR="$root/nowhere" "$DETENT" get "$KNOB" --config "$config/get.json"
check_get "DETENT_GENERATION_DIR with no file" 42 DETENT_GENERATION_DIR="$root/agent-state" "$DETENT" get "$KNOB"
check_get "--generation-dir over DETENT_GENERATION_DIR" 42 DETENT_GENERATION_DIR="$root/nowhere" "$DETENT" get "$KNOB" --generation-dir "$root/agent-state"
# The agent detent get starts beside the published store, with a managed source set.
printf '{"managed_path":"%s","generation_dir":"%s","runtime_dir":"%s"}\n' "$config/managed.json" "$root/agent-state" \
	"$root/agent-run" >"$config/launch-store.json"
chmod 0600 "$config/launch-store.json"
bash "$here/launch.sh" "$bin" "$golden/detent-launch-store.txt" ${record:+"$record"} --store "$config/launch-store.json" "$KNOB" ||
	exit 1
check_get "DETENT_READER_MAPPING_BYTES below the floor" "" DETENT_READER_MAPPING_BYTES=4096 "$DETENT" get "$KNOB" --config "$config/get.json"
out=$(clean DETENT_READER_MAPPING_BYTES=4096 "$DETENT" get "$KNOB" --config "$config/get.json" 2>&1) || true
grep -q 'invalid_argument' <<<"$out" || fail "get: DETENT_READER_MAPPING_BYTES=4096 is not refused as invalid_argument: $out"
# --status reads the durable generations with the reader_* capacity; DETENT_READER_RECORDS=0 refuses it.
out=$(clean DETENT_READER_RECORDS=0 "$bin/detent-agent" --config "$config/detent-agent.json" --status 2>&1) || true
grep -q 'local generation unavailable: invalid reader capacity: records' <<<"$out" ||
	fail "agent: DETENT_READER_RECORDS=0 is not refused by --status's read: $out"
pass "agent: DETENT_READER_RECORDS and DETENT_READER_MAPPING_BYTES are read"
out=$(clean DETENT_RUNTIME_DIR="$root/agent-run" "$bin/detent-agent" --status 2>&1) || fail "agent: --status with DETENT_RUNTIME_DIR: $out"
grep -q '^running (pid' <<<"$out" || fail "agent: DETENT_RUNTIME_DIR does not find the running agent: $out"
pass "agent: DETENT_RUNTIME_DIR locates the running agent"
# DETENT_MANAGED_CONFIG, DETENT_GENERATION_DIR and DETENT_RUNTIME_DIR with no file: the agent they name serves.
envagent=(DETENT_MANAGED_CONFIG="$config/managed.json" DETENT_GENERATION_DIR="$root/env-agent-state"
	DETENT_RUNTIME_DIR="$root/env-agent-run")
clean "${envagent[@]}" "$bin/detent-agent" --initialize-managed --daemonize >"$root/agent-env.txt" 2>&1 ||
	fail "agent: start from DETENT_MANAGED_CONFIG: $(cat "$root/agent-env.txt")"
wait_until "$READY_SECONDS" "agent: DETENT_MANAGED_CONFIG's agent publishes 42" \
	reads 42 --generation-dir "$root/env-agent-state"
pass "agent: DETENT_MANAGED_CONFIG starts the agent it names"
stop_status clean "${envagent[@]}" "$bin/detent-agent" --status

# `detent get`'s output and exit codes, against the golden file. Each per-read flag's case must print
# what its case without the flag does not: --default against "missing", --switch and --hash against
# "overridden".
cases="value|$KNOB
missing|svc:absent
missing with --default|svc:absent --default 5
overridden|svc:ramp
overridden with --switch|svc:ramp --switch employees
overridden with --hash|svc:ramp --hash user-1
invalid name|Bad!Name
other namespace|other:knob
no name|
no source|$KNOB --no-config"
: >"$root/detent-get.txt"
while IFS='|' read -r label args; do
	if [ "${args% --no-config}" != "$args" ]; then
		set -- ${args% --no-config}
	else
		set -- $args --config "$config/get.json"
	fi
	out=$(clean "$DETENT" get "$@" 2>"$root/stderr") && status=0 || status=$?
	printf '%s | exit %s | stdout %s | stderr %s\n' "$label" "$status" "$out" \
		"$(sed "s|$root|<root>|g" "$root/stderr" | tr '\n' ' ' | sed 's/ *$//')" >>"$root/detent-get.txt"
done <<<"$cases"
answer() { grep "^$1 | " "$root/detent-get.txt" | sed 's/^[^|]*| //'; }
for pair in "missing with --default|missing" "overridden with --switch|overridden" "overridden with --hash|overridden"; do
	with=${pair%%|*} without=${pair#*|}
	[ "$(answer "$with")" != "$(answer "$without")" ] ||
		fail "get: '$with' prints what '$without' does: $(answer "$with")"
	pass "get: '$with' changes the answer: $(answer "$with")"
done
if [ "$record" = --record ]; then
	mkdir -p "$golden"
	cp "$root/detent-get.txt" "$golden/detent-get.txt"
	pass "recorded $golden/detent-get.txt"
else
	diff -u "$golden/detent-get.txt" "$root/detent-get.txt" >"$root/get.diff" ||
		fail "get: output or exit codes differ from $golden/detent-get.txt: $(tr '\n' ' ' <"$root/get.diff")"
	pass "get: $(wc -l <"$root/detent-get.txt" | tr -d ' ') cases match $golden/detent-get.txt"
fi

# detent set (D5): a founded authority of one in a fresh HOME, on its own port, and each case's exit,
# stdout and stderr against GOLDEN/detent-set.txt (the run's root as <root>, its state directory as
# <S> or <state>, identities as <id>, an unknown outcome's transport error as DETAIL, and the
# oversized case's two 131040-byte runs, each under Linux's 128 KiB argv word, as <pad>).
sethome=$root/set-home
mkdir -m 0700 "$sethome"
case $(uname -s) in
Darwin) set_state="$sethome/Library/Application Support/Detent/state" ;;
*) set_state="$sethome/.local/state/detent" ;;
esac
founder=(env -i PATH="$PATH" HOME="$sethome" "$bin/detent-authority" --port "$relay_port" --runtime-dir "$root/set-run")
"${founder[@]}" --daemonize >"$root/set-found.txt" 2>&1 || fail "set: founding: $(cat "$root/set-found.txt")"
"$python" -I -c 'import json, sys; p = sys.argv[1]; d = json.load(open(p)); d["port"] = int(sys.argv[2]); open(p, "w").write(json.dumps(d))' \
	"$set_state/founded/producer.json" "$relay_port" || fail "set: the founded credential's port"
set_cases="applied|svc:set {\"default\":3}
unchanged|svc:set {\"default\":3}
deleted|svc:set null
refused by the authority|svc:set {\"default\":\"x\"}
not a definition|svc:set 3
no namespace|knob {\"default\":1}
no definition|svc:set
over request_bytes|--oversized
unknown argument|svc:set {\"default\":1} --hash x
no credential|svc:set {\"default\":1} --home-empty
lost state|svc:set {\"default\":4} --lost
unknown outcome|svc:set {\"default\":5} --stopped"
: >"$root/detent-set.txt"
while IFS='|' read -r label args; do
	home=$sethome
	case $args in
	*--home-empty) args=${args% --home-empty} home=$empty ;;
	--oversized) pad=$(head -c 131040 /dev/zero | tr '\0' v) && args="svc:$pad {\"default\":\"$pad\"}" ;; # bash 3.2's ${x//} is superlinear
	*--lost) args=${args% --lost} && rm -rf "$set_state/producer" ;;
	*--stopped) args=${args% --stopped} && stop_status env -i PATH="$PATH" HOME="$sethome" "$bin/detent-authority" \
		--port "$relay_port" --runtime-dir "$root/set-run" --status ;;
	esac
	set -- $args
	out=$(env -i PATH="$PATH" HOME="$home" "$DETENT" set "$@" 2>"$root/stderr") && status=0 || status=$?
	printf '%s | exit %s | stdout %s | stderr %s\n' "$label" "$status" "$out" \
		"$(sed -e "s|$set_state|<S>|g" -e "s|$root|<root>|g" -e 's#Library/Application Support/Detent/state#<state>#' \
			-e 's#\.local/state/detent#<state>#' -e 's/[0-9a-f]\{32\}/<id>/g' -e 's/ (.*); it is kept/ (DETAIL); it is kept/' -e 's/vvvvvvvvvvvvvvvv*/<pad>/g' \
			"$root/stderr" | tr '\n' ' ' |
			sed 's/ *$//')" >>"$root/detent-set.txt"
done <<<"$set_cases"
if [ "$record" = --record ]; then
	cp "$root/detent-set.txt" "$golden/detent-set.txt"
	pass "recorded $golden/detent-set.txt"
else
	diff -u "$golden/detent-set.txt" "$root/detent-set.txt" >"$root/set.diff" ||
		fail "set: output or exit codes differ from $golden/detent-set.txt: $(tr '\n' ' ' <"$root/set.diff")"
	pass "set: $(wc -l <"$root/detent-set.txt" | tr -d ' ') cases match $golden/detent-set.txt"
fi

stop_status clean "${agent[@]}" --status
keep=0
pass "operator surfaces hold"

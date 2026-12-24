#!/usr/bin/env bash
# shellcheck source-path=SCRIPTDIR
# The agent `detent get` starts, recorded whole from the shipped detent (A4; the launch record of
# docs/mechanisms/operator-input-freeze.md). Each case runs BINDIR's detent under a closed environment
# (`env -i`, a PATH naming only directories under the root, so no installed detent-agent is reachable)
# beside a compiled stand-in detent-agent (launch_recorder.c, built here) that fails its start with one
# line on its stderr, and records get's exit, stdout and stderr (the stand-in's line as get passes it
# on), and each start of the stand-in with the fields of its exec: the file that runs, argv, the
# working directory, the umask, the open descriptors and the whole environment, no filter and no list
# of names. Each case runs from the cwd R with umask 0027 and only descriptors 0-2 open.
# Starts no daemon. Run from PREV's checkout against HEAD's detent (operator.sh, which
# cross_version.sh runs), PREV's golden must hold whole.
#   launch.sh BINDIR GOLDEN [--record]                       the fourteen cases with no store
#   launch.sh BINDIR GOLDEN [--record] --store CONFIG KNOB   three beside CONFIG's published store:
#                                                            KNOB, a missing knob, another namespace
# --record writes GOLDEN instead. Bash 3.2 compatible.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
. "$here/../services/lib.sh"
LEG=launch
usage="usage: launch.sh BINDIR GOLDEN [--record] [--store CONFIG KNOB]"
bin=$(cd "${1:?$usage}" && pwd)
golden=${2:?$usage}
shift 2
record=
[ "${1:-}" != --record ] || { record=--record && shift; }
store='' knob=''
if [ "${1:-}" = --store ]; then
	store=${2:?$usage} knob=${3:?$usage}
fi
[ -x "$bin/detent" ] || fail "setup: $bin/detent is missing"
R=$(scratch_root launch)
trap 'rm -rf "$R"' EXIT
${CC:-cc} -std=c11 -Wall -Werror -o "$R/recorder" "$here/launch_recorder.c" || fail "setup: launch_recorder.c does not compile"
uid=$(id -u)
case $(uname -s) in Darwin) user_config="Library/Application Support/Detent" ;; *) user_config=.config/detent ;; esac
mkdir -m 0700 "$R/bin" "$R/pathbin" "$R/alone" "$R/real" "$R/linked" "$R/nopath" "$R/home" "$R/home-file" "$R/xdg" \
	"$R/xdg/detent" "$R/run" "$R/state" "$R/gen" "$R/tmp"
mkdir -p "$R/home-file/$user_config" && chmod 0700 "$R/home-file/$user_config"
mkdir -m 0777 "$R/open" && chmod 0777 "$R/open"
# A stand-in beside each detent; linked/detent is a symlink to ../real/detent, each with its own.
for dir in bin pathbin real linked; do
	[ "$dir" = linked ] || cp "$bin/detent" "$R/$dir/detent"
	cp "$R/recorder" "$R/$dir/detent-agent"
	chmod 0755 "$R/$dir/detent-agent"
	[ "$dir" = linked ] || chmod 0755 "$R/$dir/detent"
done
ln -s ../real/detent "$R/linked/detent"
# alone/detent has no agent beside it; the only detent-agent its PATH reaches is pathbin's.
cp "$bin/detent" "$R/alone/detent" && chmod 0755 "$R/alone/detent"
private() { printf '%s\n' "$2" >"$1" && chmod 0600 "$1"; }
private "$R/get.json" "{\"managed_path\": \"$R/m.json\", \"generation_dir\": \"$R/gen\", \"runtime_dir\": \"$R/rd\"}"
private "$R/gen-only.json" "{\"generation_dir\": \"$R/gen\"}"
private "$R/open.json" "{\"managed_path\": \"$R/m.json\", \"generation_dir\": \"$R/open\"}"
private "$R/xdg/detent/detent-agent.json" '{}'
private "$R/home-file/$user_config/detent-agent.json" "{\"managed_path\": \"$R/m.json\", \"generation_dir\": \"$R/gen\"}"
# Every case's environment; CANARY is a variable no list of Detent's names.
base=("PATH=$R/nopath" "HOME=$R/home" "XDG_RUNTIME_DIR=$R/run" "XDG_STATE_HOME=$R/state" "TZ=UTC0" "CANARY=kept"
	"LAUNCH_RECORD=$R/record")
out=$R/launch.txt
: >"$out"
norm() { sed -e "s|$R|<root>|g" -e "s|^\(argv\[[0-9]*\]=\)$uid\$|\1<uid>|"; }
launch_case() { # ID "ENV WORDS" PROGRAM ARGS...: one case from the cwd R, appended to the record
	local id=$1 word status=0 pid watchdog envlist
	envlist=("${base[@]}")
	for word in $2; do envlist+=("$word"); done
	shift 2
	rm -f "$R/record" "$R/launch-record.orphan"
	(
		cd "$R" && umask 0027 || exit 125
		fd=3
		while [ "$fd" -lt 64 ]; do
			eval "exec $fd>&-" || true
			fd=$((fd + 1))
		done
		exec /usr/bin/env -i "${envlist[@]}" "$@"
	) >"$R/stdout" 2>"$R/stderr" </dev/null &
	pid=$!
	(sleep 30 && kill -KILL "$pid") >/dev/null 2>&1 & # a get that waits for a generation ends here
	watchdog=$!
	wait "$pid" || status=$?
	kill "$watchdog" 2>/dev/null || true
	wait "$watchdog" 2>/dev/null || true
	{
		echo "## $id"
		echo "exit $status"
		sed 's/^/stdout /' "$R/stdout"
		sed 's/^/stderr /' "$R/stderr"
		if [ -f "$R/record" ]; then
			echo "started yes"
			cat "$R/record"
		elif [ -f "$R/launch-record.orphan" ]; then
			echo "started yes, without LAUNCH_RECORD in its environment"
			cat "$R/launch-record.orphan"
		else
			echo "started no"
		fi
	} | norm >>"$out"
}

if [ -z "$store" ]; then
	# argv[0] with a directory starts its sibling by absolute path; every flag get takes but the read's
	# own (--hash, --switch, --default) reaches the agent, in order.
	launch_case sibling-every-flag "" "$R/bin/detent" get svc:knob --hash h --switch s --config "$R/get.json" \
		--runtime-dir "$R/rt" --managed "$R/m2.json" --generation-dir "$R/gen" --publisher-user "$uid" \
		--reader-validation prepared --reader-mapping-bytes 268435456
	# A relative argv[0] resolves from the cwd; --default is not forwarded and answers the failed start.
	launch_case sibling-relative-default "" bin/detent get svc:knob --default 5 --config "$R/get.json"
	# A bare argv[0] starts the sibling of the resolved executable (D261), not a lookup of PATH.
	launch_case path-bare "PATH=$R/pathbin" detent get svc:knob --config "$R/get.json"
	# With no agent beside the executable, get fails to start it; a detent-agent on PATH is not used.
	launch_case path-no-sibling "PATH=$R/pathbin" "$R/alone/detent" get svc:knob --config "$R/get.json"
	# The managed source and directories from DETENT_*, the file from XDG_CONFIG_HOME, and CANARY: the
	# environment reaches the agent whole.
	launch_case environment "XDG_CONFIG_HOME=$R/xdg DETENT_MANAGED_CONFIG=$R/m.json DETENT_GENERATION_DIR=$R/gen DETENT_RUNTIME_DIR=$R/rt DETENT_READER_MAPPING_BYTES=268435456 TMPDIR=$R/tmp" \
		"$R/bin/detent" get svc:knob
	# managed_path in the user file HOME locates starts the agent.
	launch_case file-under-home "HOME=$R/home-file" "$R/bin/detent" get svc:knob
	# A system read starts nothing; nor does a read with no managed source.
	launch_case no-start-system "" "$R/bin/detent" get svc:knob --system --config "$R/get.json" --publisher-user "$uid"
	launch_case no-start-no-managed "" "$R/bin/detent" get svc:knob --config "$R/gen-only.json"
	# argv[0] through a symlink starts the sibling in the target's directory; a dotted argv[0] reaches
	# the agent with the executable's resolved path (D261).
	launch_case sibling-symlinked "" "$R/linked/detent" get svc:knob --config "$R/get.json"
	launch_case sibling-dotted "" ./bin/detent get svc:knob --config "$R/get.json"
	# A relative path reaches the agent as written, in get's working directory.
	launch_case forwarded-relative-config "" "$R/bin/detent" get svc:knob --config get.json
	# get starts only on an unavailable read: a read of an invalid name, and an open the reader
	# refuses (a mapping cap below its floor, an untrusted generation directory), start nothing.
	launch_case no-start-invalid-name "" "$R/bin/detent" get 'Bad!Name' --config "$R/get.json"
	launch_case no-start-invalid-argument "DETENT_READER_MAPPING_BYTES=4096" "$R/bin/detent" get svc:knob \
		--config "$R/get.json"
	launch_case no-start-untrusted "" "$R/bin/detent" get svc:knob --config "$R/open.json"
else
	# Beside a published store, with a managed source set: a read that finds its value or finds the
	# store without the knob starts nothing; one for a namespace with no generation starts the agent.
	[ -f "$store" ] || fail "setup: $store is missing"
	cp "$store" "$R/store.json" && chmod 0600 "$R/store.json"
	launch_case store-value "" "$R/bin/detent" get "$knob" --config "$R/store.json"
	launch_case store-missing "" "$R/bin/detent" get svc:absent --config "$R/store.json"
	launch_case store-other-namespace "" "$R/bin/detent" get other:knob --config "$R/store.json"
fi

cases=$(grep -c '^## ' "$out")
if [ "$record" = --record ]; then
	mkdir -p "$(dirname "$golden")"
	cp "$out" "$golden"
	pass "recorded $cases cases in $golden"
else
	[ -f "$golden" ] || fail "setup: $golden is missing"
	diff -u "$golden" "$out" >"$R/diff" || fail "the record of detent get's agent start differs from $golden: $(head -n 40 "$R/diff" | tr '\n' ' ')"
	pass "$cases cases match $golden"
fi

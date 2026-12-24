#!/bin/bash
# A2 of producer-sources (D252, D261): detent get and detent set start the detent-agent beside the
# detent binary, never one found through PATH. Each runs against the same decoy first on PATH, with no
# agent beside the binary (both refuse, naming the sibling path; the decoy never runs), then with a
# stand-in beside it (both run exactly it).
#   test_agent_lookup.sh DETENT
set -uo pipefail
detent=$(cd "$(dirname "${1:?usage: test_agent_lookup.sh DETENT}")" && pwd -P)/$(basename "$1")
# Under the build directory, not TMPDIR: get opens its store only through ancestors no group or other
# can write, and Linux's /tmp is 1777.
mkdir -p .scratch && root=$(mktemp -d "$PWD/.scratch/agent-lookup.XXXXXX") && root=$(cd "$root" && pwd -P)
trap 'rm -rf "$root"' EXIT
failed=0
check() { if [ "$2" = ok ]; then echo "PASS $1"; else echo "FAIL $1: $3"; failed=1; fi; }
stand_in() { printf '#!/bin/sh\necho "$0 $*" >> "%s"\nexit 1\n' "$2" >"$1"; chmod 0755 "$1"; }
mkdir -m 0700 "$root/decoy" "$root/alone" "$root/beside" "$root/gen" "$root/home" "$root/run"
cp "$detent" "$root/alone/detent"
cp "$detent" "$root/beside/detent"
stand_in "$root/decoy/detent-agent" "$root/decoy.ran"
printf '{"managed_path":"%s/m.json","generation_dir":"%s/gen","runtime_dir":"%s/run"}\n' "$root" "$root" "$root" >"$root/get.json"
chmod 0600 "$root/get.json"
printf '{"cluster":"x"}\n' >"$root/producer.json"
chmod 0600 "$root/producer.json"
run() { # PROGRAM ARGS...: stdout and stderr in $root/out, status in $status
	env -i PATH="$root/decoy:/usr/bin:/bin" HOME="$root/home" DETENT_PRODUCER_CONFIG="$root/producer.json" "$@" >"$root/out" 2>&1
	status=$?
}
get=(get svc:knob --config "$root/get.json") set=(set svc:knob '{"default":1}')

for command in get set; do
	args=("${get[@]}"); [ "$command" = get ] || args=("${set[@]}")
	run "$root/alone/detent" "${args[@]}"
	grep -q "$root/alone/detent-agent" "$root/out" && [ "$status" -ne 0 ] && [ ! -e "$root/decoy.ran" ]
	check "$command, no agent beside detent, decoy on PATH: refuses naming the sibling, decoy not run" \
		"$([ $? -eq 0 ] && echo ok)" "status $status: $(cat "$root/out")"
done
stand_in "$root/beside/detent-agent" "$root/beside.ran"
for command in get set; do
	args=("${get[@]}"); [ "$command" = get ] || args=("${set[@]}")
	rm -f "$root/beside.ran"
	run "$root/beside/detent" "${args[@]}"
	first=$(head -1 "$root/beside.ran" 2>/dev/null)
	case $command in get) want="$root/beside/detent-agent --daemonize --quiet" ;; set) want="$root/beside/detent-agent set" ;; esac
	[[ $first == "$want"* ]] && [ ! -e "$root/decoy.ran" ]
	check "$command, agent beside detent: starts it, decoy not run" "$([ $? -eq 0 ] && echo ok)" "ran: $first"
done
exit $failed

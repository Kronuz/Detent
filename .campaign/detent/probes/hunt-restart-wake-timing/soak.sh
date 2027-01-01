#!/bin/sh
# Runs test_authority_restart_wake RUNS times in a row beside BURNERS busy processes and lists each
# run: its result, its seconds, its round lines, its failures and any `probe start:` line.
# usage: soak.sh BUILD_DIR RUNS BURNERS
build=$(cd "$1" && pwd) runs=$2 burners=$3
bin=$build/tests/detent_authority/test_authority_restart_wake
[ -x "$bin" ] || { echo "no $bin"; exit 2; }
work=$build/restart-wake-soak
rm -rf "$work" && mkdir -p "$work" && cd "$work" || exit 2
pids=
i=0
while [ "$i" -lt "$burners" ]; do
	yes > /dev/null &
	pids="$pids $!"
	i=$((i + 1))
done
trap 'kill $pids 2> /dev/null' EXIT INT TERM
failed=0 n=1
while [ "$n" -le "$runs" ]; do
	began=$(date +%s)
	if "$bin" > run.log 2>&1; then result=pass; else result="FAIL (exit $?)"; failed=$((failed + 1)); fi
	echo "run $n: $result, $(($(date +%s) - began)) s"
	grep -E 'round [0-9]:|restart wake:|probe start:|ThreadSanitizer|SUMMARY' run.log | sed 's/^/  /'
	n=$((n + 1))
done
echo "restart_wake soak: $runs runs beside $burners burners, $failed failed"
[ "$failed" -eq 0 ]

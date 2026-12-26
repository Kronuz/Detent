#!/bin/sh
# COPIES (default 5) concurrent runs of test_relay_service beside a ctest -j8 run of the rest of the
# suite, as CI runs it: prints each run's verdict, and a failing run's log tail; exits 1 when one fails.
# Usage: service_beside.sh LABEL   (a build in .scratch/build, as the quest's checks make it)
set -u
label=${1:?label}
copies=${COPIES:-5}
B=.scratch/build
out=.scratch/beside-$label
rm -rf "$out"
mkdir -p "$out"
ctest --test-dir $B -R '^authority_tls_certificates$' >/dev/null || exit 3
set -m
ctest --test-dir $B -j8 -E 'test_relay_service|authority_tls_certificates' --timeout 900 >"$out/ctest.log" 2>&1 &
load=$!
sleep 30
pids=
for k in $(seq 1 "$copies"); do
	(
		python3 tests/detent_relay/test_relay_service.py $B/src/detent-authority $B/src/detent-relay \
			$B/tests/detent_relay/test_relay_probe $B/tests/detent_authority/tls-fixture >"$out/run-$k.log" 2>&1
		echo $? >"$out/exit-$k"
	) &
	pids="$pids $!"
done
wait $pids
kill -TERM -- -$load 2>/dev/null
sleep 2
kill -KILL -- -$load 2>/dev/null
echo "$label: suite beside the runs: $(grep -c 'Passed' "$out/ctest.log") tests passed while they ran"
status=0
for k in $(seq 1 "$copies"); do
	echo "run $k exit $(cat "$out/exit-$k")"
	if [ "$(cat "$out/exit-$k")" != 0 ]; then
		status=1
		tail -40 "$out/run-$k.log"
	fi
done
exit $status

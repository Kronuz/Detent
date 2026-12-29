#!/bin/sh
# test_agent_store_crash at main (BASE) or at this commit, beside a running suite.
#   crash_tail_ab.sh build fix|base       full build; base swaps in main's two test files
#   crash_tail_ab.sh run fix|base LABEL   5 concurrent runs (COPIES=N: N) beside a ctest -j8 suite
#   crash_tail_ab.sh profile fix|base     one idle run with an 8 s stack sample of the test itself
set -u
BASE=e33da1f070a145ff4921edfd8783c8fe1ca0b486
B=.scratch/build
FILES="tests/support/power_cut.hh tests/detent_agent/test_agent_store_crash.cc"
T=tests/detent_agent/test_agent_store_crash
mode=$1
side=$2

if [ "$mode" = build ]; then
	cmake -S . -B $B -DCMAKE_BUILD_TYPE=RelWithDebInfo "-DCMAKE_C_FLAGS_RELWITHDEBINFO=-O2 -g" \
		"-DCMAKE_CXX_FLAGS_RELWITHDEBINFO=-O2 -g" -DCMAKE_CXX_COMPILER=/usr/bin/clang++ \
		-DCMAKE_C_COMPILER=/usr/bin/clang -DCMAKE_OSX_SYSROOT= -DDETENT_BUILD_AUTHORITY=ON \
		-DDETENT_BUILD_RELAY=ON -DDETENT_BUILD_MANAGED_AGENT=ON -DDETENT_BUILD_EXAMPLES=OFF \
		-DDETENT_BUILD_BENCHMARKS=ON -DDETENT_BUILD_TESTS=ON &&
		cmake --build $B -j4 || exit 1
	if [ "$side" = base ]; then
		for f in $FILES; do git show "$BASE:$f" >"$f" || exit 1; done
		cmake --build $B -j4 --target test_agent_store_crash || exit 1
		cp $B/$T .scratch/crash-bin-base || exit 1
		git checkout -- $FILES
	fi
	exit 0
fi

if [ "$side" = base ]; then BIN=.scratch/crash-bin-base; else BIN=$B/$T; fi

if [ "$mode" = profile ]; then
	out=.scratch/crash-prof-$side
	rm -rf $out
	mkdir -p $out
	start=$(date +%s)
	$BIN $out/d >$out/o 2>&1 &
	pid=$! # the test binary itself, not a wrapper waiting on it
	sleep 2
	sample $pid 8 -file $out/sample >/dev/null 2>&1
	wait $pid
	echo "== $side one idle run: phase lines, then wall time"
	grep -E '^(first|catch-up|repair|T7|spent|primitives)' $out/o
	echo "real $(($(date +%s) - start)) s"
	echo "== $side top of stack, share of samples"
	awk '/Sort by top of stack/{f=1;next} /^Binary Images/{f=0} f&&NF{n=$NF; $NF=""; s[NR]=n; l[NR]=$0; t+=n} END{for(i in s) printf "%5.1f%% %s\n", 100*s[i]/t, substr(l[i],1,90)}' $out/sample | sort -rn | head -14
	rm -rf $out/d
	exit 0
fi

label=$3
copies=${COPIES:-5}
runs=$(seq 1 $copies)
out=.scratch/crash-ab-$side-$label
rm -rf $out
mkdir -p $out
set -m
ctest --test-dir $B -j8 -E 'test_agent_store_crash|test_reader_switch' --timeout 900 >$out/ctest.log 2>&1 &
load=$!
sleep 30
pids=
for k in $runs; do
	( timeout 400 /usr/bin/time -p $BIN $out/d-$k >$out/o-$k 2>&1; echo $? >$out/x-$k ) &
	pids="$pids $!"
done
wait $pids
kill -TERM -- -$load 2>/dev/null
sleep 2
kill -KILL -- -$load 2>/dev/null
echo "== $side $label: suite beside the runs: $(grep -c 'Passed' $out/ctest.log) tests passed before the runs ended"
fail=0
for k in $runs; do
	x=$(cat $out/x-$k)
	echo "run $k exit $x real $(awk '/^real/{print $2}' $out/o-$k)"
	grep -E '^(first|catch-up|repair|T7|spent|primitives)' $out/o-$k | sed "s/^/run $k /"
	if [ "$x" = 124 ] && [ "$side" = base ]; then echo "run $k did not finish in 400 s"; continue; fi
	[ "$x" = 0 ] || fail=1
	grep -q ' 0 violations' $out/o-$k || fail=1
done
cat $out/o-* | awk -v s="$side" -v l="$label" -v c="$copies" '/^real/{n++; if($2>m)m=$2} END{printf "p100 %s %s: %.2f s over %d finished runs of %d\n", s, l, m, n, c; if(s=="fix"&&(n!=c||m>300))exit 1}' || fail=1
echo "T7 lines (counts must agree):"
cat $out/o-* | grep '^T7' | sort | uniq -c
[ "$(cat $out/o-* | grep '^T7' | sort -u | wc -l)" -le 1 ] || fail=1
exit $fail

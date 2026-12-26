#!/bin/sh
# test_agent_store_crash at main (BASE) or at this commit, beside a running suite.
#   crash_tail_ab.sh build fix|base       full build; base swaps in main's two test files
#   crash_tail_ab.sh run fix|base LABEL   10 runs (2 rounds of 5), a ctest -j8 suite beside them
#   crash_tail_ab.sh profile fix|base     one idle run with a 8 s stack sample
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
	/usr/bin/time -p $BIN $out/d >$out/o 2>&1 &
	pid=$!
	sleep 6
	sample $pid 8 -file $out/sample >/dev/null 2>&1
	wait $pid
	echo "== $side one idle run: phase lines, then wall time"
	grep -E '^(first|catch-up|repair|T7)' $out/o
	grep -E '^(real|user|sys)' $out/o
	echo "== $side top of stack, share of samples"
	awk '/Sort by top of stack/{f=1;next} f&&NF{n=$NF; $NF=""; s[NR]=n; l[NR]=$0; t+=n} END{for(i in s) printf "%5.1f%% %s\n", 100*s[i]/t, substr(l[i],1,90)}' $out/sample | sort -rn | head -14
	rm -rf $out/d
	exit 0
fi

label=$3
out=.scratch/crash-ab-$side-$label
rm -rf $out
mkdir -p $out
set -m
ctest --test-dir $B -j8 -E 'test_agent_store_crash|test_reader_switch' --timeout 900 >$out/ctest.log 2>&1 &
load=$!
sleep 30
for r in 1 2; do
	pids=
	for k in 1 2 3 4 5; do
		( /usr/bin/time -p $BIN $out/d-$r-$k >$out/o-$r-$k 2>&1; echo $? >$out/x-$r-$k ) &
		pids="$pids $!"
	done
	wait $pids
	rm -rf $out/d-$r-*
done
kill -TERM -- -$load 2>/dev/null
sleep 2
kill -KILL -- -$load 2>/dev/null
echo "== $side $label: suite beside the runs: $(grep -c 'Passed' $out/ctest.log) tests passed before the runs ended"
fail=0
for r in 1 2; do for k in 1 2 3 4 5; do
	real=$(awk '/^real/{print $2}' $out/o-$r-$k)
	echo "r$r.$k exit $(cat $out/x-$r-$k) real $real"
	grep -E '^(first|catch-up|repair)' $out/o-$r-$k | sed "s/^/r$r.$k /"
	grep -E '^T7' $out/o-$r-$k | sed "s/^/r$r.$k /"
	[ "$(cat $out/x-$r-$k)" = 0 ] || fail=1
	grep -q ' 0 violations' $out/o-$r-$k || fail=1
done; done
cat $out/o-* | awk -v s="$side" -v l="$label" '/^real/{n++; if($2>m)m=$2} END{printf "p100 %s %s: %.2f s over %d runs\n", s, l, m, n; if(n!=10)exit 1; if(s=="fix"&&m>300)exit 1}' || fail=1
echo "distinct T7 lines (counts must agree):"
cat $out/o-* | grep '^T7' | sort | uniq -c
[ "$(cat $out/o-* | grep '^T7' | sort -u | wc -l)" = 1 ] || fail=1
exit $fail

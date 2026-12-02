#!/bin/sh
# Usage: test_multi_voter_idle_mutant.sh MUTANT BUILD [RUNS]. Applies the idle test's mutant (no_wake or
# retained_poll) to the checkout this script is in, runs its test RUNS times (default 3) against BUILD, and
# restores the source and the build. Exits 1 when every run failed on the mutant's own check, the
# fails-without result; 0 otherwise (the patch, the build or startup failed, or a run passed).
set -u
mutant=$1 build=$2 runs=${3:-3}
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
python=${PYTHON:-/usr/local/bin/python3}
test=$here/test_multi_voter_idle.py
fixture=$build/tests/detent_authority/tls-fixture
case $mutant in
no_wake)
	target=detent-authority
	reason='^multi-voter idle: node [0-9]: [0-9]* of [0-9]* frames waited above 16 ms$'
	run() { "$python" "$test" "$build/src/detent-authority" "$fixture"; } ;;
retained_poll)
	target=test_authority_multi_voter_persist
	reason='^multi-voter persist: node [0-9]: [0-9]* polls for an input retained by a persisting Worker$'
	run() { "$python" "$test" --persist "$build/tests/detent_authority/$target" "$fixture"; } ;;
*)
	echo "unknown mutant: $mutant"
	exit 0 ;;
esac
# A startup or setup failure is not the mutant's check.
startup='Traceback\|node [0-9] exited\|no leader within\|no frames admitted\|^multi-voter persist: \(exception\|open\|transaction\|usage\)'
git -C "$root" apply "$here/test_multi_voter_idle_mutant_$mutant.patch" || { echo "patch does not apply"; exit 0; }
restore() {
	git -C "$root" checkout -- src/detent_authority/service_runtime.cc
	cmake --build "$build" -j4 --target "$target" >/dev/null
}
trap restore EXIT
cmake --build "$build" -j4 --target "$target" >/dev/null || { echo "mutant build failed"; exit 0; }
ctest --test-dir "$build" -R '^authority_tls_certificates$' >/dev/null || { echo "certificates failed"; exit 0; }
killed=0
r=1
while [ "$r" -le "$runs" ]; do
	out=$build/mutant-$mutant-$r.out
	run >"$out" 2>&1
	status=$?
	grep '^node\|^multi-voter' "$out" | sed "s/^/[$r] /"
	if [ "$status" -ne 0 ] && grep -q "$reason" "$out" && ! grep -q "$startup" "$out"; then
		killed=$((killed + 1))
	else
		echo "[$r] status $status: not failed on the mutant's check"
	fi
	r=$((r + 1))
done
echo "$mutant: $killed of $runs runs failed on the mutant's check"
[ "$killed" -eq "$runs" ] && exit 1
exit 0

#!/usr/bin/env bash
# cross_version.sh's fails-without (A2): PREV is HEAD with PATCH applied (a changed frozen byte) and
# its fixtures re-recorded by the mutant's own make_fixtures.sh, so only the frozen byte differs.
# The forward and the backward case (CASES "storage", the default), or PREV's C, Python and Rust
# consumers on HEAD's library (CASES "consumer", a reader-visible value), must each run and fail,
# naming a comparison (a FAIL line of its own beside its verdict). Exits 1 when all do (the mutant is
# caught), 0 when one passes, and 126 with no verdict (the mutant does not build or record, or a case
# did not run to a verdict).
#   prev_mutant.sh PATCH HEAD [storage|consumer]
set -uo pipefail
. "$(dirname "${BASH_SOURCE[0]}")/../services/scratch.sh"
usage="usage: prev_mutant.sh PATCH HEAD [storage|consumer]"
patch=$(cd "$(dirname "${1:?$usage}")" 2>/dev/null && pwd)/${1##*/}
[ -f "$patch" ] || { echo "NO VERDICT: prev-mutant: PATCH '$1' is not a file"; exit 126; }
head=$(cd "${2:?$usage}" 2>/dev/null && pwd) || { echo "NO VERDICT: prev-mutant: HEAD '$2' is not a directory"; exit 126; }
cases=${3:-storage}
case $cases in storage | consumer) ;; *) echo "NO VERDICT: prev-mutant: CASES '$cases': $usage"; exit 126 ;; esac
root=$(scratch_root prev-mutant)
prev=$root/prev
no_verdict() {
	echo "NO VERDICT: prev-mutant: $1 (kept $root)"
	exit 126
}
git clone -q --shared --no-checkout "$head" "$prev" && git -C "$prev" checkout -q "$(git -C "$head" rev-parse HEAD)" ||
	no_verdict "cannot clone HEAD"
git -C "$prev" apply "$patch" || no_verdict "$patch does not apply"
bin=$root/bin-mutant
build=$prev/.scratch/compat-build
log=$root/build.log
# cross_version.sh's flags, so its own build of PREV reuses this one.
cmake -S "$prev" -B "$build" -DCMAKE_BUILD_TYPE=RelWithDebInfo "-DCMAKE_C_FLAGS_RELWITHDEBINFO=-O2 -g" \
	"-DCMAKE_CXX_FLAGS_RELWITHDEBINFO=-O2 -g" "-DCMAKE_CXX_COMPILER=${CXX:-/usr/bin/clang++}" \
	"-DCMAKE_C_COMPILER=${CC:-/usr/bin/clang}" -DCMAKE_OSX_SYSROOT= -DDETENT_BUILD_AUTHORITY=ON \
	-DDETENT_BUILD_RELAY=ON -DDETENT_BUILD_MANAGED_AGENT=ON -DDETENT_BUILD_EXAMPLES=OFF \
	-DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_BUILD_TESTS=ON -DDETENT_INSTALL_TESTING=ON >"$log" 2>&1 &&
	cmake --build "$build" -j"${JOBS:-4}" --target detent-authority detent-relay detent-agent detent-reader \
		detent_reader_shared >>"$log" 2>&1 || { grep -E 'error|Error' "$log" | head -n 40; no_verdict "the mutant does not build"; }
mkdir -p "$bin"
for binary in detent detent-agent detent-authority detent-relay; do
	found=$(find "$build" -type f -name "$binary" -perm -u+x | head -n 1)
	[ -n "$found" ] || no_verdict "no $binary under $build"
	ln -sf "$found" "$bin/$binary"
done
"$prev/tests/release/compat/make_fixtures.sh" --record "$bin" "$prev/tests/release/fixtures/release-1" >"$root/record.txt" 2>&1 ||
	{ tail -n 20 "$root/record.txt"; no_verdict "the mutant does not record its fixtures"; }
git -C "$prev" -c user.name=prev-mutant -c user.email=prev-mutant@localhost commit -qam "mutant: ${patch##*/}" ||
	no_verdict "cannot commit the mutant"
echo "PREV is HEAD with ${patch##*/}, fixtures re-recorded"
"$head/tests/release/compat/cross_version.sh" "$prev" "$head" | tee "$root/cross.txt"
# A case's verdict, read from its START line to its own verdict line: "pass", "fail" (it failed
# naming a comparison) or "none" (it did not run, or failed with no FAIL line of its own; a harness
# "setup:" line or a daemon start that names no directory is not one).
verdict() { # START VERDICT_PREFIX
	awk -v start="$1" -v prefix="$2" '
		index($0, start) == 1 { inside = 1; next }
		inside && index($0, "PASS cross-version: " prefix) == 1 { print "pass"; done = 1; exit }
		inside && index($0, "FAIL cross-version: " prefix) == 1 { print (named ? "fail" : "none"); done = 1; exit }
		inside && /^FAIL / && index($0, "FAIL cross-version: ") != 1 && !/^FAIL ([^ ]+: )?setup: / && !/^FAIL [^ ]+: (authority|relay|agent): / { named = 1; print "named: " $0 > "/dev/stderr" }
		END { if (!done) print "none" }' "$root/cross.txt" | tail -n 1
}
# NAME=START|PREFIX per case of CASES
if [ "$cases" = storage ]; then
	checks=("forward=== forward: |forward: HEAD on PREV" "backward=storage stamps: |backward: PREV")
else
	checks=()
	for consumer in C Python Rust; do
		checks+=("$consumer=== consumer: PREV's $consumer |consumer: PREV's $consumer ")
	done
fi
verdicts="" killed=1 none=0
for check in "${checks[@]}"; do
	what=${check%%=*} spec=${check#*=}
	result=$(verdict "${spec%%|*}" "${spec#*|}")
	verdicts="${verdicts:+$verdicts, }$what $result"
	[ "$result" = fail ] || killed=0
	[ "$result" != none ] || none=1
done
echo "$cases: $verdicts"
if [ "$killed" = 1 ]; then
	echo "MUTANT KILLED: ${patch##*/}: $cases cases all fail ($verdicts)"
	exit 1
fi
[ "$none" = 0 ] || no_verdict "$verdicts"
echo "MUTANT SURVIVED: ${patch##*/}: $verdicts (kept $root)"
exit 0

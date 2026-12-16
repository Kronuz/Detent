#!/usr/bin/env bash
# cross_version.sh's fails-without (A2): PREV is HEAD with PATCH applied (a changed frozen byte) and
# its fixtures re-recorded by the mutant's own make_fixtures.sh, so only the frozen byte differs.
# The forward and the backward case must each fail. Exits 1 when both fail (the mutant is caught),
# 0 when either passes or the run gives no verdict, printing which.
#   prev_mutant.sh PATCH HEAD
set -uo pipefail
usage="usage: prev_mutant.sh PATCH HEAD"
patch=$(cd "$(dirname "${1:?$usage}")" && pwd)/${1##*/}
head=$(cd "${2:?$usage}" && pwd)
mkdir -p .scratch
root=$(mktemp -d "$PWD/.scratch/prev-mutant.XXXXXX")
prev=$root/prev
no_verdict() {
	echo "NO VERDICT: prev-mutant: $1 (kept $root)"
	exit 0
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
	-DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_BUILD_TESTS=OFF -DDETENT_INSTALL_TESTING=ON >"$log" 2>&1 &&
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
grep -E '^FAIL ' "$root/cross.txt" | grep -v '^FAIL cross-version: ' | sed 's/^/named: /'
forward=$(grep -c '^FAIL cross-version: forward:' "$root/cross.txt")
backward=$(grep -c '^FAIL cross-version: backward:' "$root/cross.txt")
if [ "$forward" != 0 ] && [ "$backward" != 0 ]; then
	echo "MUTANT KILLED: ${patch##*/}: forward and backward both fail"
	exit 1
fi
echo "MUTANT SURVIVED: ${patch##*/}: forward failed $forward, backward failed $backward (kept $root)"
exit 0

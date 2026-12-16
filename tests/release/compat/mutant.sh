#!/bin/bash
# A release-freeze mutant (tests/release/compat/mutants/): applies PATCH, builds the four binaries and
# TEST's own executable when it has one, and runs TEST through ctest (with its fixtures). Exits the
# test's nonzero status when the mutant is killed, 0 when it survives, 126 with no verdict (the patch
# does not apply or the build fails), as tests/ctest_mutant.sh. Builds RelWithDebInfo -O2 -g (D224).
#   tests/release/compat/mutant.sh PATCH TEST
set -uo pipefail
test $# -eq 2 || { echo "NO VERDICT: usage: $0 PATCH TEST"; exit 126; }
patch=$1
name=$2
build=${RELEASE_MUTANT_BUILD:-.scratch/build-release-mutant}
no_verdict() {
	echo "NO VERDICT: $patch: $1"
	git apply -R "$patch" 2>/dev/null
	exit 126
}
git apply --check "$patch" && git apply "$patch" || { echo "NO VERDICT: $patch: patch does not apply"; exit 126; }
git diff --stat
cmake -S . -B "$build" -DCMAKE_BUILD_TYPE=RelWithDebInfo "-DCMAKE_C_FLAGS_RELWITHDEBINFO=-O2 -g" \
	"-DCMAKE_CXX_FLAGS_RELWITHDEBINFO=-O2 -g" \
	-DCMAKE_CXX_COMPILER=/usr/bin/clang++ -DCMAKE_C_COMPILER=/usr/bin/clang \
	-DCMAKE_OSX_SYSROOT= -DDETENT_BUILD_MANAGED_AGENT=ON -DDETENT_BUILD_AUTHORITY=ON \
	-DDETENT_BUILD_RELAY=ON -DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_BUILD_EXAMPLES=OFF \
	-DDETENT_BUILD_TESTS=ON >/dev/null || no_verdict "configure failed"
targets="detent-reader detent-agent detent-authority detent-relay"
if cmake --build "$build" --target help | grep -q "^\.\.\. $name\$\|: $name\$\| $name\$"; then targets="$targets $name"; fi
cmake --build "$build" -j4 --target $targets >/dev/null || no_verdict "the binaries do not build"
ctest --test-dir "$build" -R "^$name\$" --output-on-failure --timeout 900
status=$?
git apply -R "$patch"
if test "$status" -ne 0; then
	echo "MUTANT KILLED: $patch by $name (status $status)"
else
	echo "MUTANT SURVIVED: $patch, $name passes"
fi
exit "$status"

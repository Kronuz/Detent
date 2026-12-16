#!/bin/sh
# Usage: test_mutant.sh BUILD PATCH TARGETS TESTS. Applies PATCH (a file under this directory) to the checkout this
# script is in, builds the space-separated TARGETS in BUILD, runs the ctest names matching the TESTS regex, and restores
# the source and the build. Exits 1 when a test ran and failed (the fails-without result), 0 when the patch or the
# build failed or every test passed.
set -u
build=$1 patch=$2 targets=$3 tests=$4
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
files=$(sed -n 's/^+++ b\///p' "$here/$patch")
git -C "$root" apply "$here/$patch" || { echo "patch does not apply"; exit 0; }
restore() {
	# shellcheck disable=SC2086
	git -C "$root" checkout -- $files
	# shellcheck disable=SC2086
	cmake --build "$build" -j4 --target $targets >/dev/null
}
trap restore EXIT
# shellcheck disable=SC2086
cmake --build "$build" -j4 --target $targets >/dev/null || { echo "mutant build failed"; exit 0; }
ctest --no-tests=error --test-dir "$build" --output-on-failure -R "$tests" && exit 0
exit 1

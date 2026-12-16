#!/bin/sh
# Usage: test_frames_next_slot_mutant.sh BUILD. Applies the patch that removes the F4 look-before-idle guard to the
# checkout this script is in, runs test_frames_next_slot.py against BUILD, and restores the source and the build.
# Exits 1 when the test failed on the mutant's own check (S2 answered 204 unseen), the fails-without result; 0
# otherwise (the patch, the build or startup failed, or the test passed).
set -u
build=$1
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
python=${PYTHON:-/usr/local/bin/python3}
fixture=$build/tests/detent_authority/tls-fixture
git -C "$root" apply "$here/test_frames_next_slot_mutant_no_look.patch" || { echo "patch does not apply"; exit 0; }
restore() {
	git -C "$root" checkout -- src/detent_authority/service_runtime.cc
	cmake --build "$build" -j4 --target detent-authority >/dev/null
}
trap restore EXIT
cmake --build "$build" -j4 --target detent-authority >/dev/null || { echo "mutant build failed"; exit 0; }
ctest --test-dir "$build" -R '^authority_tls_certificates$' >/dev/null || { echo "certificates failed"; exit 0; }
out=$build/mutant-frames-next-slot.out
"$python" "$here/test_frames_next_slot.py" "$build/src/detent-authority" "$fixture" >"$out" 2>&1
status=$?
cat "$out"
if [ "$status" -ne 0 ] && grep -q "^FAIL: frames next slot: S2's next (wait_ms 0, never looked at) got 204 " "$out"; then
	exit 1
fi
echo "status $status: not failed on the mutant's check"
exit 0

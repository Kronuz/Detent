#!/bin/bash
# Applies one mutant patch, builds TARGET and runs the test named TARGET through ctest (so its
# fixtures, such as the delivery TLS certificates, run first). The mutant is killed only when the test
# ran and failed: ctest reports it Failed (or a crash) and its output holds no FAIL lines, or one that
# is not a harness "setup:" one. Exits 1 when killed, 0 when it passes (it survives) and 126 with no
# verdict: the patch does not apply, the mutant does not build, ctest has no such test, or the test did
# not run (Not Run: an executable not built, a fixture's setup failed), timed out, or failed on setup
# lines only. `campaign job submit --fails-without` passes on a nonzero status but 124, 126 and 127.
# PATCH "-" runs the target unmutated. MUTANT_SANITIZE=address (or address,undefined) builds with
# those sanitizers. Each run builds in a new directory under .scratch, removed when it ends, so no
# run reuses another mutant's build; CTEST_MUTANT_BUILD names a directory the caller owns instead.
#   tests/ctest_mutant.sh PATCH TARGET
set -uo pipefail

test $# -eq 2 || { echo "NO VERDICT: usage: $0 PATCH TARGET"; exit 126; }
patch=$1
target=$2
sanitize=${MUTANT_SANITIZE:-}
if test -n "${CTEST_MUTANT_BUILD:-}"; then
    build=$CTEST_MUTANT_BUILD
else
    mkdir -p .scratch && build=$(mktemp -d .scratch/build-ctest-mutant.XXXXXX) || { echo "NO VERDICT: no build directory"; exit 126; }
    trap 'rm -rf "$build"' EXIT
fi
flags=${sanitize:+-fsanitize=$sanitize -fno-sanitize-recover=all -fno-omit-frame-pointer}
revert() { test "$patch" = - || git apply -R "$patch"; }
no_verdict() {
    echo "NO VERDICT: $patch by $target: $1"
    revert 2>/dev/null
    exit 126
}
if test "$patch" != -; then
    git apply --check "$patch" && git apply "$patch" || { echo "NO VERDICT: $patch: patch does not apply"; exit 126; }
    git diff --stat 2>/dev/null
fi
cmake -S . -B "$build" -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CXX_COMPILER=/usr/bin/clang++ -DCMAKE_C_COMPILER=/usr/bin/clang \
    -DCMAKE_OSX_SYSROOT= -DDETENT_BUILD_MANAGED_AGENT=ON -DDETENT_BUILD_AUTHORITY=ON \
    -DDETENT_BUILD_RELAY=ON -DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_BUILD_EXAMPLES=OFF \
    -DDETENT_BUILD_TESTS=ON "-DCMAKE_C_FLAGS=$flags" "-DCMAKE_CXX_FLAGS=$flags" \
    "-DCMAKE_EXE_LINKER_FLAGS=${sanitize:+-fsanitize=$sanitize}" > /dev/null || no_verdict "configure failed"
cmake --build "$build" -j4 --target "$target" > /dev/null || no_verdict "target does not build"
ctest --test-dir "$build" -N -R "^$target\$" | grep -E "Test +#[0-9]+: $target\$" >/dev/null ||
    no_verdict "ctest has no test $target"
log=$build/ctest-mutant.log
ctest --test-dir "$build" -R "^$target\$" --output-on-failure --timeout 600 > "$log" 2>&1
cat "$log"
revert
# The test's result line, then its own output (ctest prints it after that line).
result=$(grep -E "Test +#[0-9]+: $target " "$log" | tail -n 1)
own=$(sed -n "/Test  *#[0-9]*: $target /,\$p" "$log" | sed 1d)
case $result in
*" Passed"*) verdict=passed ;;
*"***Failed"* | *"***Exception"*)
    fails=$(grep '^FAIL' <<< "$own")
    if test -n "$fails" && ! grep -q -v -E '^FAIL ([^ ]+: )?setup: ' <<< "$fails"; then
        verdict="failed on setup only: $(head -n 1 <<< "$fails")"
    else
        verdict=failed
    fi
    ;;
*) verdict="did not run to a verdict: ${result:-no result line}" ;;
esac
if test "$patch" = -; then
    echo "$target unmutated${sanitize:+ under $sanitize}: $verdict"
    case $verdict in passed) exit 0 ;; failed) exit 1 ;; *) exit 126 ;; esac
fi
case $verdict in
passed) echo "MUTANT SURVIVED: $patch"; exit 0 ;;
failed) echo "MUTANT KILLED: $patch by $target: $result"; exit 1 ;;
esac
echo "NO VERDICT: $patch by $target: $verdict"
exit 126

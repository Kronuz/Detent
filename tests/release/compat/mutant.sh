#!/bin/bash
# A release-freeze mutant (tests/release/compat/mutants/): applies PATCH, builds the four binaries and
# the executable TEST's ctest command names, and runs TEST through ctest (with its fixtures). The
# mutant is killed only when TEST ran whole and failed: ctest reports it Failed and its output holds a
# FAIL line and no harness "setup:" one (verdict.sh). Exits 1 when killed, 0 when TEST passes (it
# survives), and 126 with no verdict: the patch does not apply, ctest has no TEST, a target does not
# build, TEST failed on a setup line (a recorder that does not build, a missing fixture), or it did not
# run or failed without a FAIL line (Not Run, a crash, a timeout). Builds RelWithDebInfo -O2 -g (D224).
# A patch of a pinned dependency's source (paths `_deps/NAME-src/...`) applies in the build directory
# after the configure that fetches it, and is reverted there. With EXPECT (an extended regular
# expression), a kill counts only when TEST's every FAIL line matches it: a kill by another rule is no
# verdict, so the mutant shows the rule it names.
#   tests/release/compat/mutant.sh PATCH TEST [EXPECT]
set -uo pipefail
. "$(dirname "${BASH_SOURCE[0]}")/verdict.sh"
test $# -eq 2 -o $# -eq 3 || { echo "NO VERDICT: usage: $0 PATCH TEST [EXPECT]"; exit 126; }
patch=$1
name=$2
expect=${3:-}
build=${RELEASE_MUTANT_BUILD:-.scratch/build-release-mutant}
python=${PYTHON:-python3}
dependency= applied=
grep -q '^+++ b/_deps/' "$patch" && dependency=1
revert() {
	[ -n "$applied" ] || return 0
	if [ -n "$dependency" ]; then patch -s -R -p1 -d "$build" <"$patch"; else git apply -R "$patch"; fi
}
no_verdict() {
	echo "NO VERDICT: $patch by $name: $1"
	revert 2>/dev/null
	exit 126
}
if [ -z "$dependency" ]; then
	git apply --check "$patch" && git apply "$patch" || { echo "NO VERDICT: $patch: patch does not apply"; exit 126; }
	applied=1
	git diff --stat
fi
cmake -S . -B "$build" -DCMAKE_BUILD_TYPE=RelWithDebInfo "-DCMAKE_C_FLAGS_RELWITHDEBINFO=-O2 -g" \
	"-DCMAKE_CXX_FLAGS_RELWITHDEBINFO=-O2 -g" \
	-DCMAKE_CXX_COMPILER=/usr/bin/clang++ -DCMAKE_C_COMPILER=/usr/bin/clang \
	-DCMAKE_OSX_SYSROOT= -DDETENT_BUILD_MANAGED_AGENT=ON -DDETENT_BUILD_AUTHORITY=ON \
	-DDETENT_BUILD_RELAY=ON -DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_BUILD_EXAMPLES=OFF \
	-DDETENT_BUILD_TESTS=ON >/dev/null || no_verdict "configure failed"
if [ -n "$dependency" ]; then
	patch -s --dry-run -p1 -d "$build" <"$patch" >/dev/null && patch -s -p1 -d "$build" <"$patch" ||
		{ echo "NO VERDICT: $patch: patch does not apply in $build"; exit 126; }
	applied=1
	echo "patched $build: $(grep '^+++ b/' "$patch" | cut -c7- | tr '\n' ' ')"
fi
# The targets TEST's command runs: each word under the build directory, or NAME=one, that names a
# target (the executable, a tool a script is given, an image by its role), by name. The listing also holds the fixtures TEST requires
# (test_release_bindir): TEST is the one by its name. ctest omits the command of an executable not
# built yet: TEST's target is then the one named TEST.
words=$(ctest --test-dir "$build" -R "^$name\$" --show-only=json-v1 | "$python" -I -c '
import json, os, sys
tests = [t for t in json.load(sys.stdin)["tests"] if t["name"] == sys.argv[1]]
if len(tests) != 1:
    sys.exit(1)
build = os.path.realpath(sys.argv[2]) + "/"
for word in tests[0].get("command", [build + sys.argv[1]]):
    word = word.partition("=")[2] or word
    if os.path.realpath(word).startswith(build):
        print(os.path.basename(word))' "$name" "$build") || no_verdict "ctest has no test $name"
known=$(cmake --build "$build" --target help | sed -n 's/^\([^ :]*\): .*/\1/p')
targets="detent-reader detent-agent detent-authority detent-relay"
for word in $words; do
	grep -qxF -- "$word" <<<"$known" && targets="$targets $word"
done
echo "building $targets"
# shellcheck disable=SC2086 # one target per word
cmake --build "$build" -j4 --target $targets >/dev/null || no_verdict "$targets do not build"
log=$build/mutant-ctest.log
ctest --test-dir "$build" -R "^$name\$" --output-on-failure --timeout 900 >"$log" 2>&1
cat "$log"
revert
# TEST's result line, then its own output (ctest prints it after that line).
result=$(grep -E "Test +#[0-9]+: $name " "$log" | tail -n 1)
own=$(sed -n "/Test  *#[0-9]*: $name /,\$p" "$log" | sed 1d)
case $result in
*" Passed"*)
	echo "MUTANT SURVIVED: $patch, $name passes"
	exit 0
	;;
*"***Failed"*)
	verdict=$(fail_verdict <<<"$own")
	case $verdict in
	"setup "*) no_verdict "$name failed on a harness setup line: ${verdict#setup }" ;;
	"named "*)
		if [ -n "$expect" ]; then
			fails=$(grep '^FAIL' <<<"$own")
			grep -qE -- "$expect" <<<"$fails" || no_verdict "no FAIL line matches $expect"
			other=$(grep -vE -- "$expect" <<<"$fails" | head -n 1)
			[ -z "$other" ] || no_verdict "killed by a FAIL line outside $expect: $other"
		fi
		echo "MUTANT KILLED: $patch by $name: ${verdict#named }"
		exit 1
		;;
	esac
	no_verdict "$name failed without a FAIL line"
	;;
esac
no_verdict "$name did not run to a verdict: ${result:-no result line}"

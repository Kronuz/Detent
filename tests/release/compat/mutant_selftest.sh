#!/bin/bash
# mutant.sh's verdicts on the release tests it scores, through the real build: a comment-only patch
# (mutants/comment_only.patch) survives test_release_operator (V0), and with no C compiler for
# launch.sh's recorder gives no verdict (126), never a kill, from test_release_operator (V1) and
# test_release_config_selftest (V2). Exits 0 when all three hold, 1 when V1 or V2 does not, 125 when
# the control V0 does not survive (no conclusion). Run from a clean checkout's root, as mutant.sh is.
#   tests/release/compat/mutant_selftest.sh
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
patch=$here/mutants/comment_only.patch
git diff --quiet || { echo "NO VERDICT: mutant-selftest: the checkout is not clean"; exit 125; }
status=0
run() { # NAME WANT TEST [VAR=VALUE...]: mutant.sh's exit for the control patch with the variables
	local name=$1 want=$2 test=$3 code out
	shift 3
	out=$(env "$@" bash "$here/mutant.sh" "$patch" "$test" 2>&1)
	code=$?
	git diff --quiet || { echo "NO VERDICT: mutant-selftest: mutant.sh left the checkout dirty"; exit 125; }
	printf '%s\n' "$out" | grep -E '^FAIL' | head -n 4 | sed 's/^/  | /'
	if [ "$code" = "$want" ]; then
		echo "PASS mutant-selftest: $name: exit $code: $(printf '%s\n' "$out" | grep -E '^(MUTANT|NO VERDICT)' | tail -n 1)"
		return 0
	fi
	echo "FAIL mutant-selftest: $name: exit $code, expected $want: $(printf '%s\n' "$out" | grep -E '^(MUTANT|NO VERDICT)' | tail -n 1)"
	[ "$name" != V0-control ] || { echo "NO VERDICT: mutant-selftest: the control did not survive"; exit 125; }
	status=1
}
run V0-control 0 test_release_operator
run V1-operator-no-cc 126 test_release_operator CC=false
run V2-selftest-no-cc 126 test_release_config_selftest CC=false
exit "$status"

#!/bin/bash
# mutant.sh's verdicts on the release tests it scores, through the real build. The control, a
# comment-only patch (mutants/comment_only.patch), survives test_release_operator (V0). Each other case
# breaks one harness precondition, and mutant.sh must give no verdict (126), never a kill:
#   V1, V2  no C compiler for launch.sh's recorder: test_release_operator, test_release_config_selftest
#   V3-V5   LOGGER_SOURCES empty, naming a missing directory, naming one with no logger source
#           (mutants/selftest_logger_sources_*.patch): test_release_config_effective
#   V6      a corpus edit that a carry case's edit no longer matches (selftest_carry_edit_noop.patch):
#           test_release_config_selftest
# Exits 0 when all hold, 1 when a case V1-V6 does not, 125 when the control V0 does not survive (no
# conclusion). Run from a clean checkout's root, as mutant.sh is.
#   tests/release/compat/mutant_selftest.sh
set -uo pipefail
here=$(cd "$(dirname "$0")" && pwd)
mutants=$here/mutants
git diff --quiet || { echo "NO VERDICT: mutant-selftest: the checkout is not clean"; exit 125; }
status=0
run() { # NAME WANT PATCH TEST [VAR=VALUE...]: mutant.sh's exit for mutants/PATCH.patch with the variables
	local name=$1 want=$2 patch=$mutants/$3.patch test=$4 code out
	shift 4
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
run V0-control 0 comment_only test_release_operator
run V1-operator-no-cc 126 comment_only test_release_operator CC=false
run V2-selftest-no-cc 126 comment_only test_release_config_selftest CC=false
run V3-logger-sources-empty 126 selftest_logger_sources_empty test_release_config_effective
run V4-logger-sources-absent 126 selftest_logger_sources_absent test_release_config_effective
run V5-logger-sources-no-getenv 126 selftest_logger_sources_no_getenv test_release_config_effective
run V6-carry-edit-noop 126 selftest_carry_edit_noop test_release_config_selftest
exit "$status"

#!/bin/bash
# Each regenerated release mutant must apply and be killed (exit 1) by test_release_operator.
set -uo pipefail
rc=0
for patch in $(cat "$1"); do
	tests/release/compat/mutant.sh "$patch" test_release_operator >/dev/null 2>&1
	status=$?
	echo "$status $patch"
	[ "$status" -eq 1 ] || rc=1
done
exit $rc

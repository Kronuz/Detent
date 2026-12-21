#!/usr/bin/env bash
# make_fixtures.sh without --record refuses the committed fixtures by the directory, not its path's
# text: as written, through a symlink, and in another letter case (where the filesystem folds case),
# and leaves them unchanged.
#   record_guard.sh
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
src=$(cd "$here/../../.." && pwd)
fx=$src/tests/release/fixtures/release-1
mkdir -p "$PWD/.scratch"
work=$(mktemp -d "$PWD/.scratch/record-guard.XXXXXX")
trap 'rm -rf "$work"' EXIT
ln -s "$fx" "$work/link"
failures=0
before=$(find "$fx" -type f -exec cksum {} + | sort)
for out in "$fx" "$work/link" "$src/Tests/Release/Fixtures/release-1" "$src/tests/RELEASE/fixtures/release-1"; do
	if [ ! -d "$out" ]; then
		echo "PASS record-guard: $out does not exist here (a case-sensitive filesystem)"
		continue
	fi
	status=0
	bash "$here/make_fixtures.sh" "$work/no-bindir" "$out" >"$work/out.txt" 2>&1 || status=$?
	if [ "$status" != 0 ] && grep -q 'holds committed fixtures; pass --record' "$work/out.txt"; then
		echo "PASS record-guard: $out refused without --record"
	else
		echo "FAIL record-guard: $out: exit $status: $(head -n 3 "$work/out.txt" | tr '\n' ' ')"
		failures=$((failures + 1))
	fi
done
[ "$(find "$fx" -type f -exec cksum {} + | sort)" = "$before" ] || { echo "FAIL record-guard: the committed fixtures changed"; failures=$((failures + 1)); }
[ "$failures" = 0 ] || exit 1
echo "PASS record-guard: the committed fixtures need --record by any name"

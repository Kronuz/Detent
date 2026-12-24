#!/usr/bin/env bash
# A4: the quest's scripts name the HTTP route prefixes in one constant, lib.sh's ROUTES. Prints
# "FAIL <what>" for a route literal anywhere else, or for ROUTES not assigned exactly once.
#   check_routes.sh [ROOT]   (ROOT: the repository, by default this script's)
set -euo pipefail
root=$(cd "${1:-$(dirname "$0")/../../..}" && pwd)
cd "$root"
files=$(git ls-files tests/release/services packaging .github/workflows/release-services.yml \
	.github/workflows/bottles.yml .github/workflows/rpm.yml .github/actions/build-bottle)
[ -n "$files" ] || { echo "FAIL routes: no scripts under $root"; exit 1; }
status=0
# A route literal is /vN/ followed by a name; release tags (/v1.10.0/) do not match.
# shellcheck disable=SC2086
while IFS= read -r hit; do
	echo "FAIL routes: a route literal outside lib.sh's ROUTES: $hit"
	status=1
done < <(grep -nE '/v[0-9]+/[a-z]' $files | grep -vE '^tests/release/services/lib\.sh:[0-9]+:ROUTES=' || true)
count=$(grep -cE '^ROUTES=' tests/release/services/lib.sh || true)
if [ "$count" != 1 ]; then
	echo "FAIL routes: lib.sh assigns ROUTES $count times, not once"
	status=1
fi
[ "$status" != 0 ] || echo "PASS routes: $(wc -w <<<"$files" | tr -d ' ') files name route prefixes only in lib.sh's ROUTES"
exit $status

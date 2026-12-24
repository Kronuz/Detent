#!/usr/bin/env bash
# attach.sh REPOSITORY TAG FILE...: attaches each FILE to TAG's release, creating the release when it
# is absent. The bottle cells and the RPM job each run it, in any order: the first to find no release
# creates it, and one whose create loses that race finds the winner's. --clobber makes a rerun replace
# its own assets. Tested by attach_test.sh, with a stand-in gh.
set -euo pipefail
(($# >= 3)) || { echo "usage: attach.sh REPOSITORY TAG FILE..." >&2; exit 2; }
repository=$1 tag=$2
shift 2
if ! gh release view "$tag" --repo "$repository" >/dev/null 2>&1; then
	gh release create "$tag" --repo "$repository" --verify-tag --title "$tag" --notes "" ||
		gh release view "$tag" --repo "$repository" >/dev/null
fi
gh release upload "$tag" "$@" --repo "$repository" --clobber

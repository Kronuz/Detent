#!/usr/bin/env bash
# attach.sh's dry run: a stand-in gh on PATH keeps one release's state in a directory, so no case
# reaches GitHub. Each case starts from the tag pushed and the release either absent or present, and
# the two publishers (the RPM job and a bottle cell) attach in either order. Then the wiring: rpm.yml
# and the bottle action attach only through attach.sh. Prints one PASS or FAIL line per check; exits 1
# on any FAIL.
#   attach_test.sh
set -uo pipefail

here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../../.." && pwd)
attach=$here/attach.sh
status=0
pass() { echo "PASS $*"; }
fail() { echo "FAIL $*"; status=1; }

mkdir -p .scratch
root=$(mktemp -d "$PWD/.scratch/attach.XXXXXX") || { echo "setup: scratch directory"; exit 2; }
trap 'rm -rf "$root"' EXIT
mkdir -p "$root/bin" "$root/files"
# gh release view|create|upload against GH_STUB_STATE: `tag` (the tag is pushed), `release` (it
# exists), `race` (another publisher creates it just before this create), assets/, and calls. A
# create is logged as `TAG title=TITLE draft=yes|no` in created; without --verify-tag it makes the tag.
cat >"$root/bin/gh" <<'STUB'
#!/usr/bin/env bash
state=$GH_STUB_STATE
echo "$*" >>"$state/calls"
[ "$1" = release ] || { echo "stub gh: $1 is not stubbed" >&2; exit 64; }
case $2 in
view) [ -e "$state/release" ] || { echo "release not found" >&2; exit 1; } ;;
create)
	tag=$3 title= draft=no verify=no
	shift 3
	while [ $# -gt 0 ]; do
		case $1 in
		--title) title=$2; shift ;;
		--draft) draft=yes ;;
		--verify-tag) verify=yes ;;
		esac
		shift
	done
	# Without --verify-tag, gh creates the missing tag itself.
	if [ ! -e "$state/tag" ]; then
		[ "$verify" = yes ] || : >"$state/tag"
	fi
	[ -e "$state/tag" ] || { echo "tag $tag doesn't exist in the repo" >&2; exit 1; }
	if [ -e "$state/race" ]; then rm "$state/race" && : >"$state/release"; fi
	[ ! -e "$state/release" ] || { echo "a release with the same tag name already exists" >&2; exit 1; }
	: >"$state/release" && echo "$tag title=$title draft=$draft" >>"$state/created"
	;;
upload)
	[ -e "$state/release" ] || { echo "release not found" >&2; exit 1; }
	shift 3
	for file; do
		case $file in --*) break ;; esac
		cp "$file" "$state/assets/" || exit 1
	done
	;;
*) echo "stub gh: release $2 is not stubbed" >&2; exit 64 ;;
esac
STUB
chmod +x "$root/bin/gh"
for name in detent-1.0.0-1.x86_64.rpm detent-1.0.0-1.aarch64.rpm detent-1.0.0.arm64_sequoia.bottle.tar.gz; do
	echo "$name" >"$root/files/$name"
done
rpms=("$root/files/detent-1.0.0-1.x86_64.rpm" "$root/files/detent-1.0.0-1.aarch64.rpm")
bottle=("$root/files/detent-1.0.0.arm64_sequoia.bottle.tar.gz")

# fresh NAME MARKS...: a new state directory with MARKS (tag, release, race) set.
fresh() {
	state=$root/$1
	shift
	mkdir -p "$state/assets" && touch "$state/calls"
	for mark; do : >"$state/$mark"; done
}
# publish FILES...: attach.sh for FILES against the current state; sets rc.
publish() {
	GH_STUB_STATE=$state PATH="$root/bin:$PATH" bash "$attach" Kronuz/Detent v1.0.0 "$@" >>"$state/out" 2>&1 && rc=0 || rc=$?
}
assets() { (cd "$state/assets" && printf '%s\n' * | sort | tr '\n' ' '); }
creates() { [ -e "$state/created" ] && wc -l <"$state/created" | tr -d ' ' || echo 0; }
all="detent-1.0.0-1.aarch64.rpm detent-1.0.0-1.x86_64.rpm detent-1.0.0.arm64_sequoia.bottle.tar.gz "

fresh absent tag
publish "${rpms[@]}"
[ "$rc" = 0 ] && [ "$(creates)" = 1 ] && [ "$(assets)" = "detent-1.0.0-1.aarch64.rpm detent-1.0.0-1.x86_64.rpm " ] &&
	pass "release absent: the RPM job creates it and attaches both RPMs" ||
	fail "release absent: exit $rc, $(creates) creates, assets: $(assets); $(cat "$state/out")"

[ "$(cat "$state/created")" = "v1.0.0 title=v1.0.0 draft=no" ] &&
	pass "the release is created titled with its tag, published, not a draft" ||
	fail "the created release: $(cat "$state/created")"

fresh present tag release
publish "${rpms[@]}"
[ "$rc" = 0 ] && [ "$(creates)" = 0 ] && ! grep -q '^release create' "$state/calls" &&
	[ "$(assets)" = "detent-1.0.0-1.aarch64.rpm detent-1.0.0-1.x86_64.rpm " ] &&
	pass "release present: the RPM job attaches to it and creates nothing" ||
	fail "release present: exit $rc, calls: $(tr '\n' ';' <"$state/calls"); assets: $(assets)"

fresh rpm-first tag
publish "${rpms[@]}" && first=$rc
publish "${bottle[@]}"
[ "$first" = 0 ] && [ "$rc" = 0 ] && [ "$(creates)" = 1 ] && [ "$(assets)" = "$all" ] &&
	pass "the RPM job first, then a bottle cell: one release, every asset" ||
	fail "the RPM job first: exits $first and $rc, $(creates) creates, assets: $(assets); $(cat "$state/out")"

fresh bottle-first tag
publish "${bottle[@]}" && first=$rc
publish "${rpms[@]}"
[ "$first" = 0 ] && [ "$rc" = 0 ] && [ "$(creates)" = 1 ] && [ "$(assets)" = "$all" ] &&
	pass "a bottle cell first, then the RPM job: one release, every asset" ||
	fail "a bottle cell first: exits $first and $rc, $(creates) creates, assets: $(assets); $(cat "$state/out")"

fresh race tag race
publish "${rpms[@]}"
[ "$rc" = 0 ] && [ "$(creates)" = 0 ] && grep -q '^release create' "$state/calls" &&
	[ "$(assets)" = "detent-1.0.0-1.aarch64.rpm detent-1.0.0-1.x86_64.rpm " ] &&
	pass "another publisher creates the release first: this create fails, the upload goes to that release" ||
	fail "lost race: exit $rc, calls: $(tr '\n' ';' <"$state/calls"); assets: $(assets); $(cat "$state/out")"

fresh rerun tag
publish "${rpms[@]}" && first=$rc
publish "${rpms[@]}"
[ "$first" = 0 ] && [ "$rc" = 0 ] && [ "$(creates)" = 1 ] && [ "$(grep -c -- '--clobber$' "$state/calls")" = 2 ] &&
	pass "a rerun attaches again with --clobber and creates nothing" ||
	fail "rerun: exits $first and $rc, $(creates) creates, calls: $(tr '\n' ';' <"$state/calls")"

fresh no-tag
publish "${rpms[@]}"
[ "$rc" != 0 ] && [ "$(creates)" = 0 ] && [ "$(assets)" = "* " ] && ! grep -q '^release upload' "$state/calls" &&
	pass "the tag absent: --verify-tag refuses, nothing is created or attached (exit $rc)" ||
	fail "the tag absent: exit $rc, calls: $(tr '\n' ';' <"$state/calls"); assets: $(assets)"

# The step attach.sh replaces: a bare upload fails while the release is absent.
fresh bare tag
GH_STUB_STATE=$state PATH="$root/bin:$PATH" gh release upload v1.0.0 "${rpms[@]}" --repo Kronuz/Detent --clobber 2>/dev/null &&
	rc=0 || rc=$?
[ "$rc" != 0 ] && pass "the stand-in refuses a bare upload while the release is absent" ||
	fail "the stand-in accepted an upload with no release"

# Wiring: each publisher attaches through attach.sh, and nothing else uploads or creates a release.
rpm=$repo/.github/workflows/rpm.yml bottles=$repo/.github/workflows/bottles.yml action=$here/action.yml
grep -qF 'bash .github/actions/build-bottle/attach.sh "${GITHUB_REPOSITORY}" "${TAG}" dist/*.rpm' "$rpm" &&
	pass "rpm.yml attaches the RPMs through attach.sh" || fail "rpm.yml does not run attach.sh on dist/*.rpm"
grep -qF 'bash .github/actions/build-bottle/attach.sh "${GITHUB_REPOSITORY}" "${TAG}" tar/*.bottle.tar.gz' "$bottles" &&
	pass "bottles.yml attaches the bottles through attach.sh" ||
	fail "bottles.yml does not run attach.sh on tar/*.bottle.tar.gz"
others=$(grep -nE 'gh release (upload|create)|action-gh-release' "$rpm" "$bottles" "$action")
[ -z "$others" ] && pass "no other step of rpm.yml, bottles.yml or action.yml uploads or creates a release" ||
	fail "another step publishes: $others"

exit $status

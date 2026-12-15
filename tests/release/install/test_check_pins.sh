#!/bin/sh
# check_pins.cmake's self-test: a clean build passes and each kind of drift is refused (README.md here).
#   tests/release/install/test_check_pins.sh WORK
set -eu
here=$(cd "$(dirname "$0")" && pwd)
work=${1:?usage: test_check_pins.sh WORK}
rm -rf "$work"
mkdir -p "$work"
work=$(cd "$work" && pwd)
failures=0

# One dependency, `foo`, whose repository has two commits; the manifest pins the first.
git init -q "$work/upstream"
git -C "$work/upstream" -c user.name=t -c user.email=t@t commit -q --allow-empty -m one
pinned=$(git -C "$work/upstream" rev-parse HEAD)
printf 'a\n' > "$work/upstream/file"
git -C "$work/upstream" add file
git -C "$work/upstream" -c user.name=t -c user.email=t@t commit -q -m two
later=$(git -C "$work/upstream" rev-parse HEAD)
cat > "$work/manifest.json" <<JSON
[{"name": "foo", "repository": "$work/upstream", "revision": "$pinned", "source_subdir": "."}]
JSON

# A build directory: its cache lines, then foo checked out at a commit.
build() {
  dir="$work/$1"
  mkdir -p "$dir/_deps"
  printf '%s\n' "FETCHCONTENT_BASE_DIR:PATH=$dir/_deps" "FETCHCONTENT_SOURCE_DIR_FOO:PATH=" > "$dir/CMakeCache.txt"
  git clone -q "$work/upstream" "$dir/_deps/foo-src"
  git -C "$dir/_deps/foo-src" checkout -q "$2"
}

# expect NAME pass|refuse PATTERN: runs the check on $work/NAME.
expect() {
  if cmake "-DBUILD=$work/$1" "-DMANIFEST=$work/manifest.json" -P "$here/check_pins.cmake" > "$work/$1.log" 2>&1; then
    verdict=pass
  else
    verdict=refuse
  fi
  if [ "$verdict" != "$2" ]; then
    echo "FAIL $1: expected $2, the check said $verdict"; cat "$work/$1.log"; failures=$((failures + 1))
  elif [ -n "${3:-}" ] && ! grep -q -- "$3" "$work/$1.log"; then
    echo "FAIL $1: the refusal does not say '$3'"; cat "$work/$1.log"; failures=$((failures + 1))
  else
    echo "PASS $1: $2"
  fi
}

build clean "$pinned"
expect clean pass

build source-dir "$pinned"
echo "FETCHCONTENT_SOURCE_DIR_BAR:PATH=$work/upstream" >> "$work/source-dir/CMakeCache.txt"
expect source-dir refuse "live override: FETCHCONTENT_SOURCE_DIR_BAR"

build find-package "$pinned"
echo "FETCHCONTENT_TRY_FIND_PACKAGE_MODE:STRING=ALWAYS" >> "$work/find-package/CMakeCache.txt"
expect find-package refuse "FETCHCONTENT_TRY_FIND_PACKAGE_MODE=ALWAYS"

build moved "$later"
expect moved refuse "moved: foo is at $later"

build modified "$pinned"
echo edit > "$work/modified/_deps/foo-src/file"
git -C "$work/modified/_deps/foo-src" add file
expect modified refuse "modified: foo"

build unpinned "$pinned"
git clone -q "$work/upstream" "$work/unpinned/_deps/bar-src"
expect unpinned refuse "unpinned: bar"

mkdir -p "$work/empty"
echo "FETCHCONTENT_BASE_DIR:PATH=$work/empty/_deps" > "$work/empty/CMakeCache.txt"
expect empty refuse "no dependency"

if [ "$failures" -ne 0 ]; then
  echo "test_check_pins: $failures failed"
  exit 1
fi
echo "test_check_pins: every case passed"

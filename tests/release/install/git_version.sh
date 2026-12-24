#!/bin/sh
# The commit in --version and detent_version() of a build from a git checkout (README.md here; D12):
#   tests/release/install/git_version.sh OUT
# A checkout of HEAD's tree, built with each generator: the build names the checkout's HEAD; a no-change
# rebuild and a no-change reconfigure compile and link nothing and rewrite no generated file; after a new
# commit an incremental build compiles only version.cc and names it; a rebuild by another user, whose git
# refuses the checkout (dubious ownership), names it too. Then Version.cmake's precedence in
# script mode. Generators from DETENT_VERSION_GENERATORS (default Ninja when found, and Unix Makefiles);
# extra configure arguments from DETENT_INSTALL_CMAKE_ARGS. No compiler launcher: a cache that clones its
# objects (ccache file_clone) gives them the cached mtime, older than the fetched sources, so they rebuild.
set -eu
[ $# -eq 1 ] || { echo "usage: git_version.sh OUT" >&2; exit 2; }
here=$(cd "$(dirname "$0")" && pwd)
root=$(git -C "$here" rev-parse --show-toplevel)
version=$(sed -n 's/^project(detent VERSION \([0-9][0-9.]*\) .*/\1/p' "$root/CMakeLists.txt")
mkdir -p "$1"
out=$(cd "$1" && pwd)
rm -rf "$out/repo" "$out/b-"* "$out/tar"
failures=0
check() { if [ "$2" = "$3" ]; then echo "PASS $1: $2"; else echo "FAIL $1: got '$2', want '$3'"; failures=$((failures + 1)); fi; }
gitr() { git -C "$out/repo" -c user.name=t -c user.email=t@t "$@"; }

# A checkout: HEAD's tree in a new repository, its .git_archival.txt unsubstituted as in any checkout.
mkdir -p "$out/repo"
git -C "$root" archive --format=tar HEAD | tar -xf - -C "$out/repo"
git -C "$root" show HEAD:.git_archival.txt > "$out/repo/.git_archival.txt"
gitr init -q
gitr add -A
gitr commit -q -m one
# Another user: git's test knob, without the global and system config, where a runner may trust every
# directory (`safe.directory=*`). The case needs git to refuse the checkout there.
other_user() { env GIT_TEST_ASSUME_DIFFERENT_OWNER=1 GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1 "$@"; }
if other_user git -C "$out/repo" rev-parse HEAD > /dev/null 2>&1; then
  git config --show-origin --get-all safe.directory || true
  echo "FAIL git $(git --version) does not refuse a checkout under GIT_TEST_ASSUME_DIFFERENT_OWNER"; exit 1
fi

generators=${DETENT_VERSION_GENERATORS:-}
if [ -z "$generators" ]; then
  command -v ninja > /dev/null 2>&1 && generators="Ninja,"
  generators="${generators}Unix Makefiles"
fi
targets="--target detent-reader detent_reader_shared"
consumer() { # BUILD: consumer.c against the build tree's library and headers
  lib=$(find "$1" -name 'libdetent_reader.dylib' -o -name 'libdetent_reader.so' | head -1)
  ${CC:-cc} -std=c11 -I"$out/repo/include" -I"$1/generated/include" "$here/consumer.c" \
    -L"$(dirname "$lib")" -ldetent_reader -Wl,-rpath,"$(dirname "$lib")" -o "$1/consumer" && "$1/consumer" | head -1
}
# How many compiles and links LOG ran; when any, they follow on stderr.
compiles() { grep -E 'Building (CXX|C) object|Linking' "$1" | head -20 >&2; grep -cE 'Building (CXX|C) object|Linking' "$1" || true; }
compiled() { sed -n 's/.*Building CXX object .*\/\([^/]*\)\.o$/\1/p' "$1" | sort -u | tr '\n' ' '; }
# The files the project generates (README.md's table) that were written after MARKER: BUILD MARKER
rewritten() { find "$1" \( -path "$1/_deps" -o -name CMakeFiles \) -prune -o \( -path "$1/generated/*" -o -name '*.exports' \
  -o -name '*.map' \) -type f -newer "$2" -print | sed "s|^$1/||" | sort | tr '\n' ' '; }
IFS=,
for generator in $generators; do
  unset IFS
  tag=$(echo "$generator" | tr -d ' ' | tr 'A-Z' 'a-z')
  b="$out/b-$tag"
  echo "== $tag: configure the checkout"
  # shellcheck disable=SC2086
  cmake -S "$out/repo" -B "$b" -G "$generator" -DCMAKE_BUILD_TYPE=Release -DDETENT_BUILD_TESTS=OFF \
    -DDETENT_BUILD_EXAMPLES=OFF -DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_INSTALL_TESTING=ON \
    -DDETENT_BUILD_AUTHORITY=OFF -DDETENT_BUILD_RELAY=OFF -DDETENT_BUILD_MANAGED_AGENT=OFF \
    -DCMAKE_C_COMPILER_LAUNCHER= -DCMAKE_CXX_COMPILER_LAUNCHER= \
    ${DETENT_INSTALL_CMAKE_ARGS:-} > "$b.configure.log" 2>&1 || { tail -40 "$b.configure.log"; echo "FAIL $tag: configure"; failures=$((failures + 1)); continue; }
  # shellcheck disable=SC2086
  cmake --build "$b" --parallel "${DETENT_INSTALL_JOBS:-4}" $targets > "$b.1.log" 2>&1 || { tail -40 "$b.1.log"; echo "FAIL $tag: build"; failures=$((failures + 1)); continue; }
  head=$(gitr rev-parse HEAD)
  bin=$(find "$b" -type f -name detent -perm -u+x | head -1)
  check "$tag checkout --version" "$("$bin" --version)" "detent $version ($head)"
  check "$tag checkout detent_version()" "$(consumer "$b")" "$version+$head"
  touch "$b.built"
  # shellcheck disable=SC2086
  cmake --build "$b" --parallel "${DETENT_INSTALL_JOBS:-4}" $targets > "$b.2.log" 2>&1
  check "$tag no-change rebuild: compiles and links" "$(compiles "$b.2.log")" 0
  check "$tag no-change rebuild: generated files rewritten" "$(rewritten "$b" "$b.built")" ""
  cmake "$b" > "$b.reconfigure.log" 2>&1 || { tail -40 "$b.reconfigure.log"; echo "FAIL $tag: reconfigure"; failures=$((failures + 1)); continue; }
  # shellcheck disable=SC2086
  cmake --build "$b" --parallel "${DETENT_INSTALL_JOBS:-4}" $targets > "$b.2r.log" 2>&1
  check "$tag no-change reconfigure and build: compiles and links" "$(compiles "$b.2r.log")" 0
  check "$tag no-change reconfigure and build: generated files rewritten" "$(rewritten "$b" "$b.built")" ""

  gitr commit -q --allow-empty -m "two $tag"
  head=$(gitr rev-parse HEAD)
  # shellcheck disable=SC2086
  cmake --build "$b" --parallel "${DETENT_INSTALL_JOBS:-4}" $targets > "$b.3.log" 2>&1 || { tail -40 "$b.3.log"; echo "FAIL $tag: rebuild"; failures=$((failures + 1)); continue; }
  check "$tag incremental build after a commit: compiles" "$(compiled "$b.3.log")" "version.cc "
  check "$tag incremental build after a commit: --version" "$("$bin" --version)" "detent $version ($head)"
  check "$tag incremental build after a commit: detent_version()" "$(consumer "$b")" "$version+$head"

  gitr commit -q --allow-empty -m "three $tag"
  head=$(gitr rev-parse HEAD)
  # shellcheck disable=SC2086
  other_user cmake --build "$b" --parallel "${DETENT_INSTALL_JOBS:-4}" $targets > "$b.4.log" 2>&1 || { tail -40 "$b.4.log"; echo "FAIL $tag: another user's rebuild"; failures=$((failures + 1)); continue; }
  check "$tag another user's rebuild after a commit: --version" "$("$bin" --version)" "detent $version ($head)"
done
unset IFS

# Version.cmake's precedence: git, then .git_archival.txt, then -DDETENT_SOURCE_COMMIT, then unknown.
commit_of() { # SOURCE [SHA]
  cmake "-DSOURCE=$1" "-DOUTPUT=$out/v.h" ${2:+"-DDETENT_SOURCE_COMMIT=$2"} \
    -P "$out/repo/cmake/Version.cmake" > "$out/v.log" 2>&1 || { echo refused; return; }
  sed -n 's/^#define DETENT_SOURCE_COMMIT "\(.*\)"$/\1/p' "$out/v.h"
}
head=$(gitr rev-parse HEAD)
check "a checkout over -DDETENT_SOURCE_COMMIT" "$(commit_of "$out/repo" 0123abcd)" "$head"
mkdir -p "$out/repo/nested"
gitr archive --format=tar HEAD | tar -xf - -C "$out/repo/nested"
check "a tarball inside another checkout reads its .git_archival.txt" "$(commit_of "$out/repo/nested")" "$head"
mkdir -p "$out/tar"
gitr archive --format=tar HEAD | tar -xf - -C "$out/tar"
check "a tarball over -DDETENT_SOURCE_COMMIT" "$(commit_of "$out/tar" 0123abcd)" "$head"
git -C "$root" show HEAD:.git_archival.txt > "$out/tar/.git_archival.txt"
check "an unsubstituted .git_archival.txt, -DDETENT_SOURCE_COMMIT" "$(commit_of "$out/tar" 0123abcd)" 0123abcd
check "an unsubstituted .git_archival.txt, no -D" "$(commit_of "$out/tar")" unknown
check "a non-hexadecimal -DDETENT_SOURCE_COMMIT" "$(commit_of "$out/tar" not-a-sha)" refused

if [ "$failures" -ne 0 ]; then
  echo "git_version: $failures failed"
  exit 1
fi
echo "git_version: every case passed"

#!/bin/sh
# Clean install per profile from a `git archive` export of HEAD (README.md here; release-candidate.md D1, D12):
#   tests/release/install/clean_install.sh PROFILE... OUT       PROFILE: full, agent or sdk
# Each profile configures, checks its dependencies against the manifest (check_pins.cmake), builds, installs,
# and asserts the installed file list (expected/PROFILE.txt), the binaries' --version and a C consumer's
# detent_version(). Extra configure arguments come from DETENT_INSTALL_CMAKE_ARGS; build parallelism from
# DETENT_INSTALL_JOBS (default 4).
set -eu
[ $# -ge 2 ] || { echo "usage: clean_install.sh PROFILE... OUT" >&2; exit 2; }
here=$(cd "$(dirname "$0")" && pwd)
root=$(git -C "$here" rev-parse --show-toplevel)
commit=$(git -C "$root" rev-parse HEAD)
version=$(sed -n 's/^project(detent VERSION \([0-9][0-9.]*\) .*/\1/p' "$root/CMakeLists.txt")
[ -n "$version" ] || { echo "FAIL: no project(detent VERSION ...) in CMakeLists.txt"; exit 1; }
profiles=""
while [ $# -gt 1 ]; do profiles="$profiles $1"; shift; done
mkdir -p "$1"
out=$(cd "$1" && pwd)
generator=""
command -v ninja > /dev/null 2>&1 && generator="-G Ninja"
failures=0
fail() { echo "FAIL $profile: $*"; failures=$((failures + 1)); }

# The git source: Version.cmake run on this checkout names HEAD.
cmake "-DSOURCE=$root" "-DOUTPUT=$out/git-commit.h" -P "$root/cmake/Version.cmake"
profile=git
grep -q "^#define DETENT_SOURCE_COMMIT \"$commit\"$" "$out/git-commit.h" || fail "Version.cmake on the checkout does not name $commit"

for profile in $profiles; do
  case $profile in
    full) flags="-DDETENT_BUILD_AUTHORITY=ON -DDETENT_BUILD_RELAY=ON -DDETENT_BUILD_MANAGED_AGENT=ON"
          binaries="detent detent-agent detent-authority detent-relay" ;;
    agent) flags="-DDETENT_BUILD_AUTHORITY=OFF -DDETENT_BUILD_RELAY=OFF -DDETENT_BUILD_MANAGED_AGENT=ON"
           binaries="detent detent-agent" ;;
    sdk) flags="-DDETENT_BUILD_AUTHORITY=OFF -DDETENT_BUILD_RELAY=OFF -DDETENT_BUILD_MANAGED_AGENT=OFF"
         binaries="detent detent-agent" ;;
    *) echo "unknown profile: $profile (full, agent or sdk)" >&2; exit 2 ;;
  esac
  dir="$out/$profile"
  rm -rf "$dir"
  mkdir -p "$dir/src"
  echo "== $profile: export $commit"
  git -C "$root" archive --format=tar HEAD | tar -xf - -C "$dir/src"
  # The tarball source: no .git, so the commit comes from the export-substituted .git_archival.txt.
  grep -qx "commit: $commit" "$dir/src/.git_archival.txt" || { fail "the export's .git_archival.txt does not name $commit"; continue; }
  echo "== $profile: configure"
  # The file API's cmakeFiles reply names every CMake file the configure reads, for check_pins.cmake.
  mkdir -p "$dir/build/.cmake/api/v1/query"
  : > "$dir/build/.cmake/api/v1/query/cmakeFiles-v1"
  # A release build takes lz4 and zstd from the manifest, not the system.
  # shellcheck disable=SC2086
  cmake -S "$dir/src" -B "$dir/build" $generator -DCMAKE_BUILD_TYPE=Release "-DCMAKE_INSTALL_PREFIX=$dir/prefix" \
    -DDETENT_BUILD_TESTS=OFF -DDETENT_BUILD_EXAMPLES=OFF -DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_INSTALL_TESTING=ON \
    -DCOMPRESSORS_LZ4_PINNED=ON -DCOMPRESSORS_ZSTD_PINNED=ON $flags ${DETENT_INSTALL_CMAKE_ARGS:-} > "$dir/configure.log" 2>&1 || { tail -40 "$dir/configure.log"; fail "configure"; continue; }
  cmake "-DBUILD=$dir/build" "-DMANIFEST=$dir/src/cmake/dependencies.json" -P "$here/check_pins.cmake" || { fail "pins"; continue; }
  echo "== $profile: build"
  cmake --build "$dir/build" --parallel "${DETENT_INSTALL_JOBS:-4}" > "$dir/build.log" 2>&1 || { grep -E "error|FAILED" "$dir/build.log" | head -40; fail "build"; continue; }
  cmake --install "$dir/build" > "$dir/install.log" 2>&1 &&
    cmake --install "$dir/build" --component development >> "$dir/install.log" 2>&1 || { cat "$dir/install.log"; fail "install"; continue; }

  # The whole prefix, by value: expected/PROFILE.txt names every file; a fetched dependency installs none.
  # The reader carries SOVERSION 1 (D228): its versioned names are part of the prefix.
  suffix=so somajor=so.1 sofull=so.$version
  [ "$(uname -s)" = Darwin ] && suffix=dylib somajor=1.dylib sofull=$version.dylib
  installdir=$(sed -n 's/^CMAKE_INSTALL_LIBDIR:PATH=//p' "$dir/build/CMakeCache.txt")
  sed -e "s|@LIBDIR@|$installdir|" -e "s|@SOMAJOR@|$somajor|" -e "s|@SOFULL@|$sofull|" -e "s|@SO@|$suffix|" \
    "$here/expected/$profile.txt" | LC_ALL=C sort > "$dir/expected.txt"
  (cd "$dir/prefix" && find . -type f -o -type l) | sed 's|^\./||' | LC_ALL=C sort > "$dir/installed.txt"
  if diff -u "$dir/expected.txt" "$dir/installed.txt" > "$dir/installed.diff"; then
    echo "PASS $profile: the prefix holds the $(wc -l < "$dir/expected.txt" | tr -d ' ') files of expected/$profile.txt"
  else
    cat "$dir/installed.diff"
    fail "the prefix differs from expected/$profile.txt (- missing, + not expected)"
  fi
  for binary in $binaries; do
    line=$("$dir/prefix/bin/$binary" --version) || { fail "$binary --version exited $?"; continue; }
    if [ "$line" = "$binary $version ($commit)" ]; then
      echo "PASS $profile: $line"
    else
      fail "$binary --version printed '$line', not '$binary $version ($commit)'"
    fi
  done

  library=$(find "$dir/prefix" -name 'libdetent_reader.so' -o -name 'libdetent_reader.dylib' | head -1)
  [ -n "$library" ] || { fail "no libdetent_reader installed"; continue; }
  libdir=$(dirname "$library")
  ${CC:-cc} -std=c11 -Wall -Werror -I"$dir/prefix/include" "$here/consumer.c" -L"$libdir" -ldetent_reader \
    -Wl,-rpath,"$libdir" -o "$dir/consumer" || { fail "the C consumer does not build"; continue; }
  "$dir/consumer" > "$dir/consumer.out" || { fail "the C consumer exited $?"; continue; }
  if [ "$(cat "$dir/consumer.out")" = "$(printf '%s+%s\n%s' "$version" "$commit" "$version")" ]; then
    echo "PASS $profile: detent_version() is $version+$commit, detent/version.h $version"
  else
    fail "the C consumer printed '$(cat "$dir/consumer.out")', not $version+$commit and $version"
  fi
done

if [ "$failures" -ne 0 ]; then
  echo "clean_install: $failures failed"
  exit 1
fi
echo "clean_install:$profiles passed at $commit"

#!/bin/sh
# check_pins.cmake's self-test: a clean build passes and each way a dependency can come from elsewhere is
# refused with its message (README.md here).
#   tests/release/install/test_check_pins.sh WORK
set -eu
here=$(cd "$(dirname "$0")" && pwd)
work=${1:?usage: test_check_pins.sh WORK}
rm -rf "$work"
mkdir -p "$work"
work=$(cd "$work" && pwd)
failures=0
commit() { repository=$1; shift; git -C "$repository" -c user.name=t -c user.email=t@t commit -q "$@"; }

# Two dependencies: `foo`, whose repository has two commits, pinned at the first, and `bar`, pinned at the
# second. `fork` is foo plus a commit, `baz` a repository the manifest does not pin.
git init -q "$work/upstream"
printf 'cmake_minimum_required(VERSION 3.24)\nproject(foo NONE)\n' > "$work/upstream/CMakeLists.txt"
git -C "$work/upstream" add -A
commit "$work/upstream" -m one
pinned=$(git -C "$work/upstream" rev-parse HEAD)
printf 'a\n' > "$work/upstream/file"
git -C "$work/upstream" add file
commit "$work/upstream" -m two
later=$(git -C "$work/upstream" rev-parse HEAD)
git clone -q "$work/upstream" "$work/fork"
git clone -q "$work/upstream" "$work/bar"
git clone -q "$work/upstream" "$work/baz"
cat > "$work/manifest.json" <<JSON
[{"name": "foo", "repository": "$work/upstream", "revision": "$pinned", "source_subdir": "."},
 {"name": "bar", "repository": "$work/bar", "revision": "$later", "source_subdir": "."}]
JSON

# The project: fetches foo at FOO_TAG (the pin by default) and bar; BAZ fetches baz too; SYSTEM_FOO looks
# foo up on the system first, as compressors does lz4; NO_DEPS fetches nothing.
mkdir -p "$work/project"
cat > "$work/project/CMakeLists.txt" <<EOF
cmake_minimum_required(VERSION 3.24)
project(t NONE)
include(FetchContent)
set(FOO_TAG $pinned CACHE STRING "")
if(SYSTEM_FOO)
  find_path(FOO_INCLUDE_DIR foo.h)
  find_library(FOO_LIBRARY NAMES foo libfoo.a)
endif()
if(NO_DEPS)
  return()
endif()
if(NOT FOO_LIBRARY)
  FetchContent_Declare(foo GIT_REPOSITORY "$work/upstream" GIT_TAG \${FOO_TAG})
  FetchContent_MakeAvailable(foo)
endif()
FetchContent_Declare(bar GIT_REPOSITORY "$work/bar" GIT_TAG $later)
FetchContent_MakeAvailable(bar)
if(BAZ)
  FetchContent_Declare(baz GIT_REPOSITORY "$work/baz" GIT_TAG $later)
  FetchContent_MakeAvailable(baz)
endif()
EOF
mkdir -p "$work/system/include" "$work/system/lib"
: > "$work/system/include/foo.h"
: > "$work/system/lib/libfoo.a"
# A dependency provider that takes foo from the fork, installed through CMAKE_PROJECT_TOP_LEVEL_INCLUDES.
cat > "$work/provider.cmake" <<EOF
macro(from_fork method name)
  if("\${name}" STREQUAL "foo")
    add_subdirectory("$work/fork" "\${CMAKE_BINARY_DIR}/fork")
    FetchContent_SetPopulated(foo SOURCE_DIR "$work/fork" BINARY_DIR "\${CMAKE_BINARY_DIR}/fork")
  endif()
endmacro()
cmake_language(SET_DEPENDENCY_PROVIDER from_fork SUPPORTED_METHODS FETCHCONTENT_MAKEAVAILABLE_SERIAL)
EOF
printf 'set(FETCHCONTENT_SOURCE_DIR_FOO "%s")\n' "$work/fork" > "$work/toolchain-source-dir.cmake"
printf 'set(CMAKE_PROJECT_TOP_LEVEL_INCLUDES "%s")\n' "$work/provider.cmake" > "$work/toolchain-provider.cmake"
printf 'set(FETCHCONTENT_SOURCE_DIR_FOO "%s")\n' "$work/fork" > "$work/project-include.cmake"
: > "$work/toolchain-plain.cmake"

# configure NAME [ARG...]: configures the project into $work/NAME.
configure() {
  name=$1
  shift
  cmake -S "$work/project" -B "$work/$name" "$@" > "$work/$name.configure.log" 2>&1 ||
    { cat "$work/$name.configure.log"; echo "FAIL $name: configure"; failures=$((failures + 1)); }
}

# expect NAME pass|refuse [PATTERN]: runs the check on $work/NAME.
expect() {
  if cmake "-DBUILD=$work/$1" "-DMANIFEST=$work/manifest.json" -P "$here/check_pins.cmake" > "$work/$1.log" 2>&1; then
    verdict=pass
  else
    verdict=refuse
  fi
  if [ "$verdict" != "$2" ]; then
    echo "FAIL $1: expected $2, the check said $verdict"; cat "$work/$1.log"; failures=$((failures + 1))
  elif [ -n "${3:-}" ] && ! grep -qF -- "$3" "$work/$1.log"; then
    echo "FAIL $1: the refusal does not say '$3'"; cat "$work/$1.log"; failures=$((failures + 1))
  else
    echo "PASS $1: $2${3:+ ($3)}"
  fi
}

configure clean
expect clean pass

# A toolchain file with no override passes.
configure toolchain-plain "-DCMAKE_TOOLCHAIN_FILE=$work/toolchain-plain.cmake"
expect toolchain-plain pass

# Live overrides in the cache.
configure source-dir "-DFETCHCONTENT_SOURCE_DIR_FOO=$work/fork"
expect source-dir refuse "live override: FETCHCONTENT_SOURCE_DIR_FOO"

configure find-package -DFETCHCONTENT_TRY_FIND_PACKAGE_MODE=ALWAYS
expect find-package refuse "FETCHCONTENT_TRY_FIND_PACKAGE_MODE=ALWAYS"

# The same override as a normal variable (a toolchain file, a project include): no cache entry, no foo-src.
configure toolchain-source-dir "-DCMAKE_TOOLCHAIN_FILE=$work/toolchain-source-dir.cmake"
expect toolchain-source-dir refuse "not fetched: foo-build has no foo-src"

configure project-include "-DCMAKE_PROJECT_INCLUDE_BEFORE=$work/project-include.cmake"
expect project-include refuse "outside input: the configure read $work/project-include.cmake"

# A dependency provider, from the cache and from a toolchain file.
configure provider "-DCMAKE_PROJECT_TOP_LEVEL_INCLUDES=$work/provider.cmake"
expect provider refuse "dependency provider: CMAKE_PROJECT_TOP_LEVEL_INCLUDES"

configure toolchain-provider "-DCMAKE_TOOLCHAIN_FILE=$work/toolchain-provider.cmake"
expect toolchain-provider refuse "outside input: the configure read $work/provider.cmake"

# A pinned dependency found on the system instead of fetched.
configure system -DSYSTEM_FOO=ON "-DCMAKE_PREFIX_PATH=$work/system"
expect system refuse "system: foo is found on the system (FOO_LIBRARY=$work/system/lib/libfoo.a)"

# _deps drift.
configure moved "-DFOO_TAG=$later"
expect moved refuse "moved: foo is at $later"

configure modified
echo '# edit' >> "$work/modified/_deps/foo-src/CMakeLists.txt"
expect modified refuse "modified: foo"

configure untracked
echo new > "$work/untracked/_deps/foo-src/new.cc"
expect untracked refuse "modified: foo"

configure unpinned -DBAZ=ON
expect unpinned refuse "unpinned: baz"

configure empty -DNO_DEPS=ON
expect empty refuse "no dependency"

if [ "$failures" -ne 0 ]; then
  echo "test_check_pins: $failures failed"
  exit 1
fi
echo "test_check_pins: every case passed"

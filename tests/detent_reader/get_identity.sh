#!/bin/bash
# T5's record (reader.md): builds the pre-S7 tree ($JOB_REF_BASE, Detent:e7f56ae7) and runs its own `detent`
# over a store its own libdetent_testing wrote from get_identity.json, writing the table to OUT.
# test_get_identity.cc comes from this checkout and is compiled in that tree, as first-read-gate.sh does.
#   get_identity.sh record OUT   light, in the branch checkout with --ref BASE=e7f56ae7
set -euo pipefail
[ "${1:-}" = record ] && [ -n "${2:-}" ] || { echo "usage: get_identity.sh record OUT" >&2; exit 2; }
llvm=/usr/local/opt/llvm/bin
sdk=$(sed -n 's/^-isysroot //p' "$("$llvm/clang++" --version | sed -n 's/^Configuration file: //p')")
branch=$PWD
base=${JOB_REF_BASE:?--ref BASE=e7f56ae7}
build=$base/.scratch/get-identity-build
mkdir -p "$(dirname "$2")"
out=$(cd "$(dirname "$2")" && pwd)/$(basename "$2")
cat > "$build.targets.cmake" <<CMAKE
add_executable(test_get_identity "$branch/tests/detent_reader/test_get_identity.cc")
target_link_libraries(test_get_identity PRIVATE detent::testing_store)
target_include_directories(test_get_identity PRIVATE "\${rapidjson_SOURCE_DIR}/include")
CMAKE
echo "cmake_language(DEFER CALL include \"$build.targets.cmake\")" > "$build.defer.cmake"
rm -rf "$build"
cmake -S "$base" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PROJECT_detent_INCLUDE="$build.defer.cmake" \
	-DCMAKE_CXX_COMPILER="$llvm/clang++" -DCMAKE_C_COMPILER="$llvm/clang" -DCMAKE_OSX_SYSROOT="$sdk" \
	-DDETENT_BUILD_AUTHORITY=OFF -DDETENT_BUILD_RELAY=OFF -DDETENT_BUILD_EXAMPLES=OFF \
	-DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_BUILD_TESTS=ON >/dev/null
cmake --build "$build" -j4 --target detent-reader test_get_identity
cd "$base"
detent=$(find "$build" -name detent -type f -perm -u+x | head -1)
"$build/test_get_identity" record "$detent" "$branch/tests/detent_reader/get_identity.json" "$out" \
	"Detent:$(git -C "$base" rev-parse --short=8 HEAD), detent get built Release by get_identity.sh"

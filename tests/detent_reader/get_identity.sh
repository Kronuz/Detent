#!/bin/bash
# T5's record (reader.md): builds the pre-S7 tree ($JOB_REF_BASE, Detent:e7f56ae7) and runs its own `detent`
# over a store its own libdetent_testing wrote from get_identity.json, writing the table to OUT.
# test_get_identity.cc comes from this checkout and is compiled in that tree, as first-read-gate.sh does.
#   get_identity.sh record OUT   light, in the branch checkout with --ref BASE=e7f56ae7
#   get_identity.sh replay       light, in the branch checkout: builds the landed detent and replays the table (A2)
#   get_identity.sh scale        light, in the branch checkout: builds get_identity_5m, writes a 5M-record
#                                store (2.5M plain and 2.5M rollout knobs over 64 namespaces) and runs it
set -euo pipefail
llvm=/usr/local/opt/llvm/bin
sdk=$(sed -n 's/^-isysroot //p' "$("$llvm/clang++" --version | sed -n 's/^Configuration file: //p')")
if [ "${1:-}" = scale ]; then
	build=$PWD/.scratch/get-identity-scale
	rm -rf "$build"
	cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER="$llvm/clang++" -DCMAKE_C_COMPILER="$llvm/clang" \
		-DCMAKE_OSX_SYSROOT="$sdk" -DDETENT_BUILD_AUTHORITY=OFF -DDETENT_BUILD_RELAY=OFF -DDETENT_BUILD_EXAMPLES=OFF \
		-DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_BUILD_TESTS=ON >/dev/null
	cmake --build "$build" -j4 --target get_identity_5m
	tool=$(find "$build" -name get_identity_5m -type f -perm -u+x | head -1)
	trap 'rm -rf "$build/store" "$build/store.keys"' EXIT
	"$tool" --store "$build/store" --generate 2500000 --namespaces 64
	"$tool" --store "$build/store" --keys "$build/store.keys" --namespaces 64
	exit
fi
if [ "${1:-}" = replay ]; then
	build=$PWD/.scratch/get-identity-replay
	rm -rf "$build"
	cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER="$llvm/clang++" -DCMAKE_C_COMPILER="$llvm/clang" \
		-DCMAKE_OSX_SYSROOT="$sdk" -DDETENT_BUILD_AUTHORITY=OFF -DDETENT_BUILD_RELAY=OFF -DDETENT_BUILD_EXAMPLES=OFF \
		-DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_BUILD_TESTS=ON >/dev/null
	cmake --build "$build" -j4 --target detent-reader test_get_identity
	ctest --test-dir "$build" -R test_get_identity --output-on-failure
	exit
fi
branch=$PWD
mode=${1:-}
if [ "$mode" = compare ]; then
	set -- record "$branch/.scratch/get-identity-base.tsv"
fi
[ "${1:-}" = record ] && [ -n "${2:-}" ] || { echo "usage: get_identity.sh record OUT | compare | replay | scale" >&2; exit 2; }
base=${JOB_REF_BASE:?--ref BASE=e7f56ae7}
build=$base/.scratch/get-identity-build
mkdir -p "$(dirname "$2")" "$base/.scratch"
out=$(cd "$(dirname "$2")" && pwd)/$(basename "$2")
cat > "$build.targets.cmake" <<CMAKE
add_executable(test_get_identity "$branch/tests/detent_reader/test_get_identity.cc")
target_link_libraries(test_get_identity PRIVATE detent::testing_store)
target_include_directories(test_get_identity PRIVATE "\${rapidjson_SOURCE_DIR}/include")
CMAKE
echo "cmake_language(DEFER CALL include \"$build.targets.cmake\")" > "$build.defer.cmake"
# e7f56ae7 names an ErrorCategory (WrongType) its header no longer has; drop the unreachable case so the tree builds.
sed -i.orig '/ErrorCategory::WrongType/d' "$base/src/detent/errors.cc"
trap 'mv "$base/src/detent/errors.cc.orig" "$base/src/detent/errors.cc"' EXIT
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

[ "$mode" = compare ] || exit 0
# A1: the committed table (the head's record) against BASE's. A BASE row with no --default that exits 0 is an
# answer and must match byte for byte; the rest is listed by cause.
python3 - "$branch/tests/detent_reader/get_identity.tsv" "$out" <<'PY'
import collections, sys
def rows(path):
    return [l.rstrip(b"\n").split(b"\t") for l in open(path, "rb") if not l.startswith(b"#")]
head, base = rows(sys.argv[1]), rows(sys.argv[2])
assert len(head) == len(base) and all(h[:5] == b[:5] for h, b in zip(head, base)), "tables list different requests"
count, bad = collections.Counter(), []
for h, b in zip(head, base):
    if b[5] == b"0" and b[4] == b"\\N":
        count["answered, identical" if h == b else "answered, DIFFERENT"] += 1
        if h != b:
            bad.append((h, b))
    elif b[5] == b"0":
        count["exit 0 by --default fallback: BASE read no knob (per-namespace entry unpublished by its writer)"] += 1
    else:
        count["exit %s: BASE found no per-namespace entry (or refused the name)" % b[5].decode()] += 1
for cause, n in sorted(count.items()):
    print(n, cause)
for h, b in bad[:20]:
    print("DIFF head", h, "base", b)
print("rows", len(head))
sys.exit(1 if bad else 0)
PY

#!/bin/bash
# usage: benchmarks/user_paths/build.sh [BUILD]   (from the tree's root; BUILD defaults to build-up)
# The release build run.py measures: the three programs, the C read probe, the Python binding and
# the Rust binding's user_paths bench executable (BUILD/rust/user_paths).
set -euo pipefail
build=$(mkdir -p "${1:-build-up}" && cd "${1:-build-up}" && pwd)
python=/usr/local/bin/python3
cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DDETENT_BUILD_TESTS=OFF \
	-DDETENT_BUILD_EXAMPLES=OFF -DDETENT_BUILD_BENCHMARKS=ON -DDETENT_BUILD_PYTHON=ON \
	-DPython3_EXECUTABLE="$python" >/dev/null
grep -Eq '^CMAKE_BUILD_TYPE:[A-Z]+=Release$' "$build/CMakeCache.txt"
cmake --build "$build" -j4 --target detent-reader detent-agent detent-authority detent_user_paths_read \
	detent_python detent_reader_shared
# The bench executable: cargo prints its path; it links the shared libdetent_reader of BUILD.
bench=$(DETENT_BUILD_DIR=$build CARGO_TARGET_DIR=$build/rust-target cargo bench --offline --no-run \
	--manifest-path bindings/rust/Cargo.toml --bench user_paths --message-format=json |
	"$python" -I -c 'import json,sys
for line in sys.stdin:
    m = json.loads(line)
    if m.get("reason") == "compiler-artifact" and m["target"]["name"] == "user_paths" and m.get("executable"):
        print(m["executable"])')
mkdir -p "$build/rust"
cp "$bench" "$build/rust/user_paths"
git rev-parse HEAD > "$build/BUILT_COMMIT"

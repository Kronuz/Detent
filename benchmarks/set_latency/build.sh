#!/bin/bash
# usage: benchmarks/set_latency/build.sh [BUILD]   (from the tree's root; BUILD defaults to build-sl)
# The release build probe.py measures (with -g, so atos names the probe's call sites) and the phase
# probe's interposer, BUILD/libsetprobe.dylib.
set -euo pipefail
build=$(mkdir -p "${1:-build-sl}" && cd "${1:-build-sl}" && pwd)
cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS=-g -DCMAKE_CXX_FLAGS=-g \
	-DDETENT_BUILD_TESTS=OFF -DDETENT_BUILD_EXAMPLES=OFF -DDETENT_BUILD_BENCHMARKS=OFF \
	-DDETENT_BUILD_PYTHON=OFF >/dev/null
grep -Eq '^CMAKE_BUILD_TYPE:[A-Z]+=Release$' "$build/CMakeCache.txt"
cmake --build "$build" -j4 --target detent-reader detent-agent detent-authority
cc -O2 -g -dynamiclib -o "$build/libsetprobe.dylib" benchmarks/set_latency/interpose.c
git rev-parse HEAD > "$build/BUILT_COMMIT"

#!/bin/bash
# usage: benchmarks/agent_start/build.sh [BUILD]   (from the tree's root; BUILD defaults to build-as)
# The release build run.py measures: detent-agent and detent-authority.
set -euo pipefail
build=$(mkdir -p "${1:-build-as}" && cd "${1:-build-as}" && pwd)
cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DDETENT_BUILD_TESTS=OFF \
	-DDETENT_BUILD_EXAMPLES=OFF -DDETENT_BUILD_BENCHMARKS=OFF >/dev/null
grep -Eq '^CMAKE_BUILD_TYPE:[A-Z]+=Release$' "$build/CMakeCache.txt"
cmake --build "$build" -j4 --target detent-agent detent-authority
git rev-parse HEAD > "$build/BUILT_COMMIT"

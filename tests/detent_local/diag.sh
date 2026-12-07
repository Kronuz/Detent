#!/usr/bin/env bash
set -u
build=.scratch/power-cut-mutant-build
log=.scratch/power-cut-diag.log
trap 'git checkout -- src' EXIT
perl -0pi -e 's/\t\ts\.sync_group\(group\);\n(\t\tprimitive\("sync owner records"\);)/$1/' src/detent_local/agent_store.cc
git diff --quiet -- src && { echo nomutant; exit 126; }
mkdir -p .scratch
cmake -S . -B "$build" -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=/usr/bin/clang++ -DCMAKE_C_COMPILER=/usr/bin/clang \
	-DCMAKE_OSX_SYSROOT= -DDETENT_BUILD_AUTHORITY=OFF -DDETENT_BUILD_RELAY=OFF -DDETENT_BUILD_EXAMPLES=OFF \
	-DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_BUILD_TESTS=ON >/dev/null || exit 126
cmake --build "$build" -j4 --target test_local_paged_publication_artifacts >/dev/null || exit 126
POWER_CUT_TRACE=1 "$build/tests/detent_local/test_local_paged_publication_artifacts" >"$log" 2>&1
echo status $?
grep -A1 'TRACE delta after event 1 (fsync directory), kill, restart, power cut after event 4[0-9]' "$log" | cut -c1-1800
tail -c 600 "$log"

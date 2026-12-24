#!/bin/bash
# A2 of cli-set: detent get's wall time at main and at this checkout, whose detent set runs in
# detent-agent so that detent links no TLS (D252; design D5's measured cost). Both read app:flag from release 1's archived agent
# store (tests/release/fixtures/release-1/agent.tar) with --generation-dir, the read alone: no agent
# is started. `build` makes both binaries under .scratch/get-wall (a job's --build, light); `time`
# runs hyperfine on main, this checkout and main again (the A/A spread), in that order.
#   test_set_get_wall.sh build MAIN_CHECKOUT
#   test_set_get_wall.sh time
set -euo pipefail
out=$PWD/.scratch/get-wall
flags=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DDETENT_BUILD_MANAGED_AGENT=ON -DDETENT_BUILD_AUTHORITY=ON
	-DDETENT_BUILD_RELAY=ON -DDETENT_BUILD_BENCHMARKS=OFF -DDETENT_BUILD_EXAMPLES=OFF -DDETENT_BUILD_TESTS=OFF)
case ${1:-} in
build)
	main=$(cd "${2:?usage: test_set_get_wall.sh build MAIN_CHECKOUT}" && pwd)
	mkdir -p "$out"
	for side in head main; do
		source=$PWD
		[ "$side" = head ] || source=$main
		cmake -S "$source" -B "$out/$side-build" "${flags[@]}" >"$out/$side-configure.log" 2>&1 ||
			{ tail -20 "$out/$side-configure.log"; exit 1; }
		cmake --build "$out/$side-build" -j4 --target detent-reader >"$out/$side-build.log" 2>&1 ||
			{ tail -20 "$out/$side-build.log"; exit 1; }
		cp "$out/$side-build/src/detent" "$out/detent-$side"
	done
	ls -l "$out"/detent-*
	;;
time)
	store=$out/store
	rm -rf "$store" && mkdir -p "$store" && tar -xf tests/release/fixtures/release-1/agent.tar -C "$store"
	lookup() { env -i PATH=/usr/bin:/bin HOME="$out" "$out/detent-$1" get app:flag --generation-dir "$store"; }
	[ "$(lookup main)" = "$(lookup head)" ] || { echo "FAIL get-wall: main and head read app:flag differently"; exit 1; }
	echo "app:flag reads $(lookup head) at both"
	ls -l "$out"/detent-main "$out"/detent-head
	command=(env -i PATH=/usr/bin:/bin HOME="$out")
	hyperfine -N --warmup 50 --runs 1000 --export-json "$out/wall.json" \
		-n main "${command[*]} $out/detent-main get app:flag --generation-dir $store" \
		-n head "${command[*]} $out/detent-head get app:flag --generation-dir $store" \
		-n main-again "${command[*]} $out/detent-main get app:flag --generation-dir $store"
	python3 -I -c '
import json, statistics, sys
results = {r["command"]: sorted(r["times"]) for r in json.load(open(sys.argv[1]))["results"]}
def q(times, p): return times[int(p * (len(times) - 1))] * 1e6
for name, times in results.items():
    print(f"{name}: median {q(times, .5):.1f} us, p10 {q(times, .1):.1f}, p90 {q(times, .9):.1f}, n {len(times)}")
main, head, again = (q(results[n], .5) for n in ("main", "head", "main-again"))
print(f"A/A spread (main-again vs main) {100 * (again - main) / main:+.1f}%; head vs main {100 * (head - main) / main:+.1f}%")
' "$out/wall.json"
	;;
*)
	echo "usage: test_set_get_wall.sh build MAIN_CHECKOUT | time" >&2
	exit 2
	;;
esac

#!/bin/bash
# Warm `selected` lookups A/B (quest paged-find-absent-cost): table_find_bench at main ($JOB_REF_BASE),
# at $JOB_REF_BEFORE when given, and at this checkout.
#   table_find_ab.sh build OUT           light: Release table_find_bench (with -g, dSYM) in each tree
#   table_find_ab.sh find OUT [ROUNDS]   strict: ROUNDS rounds of every arm (base, before, head, and the head
#                                        again as its A/A arm), rotating which goes first; per shape and
#                                        name, each arm's paged/decoded median ratio (same binary) and the
#                                        head's paired difference against each arm, with the A/A floor;
#                                        exits 1 when a shape lacks a row
#   table_find_ab.sh profile OUT [N]     light: single-steps N random-16 lookups per arm, kind and name and
#                                        prints table_find_profile.py's counts
set -euo pipefail

build() {
	local out code src
	mkdir -p "$1"
	out=$(cd "$1" && pwd)
	for code in base before head; do
		case $code in
		base) src=${JOB_REF_BASE:?--ref base=main} ;;
		before) src=${JOB_REF_BEFORE:-}; [ -n "$src" ] || continue ;;
		head) src=$PWD ;;
		esac
		cmake -S "$src" -B "$src/.scratch/table-find-build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS=-g \
			-DDETENT_BUILD_AUTHORITY=OFF -DDETENT_BUILD_RELAY=OFF -DDETENT_BUILD_EXAMPLES=OFF \
			-DDETENT_BUILD_BENCHMARKS=ON -DDETENT_BUILD_TESTS=OFF -DDETENT_READ_COUNTERS=OFF >/dev/null
		# The head's bench source in each other tree, so every arm times the same cases; restored after.
		if [ "$code" != head ]; then
			cp "$src/benchmarks/table_find_bench.cc" "$out/$code-table_find_bench.cc"
			cp "$PWD/benchmarks/table_find_bench.cc" "$src/benchmarks/"
		fi
		cmake --build "$src/.scratch/table-find-build" -j4 --target table_find_bench
		[ "$code" = head ] || cp "$out/$code-table_find_bench.cc" "$src/benchmarks/table_find_bench.cc"
		rm -rf "${out:?}/$code"
		mkdir -p "$out/$code"
		cp "$src/.scratch/table-find-build/benchmarks/table_find_bench" "$out/$code/"
		dsymutil "$out/$code/table_find_bench" 2>/dev/null || true
		git -C "$src" rev-parse HEAD > "$out/$code/commit.txt"
	done
	file "$out"/*/table_find_bench
}

profile() {
	local out=$1 n=${2:-200} code kind name
	for code in base before head; do
		[ -x "$out/$code/table_find_bench" ] || continue
		echo "== $code $(cat "$out/$code/commit.txt")"
		for kind in decoded paged; do
			for name in absent present; do
				"$out/$code/table_find_bench" trace random-16 "$kind" "$name" "$n" "$out/$code/trace-$kind-$name"
				/usr/local/bin/python3 -I "$PWD/benchmarks/table_find_profile.py" "$out/$code/trace-$kind-$name"
				rm -f "$out/$code/trace-$kind-$name.bin"
			done
		done
	done
}

find_cost() {
	/usr/local/bin/python3 -I - "$@" <<'PY'
import itertools, json, statistics, subprocess, sys
from pathlib import Path
out, rounds = Path(sys.argv[1]).resolve(), int(sys.argv[2]) if len(sys.argv) > 2 else 10
arms = [code for code in ("base", "before", "head") if (out / code / "table_find_bench").exists()] + ["head-aa"]
print("arms " + json.dumps({code: (out / code.removesuffix("-aa") / "commit.txt").read_text().strip() for code in arms}))
rows = {}
for r in range(rounds):
    for code in arms[r % len(arms):] + arms[:r % len(arms)]:
        binary = out / code.removesuffix("-aa") / "table_find_bench"
        for line in subprocess.run([binary], check=True, capture_output=True, text=True).stdout.splitlines():
            row = json.loads(line)
            for field in ("present_ns", "absent_ns"):
                rows.setdefault((code, row["case"], field), []).append(row[field])
            print(json.dumps({"code": code, "round": r, **row}), flush=True)


def spread(values):
    return statistics.median(abs(a - b) for a, b in itertools.pairwise(values))


SHAPES = ("prefix-16", "prefix-40", "prefix-255", "random-4", "random-8", "random-16", "random-40")
missed = []
for shape in SHAPES:
    for field in ("present_ns", "absent_ns"):
        name = field.removesuffix("_ns")
        row = {"shape": shape, "name": name}
        for code in arms:
            paged, decoded = rows.get((code, f"paged/{shape}", field)), rows.get((code, f"decoded/{shape}", field))
            if not paged or not decoded:
                missed.append(f"{code} {shape} {name}")
                continue
            # paged over decoded in the same binary and round: main's StoreTable::find is the reference
            row[code] = {"paged": round(statistics.median(paged), 1), "decoded": round(statistics.median(decoded), 1),
                         "ratio": round(statistics.median(p / d for p, d in zip(paged, decoded)), 3),
                         "diff": round(statistics.median(p - d for p, d in zip(paged, decoded)), 1)}
        head = rows.get(("head", f"paged/{shape}", field))
        for code in arms:
            other = rows.get((code, f"paged/{shape}", field))
            if code == "head" or not head or not other:
                continue
            row[code]["head_minus"] = round(statistics.median(h - o for h, o in zip(head, other)), 1)
            row[code]["floor"] = round(max(spread(head), spread(other)), 1)
        print("table_find " + json.dumps(row))
print("rows " + ("complete" if not missed else "MISSING: " + ", ".join(missed)))
sys.exit(1 if missed else 0)
PY
}

case ${1:-} in
build) build "${2:?OUT}" ;;
find) find_cost "${2:?OUT}" "${@:3}" ;;
profile) profile "${2:?OUT}" "${@:3}" ;;
*) echo "usage: $0 build OUT | find OUT [ROUNDS] | profile OUT [N]" >&2; exit 2 ;;
esac

"""Summarize stash_fit.sh logs against the rule of docs/design/stash-fit.md.

Per row (fit: distribution, keys, producers; live: producers): each arm's median over rounds of its
metrics; the ratios X / b (X in b2, w, h, m) and X / bp (X in w, h, m) on cost per key, round by round,
as the median with the wheel's distribution-free 95% interval (D77); the A/A band (b2 / b, the
farther end of its interval from 1); and the rule's outcome for b and bp: win, loss or wash. Memory
rows (`fitmem`): entry plus peak heap per key, median per arm, and stash's ratio to the smallest
alternative, with and without the caller's entry.

usage: stash_fit_summary.py WHEEL_BENCH_SUMMARY.py LOG...
"""

from __future__ import annotations

import importlib.util
import statistics
import sys
from collections import defaultdict
from types import ModuleType

Arms = dict[str, dict[int, dict[str, str]]]
METRICS = {
    "fit": ["insert_ns", "drain_ns", "cost_ns"],
    "live": ["producer_ns", "consumer_ns", "cost_ns", "max_late_ms"],
}
RIVALS = {"b": ["w", "h", "m"], "bp": ["w", "h", "m"]}


def load(path: str) -> ModuleType:
    spec = importlib.util.spec_from_file_location("wheel_bench_summary", path)
    assert spec is not None and spec.loader is not None
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def outcome(lib: ModuleType, arms: Arms, stash: str, band: float) -> str:
    """The rule: a win when every rival's interval is above 1 + band with a median of 1.10 or more;
    a loss when any rival's interval is below 1 - band; otherwise a wash."""
    present = [x for x in RIVALS[stash] if x in arms]
    if stash not in arms or not present:
        return "n/a"
    if not all(r["valid"] == "1" for a in [stash, *present] for r in arms[a].values()):
        return "invalid"
    cells = {
        x: lib.median_interval(lib.paired(arms, x, stash, "cost_ns")) for x in present
    }
    if any(hi < 1 - band for _, _, hi in cells.values()):
        return "loss"
    if all(lo > 1 + band and m >= 1.10 for m, lo, _ in cells.values()):
        return "win"
    return "wash"


def main(argv: list[str]) -> None:
    lib = load(argv[0])
    runs: dict[tuple[str, str, int, int], Arms] = defaultdict(lambda: defaultdict(dict))
    mem: dict[tuple[str, int, str], list[dict[str, str]]] = defaultdict(list)
    for path in argv[1:]:
        current = -1
        with open(path) as f:
            for line in f:
                if line.startswith("round="):
                    current = int(line.split()[0].split("=", 1)[1])
                if not line.startswith(("row=fit ", "row=live ", "row=fitmem ")):
                    continue
                fields = dict(kv.split("=", 1) for kv in line.split())
                if fields["row"] == "fitmem":
                    mem[(fields["dist"], int(fields["n"]), fields["arm"])].append(
                        fields
                    )
                    continue
                key = (
                    fields["row"],
                    fields.get("dist", "-"),
                    int(fields["n"]),
                    int(fields["p"]),
                )
                if current in runs[key][fields["arm"]]:
                    sys.exit(
                        f"{path}: {fields['arm']} ran twice in round {current} of {key}"
                    )
                runs[key][fields["arm"]][current] = fields
    for (row, dist, n, p), arms in sorted(runs.items()):
        rounds = len({r for rs in arms.values() for r in rs})
        print(f"\n{row} dist={dist} n={n} p={p} rounds={rounds}")
        for arm in sorted(arms):
            rs = list(arms[arm].values())
            cells = []
            for metric in METRICS[row]:
                xs = [float(r[metric]) for r in rs]
                cells.append(
                    f"{metric}={statistics.median(xs):.1f} [{min(xs):.1f}-{max(xs):.1f}]"
                )
            wakes = "wakes" if row == "fit" else "ticks"
            empty = "empty_wakes" if row == "fit" else "empty_ticks"
            print(
                f"  {arm:3} runs={len(rs)} "
                + " ".join(cells)
                + f" {wakes}={statistics.median(int(r[wakes]) for r in rs):.0f} {empty}={statistics.median(int(r[empty]) for r in rs):.0f}"
                + f" valid={all(r['valid'] == '1' for r in rs)}"
            )
        band = 0.0
        if "b" in arms and "b2" in arms and len(set(arms["b"]) & set(arms["b2"])) > 1:
            _, lo, hi = lib.median_interval(lib.paired(arms, "b2", "b", "cost_ns"))
            band = max(abs(lo - 1), abs(hi - 1))
        for stash in ("b", "bp"):
            if stash not in arms:
                continue
            cells = []
            for x in (["b2"] if stash == "b" else []) + RIVALS[stash]:
                if x in arms and len(set(arms[x]) & set(arms[stash])) > 1:
                    cells.append(
                        f"{x}/{stash} "
                        + lib.fmt(
                            *lib.median_interval(lib.paired(arms, x, stash, "cost_ns"))
                        )
                    )
            print(
                f"  cost {', '.join(cells)}  (A/A band {band:.1%})  {stash}: {outcome(lib, arms, stash, band)}"
            )
    for dist, n in sorted({(d, k) for d, k, _ in mem}):
        cells, totals, heaps = [], {}, {}
        for arm in ("b", "w", "h", "m"):
            rs = mem.get((dist, n, arm))
            if not rs:
                continue
            totals[arm] = statistics.median(float(r["total_per_key"]) for r in rs)
            heaps[arm] = statistics.median(float(r["heap_peak_per_key"]) for r in rs)
            spread = (
                max(float(r["total_per_key"]) for r in rs)
                / min(float(r["total_per_key"]) for r in rs)
                - 1
            )
            cells.append(
                f"{arm} {rs[0]['entry_bytes']}+{heaps[arm]:.2f}={totals[arm]:.2f}"
                + (f" (runs differ {spread:.1%})" if spread > 0.01 else "")
            )
        line = f"\nmem dist={dist} n={n} bytes per key, entry+peak heap: " + "  ".join(
            cells
        )
        if "b" in totals and len(totals) > 1:
            best = min(v for a, v in totals.items() if a != "b")
            best_heap = min(v for a, v in heaps.items() if a != "b")
            line += f"  b/best total {totals['b'] / best:.2f}x, heap only {heaps['b'] / best_heap if best_heap else float('inf'):.2f}x"
        print(line)


if __name__ == "__main__":
    main(sys.argv[1:])

"""Last-mile reads through the Python binding (docs/perf/last-mile-reads.md).

  first STORE NAME LOW HIGH        C1: import, then Reader() and the first get, one JSON line
  warm STORE SHAPE CALLS OUT       W: hot and scattered loops, one sample per call, to OUT.<case>

Each sample is time.perf_counter_ns around the one call, the clock's own cost included. The binding
is imported from $LMR_PYTHON (the interpreter runs with -I, which ignores PYTHONPATH)."""

from __future__ import annotations

import json
import os
import random
import sys
import time
from array import array

KNOBS = 100_000
SHAPES = {"S4": (4, "load", 1), "S1000": (1000, "n", 3)}


def name(shape: str, i: int) -> str:
    namespaces, prefix, width = SHAPES[shape]
    return f"{prefix}{i % namespaces:0{width}d}:k{i:07d}"


def first(store: str, key: str, low: int, high: int) -> None:
    t0 = time.perf_counter_ns()
    import detent

    t1 = time.perf_counter_ns()
    reader = detent.Reader(store, os.getuid())
    t2 = time.perf_counter_ns()
    value = reader.get(key, -1)
    t3 = time.perf_counter_ns()
    if not low <= value <= high:
        sys.exit(f"first value differs: {value}")
    print(json.dumps({"import_ns": t1 - t0, "open_ns": t2 - t1, "get_ns": t3 - t2, "total_ns": t3 - t1}))


def warm(store: str, shape: str, calls: int, out: str) -> None:
    import detent

    reader = detent.Reader(store, os.getuid())
    rng = random.Random(0x4C4D52)
    cases = {"hot": [12_345], "scattered": [rng.randrange(KNOBS) for _ in range(10_000)]}
    for i in cases["scattered"]:
        if reader.get(name(shape, i), -1) != 3 * i + 1:
            sys.exit(f"value differs for knob {i}")
    clock, result = time.perf_counter_ns, {}
    for label, keys in cases.items():
        names = [name(shape, i) for i in keys]
        expected = [3 * i + 1 for i in keys]
        samples = array("I", bytes(4 * calls))
        get, n_keys = reader.get, len(names)
        start = clock()
        for n in range(calls):
            k = n % n_keys
            key = names[k]
            a = clock()
            value = get(key, -1)
            b = clock()
            samples[n] = b - a
            if value != expected[k]:
                sys.exit(f"value differs for {key}")
        result[f"{label}_loop_ns"] = clock() - start
        with open(f"{out}.{label}", "wb") as f:
            samples.tofile(f)
    print(json.dumps(result))


if __name__ == "__main__":
    sys.path.insert(0, os.environ["LMR_PYTHON"])
    if sys.argv[1] == "first":
        first(sys.argv[2], sys.argv[3], int(sys.argv[4]), int(sys.argv[5]))
    elif sys.argv[1] == "warm":
        warm(sys.argv[2], sys.argv[3], int(sys.argv[4]), sys.argv[5])
    else:
        sys.exit(__doc__)

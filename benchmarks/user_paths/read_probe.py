"""User-path reads through the Python binding, for benchmarks/user_paths/run.py.

  read_probe.py first STORE KNOBS INDEX   one fresh-process read: Reader() and the first get
  read_probe.py warm STORE KNOBS CALLS    steady-state hot and scattered lookups, p50 and p99

The same cases and corpus as read_probe.cc. Each sample is time.perf_counter_ns around the one
call, the clock's own cost included. The binding is imported from $UP_PYTHON (the interpreter runs
with -I, which ignores PYTHONPATH); $UP_MAPPING_BYTES, when set, is the reader's mapping_bytes.
"""

from __future__ import annotations

import json
import os
import resource
import sys
import time
from array import array


def name(i: int) -> str:
    return f"n{i % 100:03d}:k{i:07d}"


def scattered(knobs: int) -> list[int]:
    state, mask, keys = 0x4C4D52, (1 << 64) - 1, []
    for _ in range(10_000):
        state ^= (state << 13) & mask
        state ^= state >> 7
        state ^= (state << 17) & mask
        keys.append(state % knobs)
    return keys


def mapping() -> int:
    return int(os.environ.get("UP_MAPPING_BYTES", "0"))


def first(store: str, index: int) -> None:
    t0 = time.perf_counter_ns()
    import detent  # pyrefly: ignore[missing-import]

    before = resource.getrusage(resource.RUSAGE_SELF)
    t1 = time.perf_counter_ns()
    reader = detent.Reader(store, os.getuid(), mapping_bytes=mapping())
    t2 = time.perf_counter_ns()
    value = reader.get(name(index), -1)
    t3 = time.perf_counter_ns()
    after = resource.getrusage(resource.RUSAGE_SELF)
    if value != 3 * index + 1:
        sys.exit(f"FAIL {name(index)}: {value}")
    print(
        json.dumps(
            {
                "import_ns": t1 - t0,
                "open_ns": t2 - t1,
                "get_ns": t3 - t2,
                "total_ns": t3 - t1,
                "major_faults": after.ru_majflt - before.ru_majflt,
                "minor_faults": after.ru_minflt - before.ru_minflt,
            }
        )
    )


def warm(store: str, knobs: int, calls: int) -> None:
    import detent  # pyrefly: ignore[missing-import]

    reader = detent.Reader(store, os.getuid(), mapping_bytes=mapping())
    clock, result = time.perf_counter_ns, {}
    for label, indexes in (("hot", [12_345 % knobs]), ("scattered", scattered(knobs))):
        names = [name(i) for i in indexes]
        expected = [3 * i + 1 for i in indexes]
        get, count = reader.get, len(names)
        for k in range(count):
            if get(names[k], -1) != expected[k]:
                sys.exit(f"FAIL {names[k]}")
        samples = array("I", bytes(4 * calls))
        total = 0
        for n in range(calls):
            key = names[n % count]
            a = clock()
            value = get(key, -1)
            b = clock()
            samples[n] = b - a
            total += value
        ordered = sorted(samples)
        result[label] = {
            "p50_ns": ordered[calls // 2],
            "p99_ns": ordered[calls * 99 // 100],
            "calls": calls,
            "checksum": total,
        }
    print(json.dumps(result))


if __name__ == "__main__":
    sys.path.insert(0, os.environ["UP_PYTHON"])
    if len(sys.argv) == 5 and sys.argv[1] == "first":
        first(sys.argv[2], int(sys.argv[4]))
    elif len(sys.argv) == 5 and sys.argv[1] == "warm":
        warm(sys.argv[2], int(sys.argv[3]), int(sys.argv[4]))
    else:
        sys.exit(__doc__)

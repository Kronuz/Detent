"""Churn writes never repeat a value: the read-lease salts never make one a no-op (`no_change`)."""

from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from test_relay_write_retry_ops import churn_operations


def churn_changes_every_write() -> int:
    stored: dict[str, object] = {}
    salts = [200 + w for w in range(1, 140)] + list(range(301, 340)) + [0] * 12
    for sequence, salt in enumerate(salts, 1):
        changed = False
        for op in churn_operations("a", 0, salt, sequence):
            changed |= stored.get(op["key"]) != op["value"]
            if op["value"] is None:
                stored.pop(op["key"], None)
            else:
                stored[op["key"]] = op["value"]
        if not changed:
            print(
                f"FAIL: salt {salt} at sequence {sequence} changes nothing: no_change"
            )
            return 1
    print("churn writes always change state")
    return 0


if __name__ == "__main__":
    sys.exit(churn_changes_every_write())

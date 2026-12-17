"""The churn write the relay service tests send."""

from __future__ import annotations

from typing import Any


def churn_operations(
    name: str, step: int, salt: int, sequence: int
) -> list[dict[str, Any]]:
    """One churn write: its value is new to the run, so the authority never answers `no_change`."""
    operations: list[dict[str, Any]] = [
        {
            "key": f"{name}:k{(step + salt) % 5}",
            "value": {"default": step * 7 + salt},
        }
    ]
    if step % 11 == 10:
        operations.append({"key": f"{name}:k{(step + salt + 1) % 5}", "value": None})
    return operations

"""Fails on any /v1/ or /v2/ HTTP path, X-Detent-Session-Version header or session `version` field."""

from __future__ import annotations

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SKIP = (
    "site/package-lock.json",
    "tests/docs/check_unprefixed.py",
    "tests/detent_authority/test_service_mutant_prefix_alias.patch",  # the mutant adds the prefix back
)
SESSION_KEYS = r"(profile|session|wait_ms)"
RULES = (
    # `.cmake/api/v1/` is CMake's file API and `c++/v1/` libc++'s include directory, not HTTP paths.
    ("versioned path", re.compile(r"(?<!api)(?<!c\+\+)/v[12]/")),
    ("session version header", re.compile(r"X-Detent-Session-Version", re.I)),
    ("session version field", re.compile(r'\\?"version\\?"\s*:\s*\d+\s*,\s*\\?"' + SESSION_KEYS + r'\\?"')),
    ("session version field", re.compile(r'\\?"(session|wait_ms)\\?"\s*:\s*[^,{}]*,\s*\\?"version\\?"\s*:')),
)


def tracked(root: Path) -> list[str]:
    out = subprocess.run(["git", "-C", str(root), "ls-files", "-z"], capture_output=True, check=True)
    return [n for n in out.stdout.decode().split("\0") if n and not n.startswith(".campaign/") and n not in SKIP]


def main() -> int:
    root = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT
    found = 0
    for name in tracked(root):
        try:
            text = (root / name).read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError):
            continue
        for label, rule in RULES:
            for match in rule.finditer(text):
                line = text.count("\n", 0, match.start()) + 1
                print(f"{name}:{line}: {label}: {text.splitlines()[line - 1].strip()[:140]}")
                found += 1
    print(f"{found} match(es)")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())

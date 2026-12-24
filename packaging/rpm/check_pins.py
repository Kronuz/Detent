"""Checks packaging/rpm/pins.json, the RPM's static dependencies (docs/design/release-candidate.md D11).

Every pin names a full commit SHA and a tarball SHA-256, and its tag resolves to that commit at its
repository, so a moved tag fails the check. Prints "FAIL <what>" per failed pin and exits 1.

    python3 check_pins.py [PINS_JSON]
"""

from __future__ import annotations

import json
import re
import subprocess
import sys
from pathlib import Path

FIELDS = ("name", "version", "repository", "tag", "commit", "url", "sha256")


def tag_commit(repository: str, tag: str) -> str | None:
    """The commit `tag` names at `repository`: the peeled object of an annotated tag."""
    listed = subprocess.run(
        ["git", "ls-remote", repository, f"refs/tags/{tag}", f"refs/tags/{tag}^{{}}"],
        check=True,
        capture_output=True,
        text=True,
        timeout=120,
    ).stdout.split("\n")
    refs = dict(reversed(line.split("\t")) for line in listed if line)
    return refs.get(f"refs/tags/{tag}^{{}}") or refs.get(f"refs/tags/{tag}")


def check(pin: dict[str, object]) -> list[str]:
    name = pin.get("name", "?")
    failures = [
        f"{name}: missing {field}"
        for field in FIELDS
        if not isinstance(pin.get(field), str)
    ]
    if failures:
        return failures
    commit, digest = str(pin["commit"]), str(pin["sha256"])
    if not re.fullmatch(r"[0-9a-f]{40}", commit):
        failures.append(f"{name}: commit {commit} is not a full SHA")
    if not re.fullmatch(r"[0-9a-f]{64}", digest):
        failures.append(f"{name}: sha256 {digest} is not a SHA-256")
    if str(pin["version"]) not in str(pin["url"]):
        failures.append(
            f"{name}: url {pin['url']} does not carry version {pin['version']}"
        )
    found = tag_commit(str(pin["repository"]), str(pin["tag"]))
    if found != commit:
        failures.append(f"{name}: tag {pin['tag']} names {found}, pinned {commit}")
    return failures


def main() -> int:
    path = Path(
        sys.argv[1] if len(sys.argv) > 1 else Path(__file__).with_name("pins.json")
    )
    pins: list[dict[str, object]] = json.loads(path.read_text())
    failures = [failure for pin in pins for failure in check(pin)]
    for failure in failures:
        print(f"FAIL pins: {failure}")
    if not failures:
        named = ", ".join(f"{pin['name']} {pin['version']}" for pin in pins)
        print(f"PASS pins: {named} at their pinned commits")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())

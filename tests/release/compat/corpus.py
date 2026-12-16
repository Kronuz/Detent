"""The configuration corpus (tests/release/fixtures/config/): render, restrict and inject.

  corpus.py render SRC OUT [--keys-of DIR] NAME=VALUE...
      Writes each SRC/*.json to OUT with every @NAME@ replaced by VALUE. With --keys-of, a key that
      the same file under DIR (rendered or not) lacks is dropped, at every depth: HEAD's corpus
      restricted to PREV's keys (D5: a key added in K+1 is optional).
  corpus.py paths FILE
      Prints the path of every JSON object in FILE, one per line: "" for the top, "mirror",
      "credentials/0", ...
  corpus.py inject FILE PATH OUT
      Writes FILE to OUT with the unknown key "x_unknown_field" added to the object at PATH.

Stdlib only; run with python3 -I.
"""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path
from typing import Any

UNKNOWN = "x_unknown_field"


def substitute(text: str, values: dict[str, str]) -> str:
    def one(match: re.Match[str]) -> str:
        name = match.group(1)
        if name not in values:
            raise SystemExit(f"corpus: no value for @{name}@")
        return values[name]

    return re.sub(r"@([A-Z_]+)@", one, text)


def restrict(value: Any, keys_of: Any) -> Any:
    if isinstance(value, dict) and isinstance(keys_of, dict):
        return {k: restrict(v, keys_of[k]) for k, v in value.items() if k in keys_of}
    if isinstance(value, list) and isinstance(keys_of, list) and keys_of:
        return [restrict(v, keys_of[min(i, len(keys_of) - 1)]) for i, v in enumerate(value)]
    return value


def template_json(text: str) -> Any:
    """A template parsed with each unquoted @NAME@ read as 0, enough to compare keys."""
    return json.loads(re.sub(r"(?<!\")@[A-Z_]+@(?!\")", "0", text))


def render(source: Path, out: Path, keys_of: Path | None, values: dict[str, str]) -> None:
    out.mkdir(parents=True, exist_ok=True)
    for path in sorted(source.glob("*.json")):
        text = substitute(path.read_text(), values)
        document = json.loads(text)
        if keys_of is not None:
            other = keys_of / path.name
            if not other.exists():
                continue
            document = restrict(document, template_json(other.read_text()))
            text = json.dumps(document, indent=1) + "\n"
        (out / path.name).write_text(text)


def object_paths(value: Any, prefix: str = "") -> list[str]:
    found: list[str] = []
    if isinstance(value, dict):
        found.append(prefix)
        for key, child in value.items():
            found += object_paths(child, f"{prefix}/{key}" if prefix else key)
    elif isinstance(value, list):
        for index, child in enumerate(value):
            found += object_paths(child, f"{prefix}/{index}" if prefix else str(index))
    return found


def inject(path: Path, where: str, out: Path) -> None:
    document = json.loads(path.read_text())
    target: Any = document
    for part in where.split("/") if where else []:
        target = target[int(part)] if isinstance(target, list) else target[part]
    if not isinstance(target, dict):
        raise SystemExit(f"corpus: {where!r} is not an object in {path}")
    target[UNKNOWN] = 1
    out.write_text(json.dumps(document, indent=1) + "\n")


def main(argv: list[str]) -> int:
    if len(argv) >= 3 and argv[0] == "render":
        source, out, rest = Path(argv[1]), Path(argv[2]), argv[3:]
        keys_of: Path | None = None
        if rest[:1] == ["--keys-of"]:
            keys_of, rest = Path(rest[1]), rest[2:]
        values = dict(item.split("=", 1) for item in rest)
        render(source, out, keys_of, values)
        return 0
    if len(argv) == 2 and argv[0] == "paths":
        print("\n".join(object_paths(json.loads(Path(argv[1]).read_text()))))
        return 0
    if len(argv) == 4 and argv[0] == "inject":
        inject(Path(argv[1]), argv[2], Path(argv[3]))
        return 0
    print(__doc__, file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

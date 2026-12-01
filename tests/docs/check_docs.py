#!/usr/bin/env python3
"""Two-way check between the reference pages and the source.

Kinds: CLI flags, configuration keys, HTTP endpoints, error/status names.
`docs-only` names are on a page but not in the source; `source-only` names are in the source but
on no page. A gap is allowed only when listed in docs_exceptions.txt, one per line:

    docs-only|source-only KIND NAME -- reason

A listed gap that no longer exists is an error too, so the list only shrinks.
Exit status: 0 clean, 1 on any unlisted gap or stale exception, 2 on a malformed exceptions file.
"""

from __future__ import annotations

import os
import re
import sys
from pathlib import Path

ROOT = Path(os.environ.get("DETENT_DOCS_ROOT") or Path(__file__).resolve().parents[2])
DOCS = ROOT / "site" / "src" / "content" / "docs"
SRC = ROOT / "src"
DAEMON = SRC / "detent_authority" / "main.cc"
INCLUDE = ROOT / "include"
EXCEPTIONS = Path(__file__).with_name("docs_exceptions.txt")

Names = dict[str, set[str]]


def read_all(directory: Path, suffixes: tuple[str, ...]) -> dict[Path, str]:
    return {
        p: p.read_text(errors="replace")
        for p in sorted(directory.rglob("*"))
        if p.suffix in suffixes
    }


def page_text(*relative: str) -> str:
    return "\n".join((DOCS / r).read_text() for r in relative)


def all_docs() -> str:
    return "\n".join(t for t in read_all(DOCS, (".md", ".mdx")).values())


def all_source() -> dict[Path, str]:
    return read_all(SRC, (".cc", ".hh", ".h", ".cpp")) | read_all(
        INCLUDE, (".hh", ".h")
    )


def table_firsts(text: str) -> set[str]:
    """Backticked words in the first column of every table row."""
    found: set[str] = set()
    for line in text.splitlines():
        if line.startswith("|"):
            cell = line.split("|")[1]
            found.update(re.findall(r"`([A-Za-z_][\w]*)`", cell))
    return found


def json_keys(text: str) -> set[str]:
    blocks = re.findall(r"^```json\n(.*?)^```", text, re.DOTALL | re.MULTILINE)
    return {k for b in blocks for k in re.findall(r'"([a-z][a-z0-9_]*)"\s*:', b)}


# ---------------------------------------------------------------------------- flags

CLI_PAGES = (
    "reference/cli/detent.md",
    "reference/cli/detent-agent.md",
    "reference/cli/detent-authority.md",
)
FLAG = re.compile(r"--[a-z][a-z0-9]*(?:-[a-z0-9]+)*")


def flags() -> tuple[set[str], set[str]]:
    docs = set(FLAG.findall(page_text(*CLI_PAGES)))
    source: set[str] = set()
    for path, text in all_source().items():
        if (
            path.parts[len(SRC.parts)] in ("detent_agent", "detent_cli")
            or path == DAEMON
        ):
            source.update(
                f
                for f in re.findall(r'"(--[a-z][a-z0-9-]*)"', text)
                if not f.endswith("-")
            )
    # The reader limits are one `--reader-<field>` family built from the field list.
    fields = re.search(
        r"reader_fields\[\]\s*\{(.*?)\}",
        (SRC / "detent_agent" / "reader_capacity.hh").read_text(),
        re.DOTALL,
    )
    if fields:
        source.update(
            "--reader-" + f.replace("_", "-")
            for f in re.findall(r'"(\w+)"', fields.group(1))
        )
    return docs, source


# ---------------------------------------------------------------------------- config keys

CONFIG_PAGES = (
    "reference/configuration.md",
    "guides/managed-delivery.md",
    "operations/authority.md",
    "reference/cli/detent-authority.md",
)


def config_keys() -> tuple[set[str], set[str]]:
    text = page_text(*CONFIG_PAGES)
    docs = json_keys(text) | {
        k
        for k in table_firsts(text)
        if k.islower() and ("_" in k or k in ("port", "token", "ca", "keys"))
    }
    source: set[str] = set()
    for text in all_source().values():
        for body in re.findall(
            r"\bfields\(\s*\w+\s*,\s*\{(.*?)\}\s*\)", text, re.DOTALL
        ):
            source.update(re.findall(r'"([a-z][a-z0-9_]*)"', body))
    for rel in ("detent_authority/main.cc", "detent_agent/config.cc"):
        source.update(re.findall(r'\{"([a-z_]+)",\s*\{"--', (SRC / rel).read_text()))
    return docs, source


# ---------------------------------------------------------------------------- endpoints

ENDPOINT = re.compile(r"/v[0-9]/[a-z][a-z_/-]*[a-z]")


def endpoints() -> tuple[set[str], set[str]]:
    docs = set(
        ENDPOINT.findall(
            page_text(
                "reference/http-api.md",
                "reference/http-api/health.md",
                "reference/http-api/authority.md",
            )
        )
    )
    source: set[str] = set()
    for text in all_source().values():
        source.update(re.findall(r'"(/v[0-9]/[a-z][a-z_/-]*)"', text))
    return docs, source


# ---------------------------------------------------------------------------- errors and statuses


def errors() -> tuple[set[str], set[str]]:
    sources = all_source()
    # The reader core's statuses, which every lookup and `detent get` report.
    reader = (INCLUDE / "detent" / "reader.h").read_text()
    source = set(re.findall(r"\bDETENT_([A-Z_]+) = \d+", reader))
    for text in sources.values():
        source.update(re.findall(r'\\"error\\":\\"(\w+)\\"', text))
    service = (SRC / "detent_authority" / "service_runtime.cc").read_text()
    names = re.search(
        r"constexpr const char \*names\[\] = \{(.*?)\};", service, re.DOTALL
    )
    assert names
    source.update(re.findall(r'"(\w+)"', names.group(1)))
    errors_page = page_text("reference/errors.md")
    authority = (DOCS / "reference/http-api/authority.md").read_text()
    outcomes = authority.split("### Outcomes", 1)[1].split("\n---", 1)[0]
    docs = table_firsts(errors_page) | table_firsts(outcomes)
    docs |= set(re.findall(r'"error":\s*"(\w+)"', all_docs()))
    return docs, source


def errors_documented(name: str) -> bool:
    return re.search(rf"\b{re.escape(name)}\b", all_docs()) is not None


# ---------------------------------------------------------------------------- driver


def gaps() -> set[tuple[str, str, str]]:
    found: set[tuple[str, str, str]] = set()
    spaces = {
        "flag": flags(),
        "config": config_keys(),
        "endpoint": endpoints(),
        "error": errors(),
    }
    text = all_docs()
    for kind, (docs, source) in spaces.items():
        for name in docs - source:
            found.add(("docs-only", kind, name))
        for name in source - docs:
            # Any page may document a source name; the page sets above only decide what to verify.
            if kind in ("flag", "config", "endpoint") and re.search(
                rf"(?<![\w-]){re.escape(name)}(?![\w-])", text
            ):
                continue
            if kind == "error" and errors_documented(name):
                continue
            found.add(("source-only", kind, name))
    return found


def load_exceptions() -> dict[tuple[str, str, str], str]:
    listed: dict[tuple[str, str, str], str] = {}
    if not EXCEPTIONS.exists():
        return listed
    for number, line in enumerate(EXCEPTIONS.read_text().splitlines(), 1):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        head, _, reason = line.partition(" -- ")
        parts = head.split()
        if (
            len(parts) != 3
            or parts[0] not in ("docs-only", "source-only")
            or not reason.strip()
        ):
            print(
                f"{EXCEPTIONS.name}:{number}: expected 'docs-only|source-only KIND NAME -- reason'"
            )
            sys.exit(2)
        listed[(parts[0], parts[1], parts[2])] = reason.strip()
    return listed


REMOVED = (
    # The authority's old flag; its credentials now sit in the `secrets` file `--config` names.
    (re.compile(r"--authority(?![-\w])"), "the removed --authority flag"),
    # The agent refuses a managed.json that group or other can access.
    (
        re.compile(r"managed\.json.*0640|0640.*managed\.json"),
        "a managed.json mode of 0640",
    ),
)


# Private files (docs/mechanisms/server-composition.md#private-files): every secrets file allows no group
# or other access, and the packaged units run as the service account, which cannot open a root-owned 0600
# file. Each rule is (subject, wrong statement, what); a sentence that matches both is refused.
SECRETS_FILE = re.compile(r"secrets|managed\.json|credential|token", re.IGNORECASE)
CONFIG_FILE = re.compile(
    r"config|secrets|managed\.json|credential|token|\.json", re.IGNORECASE
)
PRIVATE = (
    (
        CONFIG_FILE,
        re.compile(r"\bworld\b", re.IGNORECASE),
        "world access, which no daemon's rule names",
    ),
    (
        SECRETS_FILE,
        re.compile(
            r"\b0?64[04]\b|group[- ]read|readable by the (service )?group",
            re.IGNORECASE,
        ),
        "a secrets file readable by a group, which the daemons refuse",
    ),
    (
        re.compile(
            r"root or (the )?service (account|user)|service (account|user) or root|install\b.*-o root",
            re.IGNORECASE,
        ),
        re.compile(r"\b0?600\b"),
        "a root-owned 0600 file, which the packaged service account cannot open",
    ),
)
# A sentence that states the refusal is right, not a weaker rule.
UNREADABLE = re.compile(r"unreadable|cannot (open|read)|refus|reject", re.IGNORECASE)


def sentences(text: str) -> list[tuple[int, str]]:
    """Each sentence of a page with its first line; a code line or table row is one sentence."""
    found: list[tuple[int, str]] = []
    paragraph: list[tuple[int, str]] = []

    def flush() -> None:
        if paragraph:
            first = paragraph[0][0]
            joined = "\n".join(line for _, line in paragraph)
            start = 0
            for match in re.finditer(r"(?<=[.;:!?])\s+|$", joined):
                piece = joined[start : match.start()].strip()
                if piece:
                    found.append(
                        (first + joined.count("\n", 0, start), piece.replace("\n", " "))
                    )
                start = match.end()
            paragraph.clear()

    fenced = False
    for number, line in enumerate(text.splitlines(), 1):
        stripped = line.strip()
        if stripped.startswith("```"):
            flush()
            fenced = not fenced
        elif fenced or stripped.startswith("|"):
            flush()
            found.append((number, stripped))
        elif (
            not stripped
            or stripped.startswith("#")
            or re.match(r"(\d+\.|[-*])\s", stripped)
        ):
            flush()
            if stripped:
                paragraph.append((number, stripped))
        else:
            paragraph.append((number, stripped))
    flush()
    return found


def removed() -> list[str]:
    """Lines of the current docs that describe what the binaries refuse or no longer have."""
    pages = [
        ROOT / "README.md",
        ROOT / "QUICKSTART.md",
        *sorted((ROOT / "docs").glob("*.md")),
    ]
    pages += sorted(DOCS.rglob("*.md"))
    pages = [page for page in pages if page.exists()]
    bad = [
        f"{page.relative_to(ROOT)}:{number}: {what}"
        for page in pages
        for number, line in enumerate(page.read_text().splitlines(), 1)
        for pattern, what in REMOVED
        if pattern.search(line)
    ]
    bad += [
        f"{page.relative_to(ROOT)}:{number}: {what}"
        for page in pages
        for number, sentence in sentences(page.read_text())
        for subject, wrong, what in PRIVATE
        if subject.search(sentence)
        and wrong.search(sentence)
        and not UNREADABLE.search(sentence)
    ]
    return bad


def main() -> int:
    bad = removed()
    for line in bad:
        print(f"REMOVED {line}")
    found = gaps()
    listed = load_exceptions()
    new = sorted(found - listed.keys())
    stale = sorted(listed.keys() - found)
    for direction, kind, name in new:
        print(f"GAP {direction} {kind} {name}")
    for direction, kind, name in stale:
        print(f"STALE exception {direction} {kind} {name}")
    print(
        f"docs check: {len(found)} gaps, {len(listed)} listed, {len(new)} unlisted, {len(stale)} stale"
    )
    return 1 if new or stale or bad else 0


if __name__ == "__main__":
    sys.exit(main())

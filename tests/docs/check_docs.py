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
from dataclasses import dataclass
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
)


# ---------------------------------------------------------------------------- private files

# The private-files table of docs/mechanisms/server-composition.md is the one source: each row names a
# file, the mode bits its reader refuses and its check. A page that gives a file a mode, an owner, an ACL
# grant or a check its row does not is refused. The packaged units run as the service account, so a
# root-owned file must also give group or other read.
NOTE = (
    Path(__file__).resolve().parents[2]
    / "docs"
    / "mechanisms"
    / "server-composition.md"
)
HEADER = "| File | Daemon | Holds | Refused mode bits (passes) | Check |"


@dataclass(frozen=True)
class Row:
    file: str
    refused: int
    condition: re.Pattern[str] | None  # the fields that make the reader check it at all
    when: str
    links: bool  # the reader refuses a second link


FileNames = list[tuple[re.Pattern[str], tuple[Row, ...]]]


def private_rows(note: Path = NOTE) -> FileNames:
    """How a page names each row's file; a key two rows share (`secrets`) names both."""
    section = (
        note.read_text().partition("\n## Private files\n")[2].partition("\n## ")[0]
    )
    table = [line for line in section.splitlines() if line.startswith("|")]
    if not table or table[0] != HEADER:
        sys.exit(f"{note}: no private-files table with the header {HEADER}")
    named: dict[str, list[Row]] = {}
    for line in table[2:]:
        file, _, _, refused, check = (
            cell.strip() for cell in line.strip("|").split("|")
        )
        if refused == "none":
            continue
        bits = re.match(r"`(0?[0-7]{3})`", refused)
        if not bits:
            sys.exit(f"{note}: {file}: no refused mode bits in {refused!r}")
        when = refused.partition(" when ")[2]
        fields = [
            re.escape(f).replace(r"\*", r"\w*")
            for f in re.findall(r"`([a-z_*]+)`", when)
        ]
        row = Row(
            file,
            int(bits[1], 8),
            re.compile("|".join(["trusted", *fields])) if when else None,
            when.partition(";")[0],
            "read_private_configuration" in check,
        )
        words = re.sub(r"`[^`]*`|\(.*?\)", "", file).split()
        for name in re.findall(r"`([^`]+)`", file):
            key = re.escape(name)
            for word in words:
                named.setdefault(rf"\b{word}(?:'s)?[-_ ]`?{key}\b", []).append(row)
            named.setdefault(rf"(?<![\w-]){key}\b", []).append(row)
    return [(re.compile(name), tuple(rows)) for name, rows in named.items()]


GRANTS = (  # what a page says a file allows, as the mode bits it gives
    (
        r"group[- ]readable|group[- ]read\b|readable by (?:the |its |a )?(?:[\w`-]+ )?group|group (?:may|can) read",
        0o040,
    ),
    (r"group[- ]writ\w*|writable by (?:the |its |a )?(?:[\w`-]+ )?group", 0o020),
    (
        (
            r"world[- ]readable|other[- ]readable|readable by (?:everyone|anyone|all users|others|any (?:local )?user)"
            r"|(?:any|every) (?:local )?user (?:may|can) read|\bworld\b(?![- ]writ)"
        ),
        0o004,
    ),
    (r"world[- ]writ\w*|other[- ]writ\w*", 0o002),
)
OCTAL = re.compile(
    r"(?<![\w./-])`?(0[0-7]{3})\b|(?:\bchmod|(?<!\w)-m|\bmode)\s+`?([0-7]{3})\b"
)
SYMBOLIC = re.compile(r"\bchmod\s+(?:-\w+\s+)*([ugoa]*)\+([rwx]+)")
ROOT_OWNER = re.compile(
    r"owned by root|root-owned|\broot:|\bchown\s+(?:-\w+\s+)*root\b|-o\s+root\b"
    r"|\bsudo\s+(?:install|tee|cp)\b(?![^\n]*\s-o\s)|\broot,?\s+or\s+(?:the\s+)?(?:service|user|effective)"
    r"|(?:service (?:account|user)|user it runs as),?\s+or\s+root\b"
)
SERVICE_OWNER = re.compile(
    r"owned by (?:the )?(?:service (?:account|user)|user (?:it|the \w+) runs as)"
    r"|(?<!\w)-o\s+(?!root\b)[\w$]+|\bchown\s+(?:-\w+\s+)*(?!root\b)[\w$]+"
)
ACL_GRANT = re.compile(
    r"\bsetfacl\s+-m|\bACL\b[^.;]{0,40}\bgrant|\bgrant\w*[^.;]{0,40}\bACL\b"
)
LINK_CHECK = re.compile(r"single-link|\bone link|link count|\bhard link|second link")
CHECK = re.compile(
    r"refus|reject|\bACL\b|single-link|\bone link|no group or other|no other|owned by root or"
)
NEGATED = re.compile(r"\b(?:no|not|without|never|nor)\b[^,.;()]{0,25}$")
REFUSAL = re.compile(r"unreadable|cannot (?:open|read)|refus|reject")
CLAUSE = re.compile(r"[():]|,\s+(?:and|but|while|whereas)\s+|\s+but\s+")
THESE_FILES = re.compile(r"\b(?:these|those|the above) files\b")
PRIVATE_FILES = re.compile(
    r"\bprivate (?:configuration|config|file)s?\b|\bcredentials? files?\b"
)

Claim = tuple[int, int, str, int]  # start, end, kind, mode bits


def mode_bits(who: str, what: str) -> int:
    perm = sum({"r": 4, "w": 2, "x": 1}[c] for c in what)
    return sum(
        perm << {"u": 6, "g": 3, "o": 0}[w] for w in (who.replace("a", "") or "ugo")
    )


def claims(part: str) -> list[Claim]:
    """Every mode, grant, owner, ACL grant and check a part states."""
    found: list[Claim] = [
        (m.start(), m.end(), "mode", int(m[1] or m[2], 8))
        for m in OCTAL.finditer(part)
        if not part[: m.start()].endswith("umask ")
    ]
    found += [
        (m.start(), m.end(), "grant", mode_bits(m[1], m[2]))
        for m in SYMBOLIC.finditer(part)
    ]
    for pattern, bits in GRANTS:
        found += [
            (m.start(), m.end(), "grant", bits)
            for m in re.finditer(pattern, part, re.IGNORECASE)
            if not NEGATED.search(part[: m.start()])
        ]
    for pattern, kind in (
        (ROOT_OWNER, "root"),
        (SERVICE_OWNER, "service"),
        (ACL_GRANT, "acl"),
        (LINK_CHECK, "link"),
        (CHECK, "check"),
    ):
        found += [(m.start(), m.end(), kind, 0) for m in pattern.finditer(part)]
    return found


def gap(a: tuple[int, int], b: tuple[int, int]) -> int:
    return max(a[0] - b[1], b[0] - a[1], 0)


def clause_spans(part: str) -> list[tuple[int, int]]:
    """A table row is one clause; prose splits at parentheses, colons and a contrasting conjunction."""
    if part.startswith("|"):
        return [(0, len(part))]
    cuts = [
        0,
        *(x for m in CLAUSE.finditer(part) for x in (m.start(), m.end())),
        len(part),
    ]
    return list(zip(cuts[::2], cuts[1::2]))


def private_findings(text: str, names: FileNames) -> list[tuple[int, str]]:
    """Each sentence or code block of a page that states a private file's rule otherwise than its row."""
    private = tuple(
        dict.fromkeys(r for _, rows in names for r in rows if r.refused == 0o077)
    )
    bad: list[tuple[int, str]] = []
    table: tuple[Row, ...] = ()
    in_table = False
    for line, parts, code in units(text):
        owners: dict[
            Row, set[str]
        ] = {}  # a code block's owners and modes, per file, over the block
        modes: dict[Row, list[int]] = {}
        for part in parts:
            mentions = [
                (m.start(), m.end(), rows)
                for pattern, rows in names
                for m in pattern.finditer(part)
            ]
            mentions += [
                (m.start(), m.end(), private) for m in PRIVATE_FILES.finditer(part)
            ]
            mentions = [
                a
                for a in mentions
                if not any(b[0] <= a[0] and a[1] <= b[1] and a != b for b in mentions)
            ]
            if part.startswith("|"):
                table = (table if in_table else ()) + tuple(
                    r for _, _, rows in mentions for r in rows
                )
                in_table = True
            else:
                in_table = False
                mentions += [
                    (m.start(), m.end(), table)
                    for m in THESE_FILES.finditer(part)
                    if table
                ]
            if not mentions:
                continue
            spans = clause_spans(part)
            stated = claims(part)
            refusal = [bool(REFUSAL.search(part[s:e])) for s, e in spans]
            clause = [
                next(i for i, (s, e) in enumerate(spans) if s <= c[0] <= e)
                for c in stated
            ]
            ownership = [
                c
                for c, i in zip(stated, clause)
                if c[2] in ("root", "service") and not refusal[i]
            ]
            for claim, i in zip(stated, clause):
                _, _, kind, bits = claim
                start, end = spans[i]
                local = [x for x in mentions if start <= x[0] < end] or (
                    [] if kind in ("check", "link") else mentions
                )
                if not local:
                    continue
                nearest = min(gap(x[:2], claim[:2]) for x in local)
                rows = {
                    r
                    for x in local
                    if kind == "check" or gap(x[:2], claim[:2]) == nearest
                    for r in x[2]
                }
                for row in sorted(rows, key=lambda r: r.file):
                    unconditional = (
                        row.condition is not None and not row.condition.search(part)
                    )
                    if kind == "link" and not row.links:
                        bad.append(
                            (line, f"{row.file}: a link check its reader does not make")
                        )
                    elif kind == "check" and unconditional:
                        bad.append(
                            (line, f"{row.file}: a check it gets only when {row.when}")
                        )
                    elif refusal[i] or unconditional:
                        continue
                    elif kind in ("mode", "grant") and bits & row.refused:
                        bad.append(
                            (
                                line,
                                f"{row.file}: mode bits {bits:04o}, its reader refuses {row.refused:03o}",
                            )
                        )
                    elif kind == "acl":
                        bad.append(
                            (
                                line,
                                f"{row.file}: an ACL grant, which its reader refuses",
                            )
                        )
                    elif kind in ("root", "service") and code:
                        owners.setdefault(row, set()).add(kind)
                    elif kind == "mode" and code:
                        modes.setdefault(row, []).append(bits)
                    elif kind == "mode" and ownership and not bits & 0o044:
                        # The nearest owner a sentence gives this mode; root when both are as near.
                        near = min(gap(o[:2], claim[:2]) for o in ownership)
                        if any(
                            o[2] == "root" and gap(o[:2], claim[:2]) == near
                            for o in ownership
                        ):
                            bad.append(
                                (
                                    line,
                                    f"{row.file}: root-owned at {bits:04o}, which the service account cannot read",
                                )
                            )
        for row, kinds in sorted(owners.items(), key=lambda item: item[0].file):
            for bits in modes.get(row, []) if kinds == {"root"} else []:
                if not bits & 0o044:
                    bad.append(
                        (
                            line,
                            f"{row.file}: root-owned at {bits:04o}, which the service account cannot read",
                        )
                    )
    return list(dict.fromkeys(bad))


def units(text: str) -> list[tuple[int, list[str], bool]]:
    """Each sentence of a page with its first line; a table row is one sentence, a code block one unit."""
    found: list[tuple[int, list[str], bool]] = []
    paragraph: list[tuple[int, str]] = []
    block: list[str] = []

    def flush() -> None:
        if paragraph:
            first = paragraph[0][0]
            joined = "\n".join(line for _, line in paragraph)
            start = 0
            for match in re.finditer(r"(?<=[.;!?])\s+|$", joined):
                piece = joined[start : match.start()].strip()
                if piece:
                    found.append(
                        (
                            first + joined.count("\n", 0, start),
                            [piece.replace("\n", " ")],
                            False,
                        )
                    )
                start = match.end()
            paragraph.clear()

    fenced = 0
    for number, line in enumerate(text.splitlines(), 1):
        stripped = line.strip()
        if stripped.startswith("```"):
            flush()
            if fenced:
                found.append((fenced, block[:], True))
                block.clear()
            fenced = 0 if fenced else number
        elif fenced:
            block.append(stripped)
        elif stripped.startswith("|"):
            flush()
            found.append((number, [stripped], False))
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
    pages += sorted(p for p in DOCS.rglob("*") if p.suffix in (".md", ".mdx"))
    pages = [page for page in pages if page.exists()]
    bad = [
        f"{page.relative_to(ROOT)}:{number}: {what}"
        for page in pages
        for number, line in enumerate(page.read_text().splitlines(), 1)
        for pattern, what in REMOVED
        if pattern.search(line)
    ]
    names = private_rows()
    bad += [
        f"{page.relative_to(ROOT)}:{number}: {what}"
        for page in pages
        for number, what in private_findings(page.read_text(), names)
    ]
    return bad


# Sentences that state a private file's rule, each with whether the table refutes it.
PRIVATE_CASES = (
    (True, "Make `authority-secrets.json` readable by the detent group."),
    (True, "Run `chmod g+r managed.json` so the service group can read it."),
    (True, "Install `managed.json` at mode `0660`, owned by `detent:detent`."),
    (True, "The relay secrets file may be mode `0440`."),
    (True, "For `managed.json`: mode `0640`, group `detent`."),
    (True, "The secrets file may be group-readable."),
    (True, "Any local user may read `managed.json`."),
    (True, "Running `chmod o+r authority-secrets.json` is harmless."),
    (True, "The secrets file may be mode `0604`."),
    (True, "Make `managed.json` world-readable."),
    (True, "Create the secrets file owned by root with mode `0600`."),
    (
        True,
        "```sh\nsudo chown root:root /etc/detent/authority-secrets.json\nsudo chmod 0600 /etc/detent/authority-secrets.json\n```",
    ),
    (True, "Keep `managed.json` root-owned at `0600`."),
    (True, "```sh\nsudo install -m 0600 authority-secrets.json /etc/detent/\n```"),
    (True, "The secrets file is owned by root or the service account, mode `0600`."),
    (
        True,
        "The agent refuses a symlink, but `managed.json` may be `0640` for the service group.",
    ),
    (
        True,
        "Detent refuses a hard link; the secrets file may be world-readable, mode `0644`.",
    ),
    (True, "Create `detent-authority.json` with mode `0644`, readable by everyone."),
    (True, "`detent-relay.json` may be group-writable (`0664`)."),
    (
        True,
        "Grant the deploy user read access to `managed.json` with `setfacl -m u:deploy:r`.",
    ),
    (True, "Detent reads `detent-agent.json` as a regular, single-link file."),
    (
        True,
        "| `detent-agent.json`, `detent-relay.json` | root | `0644` (no group or other write) |",
    ),
    (
        True,
        "| `detent-agent.json` | root | `0644` |\n\nDetent refuses each of these files with a second link.",
    ),
    (
        False,
        "Keep `managed.json` owned by the service account at `0600`; the agent refuses group read.",
    ),
    (
        False,
        "`detent-authority.json`: root-owned `0640` with the service account's group.",
    ),
    (False, "`detent-relay.json` and `detent-agent.json` may be root-owned `0644`."),
    (
        False,
        "When it sets `publisher_user`, `detent-agent.json` has no group or other write and no ACL.",
    ),
    (
        False,
        "The authority refuses a secrets file at `0640` or readable through an ACL.",
    ),
    (
        False,
        "Provision `managed.json` as a regular, single-link file owned by the user the agent runs as.",
    ),
)


def private_self_test(names: FileNames) -> list[str]:
    """The cases each rule must refuse or pass, so a rule narrower than the table fails here."""
    return [
        f"SELFTEST {'missed' if refuted else 'refused'}: {text!r}"
        for refuted, text in PRIVATE_CASES
        if bool(private_findings(text, names)) != refuted
    ]


def main() -> int:
    bad = removed() + private_self_test(private_rows())
    for line in bad:
        print(line if line.startswith("SELFTEST") else f"REMOVED {line}")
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

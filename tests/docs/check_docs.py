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
)


# ---------------------------------------------------------------------------- file permissions

# D179: the configuration reference's File Permissions table is the one place the docs state a file's mode,
# `chmod` or ACL rule. Its rows that name a reader rule must state that rule's mode bits as the reader defines them
# (include/detent/config_trust_internal.hh). Every scanned page, the rest of the reference included, states no
# mode numeral, `chmod` or ACL; in a paragraph that names a main, secrets or key file, no access phrase either.
# The only exceptions are the exact command lines RULE_LINES lists, whose modes are checked against their rows.
CONFIGURATION = Path("site/src/content/docs/reference/configuration.md")
SECTION = "## File Permissions"
TABLE = "| File | Owner | Mode | Reader refuses |"
READER = Path("include/detent/config_trust_internal.hh")
RULE_CONSTANT = re.compile(
    r"^inline constexpr mode_t (\w+) = (0[0-7]+);$", re.MULTILINE
)

# What a line may not state outside the table: a mode numeral in any spelling, or a `chmod` or `setfacl`.
MODE = re.compile(
    r"\bchmod\b|\b(?:set|get)facl\b"
    r"|(?<![\w./:+,-])0[0-7]{2,3}(?![\w./:,-])"
    r"|(?:\bmode\b|\bumask\b|(?<![\w-])-m|--mode)[\s=:`]*[0-7]{3,4}\b"
    r"|(?<![\w-])[-dl][r-][w-][xsS-][r-][w-][xsS-][r-][w-][xtT-](?![\w-])",
    re.IGNORECASE,
)
# What a paragraph that names a main, secrets or key file may not state: an ACL, or who may read or write it.
ACCESS = re.compile(
    r"\bACLs?\b|access control list|(?<!\w)(?:un)?(?:readable|writ(?:e)?able|accessible)|\baccess(?:es|ed)?\b|`[0-7]{3}`"
    r"|\b(?:may|can|cannot|can't|must|could|should)\s+(?:not\s+|also\s+|only\s+)?(?:read|write|open|access)\b",
    re.IGNORECASE,
)
READER_FILES = (
    r"\bsecrets\b|\bsecrets? files?\b|\bcredentials? files?\b|\bprivate[ _](?:keys?|configuration|config|files?)\b"
    r"|\bTLS (?:private )?keys?\b|\bkey files?\b|\.key\b|\b(?:configuration|config|main) files?\b"
)
NUMERAL = re.compile(r"(?<![\w./:+,-])0?[0-7]{3}(?![\w./:,-])")

# Command lines a page must run as written (the quickstarts and the service setup execute them), each with the
# reader rules of the files it names; its mode numerals must have no bit those rules refuse.
RULE_LINES: tuple[tuple[str, str, tuple[str, ...], str], ...] = (
    (
        "QUICKSTART.md",
        "chmod 600 detent-authority.json authority-secrets.json",
        ("main_file", "secret_file"),
        "the authority refuses a secrets file at the umask's mode",
    ),
    (
        "QUICKSTART.md",
        "chmod 600 managed.json",
        ("secret_file",),
        "the agent refuses managed.json at the umask's mode",
    ),
    (
        "site/src/content/docs/quickstart.md",
        "chmod 600 detent-authority.json authority-secrets.json",
        ("main_file", "secret_file"),
        "the e2e run starts the authority from these files",
    ),
    (
        "site/src/content/docs/quickstart.md",
        "chmod 600 managed.json",
        ("secret_file",),
        "the e2e run starts the agent from this file",
    ),
    (
        "site/src/content/docs/guides/durable-authority.md",
        "chmod 600 detent-authority.json authority-secrets.json",
        ("main_file", "secret_file"),
        "the guide's authority starts from these files",
    ),
    (
        "site/src/content/docs/operations/services.md",
        "sudo install -m 0640 -o root -g detent detent-authority.json /etc/detent/",
        ("main_file",),
        "the packaged unit reads it as the service account",
    ),
    (
        "site/src/content/docs/operations/services.md",
        "sudo install -m 0600 -o detent -g detent authority-secrets.json /etc/detent/",
        ("secret_file",),
        "the packaged unit reads it as the service account",
    ),
)


def reader_rules(header: str) -> dict[str, int]:
    """The mode bits each reader rule refuses, from config_trust_internal.hh."""
    return {name: int(bits, 8) for name, bits in RULE_CONSTANT.findall(header)}


def section_lines(text: str) -> tuple[int, int]:
    """The configuration reference's File Permissions section, as 1-based line bounds [first, last)."""
    lines = text.splitlines()
    try:
        first = lines.index(SECTION) + 1
    except ValueError:
        return 0, 0
    last = next(
        (i + 1 for i in range(first, len(lines)) if lines[i].startswith("## ")),
        len(lines) + 1,
    )
    return first, last


def table_findings(
    text: str, rules: dict[str, int]
) -> tuple[list[str], dict[str, int]]:
    """The table against the reader's rules: each named rule's bits, every rule named, no row mode it refuses."""
    first, last = section_lines(text)
    rows = [
        line for line in text.splitlines()[first : last - 1] if line.startswith("|")
    ]
    if not rows or rows[0] != TABLE:
        return [f"{CONFIGURATION}: no {SECTION!r} table with the header {TABLE}"], {}
    bad: list[str] = []
    named: dict[str, int] = {}
    for row in rows[2:]:
        cells = [cell.strip() for cell in row.strip("|").split("|")]
        if len(cells) != 4:
            bad.append(f"{CONFIGURATION}: {row}: not four cells")
            continue
        rule = re.fullmatch(r"`(\w+)`: `(0?[0-7]{3})`.*", cells[3])
        if not rule:
            continue
        name, bits = rule[1], int(rule[2], 8)
        if name not in rules:
            bad.append(f"{CONFIGURATION}: {cells[0]}: {name} is no reader rule")
        elif bits != rules[name]:
            bad.append(
                f"{CONFIGURATION}: {cells[0]}: {name} refuses {rules[name]:03o}, the table says {bits:03o}"
            )
        named[name] = bits
        for mode in NUMERAL.findall(cells[2]):
            if int(mode, 8) & rules.get(name, bits):
                bad.append(
                    f"{CONFIGURATION}: {cells[0]}: mode {mode}, which {name} refuses"
                )
    bad += [
        f"{CONFIGURATION}: the reader rule {name} has no row"
        for name in rules
        if name not in named
    ]
    return bad, named


def paragraphs(text: str) -> list[tuple[int, list[tuple[int, str]]]]:
    """Each paragraph, list item, table row and code block of a page, as its numbered lines."""
    found: list[tuple[int, list[tuple[int, str]]]] = []
    current: list[tuple[int, str]] = []
    fenced = False

    def flush() -> None:
        if current:
            found.append((current[0][0], current[:]))
            current.clear()

    for number, line in enumerate(text.splitlines(), 1):
        stripped = line.strip()
        if stripped.startswith("```"):
            flush()
            fenced = not fenced
        elif fenced:
            current.append((number, stripped))
        elif not stripped or stripped.startswith("#"):
            flush()
        elif stripped.startswith("|") or re.match(r"(\d+\.|[-*])\s", stripped):
            flush()
            current.append((number, stripped))
            if stripped.startswith("|"):
                flush()
        else:
            current.append((number, stripped))
    flush()
    return found


def rule_findings(
    page: str, text: str, names: re.Pattern[str], rules: dict[str, int]
) -> list[tuple[int, str]]:
    """Each line of a page outside the table that states a mode, `chmod` or ACL rule, or an access rule for a
    reader's file."""
    first, last = section_lines(text) if page == str(CONFIGURATION) else (0, 0)
    listed = {line: files for where, line, files, _ in RULE_LINES if where == page}
    bad: list[tuple[int, str]] = []
    for _, lines in paragraphs(text):
        lines = [(n, line) for n, line in lines if not first <= n < last]
        free = [(n, line) for n, line in lines if line not in listed]
        for number, line in free:
            bad += [
                (number, f"{m[0]!r} outside the file-permissions table")
                for m in MODE.finditer(line)
            ][:1]
        for number, line in lines:
            for files in [listed[line]] if line in listed else []:
                for mode in NUMERAL.findall(line):
                    bad += [
                        (number, f"mode {mode}, which {name} refuses")
                        for name in files
                        if int(mode, 8) & rules.get(name, 0o777)
                    ]
        joined = " ".join(line for _, line in free)
        if names.search(joined):
            for number, line in free:
                bad += [
                    (
                        number,
                        f"{m[0]!r} for a main, secrets or key file outside the file-permissions table",
                    )
                    for m in ACCESS.finditer(line)
                ][:1]
    return list(dict.fromkeys(bad))


def scanned_pages() -> list[Path]:
    """Every page the check reads; docs.yml runs it on a push that changes any of them."""
    pages = [ROOT / "README.md", ROOT / "QUICKSTART.md", ROOT / "CHANGELOG.md"]
    pages += sorted((ROOT / "docs").glob("*.md")) + sorted(
        (ROOT / "docs" / "mechanisms").glob("*.md")
    )
    pages += sorted(p for p in DOCS.rglob("*") if p.suffix in (".md", ".mdx"))
    return [page for page in pages if page.exists()]


WORKFLOW = Path(".github/workflows/docs.yml")


def workflow_findings(workflow: str, pages: list[str]) -> list[str]:
    """Each scanned page that a push or pull request changing only it would not run docs.yml on."""

    def pattern(glob: str) -> re.Pattern[str]:
        parts = re.split(r"(\*\*|\*)", glob)
        return re.compile(
            "".join(
                {"**": ".*", "*": "[^/]*"}.get(part, re.escape(part)) for part in parts
            )
        )

    bad: list[str] = []
    for event in ("push", "pull_request"):
        block = re.search(
            rf"^  {event}:\n(?:    .*\n)*?    paths:\n((?:      - .*\n)+)",
            workflow,
            re.MULTILINE,
        )
        globs: list[str] = re.findall(r"- '([^']+)'", block[1]) if block else []
        bad += [
            f"{WORKFLOW}: {event} does not run on {page}"
            for page in pages
            if not any(pattern(glob).fullmatch(page) for glob in globs)
        ]
    return bad


def file_names(configuration: str) -> re.Pattern[str]:
    """The files the table gives a reader rule, by their backticked names, and the generic words for them."""
    first, last = section_lines(configuration)
    found = [
        re.escape(name)
        for row in configuration.splitlines()[first : last - 1]
        if row.startswith("|") and re.search(r"\| `\w+`: `0?[0-7]{3}`[^|]*\|$", row)
        for name in re.findall(r"`([^`]+)`", row.split("|")[1])
    ]
    return re.compile("|".join([READER_FILES, *(rf"(?<![\w-]){n}\b" for n in found)]))


def removed() -> list[str]:
    """Lines of the current docs that describe what the binaries refuse or no longer have."""
    pages = scanned_pages()
    current = [
        p for p in pages if p.name != "CHANGELOG.md" and p.parent.name != "mechanisms"
    ]
    bad = [
        f"{page.relative_to(ROOT)}:{number}: {what}"
        for page in current
        for number, line in enumerate(page.read_text().splitlines(), 1)
        for pattern, what in REMOVED
        if pattern.search(line)
    ]
    configuration = (ROOT / CONFIGURATION).read_text()
    rules = reader_rules((ROOT / READER).read_text())
    table, _ = table_findings(configuration, rules)
    bad += table
    names = file_names(configuration)
    for page in pages:
        relative = str(page.relative_to(ROOT))
        bad += [
            f"{relative}:{number}: {what}"
            for number, what in rule_findings(relative, page.read_text(), names, rules)
        ]
    # The checker's own workflow: a DETENT_DOCS_ROOT tree (tests/docs/mutants.py) holds only the pages.
    bad += workflow_findings(
        (Path(__file__).resolve().parents[2] / WORKFLOW).read_text(),
        [str(page.relative_to(ROOT)) for page in pages],
    )
    texts = {
        str(page.relative_to(ROOT)): page.read_text().splitlines() for page in pages
    }
    bad += [
        f"{where}: listed in RULE_LINES but not on the page: {line!r}"
        for where, line, _, _ in RULE_LINES
        if line not in (text.strip() for text in texts.get(where, []))
    ]
    return bad


# r4 F6's sentences: each states a file's rule, so each is refused outside the table and passes inside it.
RULE_CASES = (
    "Run `chmod g=r managed.json`.",
    "Run `chmod u+rw,g+r managed.json`.",
    "Run `chmod go=rw detent-relay.json`.",
    "```sh\nsudo chmod -R 640 /etc/detent/managed.json\n```",
    "Run `chmod 640 managed.json`.",
    "Keep `managed.json` at `640`.",
    "Mode `640` suits `managed.json`.",
    "```sh\nsudo install --mode=640 -o detent managed.json /etc/detent/\n```",
    "`managed.json` may be `-rw-r-----`.",
    "The secrets file may be mode `0640`.",
    "Everyone can read `managed.json`.",
    "Other users may read the relay secrets file.",
    "`managed.json` is readable by all.",
    "Anyone may write `detent-agent.json`.",
    "The detent group may write `detent-relay.json`.",
    "Make `managed.json` group-accessible.",
    "Make `managed.json` world-readable.",
    'On macOS, run `chmod +a "deploy allow read" managed.json`.',
    "Run `setfacl --modify u:deploy:r managed.json`.",
    "Grant the deploy user read access to `managed.json` with `setfacl -m u:deploy:r`.",
    "```sh\nsudo chown 0:0 /etc/detent/managed.json\nsudo chmod 600 /etc/detent/managed.json\n```",
    "```sh\nsudo install -o 0 -g 0 -m 600 managed.json /etc/detent/\n```",
    "Create `managed.json` as root with mode `0600`.",
    "Keep `managed.json` root-owned at `0600`.",
    "Never make `managed.json` world-readable.",
    "Do not run `chmod g+r managed.json`.",
    "Keep `managed.json` at `0600`, not `0640`.",
    "A root-owned `0644` `detent-relay.json` is fine.",
    "Keep `managed.json` owned by the service account at `0600`.",
    # A secrets file named by its path, a pronoun after the file, an ACL in words, a symbolic mode.
    "Run `chmod 640 /etc/detent/authority-secrets.json`.",
    "Create `managed.json`. Then run `chmod 640` on it.",
    "An ACL entry for the deploy user is fine on `managed.json`.",
    "The TLS key may be group-readable.",
    # r4 F8: the sentence the round-4 grammar cut into clauses.
    "Detent refuses any group or other access on secrets files and TLS private keys (077) and group or other"
    " write on its main configuration files (022), D175; it has no service-group exception.",
)
# Sentences that name a reader's file and state no rule: each passes everywhere.
PLAIN_CASES = (
    "Detent reads `detent-agent.json` as a regular, single-link file.",
    "The relay's `secrets` field names the file that holds its upstream token.",
    "See [file permissions](/Detent/reference/configuration/#file-permissions) for `managed.json`.",
    "Restart the agent after editing `managed.json`.",
)


def rule_self_test(configuration: str, rules: dict[str, int]) -> list[str]:
    """Each case outside the table must be refused and inside it must pass; a table that disagrees with the reader
    must be refused."""
    names = file_names(configuration)
    _, last = section_lines(configuration)
    lines = configuration.splitlines()

    def inside(case: str) -> str:
        return "\n".join([*lines[: last - 1], "", case, "", *lines[last - 1 :]])

    bad = [
        f"SELFTEST missed outside the table: {case!r}"
        for case in RULE_CASES
        if not rule_findings("site/src/content/docs/probe.md", case, names, rules)
    ]
    alone = [
        w for _, w in rule_findings(str(CONFIGURATION), configuration, names, rules)
    ]
    bad += [
        f"SELFTEST refused inside the table: {case!r}"
        for case in RULE_CASES + PLAIN_CASES
        if [w for _, w in rule_findings(str(CONFIGURATION), inside(case), names, rules)]
        != alone
    ]
    bad += [
        f"SELFTEST refused a plain sentence: {case!r}"
        for case in PLAIN_CASES
        if rule_findings("site/src/content/docs/probe.md", case, names, rules)
    ]
    # The table against the reader: changed bits, a rule with no row, a row mode its rule refuses.
    for name, refused in rules.items():
        loose = {**rules, name: refused & ~0o020 | 0o002}
        if not table_findings(configuration, loose)[0]:
            bad.append(
                f"SELFTEST missed a reader rule {name} at {loose[name]:03o} the table does not state"
            )
    extra = {**rules, "spare_file": 0o007}
    if not table_findings(configuration, extra)[0]:
        bad.append("SELFTEST missed a reader rule with no row")
    looser = configuration.replace("| `0600` |", "| `0640` |", 1)
    if looser == configuration or not table_findings(looser, rules)[0]:
        bad.append("SELFTEST missed a secret row at 0640")
    return bad


def main() -> int:
    bad = removed() + rule_self_test(
        (ROOT / CONFIGURATION).read_text(), reader_rules((ROOT / READER).read_text())
    )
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

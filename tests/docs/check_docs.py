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
from typing import NamedTuple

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
        # Each schema entry: a key and its flag, or its own name where no flag names it.
        source.update(re.findall(r'\{"([a-z_]+)",\s*\{"(?:--|[a-z_]+")', (SRC / rel).read_text()))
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

# D179, D180: the configuration reference's File Permissions table is the one place the docs state a file's mode,
# `chmod` or ACL rule. The check holds two things.
#
# 1. The table against the readers. Each row that names a reader rule states that rule's mode bits as the reader
#    defines them (include/detent/config_trust_internal.hh); and, file by file, the rule each file follows is the
#    one its reader applies (READS names each call site in src/).
# 2. The rest of the docs against PATTERNS (D181), the one table of what the check refuses: each entry holds its
#    regex, its one-line description and its cases. On every page the check scans, headings included, outside
#    the table's section and the lines rule_exceptions.txt lists, a paragraph's lines are joined and matched
#    against each pattern; claim() is the list of descriptions, which the mechanism note repeats and every run
#    checks. The only other exceptions are the command lines RULE_LINES lists, whose files, modes and owners are
#    checked against their rows; a line the check cannot parse is refused.
#
# The check covers only the table's spellings. A sentence that states a rule in other words ("anyone in the
# detent group may look") is not caught: it is a review matter (D180).
CONFIGURATION = Path("site/src/content/docs/reference/configuration.md")
SECTION = "## File Permissions"
TABLE = "| File | Owner | Mode | Reader refuses |"
READER = Path("include/detent/config_trust_internal.hh")
EXCEPTIONS_FILE = Path(__file__).with_name("rule_exceptions.txt")
RULE_CONSTANT = re.compile(
    r"^inline constexpr mode_t (\w+) = (0[0-7]+);$", re.MULTILINE
)

# Which file follows which rule is each reader's call: (the table row's text, the file names a command line may
# use, the source file, the call whose captured argument is the rule). Every call of a rule in src/ is listed.
READS: tuple[tuple[str, str, str, str], ...] = (
    (
        "`detent-authority.json`",
        r"detent-authority\.json",
        "src/detent_authority/service_options.cc",
        r'read_private\("authority configuration",[^;]*?internal::(\w+)',
    ),
    (
        "`detent-relay.json`",
        r"detent-relay\.json",
        "src/detent_relay/configuration.cc",
        r"read_file\(configuration,\s*detent::internal::(\w+)",
    ),
    (
        "`detent-agent.json`",
        r"detent-agent\.json",
        "src/detent_cli/config.cc",
        r"read_private_configuration\(path,\s*detent::internal::(\w+)",
    ),
    (
        "`managed.json`",
        r"managed\.json",
        "src/detent_delivery/configuration.cc",
        r"read_private_configuration\(configuration,\s*detent::internal::(\w+)",
    ),
    (
        "authority's `secrets` file",
        r"authority-secrets\.json",
        "src/detent_authority/service_options.cc",
        r'read_private\("authority secrets",[^;]*?internal::(\w+)',
    ),
    (
        "relay's `secrets` file",
        r"relay-secrets\.json",
        "src/detent_relay/configuration.cc",
        r'read_file\(path\(field\(object, "secrets"\), base\),\s*detent::internal::(\w+)',
    ),
    (
        "(`private_key`)",
        r"authority-key\.pem",
        "src/detent_authority/service_options.cc",
        r'read_private\("authority TLS key",[^;]*?internal::(\w+)',
    ),
    (
        "(`private_key`)",
        r"relay-key\.pem",
        "src/detent_relay/configuration.cc",
        r"read_file\(private_key,\s*detent::internal::(\w+)",
    ),
    (
        "`producer.json`",
        r"producer\.json",
        "src/detent_agent/producer.hh",
        r"read_private_configuration\(path,\s*detent::internal::(\w+)",
    ),
)
Reads = list[tuple[str, str, str]]  # (row text, file-name pattern, rule)

MODE_WORDS = re.compile(
    r"\bmodes?\b|\bumask\b|\bpermissions?\b|\boctal\b|\bbits\b|\bperms?\b|(?<![\w-])-\w*m\b|-perm|--mode|\bmkdir\b",
    re.IGNORECASE,
)
READER_FILES = (
    r"\bsecrets\b|\bsecrets? files?\b|\bcredentials? files?\b|\bprivate[ _](?:keys?|configuration|config|files?)\b"
    r"|\bTLS (?:private )?keys?\b|\bkey files?\b|\.key\b|\b(?:configuration|config|main) files?\b"
)
UNITS = (
    r"(?!\s*(?:[KMGT]i?B|bytes?|ms|seconds?|minutes?|sessions?|records?|entries|generations?|bindings?"
    r"|connections?|retries|requests?|lines?|%)\b)"
)


# What may stand right before a bare mode: a preposition, a verb that sets or states one, a mode word, a colon.
LEAD = (
    r"(?:\b(?:at|to|be|is|are|as|of|for|use|uses|using|set|sets|keep|keeps|make|makes|on|read|write"
    r"|modes?|permissions?|perms?|bits|value|values):?|\.(?:json|key|pem)`?:)"
)


class Spelling(NamedTuple):
    """One thing the docs check refuses: its pattern, the claim the docs make for it, and its cases."""

    name: str
    regex: re.Pattern[str]
    scope: str  # "any" line; "context": the paragraph says mode or names a reader's file; "named": names one
    says: str  # one line, in words that trip no pattern: the header, the note and the self-test read it
    cases: tuple[
        str, ...
    ]  # refused outside the file-permissions table, accepted inside it
    skipped: tuple[
        tuple[str, str], ...
    ] = ()  # (sentence, why it is out of scope): passes everywhere


CASES_COMMANDS: tuple[str, ...] = (
    "Run `chmod g=r managed.json`.",
    "Run `chmod u+rw,g+r managed.json`.",
    "Run `chmod go=rw detent-relay.json`.",
    "```sh\nsudo chmod -R 640 /etc/detent/managed.json\n```",
    "Run `chmod 640 managed.json`.",
    'On macOS, run `chmod +a "deploy allow read" managed.json`.',
    "Run `setfacl --modify u:deploy:r managed.json`.",
    "Grant the deploy user read access to `managed.json` with `setfacl -m u:deploy:r`.",
    "```sh\nsudo chown 0:0 /etc/detent/managed.json\nsudo chmod 600 /etc/detent/managed.json\n```",
    "Do not run `chmod g+r managed.json`.",
    "Run `chmod 640 /etc/detent/authority-secrets.json`.",
    "Create `managed.json`. Then run `chmod 640` on it.",
    "Call `os.fchmod(fd, 0o640)` on `managed.json`.",
    "### chmod 640 managed.json",
    "Run `nfs4_setfacl -a A::deploy@localdomain:R managed.json`.",
    "Run `chacl u::rw-,g::---,o::---,u:deploy:r--,m::r-- managed.json`.",
    "Run `chmod` first.",
    "Run `setfacl` first.",
    "Run `getfacl` first.",
    "Run `fchmodat` on it.",
    "Run `os.chmod` on it.",
    "Run chmod(2) first.",
    "Run CHMOD first.",
    "Run `SETFACL -b` first.",
    "Run `setfacl -b` first.",
    "Run `chmod +a` on macOS.",
    "<!-- chmod 600 managed.json -->",
    "    chmod 600 managed.json",
    "~~~sh\nchmod 640 managed.json\n~~~",
    "---\ntitle: chmod 640\n---",
    "1. Run `chmod 640 managed.json`.",
)
CASES_OCTAL: tuple[str, ...] = (
    "The secrets file may be mode `0640`.",
    "Create `managed.json` as root with mode `0600`.",
    "Keep `managed.json` root-owned at `0600`.",
    "Keep `managed.json` at `0600`, not `0640`.",
    "A root-owned `0644` `detent-relay.json` is fine.",
    "Keep `managed.json` owned by the service account at `0600`.",
    "Detent refuses any group or other access on secrets files and TLS private keys (077) and group or other write on its main configuration files (022), D175; it has no service-group exception.",
    "Keep `managed.json` at 0640.",
    "Set `managed.json` to 0640, then restart the agent.",
    "The relay secrets file may be 0644.",
    "`managed.json` works at 0o640.",
    "### Keep `managed.json` at `0640`",
    "Set the permissions to 0640.",
    "Set the permissions to 0o640.",
    "Set the umask to 077.",
    "Lock the relay key down to 0600.",
    "Use 0640; the agent then starts.",
    "Use 0640: the agent then starts.",
    "Use 0640! It works.",
    "Is 0640 enough?",
    "The relay accepts its main file (0640) when root owns it.",
    'Set it to "0640".',
    "Set it to '0640'.",
    "`managed.json`=0600 works.",
    "Use 0640/0600 as needed.",
    "A 0640-mode main file is fine.",
    "Check with `find /etc/detent -perm -0044`.",
    "The state directory is 02750.",
    "Use 00640 on the key.",
    "Write it as 0O640.",
    "Write it as 0o0640.",
    "Write it as 0o600.",
    "Its permission bits are 0640 and 600.",
    "| `managed.json` | 0600 |",
    "- Keep it at 0640.",
    "> Keep it at 0640.",
)
CASES_FLAG: tuple[str, ...] = (
    "Mode `640` suits `managed.json`.",
    "```sh\nsudo install --mode=640 -o detent managed.json /etc/detent/\n```",
    "```sh\nsudo install -o 0 -g 0 -m 600 managed.json /etc/detent/\n```",
    "The unit sets mode:0640 on it.",
    "Use modes 640 and 600.",
    "Run `find /etc/detent -perm 644`.",
    "Run `mkdir -pm 700 /etc/detent`.",
    "Run `install -m640 managed.json /etc/detent/`.",
)
CASES_SYMBOLIC: tuple[str, ...] = (
    "Add `g+r` to `managed.json`.",
    "Set `managed.json` to `u=rw,g=r`.",
    "Give the group `g+r`.",
    "Give the group `go-w`.",
    "Give the key `+r`.",
    "Give the key `a+r`.",
    "Grant `o+r`.",
    "Use `ug+rw,o-rwx`.",
    "Clear the others with `go=`.",
    "Add `+t` to the directory.",
    "Add `o+t` to the directory.",
    "Use `a-w`.",
    "Use `g+rX`.",
    "Use `=rw`.",
    "Use u+r,g+r on the key.",
)
CASES_LS: tuple[str, ...] = (
    "`managed.json` may be `-rw-r-----`.",
    "`managed.json` may be `rw-r-----`.",
    "The key is `-rw-r--r--`.",
    "The key is `rw-r--r--`.",
    "`ls -le` shows `-rw-r-----+`.",
    "`ls -l@` shows `-rw-r-----@`.",
    "The directory is `drwxr-x---`.",
    "It shows rw-r-----.",
    "A setuid `-rwsr-xr-x` binary.",
    "rw-r--r-- on `managed.json`",
)
CASES_ACL: tuple[str, ...] = (
    "An ACL entry for the deploy user is fine on `managed.json`.",
    "On Linux, Detent accepts a read-only ACL entry on the daemons' settings.",
    "Detent checks `managed.json` at startup.\n\nOn macOS it also accepts an ACL that only denies.",
    "The relay's token file may carry an ACL.",
    "Add an ACE for the deploy user to `managed.json`.",
    "An ACL on the directory.",
    "An access control list on the directory.",
    "An acl entry on the key is refused.",
    "An Access Control List on the key.",
    "An access-control list on the key.",
    "The access control\nlist of the key.",
    "ACLs and ACEs are refused.",
    "### ACL",
)
CASES_NUMERAL: tuple[str, ...] = (
    "Keep `managed.json` at `640`.",
    "Keep `managed.json` at 640.",
    "Its mode bits may be 640 on `managed.json`.",
    "Set the mode to 640.",
    "Keep `managed.json`\nat 640.",
    "The mode of the key file is\n640.",
    "Set the permissions 640 on the key.",
    "The mode should read 640.",
    "Use 640 for `managed.json`.",
    "`managed.json`: 640",
    "Permissions: 640.",
    "The key's mode is 600.",
)
CASES_WHO: tuple[str, ...] = (
    "Everyone can read `managed.json`.",
    "Other users may read the relay secrets file.",
    "`managed.json` is readable by all.",
    "Anyone may write `detent-agent.json`.",
    "The detent group may write `detent-relay.json`.",
    "Make `managed.json` group-accessible.",
    "Make `managed.json` world-readable.",
    "Never make `managed.json` world-readable.",
    "The TLS key may be group-readable.",
)
SKIPPED_SYMBOLIC = (
    (
        "Remove `-w` from the key.",
        "a minus with no who is also the flag of curl and make, so it is no mode",
    ),
)
SKIPPED_NUMERAL = (
    (
        "The agent keeps 640 sessions for `managed.json`.",
        "a number followed by a unit or a count noun is a size, not a mode",
    ),
    (
        "`managed.json` needs 640.",
        "only the lead-in words of LEAD introduce a bare number; any other wording is a review matter (D180)",
    ),
)

# D181: the one table of what the check refuses. `claim()` is its documented list, and every run checks the
# mechanism note against it and each case against its own pattern.
PATTERNS: tuple[Spelling, ...] = (
    Spelling(
        "commands",
        re.compile(
            r"(?<![\w-])\w*chmod\w*|(?<![\w-])\w*facl\b|\bchacl\b", re.IGNORECASE
        ),
        "any",
        "the commands and calls that change a mode or a file's extra-user list, by any prefix or case",
        CASES_COMMANDS,
    ),
    Spelling(
        "octal",
        re.compile(
            r"(?<![\w./:+,$])(?<!\w-)0(?:[oO][0-7]{3,5}|[0-7]{2,4})(?!\w)(?![.,]\d)"
        ),
        "any",
        "an octal mode written with a leading zero or the letter o, of any length, before any punctuation",
        CASES_OCTAL,
    ),
    Spelling(
        "flag",
        re.compile(
            r"(?:\bmodes?\b|\bumask\b|(?<![\w-])-\w*m|--mode)[\s=:`]*[0-7]{3,4}\b|-perm[\s=:`]*[-/+]?[0-7]{3,4}\b",
            re.IGNORECASE,
        ),
        "any",
        "a number after the word mode or umask, or after a mode flag such as the one of find or install",
        CASES_FLAG,
    ),
    Spelling(
        "symbolic",
        re.compile(
            r"(?<![\w+-])(?:[ugoa]*[+=][rwxXst]{1,4}|[ugoa]+[-+=][rwxXst]{0,4})(?:,[ugoa]*[-+=][rwxXst]{0,4})*(?![\w-])"
        ),
        "any",
        "a symbolic mode: who, an operator and the bits, or the operator and bits alone after a plus or equals sign",
        CASES_SYMBOLIC,
        SKIPPED_SYMBOLIC,
    ),
    Spelling(
        "ls",
        re.compile(
            r"(?<![\w-])(?=[dl]|-*[rwxsStT])[-dl]?[r-][w-][xsS-][r-][w-][xsS-][r-][w-][xtT-](?![\w-])"
        ),
        "any",
        "a listing's permission string, with or without its type letter",
        CASES_LS,
    ),
    Spelling(
        "acl",
        re.compile(
            r"\bacls?\b|\bACEs?\b|\baccess[\s-]+control[\s-]+(?:list|entry|entries)",
            re.IGNORECASE,
        ),
        "any",
        "the words for an extra-user list or its entries, in any case or hyphenation and across a line break",
        CASES_ACL,
    ),
    Spelling(
        "numeral",
        re.compile(rf"{LEAD}\s*`?[0-7]{{3,4}}(?!\w)(?![.,]\d){UNITS}", re.IGNORECASE),
        "context",
        "a bare three- or four-digit octal number, not followed by a unit, in a paragraph about modes or naming a reader's file",
        CASES_NUMERAL,
        SKIPPED_NUMERAL,
    ),
    Spelling(
        "who",
        re.compile(
            r"(?<!\w)(?:un)?(?:readable|writ(?:e)?able|accessible)|\baccess(?:es|ed)?\b"
            r"|\b(?:may|can|cannot|can't|must|could|should)\s+(?:not\s+|also\s+|only\s+)?(?:read|write|open|access)\b",
            re.IGNORECASE,
        ),
        "named",
        "the wording that says who is allowed to use a file, in a paragraph that names a main, secrets or key file",
        CASES_WHO,
    ),
)
RULE_CASES = tuple(case for p in PATTERNS for case in p.cases)


def claim() -> list[str]:
    """The documented list of what the check refuses, from PATTERNS."""
    return [p.says for p in PATTERNS]


MODE_CELL = re.compile(r"`(0[0-7]{3})`")
FILE_TOKEN = re.compile(r"[\w./-]+\.(?:json|key|pem)\b")

# Command lines a page must run as written (the quickstarts and the service setup execute them). Each line's
# files, modes and owners are checked against the table rows its file names match.
RULE_LINES: tuple[tuple[str, str, str], ...] = (
    (
        "QUICKSTART.md",
        "chmod 600 detent-authority.json authority-secrets.json",
        "the authority refuses a secrets file at the umask's mode",
    ),
    (
        "QUICKSTART.md",
        "chmod 600 managed.json",
        "the agent refuses managed.json at the umask's mode",
    ),
    (
        "site/src/content/docs/quickstart.md",
        "chmod 600 detent-authority.json authority-secrets.json",
        "the e2e run starts the authority from these files",
    ),
    (
        "site/src/content/docs/quickstart.md",
        "chmod 600 managed.json",
        "the e2e run starts the agent from this file",
    ),
    (
        "site/src/content/docs/quickstart.md",
        "chmod 600 certs/authority-key.pem",
        "the e2e run starts the authority with this key",
    ),
    (
        "site/src/content/docs/guides/durable-authority.md",
        "chmod 600 detent-authority.json authority-secrets.json",
        "the guide's authority starts from these files",
    ),
    (
        "site/src/content/docs/operations/services.md",
        "sudo install -m 0640 -o root -g detent detent-authority.json /etc/detent/",
        "the packaged unit reads it as the service account",
    ),
    (
        "site/src/content/docs/operations/services.md",
        "sudo install -m 0600 -o detent -g detent authority-secrets.json /etc/detent/",
        "the packaged unit reads it as the service account",
    ),
)


class Row(NamedTuple):
    files: str
    owner: str
    modes: frozenset[int]
    rule: str | None
    bits: int


class Context(NamedTuple):
    """What the checks compare a page against."""

    names: re.Pattern[str]
    rules: dict[str, int]
    rows: list[Row]
    reads: Reads
    exceptions: frozenset[tuple[str, str]]


def reader_rules(header: str) -> dict[str, int]:
    """The mode bits each reader rule refuses, from config_trust_internal.hh."""
    return {name: int(bits, 8) for name, bits in RULE_CONSTANT.findall(header)}


def reader_reads(root: Path) -> tuple[Reads, list[str]]:
    """The rule each file's reader applies, read from the call sites in src/; every call must be listed."""
    found: Reads = []
    bad: list[str] = []
    for row, names, source, call in READS:
        match = re.search(call, (root / source).read_text(), re.DOTALL)
        if match:
            found.append((row, names, match[1]))
        else:
            bad.append(f"{source}: no call matching {call!r} for the row {row}")
    calls = sum(
        len(re.findall(r"internal::(?:main_file|secret_file)\b", text))
        for text in all_source().values()
    )
    if calls != len(READS):
        bad.append(
            f"src: {calls} reads of a private file's rule, READS names {len(READS)}"
        )
    return found, bad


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


def table_rows(text: str) -> tuple[list[Row], list[str]]:
    """The File Permissions table's rows, and what is wrong with its shape."""
    first, last = section_lines(text)
    rows = [
        line for line in text.splitlines()[first : last - 1] if line.startswith("|")
    ]
    if not rows or rows[0] != TABLE:
        return [], [f"{CONFIGURATION}: no {SECTION!r} table with the header {TABLE}"]
    found: list[Row] = []
    bad: list[str] = []
    for row in rows[2:]:
        cells = [cell.strip() for cell in row.strip("|").split("|")]
        if len(cells) != 4:
            bad.append(f"{CONFIGURATION}: {row}: not four cells")
            continue
        rule = re.fullmatch(r"`(\w+)`: `(0?[0-7]{3})`.*", cells[3])
        modes = frozenset(int(mode, 8) for mode in MODE_CELL.findall(cells[2]))
        found.append(
            Row(
                cells[0],
                cells[1],
                modes,
                rule[1] if rule else None,
                int(rule[2], 8) if rule else 0,
            )
        )
    return found, bad


def table_findings(text: str, rules: dict[str, int], reads: Reads) -> list[str]:
    """The table against the readers: each named rule's bits, every rule named, no row mode it refuses, and each
    file on the row of the rule its reader applies."""
    rows, bad = table_rows(text)
    named: set[str] = set()
    for row in rows:
        if row.rule is None:
            continue
        if row.rule not in rules:
            bad.append(f"{CONFIGURATION}: {row.files}: {row.rule} is no reader rule")
        elif row.bits != rules[row.rule]:
            bad.append(
                f"{CONFIGURATION}: {row.files}: {row.rule} refuses {rules[row.rule]:03o}, the table says {row.bits:03o}"
            )
        named.add(row.rule)
        bad += [
            f"{CONFIGURATION}: {row.files}: mode {mode:04o}, which {row.rule} refuses"
            for mode in sorted(row.modes)
            if mode & rules.get(row.rule, row.bits)
        ]
    bad += [
        f"{CONFIGURATION}: the reader rule {name} has no row"
        for name in rules
        if name not in named
    ]
    covered: set[int] = set()
    for needle, _, rule in reads:
        hits = [i for i, row in enumerate(rows) if needle in row.files]
        if not hits:
            bad.append(
                f"{CONFIGURATION}: no row names {needle}, which a reader applies {rule} to"
            )
        covered.update(hits)
        bad += [
            f"{CONFIGURATION}: {rows[i].files}: the table gives it {rows[i].rule}, its reader applies {rule}"
            for i in hits
            if rows[i].rule != rule
        ]
    bad += [
        f"{CONFIGURATION}: {row.files}: a rule {row.rule} no reader in READS applies"
        for i, row in enumerate(rows)
        if row.rule and i not in covered
    ]
    return bad


def parse_line(line: str) -> tuple[list[str], str | None, str | None, list[str]]:
    """A listed command line as `chmod MODE FILE...` or `install -m MODE [-o OWNER] [-g GROUP] FILE... DIR/`:
    what it names that the check cannot parse, its mode, its owner and its files."""
    tokens = line.split()
    if tokens[:1] == ["sudo"]:
        tokens = tokens[1:]
    command, args = (tokens[0] if tokens else ""), tokens[1:]
    bad: list[str] = []
    mode: str | None = None
    owner: str | None = None
    files: list[str] = []
    if command not in ("chmod", "install"):
        bad.append(f"command {command!r} is not chmod or install")
    values: dict[str, str] = {}
    flag = None
    for arg in args:
        if flag:
            values[flag], flag = arg, None
        elif command == "install" and arg in ("-m", "-o", "-g"):
            flag = arg
        elif arg.startswith("-"):
            bad.append(f"flag {arg!r} is not one it parses")
        elif command == "chmod" and mode is None:
            mode = arg
        elif FILE_TOKEN.fullmatch(arg) or (command == "install" and arg.endswith("/")):
            files.append(arg)
        else:
            bad.append(f"argument {arg!r} is not one it parses")
    if flag:
        bad.append(f"flag {flag!r} has no value")
    if command == "install":
        mode, owner = values.get("-m"), values.get("-o")
    if mode is None:
        bad.append("states no mode")
    elif not re.fullmatch(r"0?[0-7]{3,4}", mode):
        bad.append(f"mode {mode!r} is not an octal number")
        mode = None
    return bad, mode, owner, files


def line_findings(line: str, ctx: Context) -> list[str]:
    """A command line the docs run: each file it names takes the rules of the row its reader's file matches, its
    mode and owner must be ones that row states, and anything it cannot parse is refused."""
    bad, mode, owner, files = parse_line(line)
    entries: Reads = []
    for name in (
        path.rsplit("/", 1)[-1] for path in files if FILE_TOKEN.fullmatch(path)
    ):
        hit = [read for read in ctx.reads if re.fullmatch(read[1], name)]
        if hit:
            entries += hit
        else:
            bad.append(f"names {name}, which no table row gives a reader rule")
    if not entries and not bad:
        bad.append("names no file with a reader rule")
    for needle, _, rule in entries:
        row = next((row for row in ctx.rows if needle in row.files), None)
        if row is None:
            bad.append(f"no row names {needle}")
            continue
        if mode is not None:
            value = int(mode, 8)
            if value & ctx.rules.get(rule, 0o777):
                bad.append(f"mode {mode}, which {rule} refuses")
            elif value not in row.modes:
                bad.append(f"mode {mode}, which the row of {needle} does not state")
        if owner:
            who = "root" if owner in ("root", "0") else "service account"
            if who not in row.owner:
                bad.append(f"owner {owner}, which the row of {needle} does not state")
    return list(dict.fromkeys(bad))


def paragraphs(text: str) -> list[tuple[int, list[tuple[int, str]]]]:
    """Each paragraph, heading, list item, table row and code block of a page, as its numbered lines."""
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
        elif not stripped:
            flush()
        elif stripped.startswith(("#", "|")) or re.match(r"(\d+\.|[-*])\s", stripped):
            flush()
            current.append((number, stripped))
            if stripped.startswith(("#", "|")):
                flush()
        else:
            current.append((number, stripped))
    flush()
    return found


def spelling(line: str, named: bool) -> str | None:
    """What the first pattern that applies to one line matches on it, or None."""
    for pattern in PATTERNS:
        if pattern.scope == "named" and not named:
            continue
        if pattern.scope == "context" and not (named or MODE_WORDS.search(line)):
            continue
        if match := pattern.regex.search(line):
            return match[0]
    return None


def rule_hits(page: str, text: str, ctx: Context) -> list[tuple[int, Spelling, str]]:
    """Each line of a page outside the table that PATTERNS refuses, as (line, pattern, what matched): a
    paragraph's lines are joined, so a phrase wrapped across two lines is one match, reported at its first line."""
    first, last = section_lines(text) if page == str(CONFIGURATION) else (0, 0)
    skip = {line for where, line, _ in RULE_LINES if where == page} | {
        line for where, line in ctx.exceptions if where == page
    }
    found: list[tuple[int, Spelling, str]] = []
    for _, lines in paragraphs(text):
        lines = [(n, line) for n, line in lines if not first <= n < last]
        whole = " ".join(line for _, line in lines)
        named = bool(ctx.names.search(whole))
        about = named or bool(MODE_WORDS.search(whole))
        free = [(n, line) for n, line in lines if line not in skip]
        joined = " ".join(line for _, line in free)
        starts = [
            len(" ".join(line for _, line in free[:i])) + bool(i)
            for i in range(len(free))
        ]
        for pattern in PATTERNS:
            if (
                pattern.scope == "named"
                and not named
                or pattern.scope == "context"
                and not about
            ):
                continue
            for match in pattern.regex.finditer(joined):
                at = max(i for i, start in enumerate(starts) if start <= match.start())
                found.append((free[at][0], pattern, match[0]))
    return found


def rule_findings(page: str, text: str, ctx: Context) -> list[tuple[int, str]]:
    """Each line of a page outside the table that states a mode, `chmod` or ACL rule, or an access rule for a
    reader's file, and each listed command line that its rows refuse."""
    listed = {line for where, line, _ in RULE_LINES if where == page}
    bad: list[tuple[int, str]] = []
    for _, lines in paragraphs(text):
        bad += [
            (number, what)
            for number, line in lines
            if line in listed
            for what in line_findings(line, ctx)
        ]
    seen: set[int] = set()
    for number, pattern, found in sorted(
        rule_hits(page, text, ctx), key=lambda hit: hit[0]
    ):
        if number in seen:
            continue
        seen.add(number)
        where = " for a main, secrets or key file" if pattern.scope == "named" else ""
        bad.append((number, f"{found!r}{where} outside the file-permissions table"))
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


def load_rule_exceptions() -> tuple[frozenset[tuple[str, str]], list[str]]:
    """The lines exempt from the listed spellings: `PAGE<TAB>exact line<TAB>reason`, one per line."""
    listed: set[tuple[str, str]] = set()
    bad: list[str] = []
    for number, line in enumerate(EXCEPTIONS_FILE.read_text().splitlines(), 1):
        if not line.strip() or line.startswith("#"):
            continue
        parts = line.split("\t")
        if len(parts) != 3 or not all(part.strip() for part in parts):
            bad.append(
                f"{EXCEPTIONS_FILE.name}:{number}: expected 'PAGE<TAB>line<TAB>reason'"
            )
        else:
            listed.add((parts[0], parts[1]))
    return frozenset(listed), bad


def context(configuration: str, rules: dict[str, int], reads: Reads) -> Context:
    exceptions, _ = load_rule_exceptions()
    return Context(
        file_names(configuration),
        rules,
        table_rows(configuration)[0],
        reads,
        exceptions,
    )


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
    reads, unread = reader_reads(ROOT)
    bad += unread + table_findings(configuration, rules, reads)
    bad += note_findings((ROOT / NOTE).read_text(), claim())
    ctx = context(configuration, rules, reads)
    bad += load_rule_exceptions()[1]
    for page in pages:
        relative = str(page.relative_to(ROOT))
        bad += [
            f"{relative}:{number}: {what}"
            for number, what in rule_findings(relative, page.read_text(), ctx)
        ]
    # The checker's own workflow: a DETENT_DOCS_ROOT tree (tests/docs/mutants.py) holds only the pages.
    bad += workflow_findings(
        (Path(__file__).resolve().parents[2] / WORKFLOW).read_text(),
        [str(page.relative_to(ROOT)) for page in pages],
    )
    texts = {
        str(page.relative_to(ROOT)): [
            line.strip() for line in page.read_text().splitlines()
        ]
        for page in pages
    }
    bad += [
        f"{where}: listed in {origin} but not on the page: {line!r}"
        for origin, listed in (
            ("RULE_LINES", [(where, line) for where, line, _ in RULE_LINES]),
            ("rule_exceptions.txt", sorted(ctx.exceptions)),
        )
        for where, line in listed
        if line not in texts.get(where, [])
    ]
    return bad


# Headings of the table's own level end its section, so these are refused outside it and have no place inside.
HEADING_CASES = (
    "## Keep `managed.json` at `0640`",
    "## Set the mode to 640",
    "# chmod 640 managed.json",
)
# Command lines the docs must not run: a rule, a mode, an owner or a file the table does not state.
LINE_CASES = (
    "chmod 644 managed.json",
    "chmod 640 detent-agent.json",
    "chmod 644 detent-relay.json authority-secrets.json",
    "sudo install -m 0640 -o root -g detent managed.json /etc/detent/",
    "sudo install -m 0600 -o root managed.json /etc/detent/",
    "chmod 600 notes.json",
    "chmod 600",
    # F17: a mode, owner or flag the check cannot parse is refused.
    "chmod g+r managed.json",
    "chmod u=rw,g=r managed.json",
    "chmod -R 600 managed.json",
    "chmod 0o600 managed.json",
    "sudo install -m640 -o detent managed.json /etc/detent/",
    "sudo install -m 0600 --owner=root managed.json /etc/detent/",
    "sudo install --mode=0600 -o detent managed.json /etc/detent/",
    "sudo install -m 0600 -o detent -g managed.json /etc/detent/",
    "sudo install -o detent managed.json /etc/detent/",
    "sudo install -m 0600 -o detent managed.json /etc/detent/ --verbose",
    "setfacl -m u:root:r managed.json",
)
# Sentences that name a reader's file and state no rule: each passes everywhere.
PLAIN_CASES = (
    "Detent reads `detent-agent.json` as a regular, single-link file.",
    "The relay's `secrets` field names the file that holds its upstream token.",
    "See [file permissions](/Detent/reference/configuration/#file-permissions) for `managed.json`.",
    "Restart the agent after editing `managed.json`.",
    "Version 0.640 of the client reads `managed.json`.",
    "The agent keeps 1,024 sessions and 500 records for `managed.json`.",
    "Run `curl -s` against the health endpoint.",
    "Run `ls -l` on the directory.",
    "Run `tar -x` and `curl -w` on the file.",
    "Run `curl -sS -o out.json -w '%{http_code}'`.",
    "Run `curl -so /dev/null` first.",
    "Run `tar -xzf detent.tar.gz`.",
    "Run `ls -la`.",
    "Run `grep -rw detent`.",
    "Run `rsync -av src/ dst/`.",
    "Run `cp -a src dst`.",
    "Run `sed -i -e s/a/b/ file`.",
    "Run `gcc -o detent main.cc`, `make -j4`, `ctest -j 4`, `nice -n 19`.",
    "Run `python3 -m venv .venv`.",
    "Run `docker run -p 8080:8080 detent`.",
    "Run `ssh -p 2222 host`.",
    "Detent 0.6.40 adds a flag; version 1.0.640 too; v0.640 as well.",
    "Listen on `[::1]:8080` or `0.0.0.0:8318`.",
    "Released 2026-01-07 at 12:00 +0700.",
    "It keeps 1,000 records and 1.000 ratios.",
    "See commit `a0640b2`.",
    "HTTP 404 on `/agents`.",
    "The ACME directory and race-free spaces.",
    "Run `dd bs=4k count=640`.",
)


def rule_self_test(
    configuration: str, rules: dict[str, int], reads: Reads
) -> list[str]:
    """Each case outside the table must be refused and inside it must pass; a table or a reader that disagrees
    with the other, or a command line its rows refuse, must be refused."""
    ctx = context(configuration, rules, reads)
    _, last = section_lines(configuration)
    lines = configuration.splitlines()
    probe = "site/src/content/docs/probe.md"

    def inside(case: str) -> str:
        return "\n".join([*lines[: last - 1], "", case, "", *lines[last - 1 :]])

    bad = [
        f"SELFTEST missed outside the table: {case!r}"
        for case in HEADING_CASES
        if not rule_findings(probe, case, ctx)
    ]
    for pattern in PATTERNS:
        bad += [
            f"SELFTEST {pattern.name} missed outside the table: {case!r}"
            for case in pattern.cases
            if pattern.name
            not in {hit.name for _, hit, _ in rule_hits(probe, case, ctx)}
        ]
        bad += [
            f"SELFTEST {pattern.name} refused an out-of-scope sentence ({why}): {case!r}"
            for case, why in pattern.skipped
            if rule_findings(probe, case, ctx)
        ]
    alone = [w for _, w in rule_findings(str(CONFIGURATION), configuration, ctx)]
    bad += [
        f"SELFTEST refused inside the table: {case!r}"
        for case in RULE_CASES + PLAIN_CASES
        if [w for _, w in rule_findings(str(CONFIGURATION), inside(case), ctx)] != alone
    ]
    bad += [
        f"SELFTEST refused a plain sentence: {case!r}"
        for case in PLAIN_CASES
        if rule_findings(probe, case, ctx)
    ]
    # A listed command line is checked against the rows its file names match.
    bad += [
        f"SELFTEST accepted a command line its rows refuse: {case!r}"
        for case in LINE_CASES
        if not line_findings(case, ctx)
    ]
    bad += [
        f"SELFTEST refused a listed command line: {line!r}: {what}"
        for _, line, _ in RULE_LINES
        for what in line_findings(line, ctx)
    ]
    # The note's list: a dropped, reworded or reordered line is refused.
    says = claim()
    note = (
        "<!-- spellings -->\n"
        + "\n".join(f"- {line}" for line in says)
        + "\n<!-- /spellings -->"
    )
    if note_findings(note, says):
        bad.append("SELFTEST refused a note list that matches PATTERNS")
    for changed in (says[1:], says[::-1], [*says[:-1], says[-1] + " "], list[str]()):
        if not note_findings(note, changed):
            bad.append(
                f"SELFTEST accepted a note list that differs from PATTERNS: {changed!r}"
            )
    # The table against the readers: changed bits, a rule with no row, a row mode its rule refuses.
    for name, refused in rules.items():
        loose = {**rules, name: refused & ~0o020 | 0o002}
        if not table_findings(configuration, loose, reads):
            bad.append(
                f"SELFTEST missed a reader rule {name} at {loose[name]:03o} the table does not state"
            )
    if not table_findings(configuration, {**rules, "spare_file": 0o007}, reads):
        bad.append("SELFTEST missed a reader rule with no row")
    looser = configuration.replace("| `0600` |", "| `0640` |", 1)
    if looser == configuration or not table_findings(looser, rules, reads):
        bad.append("SELFTEST missed a secret row at 0640")
    # Which file follows which rule: each file moved to the other rule's row, in the table and in the reader.
    for needle, _, rule in reads:
        other = "main_file" if rule == "secret_file" else "secret_file"
        swapped = [(n, f, other if n == needle else r) for n, f, r in reads]
        if not table_findings(configuration, rules, swapped):
            bad.append(f"SELFTEST missed a reader that gives {needle} {other}")
    return bad


NOTE = Path("docs/mechanisms/server-composition.md")
NOTE_LIST = re.compile(r"<!-- spellings -->\n(.*?)\n<!-- /spellings -->", re.DOTALL)


def note_findings(note: str, says: list[str]) -> list[str]:
    """The mechanism note's list of refused spellings against PATTERNS: the same lines in the same order."""
    block = NOTE_LIST.search(note)
    if not block:
        return [f"{NOTE}: no list between <!-- spellings --> and <!-- /spellings -->"]
    listed = [line.removeprefix("- ") for line in block[1].splitlines()]
    return [
        f"{NOTE}: the list of spellings differs from PATTERNS: {listed!r} against {says!r}"
    ] * (listed != says)


def main() -> int:
    configuration = (ROOT / CONFIGURATION).read_text()
    rules = reader_rules((ROOT / READER).read_text())
    bad = removed() + rule_self_test(configuration, rules, reader_reads(ROOT)[0])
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

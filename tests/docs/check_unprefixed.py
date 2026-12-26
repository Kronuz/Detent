"""Fails on any /v1 or /v2 HTTP path (literal or built from pieces), X-Detent-Session-Version header or session `version` field.

`--self-test` runs the rules over FIXTURES, which must each be refused.
"""

from __future__ import annotations

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SKIP = (
    "site/package-lock.json",
    "tests/docs/check_unprefixed.py",
    "tests/release/services/checks_test.sh",  # its fixtures hold the split prefixes check_routes.sh must flag
    "tests/detent_authority/test_service_mutant_prefix_alias.patch",  # the mutant adds the prefix back
)
SESSION_KEYS = r"(profile|session|wait_ms)"
# Test lines that assert the removed prefix or version field is refused (exact text, per file).
REMOVED = 'const std::string removed = ",\\"version\\":2";'
EXEMPT = {
    "tests/detent_authority/test_service.cc": (
        'for (const char *prefix : {"/v1", "/v2"}) {',
    ),
    "tests/detent_authority/test_frames_service.cc": (REMOVED,),
    "tests/detent_delivery/test_session_request.cc": (
        REMOVED + " // the field no session body carries",
    ),
    "tests/detent_relay/test_relay_service.py": ('for prefix in ("/v1", "/v2"):',),
}
QUOTE = r"""\\?["']"""  # a quote, possibly backslash-escaped
RULES = (
    # `.cmake/api/v1/` is CMake's file API and `c++/v1/` libc++'s include directory, not HTTP paths.
    ("versioned path", re.compile(r"(?<!api)(?<!c\+\+)/v[12]/")),
    # A string piece that starts with the prefix ("/v2", "/v1/x") or builds it ("/v" + n, f"/v{n}").
    (
        "versioned path piece",
        re.compile(QUOTE + r"/v[12]" + QUOTE + r"|" + QUOTE + r"/v[12]/"),
    ),
    ("versioned path built", re.compile(QUOTE + r"/v" + QUOTE + r"|/v\{|/v%")),
    ("session version header", re.compile(r"X-Detent-Session-Version", re.IGNORECASE)),
    (
        "session version field",
        re.compile(r'\?"version\?"\s*:\s*\d+\s*,\s*\?"' + SESSION_KEYS + r'\?"'),
    ),
    (
        "session version field",
        re.compile(r'\?"(session|wait_ms)\?"\s*:\s*[^,{}]*,\s*\?"version\?"\s*:'),
    ),
)
# A `version` key (JSON, Key("version"), version=N) with a session-body key within WINDOW characters.
VERSION_KEY = re.compile(
    QUOTE
    + r"version"
    + QUOTE
    + r"\s*:\s*\d|Key\(\s*\"version\"\s*\)|\bversion\s*=\s*\d"
)
SESSION_KEY = re.compile(
    r"""[\\"']?\b(?:session|profile|wait_ms|coding)\b\\?["']?\s*(?::|=|\))"""
)
WINDOW = 160


def scan(name: str, text: str) -> list[str]:
    lines = text.splitlines()
    exempt = EXEMPT.get(name, ())
    hits: dict[int, str] = {}
    for label, rule in RULES:
        for match in rule.finditer(text):
            line = text.count("\n", 0, match.start()) + 1
            if lines[line - 1].strip() not in exempt:
                hits.setdefault(line, label)
    for match in VERSION_KEY.finditer(text):
        around = text[max(0, match.start() - WINDOW) : match.end() + WINDOW]
        line = text.count("\n", 0, match.start()) + 1
        if SESSION_KEY.search(around) and lines[line - 1].strip() not in exempt:
            hits.setdefault(line, "session version key")
    return [
        f"{name}:{n}: {label}: {lines[n - 1].strip()[:140]}"
        for n, label in sorted(hits.items())
    ]


# The twelve spellings of an unprefixed API path from the api-unprefixed review's probe.
FIXTURES = {
    "literal.cc": 'auto p = "/v2/read";',
    "header_lower.py": 'h = "x-detent-session-version"',
    "joined_constant.cc": 'constexpr auto kPrefix = "/v2";\nauto p = std::string(kPrefix) + "/read";',
    "joined_inline.cc": 'auto p = std::string("/v1") + "/health";',
    "fstring.py": 'version = 2\npath = f"/v{version}/read"',
    "format.cc": 'auto p = "/v" + std::to_string(2) + "/read";',
    "py_join.py": 'PREFIX = "/v2"\npath = PREFIX + "/distribution/session/open"',
    "py_single_quote.py": "body = {'version': 2, 'session': sid}",
    "json_version_first_coding.py": 'body = {"version": 2, "coding": "raw", "profile": 1}',
    "json_version_last.py": 'body = {"profile": 1, "coding": "raw", "namespaces": [["a"]], "version": 2}',
    "cc_key_writer.cc": 'w.Key("version"); w.Uint(2); w.Key("session");',
    "py_kwarg.py": "body = dict(version=2, session=sid)",
}


def tracked(root: Path) -> list[str]:
    out = subprocess.run(
        ["git", "-C", str(root), "ls-files", "-z"], capture_output=True, check=True
    )
    return [
        n
        for n in out.stdout.decode().split("\0")
        if n and not n.startswith(".campaign/") and n not in SKIP
    ]


def self_test() -> int:
    missed = [name for name, text in FIXTURES.items() if not scan(name, text)]
    for name in missed:
        print(f"MISSED {name}")
    print(f"{len(FIXTURES) - len(missed)} of {len(FIXTURES)} fixtures refused")
    return 1 if missed else 0


def main() -> int:
    if self_test():
        return 1
    root = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT
    found = 0
    for name in tracked(root):
        try:
            text = (root / name).read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError):
            continue
        for hit in scan(name, text):
            print(hit)
            found += 1
    print(f"{found} match(es)")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())

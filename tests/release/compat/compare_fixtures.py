#!/usr/bin/env python3
"""Compares two releases' fixtures by value (tests/release/compat/README.md).

    compare_fixtures.py state EXPECTED ACTUAL [--sections a,b]
    compare_fixtures.py transcript RECORDED REPLAYED
    compare_fixtures.py consumer STATE CONSUMER_OUTPUT
    compare_fixtures.py sets FIXTURES REGENERATED   (two runs' sets: ids mapped)
    compare_fixtures.py written STATE STORE         (STATE's agent store after one more publication)

Prints one FAIL line per difference and one PASS line per section or exchange that matches; exits 1
on any FAIL. Everything is compared exactly except the fields VOLATILE names, each with its reason.
Also the decoders transcript.py loads: DTMIRR01 layout tables and DTDIST01 fragments.
"""

from __future__ import annotations

import base64
import hashlib
import json
import re
import struct
import sys
from typing import Any

# The one list of what a comparison masks, and why. (kind, route or "*", field).
# Random ids are mapped, never masked: a namespace incarnation (per authority directory) from the
# layouts answers, a session id from the session open, between two runs the authority identity, and
# a /transactions body's SHA-256 (a /result digest); every recorded request, header, file name, file
# byte and frame payload is compared with them substituted.
VOLATILE: list[tuple[str, str, str, str]] = [
    ("health", "/health", "*", "/health freezes its status and field names, not its values (D3)"),
    ("layouts", "*", "digest", "a history file's SHA-256 covers its incarnation"),
    ("frames", "/distribution/session/next", "update", "a fragment's update identity is random"),
]


def masked(kind: str, route: str, field: str) -> bool:
    return any(k == kind and r in ("*", route) and f in ("*", field) for k, r, f, _ in VOLATILE)


class Reader:
    """Little-endian reads over one DTMIRR01 table."""

    def __init__(self, data: bytes, at: int) -> None:
        self.data = data
        self.at = at

    def integer(self, width: int) -> int:
        if len(self.data) - self.at < width:
            raise ValueError("truncated")
        value = int.from_bytes(self.data[self.at : self.at + width], "little")
        self.at += width
        return value

    def raw(self, size: int) -> bytes:
        if len(self.data) - self.at < size:
            raise ValueError("truncated")
        value = self.data[self.at : self.at + size]
        self.at += size
        return value


def decode_layouts(data: bytes) -> dict[str, Any]:
    """A DTMIRR01 table (src/detent_relay/layout.cc) as plain values; raises ValueError."""
    if len(data) < 12 or data[:8] != b"DTMIRR01":
        raise ValueError("not a DTMIRR01 table")
    r = Reader(data, 8)
    layout = r.integer(4)
    if layout != 1:
        return {"layout": layout}
    if hashlib.sha256(data[:-32]).digest() != data[-32:]:
        raise ValueError("DTMIRR01 digest")
    r = Reader(data[:-32], 12)
    count = r.integer(4)
    table: dict[str, Any] = {"layout": layout, "sequence": r.integer(8), "seal": r.integer(8), "entries": []}
    for _ in range(count):
        entry: dict[str, Any] = {"name": r.raw(r.integer(1)).decode()}
        entry["incarnation"] = r.raw(16).hex()
        entry["seal"] = r.integer(8)
        entry["ordinal"] = r.integer(8)
        entry["cut"] = r.integer(8)
        entry["policy"] = r.raw(r.integer(4)).hex()
        files = []
        for _ in range(r.integer(4)):
            kind = r.integer(1)
            first, last, size = r.integer(8), r.integer(8), r.integer(8)
            digest = r.raw(32).hex()
            name = r.raw(r.integer(1)).decode()
            files.append({"kind": kind, "first": first, "last": last, "size": size, "digest": digest, "name": name})
        entry["files"] = files
        table["entries"].append(entry)
    if r.at != len(r.data):
        raise ValueError("DTMIRR01 trailing bytes")
    return table


def decode_fragments(data: bytes) -> list[dict[str, Any]]:
    """DTDIST01 fragments (docs/DISTRIBUTION_ARCHITECTURE.md, big-endian 96-byte headers)."""
    out = []
    at = 0
    while at < len(data):
        header = data[at : at + 96]
        if len(header) < 96 or header[:8] != b"DTDIST01":
            raise ValueError(f"DTDIST01 header at {at}")
        version, kind = header[8], header[9]
        (flags, encoded, decoded, reserved) = struct.unpack(">HIII", header[10:24])
        update = header[24:40].hex()
        offset, total, reserved2 = struct.unpack(">QQQ", header[40:64])
        payload = data[at + 96 : at + 96 + encoded]
        if len(payload) != encoded:
            raise ValueError("DTDIST01 truncated payload")
        checksum = hashlib.sha256(header[:64] + payload).digest() == header[64:96]
        out.append(
            {
                "version": version,
                "kind": kind,
                "flags": flags,
                "encoded": encoded,
                "decoded": decoded,
                "reserved": reserved | reserved2,
                "update": update,
                "offset": offset,
                "total": total,
                "checksum": checksum,
                "payload": payload.hex(),
            }
        )
        at += 96 + encoded
    return out


def decode_store_table(data: bytes) -> dict[str, Any]:
    """The agent store's `selected` (DTTABLE1 layout 4, docs/LOCAL_IMAGE_FORMAT.md, big-endian) as
    plain values, its table digest and page digests checked; raises ValueError."""
    if len(data) < 12 or data[:8] != b"DTTABLE1":
        raise ValueError("not a DTTABLE1 table")
    layout = int.from_bytes(data[8:12], "big")
    if layout != 4:
        return {"layout": layout}
    if len(data) < 72 + 32 or any(data[68:72]):
        raise ValueError("DTTABLE1 header")

    def big(at: int, width: int) -> int:
        return int.from_bytes(data[at : at + width], "big")

    count, pages = big(12, 4), big(60, 4)
    table: dict[str, Any] = {
        "layout": layout,
        "count": count,
        "sequence": big(16, 8),
        "directory": {"cluster": data[24:40].hex(), "position": big(40, 8)},
        "profile": {"semantic_id": big(48, 4), "required_capabilities": big(52, 8)},
        "pages": pages,
        "slots": big(64, 4),
        "entries": [],
    }
    at, digests = 72, []
    for _ in range(pages):
        digests.append(data[at : at + 32])
        at += 33 + data[at + 32]
    if hashlib.sha256(data[:at]).digest() != data[at : at + 32]:
        raise ValueError("DTTABLE1 table digest")
    page_at = at + 32
    for k, page_digest in enumerate(digests):
        end = page_at + 4096 if k + 1 < pages else len(data)
        if hashlib.sha256(data[page_at:end]).digest() != page_digest:
            raise ValueError(f"DTTABLE1 page {k} digest")
        at = page_at
        while at < end and data[at]:
            name_end = at + 1 + data[at]
            fields = data[name_end : name_end + 136]
            if len(fields) != 136:
                raise ValueError("DTTABLE1 truncated entry")
            table["entries"].append(
                {
                    "name": data[at + 1 : name_end].decode(),
                    "cursor": {
                        "cluster": fields[0:16].hex(),
                        "incarnation": fields[16:32].hex(),
                        "position": int.from_bytes(fields[32:40], "big"),
                    },
                    "slot": int.from_bytes(fields[40:44], "big"),
                    "generation": fields[44:60].hex(),
                    "ordinal": int.from_bytes(fields[60:64], "big"),
                    "root_length": int.from_bytes(fields[64:72], "big"),
                    "root": fields[72:104].hex(),
                    "read": fields[104:136].hex(),
                }
            )
            at = name_end + 136
        page_at = end
    if len(table["entries"]) != count:
        raise ValueError(f"DTTABLE1 {len(table['entries'])} entries, the header says {count}")
    return table


def key_paths(value: Any, prefix: str = "") -> set[str]:
    """Every object key path of a JSON value; array elements share their array's path."""
    paths: set[str] = set()
    if isinstance(value, dict):
        for key, item in value.items():
            path = f"{prefix}.{key}"
            paths.add(path)
            paths |= key_paths(item, path)
    elif isinstance(value, list):
        for item in value:
            paths |= key_paths(item, prefix + "[]")
    return paths


def line_shape(line: str) -> str:
    """A text line with each hex id (8 or more hex digits) as H and each run of digits as N."""
    return re.sub(r"[0-9]+", "N", re.sub(r"\b[0-9a-f]{8,}\b", "H", line))


def identical(a: Any, b: Any) -> bool:
    """JSON values equal in type and value: 2, 2.0 and true differ, as they do to a strict client."""
    if type(a) is not type(b):
        return False
    if isinstance(a, dict):
        return a.keys() == b.keys() and all(identical(a[k], b[k]) for k in a)
    if isinstance(a, list):
        return len(a) == len(b) and all(identical(x, y) for x, y in zip(a, b, strict=True))
    return a == b


def refuse_duplicates(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
    out: dict[str, Any] = {}
    for key, value in pairs:
        if key in out:
            raise ValueError(f"duplicate JSON field {key!r}")
        out[key] = value
    return out


def refuse_constant(name: str) -> Any:
    raise ValueError(f"non-standard JSON constant {name}")


def loads(data: str | bytes) -> Any:
    """JSON as a strict client reads it: a duplicate field or NaN/Infinity is refused."""
    return json.loads(data, object_pairs_hook=refuse_duplicates, parse_constant=refuse_constant)


class Comparison:
    def __init__(self) -> None:
        self.failures = 0

    def fail(self, what: str) -> None:
        print(f"FAIL {what}")
        self.failures += 1

    def same(self, what: str, expected: Any, actual: Any) -> bool:
        if identical(expected, actual):
            return True
        self.fail(
            f"{what}: expected {json.dumps(expected, sort_keys=True)[:400]}, got {json.dumps(actual, sort_keys=True)[:400]}"
        )
        return False

    def tree(self, what: str, expected: Any, actual: Any) -> None:
        """Compares two JSON values, naming each differing path."""
        if isinstance(expected, dict) and isinstance(actual, dict):
            for key in sorted(set(expected) | set(actual)):
                if key not in actual:
                    self.fail(f"{what}.{key}: missing")
                elif key not in expected:
                    self.fail(f"{what}.{key}: unexpected {json.dumps(actual[key])[:200]}")
                else:
                    self.tree(f"{what}.{key}", expected[key], actual[key])
        elif isinstance(expected, list) and isinstance(actual, list) and len(expected) == len(actual):
            for i, (a, b) in enumerate(zip(expected, actual, strict=True)):
                self.tree(f"{what}[{i}]", a, b)
        else:
            self.same(what, expected, actual)


def layouts_shape(table: dict[str, Any], route: str) -> dict[str, Any]:
    """A decoded table without the fields VOLATILE masks for layouts."""
    shaped = json.loads(json.dumps(table))
    for entry in shaped.get("entries", []):
        for file in entry.get("files", []):
            if masked("layouts", route, "digest"):
                file.pop("digest", None)
    return shaped


def substitute(data: bytes, incarnations: dict[str, str]) -> bytes:
    """`data` with each recorded incarnation, raw and in hex, replaced by its replayed one."""
    for recorded, replayed in incarnations.items():
        data = data.replace(bytes.fromhex(recorded), bytes.fromhex(replayed))
        data = data.replace(recorded.encode(), replayed.encode())
    return data


def compare_status(c: Comparison, expected: dict[str, Any], actual: dict[str, Any]) -> None:
    """--status by shape: equal exit codes; the expected JSON key paths and line shapes a subset of the
    actual ones (a release may add, never remove: D5's configuration and CLI rule)."""
    for name in sorted(expected):
        mine = actual.get(name)
        if mine is None:
            c.fail(f"status {name}: not captured")
            continue
        c.same(f"status {name}: exit code", expected[name]["exit"], mine["exit"])
        for part in ("json", "lines"):
            missing = sorted(set(expected[name][part]) - set(mine[part]))
            if missing:
                c.fail(f"status {name}: {part} missing: {'; '.join(missing[:20])}")


def compare_state(expected: dict[str, Any], actual: dict[str, Any], sections: list[str] | None) -> int:
    """States of the same directories: equal in every field, random ids included; --status by shape."""
    c = Comparison()
    for section in sections or sorted(set(expected) | set(actual)):
        before = c.failures
        if section == "status" and isinstance(expected.get(section), dict):
            compare_status(c, expected[section], actual.get(section) or {})
        else:
            c.tree(section, expected.get(section), actual.get(section))
        if c.failures == before:
            print(f"PASS state {section} is the same")
    return c.failures


def body(record: dict[str, Any]) -> bytes:
    return base64.b64decode(record.get("body", ""))


def learn(mapping: dict[str, str], kind: str, route: str, a: bytes, b: bytes) -> None:
    """Maps the random ids an answer introduces, recorded to replayed: incarnations and session ids."""
    try:
        if kind == "application/vnd.detent.layouts":
            for x, y in zip(decode_layouts(a)["entries"], decode_layouts(b)["entries"], strict=False):
                mapping.setdefault(x["incarnation"], y["incarnation"])
        elif route == "/distribution/session/open" and a and b:
            x, y = json.loads(a).get("session"), json.loads(b).get("session")
            if x and y:
                mapping.setdefault(x, y)
    except (KeyError, ValueError, AttributeError):
        pass


def learn_digest(mapping: dict[str, str], route: str, expected: dict[str, Any], actual: dict[str, Any]) -> None:
    """Maps a /transactions body's SHA-256, recorded to replayed: a /result `digest` is that hash
    (D257), so it maps through the hash as the ids in the body map textually (D266)."""
    if route == "/transactions" and expected.get("request") and actual.get("request"):
        recorded = hashlib.sha256(base64.b64decode(expected["request"])).hexdigest()
        mapping.setdefault(recorded, hashlib.sha256(base64.b64decode(actual["request"])).hexdigest())


def compare_exchange(c: Comparison, expected: dict[str, Any], actual: dict[str, Any], mapping: dict[str, str]) -> None:
    """One exchange: the request bytes, the status, the headers and the body, with `mapping`'s ids."""
    route = expected["path"]
    what = f"{expected['phase']} {expected['step']} {expected['method']} {route}"
    kind = expected["headers"].get("content-type", "").split(";")[0]
    a, b = body(expected), body(actual)
    learn(mapping, kind, route, a, b)
    learn_digest(mapping, route, expected, actual)
    if expected.get("request") is not None or actual.get("request") is not None:
        request = substitute(base64.b64decode(expected.get("request") or ""), mapping)
        c.same(
            f"{what}: request",
            request.decode(errors="replace"),
            base64.b64decode(actual.get("request") or "").decode(errors="replace"),
        )
    c.same(f"{what}: status", expected["status"], actual["status"])
    headers = json.loads(substitute(json.dumps(expected["headers"]).encode(), mapping))
    c.tree(f"{what}: headers", headers, actual["headers"])

    def mapped(value: Any) -> Any:
        return json.loads(substitute(json.dumps(value).encode(), mapping))

    if not a or not b:
        c.same(f"{what}: body", a.hex(), b.hex())
    elif route == "/health" and kind == "application/json" and masked("health", route, "*"):
        missing = sorted(key_paths(loads(a)) - key_paths(loads(b)))
        if missing:
            c.fail(f"{what}: health fields missing: {', '.join(missing[:20])}")
    elif kind == "application/json":
        try:
            c.tree(f"{what}: body", mapped(loads(a)), loads(b))
        except ValueError as error:
            c.fail(f"{what}: body: {error}")
    elif kind == "application/vnd.detent.layouts":
        left, right = layouts_shape(decode_layouts(a), route), layouts_shape(decode_layouts(b), route)
        c.tree(f"{what}: layouts", mapped(left), right)
    elif kind == "application/vnd.detent.frames":

        def shape(fragments: list[dict[str, Any]]) -> list[dict[str, Any]]:
            for fragment in fragments:
                if masked("frames", route, "update"):
                    fragment.pop("update")
            return fragments

        frames = shape(decode_fragments(b))
        c.tree(f"{what}: frames", mapped(shape(decode_fragments(a))), frames)
        if not all(f["checksum"] for f in frames):
            c.fail(f"{what}: a fragment fails its SHA-256")
    else:
        c.same(f"{what}: body", substitute(a, mapping).hex(), b.hex())


def compare_transcript(
    recorded: list[dict[str, Any]], replayed: list[dict[str, Any]], ids: dict[str, str] | None = None
) -> int:
    """Two transcripts' exchanges in order; `ids` maps the recorded identity to the replayed one."""
    c = Comparison()
    mappings: dict[str, dict[str, str]] = {}  # per phase: recorded id -> replayed id
    left = [r for r in recorded if "status" in r]
    right = [r for r in replayed if "status" in r]
    if len(left) != len(right):
        c.fail(f"transcript: {len(left)} exchanges recorded, {len(right)} replayed")
    for expected, actual in zip(left, right, strict=False):
        before = c.failures
        if (expected["phase"], expected["step"], expected["path"]) != (actual["phase"], actual["step"], actual["path"]):
            c.fail(
                f"transcript: recorded {expected['step']} {expected['path']}, replayed {actual['step']} {actual['path']}"
            )
            continue
        compare_exchange(c, expected, actual, mappings.setdefault(expected["phase"], dict(ids or {})))
        if c.failures == before:
            print(
                f"PASS {expected['phase']} {expected['step']} {expected['method']} {expected['path']}: {expected['status']}"
            )
    return c.failures


def store_shape(store: dict[str, Any]) -> dict[str, Any]:
    """An agent store across runs: its generation and segment ids are random, so each suffix's count
    and modes, the `change` word count, the leases' bytes, and `selected` without its generation ids,
    hashes and sequence (the agent's cycle count follows the run's timing)."""
    shape: dict[str, Any] = {"mode": store["mode"], "suffixes": {}}
    for name, entry in sorted(store["files"].items()):
        suffix = name.rsplit(".", 1)[1] if name.startswith(("generation-", "segment-")) else name
        info = shape["suffixes"].setdefault(suffix, {"count": 0, "modes": []})
        info["count"] += 1
        info["modes"] = sorted(set(info["modes"]) | {entry["mode"]})
        if "words" in entry:  # its counts follow the run's publications: one word per slot, each counted
            info.setdefault("words", []).append([word > 0 for word in entry["words"]])
        if "bytes" in entry:
            info.setdefault("bytes", []).append(entry["bytes"])
        if "table" in entry:
            table = {k: v for k, v in entry["table"].items() if k not in ("sequence", "entries")}
            table["entries"] = [
                {k: v for k, v in e.items() if k not in ("generation", "root", "read")}
                for e in entry["table"].get("entries", [])
            ]
            info["table"] = table
    return shape


def compare_written(fixture: dict[str, Any], written: dict[str, Any]) -> int:
    """The agent store after a binary read the fixture's store and wrote one publication on it
    (check_fixtures.sh): `selected` decoded by release 1's layout follows the fixture's table field
    by field, every changed slot's `change` word advanced, and each entry's generation has its
    `.image`, `.live` and empty `.lease`."""
    c = Comparison()
    before, after = fixture["files"]["selected"]["table"], written["files"]["selected"]["table"]
    c.same("written table: layout", before["layout"], after["layout"])
    if after.get("sequence", 0) <= before["sequence"]:
        c.fail(f"written table: sequence {after.get('sequence')} does not follow the fixture's {before['sequence']}")
    for field in ("directory", "profile", "slots", "count"):
        c.same(f"written table: {field}", before[field], after.get(field))
    old = {e["name"]: e for e in before["entries"]}
    new = {e["name"]: e for e in after.get("entries", [])}
    c.same("written table: namespaces", sorted(old), sorted(new))
    words_before = fixture["files"]["change"]["words"]
    words_after = written["files"]["change"]["words"]
    if len(words_after) < 1 + after.get("slots", 0):
        c.fail(f"written change: {len(words_after)} words for {after.get('slots')} slots")
    for name in sorted(set(old) & set(new)):
        a, b = old[name], new[name]
        c.same(f"written table: {name} slot", a["slot"], b["slot"])
        c.same(f"written table: {name} cursor cluster", a["cursor"]["cluster"], b["cursor"]["cluster"])
        if b["cursor"]["position"] <= a["cursor"]["position"] or b["generation"] == a["generation"]:
            c.fail(f"written table: {name} did not take the publication: {a['cursor']} -> {b['cursor']}")
        slot = 1 + b["slot"]
        if slot >= len(words_after) or words_after[slot] <= words_before[slot]:
            c.fail(f"written change: {name}'s word {slot} did not advance from {words_before[slot]}")
        for suffix in ("image", "live", "lease"):
            if f"generation-{b['generation']}.{suffix}" not in written["files"]:
                c.fail(f"written store: {name}'s generation-{b['generation']}.{suffix} is missing")
        lease = written["files"].get(f"generation-{b['generation']}.lease", {})
        c.same(f"written store: {name}'s lease bytes", "", lease.get("bytes"))
    if c.failures == 0:
        print(f"PASS written: sequence {before['sequence']} -> {after['sequence']}, {len(new)} namespaces advanced")
    return c.failures


def compare_sets(a_dir: str, b_dir: str) -> int:
    """Two fixture sets written by separate runs (a committed set and one regenerated from the same
    commit): identities, incarnations and store ids are mapped or shaped, all else equal."""
    a_ids, b_ids = identity_env(f"{a_dir}/identity.env"), identity_env(f"{b_dir}/identity.env")
    ids = {a_ids[k]: b_ids[k] for k in ("CLUSTER", "GROUP", "EPOCH")}
    failures = compare_transcript(lines(f"{a_dir}/transcript.jsonl"), lines(f"{b_dir}/transcript.jsonl"), ids)
    with open(f"{a_dir}/state.json", encoding="utf-8") as x, open(f"{b_dir}/state.json", encoding="utf-8") as y:
        expected, actual = loads(x.read()), loads(y.read())
    mapping = dict(ids)
    for left, right in zip(
        expected["authority layouts"].get("entries", []), actual["authority layouts"].get("entries", []), strict=False
    ):
        mapping.setdefault(left["incarnation"], right["incarnation"])
    for state in (expected, actual):
        for section in ("authority layouts", "relay layouts"):
            state[section] = layouts_shape(state[section], "*")
        state["agent store"] = store_shape(state["agent store"])
    expected = json.loads(substitute(json.dumps(expected).encode(), mapping))
    return failures + compare_state(expected, actual, None)


def compare_consumer(state: dict[str, Any], output: str) -> int:
    """A consumer's probe lines against the SDK's reads: each value equal, each miss the SDK's status
    (`exit 1: ERR missing: KEY` is `!missing`)."""
    c = Comparison()
    got = dict(line.split("\t", 1) for line in output.splitlines() if "\t" in line)
    for label, expected in state["sdk"].items():
        actual = got.get(label)
        miss = re.fullmatch(r"exit [0-9]+: ERR ([a-z_]+): .*", expected)
        if actual is None:
            c.fail(f"consumer {label}: not read")
        elif expected.lstrip("-").isdigit():
            c.same(f"consumer {label}", expected, actual)
        elif miss is None:
            c.fail(f"consumer {label}: the fixture's SDK read {expected!r} is neither a value nor a miss")
        elif c.same(f"consumer {label}", f"!{miss.group(1)}", actual):
            print(f"PASS consumer {label}: {actual[1:]}")
    if c.failures == 0:
        print(f"PASS consumer: {len(state['sdk'])} probes read as the fixture's SDK reads")
    return c.failures


def identity_env(path: str) -> dict[str, str]:
    with open(path, encoding="utf-8") as stream:
        return dict(line.strip().split("=", 1) for line in stream if "=" in line)


def lines(path: str) -> list[dict[str, Any]]:
    with open(path, encoding="utf-8") as stream:
        return [loads(line) for line in stream if line.strip()]


def main(argv: list[str]) -> int:
    if len(argv) >= 3 and argv[0] == "state":
        sections = argv[4].split(",") if len(argv) == 5 and argv[3] == "--sections" else None
        with open(argv[1], encoding="utf-8") as a, open(argv[2], encoding="utf-8") as b:
            failures = compare_state(loads(a.read()), loads(b.read()), sections)
    elif len(argv) == 3 and argv[0] == "transcript":
        failures = compare_transcript(lines(argv[1]), lines(argv[2]))
    elif len(argv) == 3 and argv[0] == "consumer":
        with open(argv[1], encoding="utf-8") as a, open(argv[2], encoding="utf-8") as b:
            failures = compare_consumer(loads(a.read()), b.read())
    elif len(argv) == 3 and argv[0] == "sets":
        failures = compare_sets(argv[1], argv[2])
    elif len(argv) == 3 and argv[0] == "written":
        with open(argv[1], encoding="utf-8") as a, open(argv[2], encoding="utf-8") as b:
            failures = compare_written(loads(a.read())["agent store"], loads(b.read())["agent store"])
    else:
        print(__doc__)
        return 2
    if failures:
        print(f"FAIL {argv[0]}: {failures} differences between {argv[1]} and {argv[2]}")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

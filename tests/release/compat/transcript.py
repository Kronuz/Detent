#!/usr/bin/env python3
"""Records, replays and reads the release fixtures' HTTP surface (tests/release/compat/README.md).

    transcript.py record PHASE OUT --port P --ca CA --identity ENV --knobs KNOBS
    transcript.py replay PHASE RECORDED OUT --port P --ca CA --identity ENV --knobs KNOBS
    transcript.py state OUT --port P --relay-port R --ca CA --identity ENV --knobs KNOBS
                        --detent BIN --agent-config FILE [--sdk-only]
    transcript.py publish OUT --expected-generation E --port P --ca CA --identity ENV --knobs KNOBS
    transcript.py churn OUT --count N --expected-generation E --port P --ca CA --identity ENV --knobs KNOBS
    transcript.py reads OUT --port P --ca CA --identity ENV --knobs KNOBS
    transcript.py store DIRECTORY OUT
    transcript.py files --voter-archive TAR --relay-archive TAR
        --port P --relay-port R --ca CA --identity ENV --knobs KNOBS
    transcript.py synced --port P --relay-port R --ca CA --identity ENV --knobs KNOBS

PHASE is `authority` (the voter's routes) or `relay` (the relay's). `record` appends each exchange
to OUT as one JSON line; `replay` sends RECORDED's requests of PHASE again, mapping the random ids
the replayed answers carry (session ids, file names), and writes the answers to OUT for
compare_fixtures.py. `state` writes the semantic state; `synced` exits 0 once the relay serves the
authority's layouts.
"""

from __future__ import annotations

import argparse
import base64
import hashlib
import http.client
import importlib.util
import json
import os
import socket
import ssl
import subprocess
import sys
import tarfile
import time
from pathlib import Path
from typing import Any

HERE = Path(__file__).resolve().parent
_spec = importlib.util.spec_from_file_location("compare_fixtures", HERE / "compare_fixtures.py")
assert _spec and _spec.loader
compare = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(compare)

# The routes this harness calls, the one place it names them.
ROUTES = {
    "health": "/health",
    "open": "/open",
    "close": "/close",
    "transactions": "/transactions",
    "read": "/read",
    "result": "/result",
    "session_open": "/distribution/session/open",
    "session_next": "/distribution/session/next",
    "session_close": "/distribution/session/close",
    "layouts": "/history/layouts",
    "file": "/history/file",
}
BAD_TOKEN = "0" * 47 + "1"
NONCE = "0123456789abcdef0123456789abcdef"
RECORDED_HEADERS = ("content-type", "x-detent-session", "x-detent-coding", "x-detent-seal", "date")


def identity(path: str) -> dict[str, str]:
    values = {}
    for line in Path(path).read_text().splitlines():
        if "=" in line:
            key, value = line.split("=", 1)
            values[key] = value
    return values


class Client:
    def __init__(self, port: int, ca: str, ids: dict[str, str]) -> None:
        self.port = port
        self.context = ssl.create_default_context(cafile=ca)
        self.ids = ids
        self.tokens = {
            "writer": ids["WRITER_TOKEN"],
            "reader": ids["READER_TOKEN"],
            "relay": ids["RELAY_TOKEN"],
            "bad": BAD_TOKEN,
        }

    def send(self, method: str, path: str, token: str | None, data: bytes | None) -> tuple[int, dict[str, str], bytes]:
        connection = http.client.HTTPSConnection("localhost", self.port, timeout=30, context=self.context)
        sock = socket.create_connection(("127.0.0.1", self.port), timeout=30)
        connection.sock = self.context.wrap_socket(sock, server_hostname="localhost")
        headers = {"Connection": "close"}
        if token:
            headers["Authorization"] = f"Bearer {self.tokens[token]}"
        if data is not None:
            headers["Content-Type"] = "application/json"
        try:
            connection.request(method, path, body=data, headers=headers)
            response = connection.getresponse()
            payload = response.read()
            found = {k.lower(): v for k, v in response.getheaders() if k.lower() in RECORDED_HEADERS}
            return response.status, found, payload
        except (ConnectionError, http.client.HTTPException, ssl.SSLError) as error:
            return 0, {"error": type(error).__name__}, b""
        finally:
            connection.close()

    def identity_fields(self) -> dict[str, str]:
        return {"cluster": self.ids["CLUSTER"], "group": self.ids["GROUP"], "epoch": self.ids["EPOCH"]}

    def layouts(self, names: list[str], token: str) -> bytes | None:
        status, _, payload = self.send("POST", ROUTES["layouts"], token, json.dumps({"namespaces": names}).encode())
        return payload if status == 200 else None


def json_bytes(value: Any) -> bytes:
    return json.dumps(value, separators=(",", ":")).encode()


class Session:
    """One phase's exchanges, recorded or replayed in order."""

    def __init__(self, client: Client, phase: str, out: Path) -> None:
        self.client = client
        self.phase = phase
        self.out = out
        self.mapping: dict[str, str] = {}

    def write(self, record: dict[str, Any]) -> None:
        with self.out.open("a", encoding="utf-8") as stream:
            stream.write(json.dumps(record, sort_keys=True) + "\n")

    def exchange(self, step: str, method: str, route: str, token: str | None, data: bytes | None) -> tuple[int, bytes]:
        path = ROUTES[route]
        if data is not None:
            for recorded, replayed in self.mapping.items():
                data = data.replace(recorded.encode(), replayed.encode())
        status, headers, payload = self.client.send(method, path, token, data)
        record = {
            "phase": self.phase,
            "step": step,
            "method": method,
            "path": path,
            "token": token,
            "request": base64.b64encode(data).decode() if data is not None else None,
            "status": status,
            "headers": headers,
            "body": base64.b64encode(payload).decode(),
        }
        self.write(record)
        return status, payload

    def wait(self, what: str, names: list[str], token: str, before: bytes | None = None) -> bytes:
        """Waits, unrecorded, for the history (`history`) or a seal after a change (`sealed`)."""
        self.write({"phase": self.phase, "wait": what})
        deadline = time.monotonic() + 60
        if what == "history":
            while time.monotonic() < deadline:
                answer = self.client.layouts(names, token)
                if answer is not None:
                    return answer
                time.sleep(0.2)
            raise SystemExit(f"FAIL {self.phase}: no history within 60 s")
        # A change seals within about a second; an answer stable for 1.5 s after it is the seal.
        changed_by = time.monotonic() + 5
        last, since = None, time.monotonic()
        while time.monotonic() < deadline:
            answer = self.client.layouts(names, token)
            now = time.monotonic()
            if answer != last:
                last, since = answer, now
            elif answer is not None and (answer != before or now > changed_by) and now - since >= 1.5:
                return answer
            time.sleep(0.25)
        raise SystemExit(f"FAIL {self.phase}: history did not settle within 60 s")


def first_files(table: bytes) -> list[tuple[str, str, int]]:
    """(namespace, file name, size) of each entry's first file."""
    decoded = compare.decode_layouts(table)
    return [(e["name"], e["files"][0]["name"], e["files"][0]["size"]) for e in decoded["entries"] if e["files"]]


def map_tables(mapping: dict[str, str], recorded: bytes, replayed: bytes) -> None:
    """Maps the recorded table's random ids (incarnations, file names) to the replayed table's."""
    try:
        a, b = compare.decode_layouts(recorded), compare.decode_layouts(replayed)
    except ValueError:
        return
    for left, right in zip(a.get("entries", []), b.get("entries", []), strict=False):
        if left["incarnation"] != right["incarnation"]:
            mapping[left["incarnation"]] = right["incarnation"]
        for x, y in zip(left["files"], right["files"], strict=False):
            if x["name"] != y["name"]:
                mapping[x["name"]] = y["name"]


def authority_steps(s: Session, knobs: dict[str, Any]) -> None:
    c = s.client
    ids = c.identity_fields()
    names = knobs["namespaces"]
    s.exchange("health", "GET", "health", None, None)
    s.exchange("health with a body", "GET", "health", None, b"{}")
    s.exchange("open, bad token", "POST", "open", "bad", json_bytes({**ids, "expected_generation": 0, "nonce": NONCE}))
    s.exchange("open, invalid body", "POST", "open", "writer", b"{")
    s.exchange(
        "open, wrong cluster",
        "POST",
        "open",
        "writer",
        json_bytes({**ids, "cluster": "f" * 32, "expected_generation": 0, "nonce": NONCE}),
    )
    s.exchange(
        "open, a reader", "POST", "open", "reader", json_bytes({**ids, "expected_generation": 0, "nonce": NONCE})
    )
    status, opened = s.exchange("open", "POST", "open", "writer", json_bytes({**ids, "expected_generation": 0, "nonce": NONCE}))
    # The open's answer names the session's generation (D262); with none, the steps record refusals.
    generation = json.loads(opened).get("generation", 0) if status == 200 else 0
    s.exchange("open, retried", "POST", "open", "writer", json_bytes({**ids, "expected_generation": 0, "nonce": NONCE}))
    before = s.wait("history", names, "reader")
    for sequence, transaction in enumerate(knobs["transactions"], 1):
        body = {**ids, "generation": generation, "sequence": sequence, **transaction}
        s.exchange(f"transaction {sequence}", "POST", "transactions", "writer", json_bytes(body))
        before = s.wait("sealed", names, "reader", before)
    count = len(knobs["transactions"])
    first = {**ids, "generation": generation, "sequence": 1, **knobs["transactions"][0]}
    s.exchange("transaction 1, retried", "POST", "transactions", "writer", json_bytes(first))
    s.exchange(
        "transaction, out of order", "POST", "transactions", "writer", json_bytes({**first, "sequence": count + 5})
    )
    s.exchange(
        "transaction, invalid",
        "POST",
        "transactions",
        "writer",
        json_bytes(
            {
                **ids,
                "generation": generation,
                "sequence": count + 1,
                "namespace": "app",
                "operations": [{"key": "app:x", "value": {"default": True}}],
            }
        ),
    )
    for name in names:
        keys = sorted({op["key"] for t in knobs["transactions"] if t["namespace"] == name for op in t["operations"]})
        s.exchange(f"read {name}", "POST", "read", "writer", json_bytes({**ids, "namespace": name, "keys": keys}))
    s.exchange(
        "read, duplicate field",
        "POST",
        "read",
        "writer",
        b'{"cluster":"%s","cluster":"%s"}' % (ids["cluster"].encode(), ids["cluster"].encode()),
    )
    last = {**ids, "generation": generation, "sequence": count, **knobs["transactions"][-1]}
    for step, sequence, sent in (("result 1", 1, first), (f"result {count}", count, last),
                                 ("result 1, another request's digest", 1, last)):
        digest = hashlib.sha256(json_bytes(sent)).hexdigest()
        s.exchange(step, "POST", "result", "writer",
                   json_bytes({**ids, "generation": generation, "sequence": sequence, "digest": digest}))
    s.exchange("result 1, no digest", "POST", "result", "writer", json_bytes({**ids, "generation": generation, "sequence": 1}))
    history(s, names, "reader")
    sessions(s, names, "reader")
    s.exchange("close", "POST", "close", "writer", json_bytes({**ids, "generation": generation}))
    s.exchange(
        "transaction after close", "POST", "transactions", "writer", json_bytes({**first, "sequence": count + 1})
    )


def history(s: Session, names: list[str], token: str) -> None:
    status, table = s.exchange("layouts", "POST", "layouts", token, json_bytes({"namespaces": names}))
    s.exchange("layouts, not granted", "POST", "layouts", token, json_bytes({"namespaces": ["zzz"]}))
    s.exchange("layouts, bad token", "POST", "layouts", "bad", json_bytes({"namespaces": names}))
    if status != 200:
        raise SystemExit(f"FAIL {s.phase}: layouts answered {status}")
    files = first_files(table)
    for name, file, size in files:
        s.exchange(f"file {name}", "POST", "file", token, json_bytes({"namespace": name, "name": file}))
    name, file, size = files[0]
    s.exchange(
        "file range",
        "POST",
        "file",
        token,
        json_bytes({"namespace": name, "name": file, "offset": 1, "length": max(1, size // 2)}),
    )
    s.exchange(
        "file range past the end",
        "POST",
        "file",
        token,
        json_bytes({"namespace": name, "name": file, "offset": size, "length": 1}),
    )
    s.exchange("file not in the layout", "POST", "file", token, json_bytes({"namespace": name, "name": "no-such-file"}))


def sessions(s: Session, names: list[str], token: str) -> None:
    cluster = s.client.ids["CLUSTER"]
    cursors = [[name] for name in names]
    status, payload = s.exchange(
        "session open",
        "POST",
        "session_open",
        token,
        json_bytes({"profile": 1, "coding": "raw", "cluster": cluster, "namespaces": cursors}),
    )
    if status != 200:
        raise SystemExit(f"FAIL {s.phase}: session open answered {status}")
    session = json.loads(payload)["session"]
    s.exchange(
        "session open, not granted",
        "POST",
        "session_open",
        token,
        json_bytes({"profile": 1, "coding": "raw", "cluster": cluster, "namespaces": [["zzz"]]}),
    )
    s.exchange(
        "session open, profile 2",
        "POST",
        "session_open",
        token,
        json_bytes({"profile": 2, "coding": "raw", "cluster": cluster, "namespaces": cursors}),
    )
    nxt = {"session": session, "cluster": cluster, "namespaces": cursors, "seal": 2**64 - 1, "wait_ms": 0}
    s.exchange("session next", "POST", "session_next", token, json_bytes(nxt))
    s.exchange("session close", "POST", "session_close", token, json_bytes({"session": session}))
    s.exchange("session close, again", "POST", "session_close", token, json_bytes({"session": session}))
    s.exchange("session next, closed", "POST", "session_next", token, json_bytes(nxt))


def publish(args: argparse.Namespace) -> int:
    """Opens a session fencing the producer's generation E and applies KNOBS' `upgrade` transactions
    under the generation the open answers (D262), each sealed before the next; exits 1 unless each is
    acknowledged as applied."""
    knobs = json.loads(Path(args.knobs).read_text())
    s = Session(Client(args.port, args.ca, identity(args.identity)), "publish", Path(args.out))
    ids = s.client.identity_fields()
    nonce = f"{args.expected_generation + 1:032x}"
    status, payload = s.exchange(
        "open",
        "POST",
        "open",
        "writer",
        json_bytes({**ids, "expected_generation": args.expected_generation, "nonce": nonce}),
    )
    generation = json.loads(payload).get("generation") if status == 200 else None
    if type(generation) is not int or generation <= args.expected_generation:
        raise SystemExit(f"FAIL publish: open fencing {args.expected_generation} answered {status}: {payload[:200]!r}")
    before = s.client.layouts(knobs["namespaces"], "reader")
    for sequence, transaction in enumerate(knobs["upgrade"], 1):
        body = {**ids, "generation": generation, "sequence": sequence, **transaction}
        status, payload = s.exchange(f"transaction {sequence}", "POST", "transactions", "writer", json_bytes(body))
        if status != 200 or json.loads(payload).get("status") != "applied":
            raise SystemExit(f"FAIL publish: transaction {sequence} answered {status}: {payload[:200]!r}")
        before = s.wait("sealed", knobs["namespaces"], "reader", before)
    s.exchange("close", "POST", "close", "writer", json_bytes({**ids, "generation": generation}))
    print(f"PASS publish: generation {generation}, {len(knobs['upgrade'])} transactions applied")
    return 0


def churn(args: argparse.Namespace) -> int:
    """Opens a session fencing the producer's generation E and applies N one-key transactions, setting
    `NAME:image` in KNOBS' namespaces in turn, so the voter's log reaches its checkpoint threshold;
    exits 1 unless each is acknowledged as applied."""
    knobs = json.loads(Path(args.knobs).read_text())
    s = Session(Client(args.port, args.ca, identity(args.identity)), "churn", Path(args.out))
    ids = s.client.identity_fields()
    nonce = f"{args.expected_generation + 1:032x}"
    status, payload = s.exchange(
        "open", "POST", "open", "writer", json_bytes({**ids, "expected_generation": args.expected_generation, "nonce": nonce})
    )
    generation = json.loads(payload).get("generation") if status == 200 else None
    if type(generation) is not int or generation <= args.expected_generation:
        raise SystemExit(f"FAIL churn: open fencing {args.expected_generation} answered {status}: {payload[:200]!r}")
    names = knobs["namespaces"]
    for sequence in range(1, args.count + 1):
        name = names[sequence % len(names)]
        operation = {"key": f"{name}:image", "value": {"default": generation * 1000 + sequence}}
        body = {**ids, "generation": generation, "sequence": sequence, "namespace": name, "operations": [operation]}
        status, payload = s.exchange(f"transaction {sequence}", "POST", "transactions", "writer", json_bytes(body))
        if status != 200 or json.loads(payload).get("status") != "applied":
            raise SystemExit(f"FAIL churn: transaction {sequence} answered {status}: {payload[:200]!r}")
    s.exchange("close", "POST", "close", "writer", json_bytes({**ids, "generation": generation}))
    print(f"PASS churn: generation {generation}, {args.count} transactions applied")
    return 0


def reads(args: argparse.Namespace) -> int:
    """The authority's `/read` of every corpus key and `NAME:image` in each namespace, as a state file's
    `authority read` section."""
    knobs = json.loads(Path(args.knobs).read_text())
    client = Client(args.port, args.ca, identity(args.identity))
    out = {}
    for name in knobs["namespaces"]:
        keys = sorted(
            {op["key"] for t in knobs["transactions"] if t["namespace"] == name for op in t["operations"]}
            | {f"{name}:image"}
        )
        status, _, payload = client.send(
            "POST", ROUTES["read"], "writer", json_bytes({**client.identity_fields(), "namespace": name, "keys": keys})
        )
        out[name] = json.loads(payload) if status == 200 else f"status {status}: {payload[:200]!r}"
    Path(args.out).write_text(json.dumps({"authority read": out}, indent=1, sort_keys=True) + "\n")
    return 0


def relay_steps(s: Session, knobs: dict[str, Any]) -> None:
    ids = s.client.identity_fields()
    names = knobs["namespaces"]
    s.exchange("health", "GET", "health", None, None)
    s.exchange(
        "open, a member route", "POST", "open", "relay", json_bytes({**ids, "expected_generation": 0, "nonce": NONCE})
    )
    s.exchange(
        "read, a member route", "POST", "read", "relay", json_bytes({**ids, "namespace": "app", "keys": ["app:flag"]})
    )
    s.exchange(
        "session open, all",
        "POST",
        "session_open",
        "relay",
        json_bytes({"profile": 1, "coding": "raw", "cluster": ids["cluster"], "namespaces": [], "all": 0}),
    )
    history(s, names, "relay")
    sessions(s, names, "relay")


def record(args: argparse.Namespace) -> int:
    knobs = json.loads(Path(args.knobs).read_text())
    session = Session(Client(args.port, args.ca, identity(args.identity)), args.phase, Path(args.out))
    (authority_steps if args.phase == "authority" else relay_steps)(session, knobs)
    return 0


def replay(args: argparse.Namespace) -> int:
    """Sends RECORDED's requests of PHASE, in order, mapping random ids; waits as the recording did."""
    recorded = [r for r in compare.lines(args.recorded) if r.get("phase") == args.phase]
    knobs = json.loads(Path(args.knobs).read_text())
    session = Session(Client(args.port, args.ca, identity(args.identity)), args.phase, Path(args.out))
    before: bytes | None = None
    token = "reader" if args.phase == "authority" else "relay"
    for entry in recorded:
        if "wait" in entry:
            before = session.wait(entry["wait"], knobs["namespaces"], token, before)
            continue
        data = base64.b64decode(entry["request"]) if entry["request"] is not None else None
        route = next(k for k, v in ROUTES.items() if v == entry["path"])
        status, payload = session.exchange(entry["step"], entry["method"], route, entry["token"], data)
        if entry["step"] == "session open" and status == 200:
            old = json.loads(base64.b64decode(entry["body"]) or b"{}").get("session")
            if old:
                session.mapping[old] = json.loads(payload).get("session", "")
        if entry["step"] == "layouts":
            map_tables(session.mapping, base64.b64decode(entry["body"]), payload)
    return 0


def sdk(binary: str, config: str, knobs: dict[str, Any]) -> dict[str, str]:
    """What `detent get` reads for each probe in KNOBS, with only the configured store."""
    out = {}
    environment = {k: v for k, v in os.environ.items() if not k.startswith("DETENT_")}
    for probe in knobs["reads"]:
        command = [binary, "get", probe["key"], "--config", config]
        label = probe["key"]
        for option in ("hash", "switch"):
            if option in probe:
                command += [f"--{option}", probe[option]]
                label += f" {option}={probe[option]}"
        done = subprocess.run(command, capture_output=True, text=True, env=environment, check=False)
        out[label] = done.stdout.strip() if done.returncode == 0 else f"exit {done.returncode}: {done.stderr.strip()}"
    return out


def status_shape(directory: Path) -> dict[str, Any]:
    """Each daemon's --status: its exit code, the key paths of its JSON lines and the shape of the rest."""
    out: dict[str, Any] = {}
    for file in sorted(directory.glob("*.out")):
        paths: set[str] = set()
        shapes: set[str] = set()
        for line in file.read_text(errors="replace").splitlines():
            try:
                paths |= compare.key_paths(json.loads(line))
            except ValueError:
                shapes.add(compare.line_shape(line))
        code = int(file.with_suffix(".code").read_text())
        out[file.stem] = {"exit": code, "json": sorted(paths), "lines": sorted(shapes)}
    return out


def state(args: argparse.Namespace) -> int:
    knobs = json.loads(Path(args.knobs).read_text())
    result: dict[str, Any] = {"sdk": sdk(args.detent, args.agent_config, knobs)}
    if not args.sdk_only:
        ids = identity(args.identity)
        authority = Client(args.port, args.ca, ids)
        relay = Client(args.relay_port, args.ca, ids)
        fields = authority.identity_fields()
        reads = {}
        for name in knobs["namespaces"]:
            keys = sorted(
                {op["key"] for t in knobs["transactions"] if t["namespace"] == name for op in t["operations"]}
            )
            status, _, payload = authority.send(
                "POST", ROUTES["read"], "writer", json_bytes({**fields, "namespace": name, "keys": keys})
            )
            reads[name] = json.loads(payload) if status == 200 else f"status {status}: {payload[:200]!r}"
        result["authority read"] = reads
        table = authority.layouts(knobs["namespaces"], "reader")
        result["authority layouts"] = compare.decode_layouts(table) if table else "unavailable"
        table = relay.layouts(knobs["namespaces"], "relay")
        result["relay layouts"] = compare.decode_layouts(table) if table else "unavailable"
        if args.status_dir:
            result["status"] = status_shape(Path(args.status_dir))
    Path(args.out).write_text(json.dumps(result, indent=1, sort_keys=True) + "\n")
    return 0


def store(directory: Path) -> dict[str, Any]:
    """The agent store by value: each name's mode and size, the `change` words, each `.lease` and
    `selected` decoded by release 1's layout."""
    out: dict[str, Any] = {"mode": oct(directory.stat().st_mode & 0o7777), "files": {}}
    for path in sorted(directory.iterdir()):
        info = path.stat()
        entry: dict[str, Any] = {"mode": oct(info.st_mode & 0o7777), "size": info.st_size}
        if path.name == "change":
            data = path.read_bytes()
            entry["words"] = [int.from_bytes(data[i : i + 8], sys.byteorder) for i in range(0, len(data), 8)]
        elif path.suffix == ".lease":
            entry["bytes"] = path.read_bytes().hex()
        elif path.name == "selected":
            entry["table"] = compare.decode_store_table(path.read_bytes())
        out["files"][path.name] = entry
    if "selected" not in out["files"] or "change" not in out["files"]:
        raise SystemExit(f"FAIL agent store {directory}: no `selected` table or no `change` word file")
    if not any(name.endswith(".lease") for name in out["files"]):
        raise SystemExit(f"FAIL agent store {directory}: no `.lease` file")
    return out


def store_section(args: argparse.Namespace) -> int:
    """Adds the agent store's section to a state file (written when it does not exist)."""
    out = Path(args.out)
    result = json.loads(out.read_text()) if out.exists() else {}
    result["agent store"] = store(Path(args.directory))
    out.write_text(json.dumps(result, indent=1, sort_keys=True) + "\n")
    return 0


def files(args: argparse.Namespace) -> int:
    """Every history file the authority's and the relay's layouts list, fetched through /history/file:
    its size and SHA-256 the layout's, and its bytes the committed archive's: an authority file is
    voter.tar's authority.history/NAME, a relay file one of relay.tar's mirror files. The archives,
    not the running directories, since a server that rewrote a file would match its own copy."""
    knobs = json.loads(Path(args.knobs).read_text())
    ids = identity(args.identity)
    with tarfile.open(args.voter_archive) as voter:
        history = {
            m.name.rsplit("/", 1)[1]: voter.extractfile(m).read()  # type: ignore[union-attr]
            for m in voter.getmembers()
            if m.isfile() and m.name.lstrip("./").startswith("authority.history/")
        }
    with tarfile.open(args.relay_archive) as relay:
        mirror = {
            relay.extractfile(m).read()  # type: ignore[union-attr]
            for m in relay.getmembers()
            if m.isfile() and m.name.rsplit("/", 1)[1].startswith("m-")
        }
    failures = checked = 0
    for who, port, token in (("authority", args.port, "reader"), ("relay", args.relay_port, "relay")):
        client = Client(port, args.ca, ids)
        table = client.layouts(knobs["namespaces"], token)
        if table is None:
            print(f"FAIL files: the {who} answers no layouts")
            failures += 1
            continue
        for entry in compare.decode_layouts(table)["entries"]:
            for file in entry["files"]:
                what = f"{who} {entry['name']} {file['name']}"
                body = json_bytes({"namespace": entry["name"], "name": file["name"]})
                status, _, data = client.send("POST", ROUTES["file"], token, body)
                if status != 200:
                    print(f"FAIL files: {what}: status {status}")
                elif len(data) != file["size"] or hashlib.sha256(data).hexdigest() != file["digest"]:
                    print(
                        f"FAIL files: {what}: {len(data)} bytes, SHA-256 {hashlib.sha256(data).hexdigest()}; "
                        f"the layout lists {file['size']} bytes, {file['digest']}"
                    )
                elif who == "authority" and history.get(file["name"]) != data:
                    print(f"FAIL files: {what}: the answer is not voter.tar's authority.history/{file['name']}")
                elif who == "relay" and data not in mirror:
                    print(f"FAIL files: {what}: the answer is none of relay.tar's mirror files")
                else:
                    checked += 1
                    continue
                failures += 1
    if checked == 0:
        print("FAIL files: no history file listed")
        failures += 1
    if failures == 0:
        print(f"PASS files: {checked} history files served as their layouts and voter.tar and relay.tar hold them")
    return 1 if failures else 0


def synced(args: argparse.Namespace) -> int:
    knobs = json.loads(Path(args.knobs).read_text())
    ids = identity(args.identity)
    a = Client(args.port, args.ca, ids).layouts(knobs["namespaces"], "reader")
    b = Client(args.relay_port, args.ca, ids).layouts(knobs["namespaces"], "relay")
    return 0 if a is not None and a == b else 1


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument(
        "command", choices=["record", "replay", "publish", "churn", "reads", "state", "store", "files", "synced"]
    )
    parser.add_argument("rest", nargs="*")
    options = ("--ca", "--identity", "--knobs", "--detent", "--agent-config", "--status-dir")
    for option in (*options, "--voter-archive", "--relay-archive"):
        parser.add_argument(option)
    parser.add_argument("--port", type=int)
    parser.add_argument("--relay-port", type=int)
    parser.add_argument("--sdk-only", action="store_true")
    parser.add_argument("--expected-generation", type=int)
    parser.add_argument("--count", type=int)
    args = parser.parse_args()
    if args.command == "record":
        args.phase, args.out = args.rest
        return record(args)
    if args.command == "replay":
        args.phase, args.recorded, args.out = args.rest
        return replay(args)
    if args.command == "publish":
        (args.out,) = args.rest
        return publish(args)
    if args.command == "churn":
        (args.out,) = args.rest
        return churn(args)
    if args.command == "reads":
        (args.out,) = args.rest
        return reads(args)
    if args.command == "store":
        args.directory, args.out = args.rest
        return store_section(args)
    if args.command == "state":
        (args.out,) = args.rest
        return state(args)
    if args.command == "files":
        return files(args)
    return synced(args)


if __name__ == "__main__":
    sys.exit(main())

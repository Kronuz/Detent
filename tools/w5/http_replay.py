#!/usr/bin/env python3
"""Replay one fixed set of raw HTTP requests against a three-voter authority and record every response byte.

  http_replay.py --daemon BINARY --certificates DIR --out DIR [--port N]

Starts three voters of BINARY (detent-authority) on fresh state directories under DIR with the TLS
fixture in --certificates (tests/detent_authority/tls_certificates.cmake builds it), waits for the
leader, sends each request on its own TLS connection to the leader (and a few pipelined or split
ones), and writes the response bytes to DIR/responses.txt with the Date header removed and each
daemon's log to DIR/voter-N.log. Ports N..N+5 are used: peers on N..N+2, publishers on N+3..N+5.

The requests name the routes the authority serves (/health, /open, /close, /transactions, /read,
/result, /history/layouts, /history/file) and the request-smuggling and malformed-message classes
http-parser rejects. Each request meant to reach a route carries the status that route answers it
with; the replay exits 1 when one differs (a 404 for a served route among them), and
DIR/expectations.txt lists every check. Run it with the old and the new daemon, then compare the
files with replay_compare.py.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import shutil
import socket
import ssl
import subprocess
import sys
import time
from collections.abc import Generator
from pathlib import Path
from typing import Any

CONTEXT = {
    "cluster": "63" + "00" * 15,
    "group": "67" + "00" * 15,
    "epoch": "65" + "00" * 15,
}
WRITER = "0123456789abcdef0123456789abcdef"
READER = "fedcba9876543210fedcba9876543210"
ROUTES = (
    "/open",
    "/close",
    "/transactions",
    "/read",
    "/result",
    "/history/layouts",
    "/history/file",
)
PUBLISHING = ("/open", "/close", "/transactions")

# A case is a name, the chunks to send, and the status it must answer (None: recorded, not checked).
Case = tuple[str, list[bytes], int | None]


def bearer(token: str) -> dict[str, str]:
    return {"Authorization": f"Bearer {token}"}


def request(
    method: str, path: str, body: bytes = b"", headers: dict[str, str] | None = None
) -> bytes:
    lines = [f"{method} {path} HTTP/1.1", "Host: localhost"]
    for key, value in (headers or {}).items():
        lines.append(f"{key}: {value}")
    if body or method in ("PUT", "PATCH", "POST"):
        lines.append(f"Content-Length: {len(body)}")
    return ("\r\n".join(lines) + "\r\n\r\n").encode() + body


def command(path: str, fields: dict[str, Any], token: str = WRITER) -> bytes:
    body = json.dumps(CONTEXT | fields, separators=(",", ":")).encode()
    return request("POST", path, body, bearer(token))


def head(path: str, token: str = WRITER) -> bytes:
    """The head of a POST to PATH that names its framing in the extra lines the caller appends."""
    return f"POST {path} HTTP/1.1\r\nHost: localhost\r\nAuthorization: Bearer {token}\r\n".encode()


def client_context(certificates: Path) -> ssl.SSLContext:
    return ssl.create_default_context(cafile=str(certificates / "ca.pem"))


def exchange(
    context: ssl.SSLContext,
    port: int,
    payload: list[bytes],
    settle: float = 0.15,
    limit: float = 3.0,
) -> bytes:
    """Sends each chunk of payload (with a short pause between them) and reads until the peer closes or goes quiet."""
    with socket.create_connection(("127.0.0.1", port), timeout=2.0) as raw:
        with context.wrap_socket(raw, server_hostname="localhost") as s:
            for chunk in payload:
                try:
                    s.sendall(chunk)
                except OSError:
                    break
                time.sleep(settle)
            received = b""
            deadline = time.monotonic() + limit
            s.settimeout(0.5)
            quiet = 0
            while time.monotonic() < deadline:
                try:
                    data = s.recv(1 << 20)
                except TimeoutError:
                    quiet += 1
                    if quiet >= 2:
                        break
                    continue
                except OSError as error:
                    received += f"<{type(error).__name__}>".encode()
                    break
                if not data:
                    received += b"<closed>"
                    break
                received += data
            return received


DATE = re.compile(rb"^Date: .*\r\n", re.MULTILINE)
STATUS = re.compile(rb"^HTTP/1\.[01] (\d{3}) ")


def normalize(response: bytes) -> bytes:
    return DATE.sub(b"", response)


def status_of(response: bytes) -> int | None:
    match = STATUS.match(response)
    return int(match.group(1)) if match else None


def body_of(response: bytes) -> Any:
    _, _, body = response.partition(b"\r\n\r\n")
    try:
        return json.loads(body)
    except ValueError:
        return None


def cases() -> Generator[Case, bytes, None]:
    """Yields the cases in order; each yield returns the response to the case it yielded."""
    yield "health", [request("GET", "/health")], 200
    for route in ROUTES:
        name = route.strip("/").replace("/", "-")
        yield f"{name}-no-auth", [request("POST", route, b"{}")], 401
        yield f"{name}-bad-token", [request("POST", route, b"{}", bearer("0" * 32))], 401
        yield f"{name}-get", [request("GET", route, headers=bearer(WRITER))], 400
        yield f"{name}-bad-json", [request("POST", route, b"{", bearer(WRITER))], 400
    for route in PUBLISHING:
        name = route.strip("/")
        yield f"{name}-reader", [command(route, {}, READER)], 403
    # Routes that are not served: unknown before authentication, with or without a token.
    for path in ("/nope", "/v1/open"):
        name = path.strip("/").replace("/", "-")
        yield f"{name}-no-auth", [request("GET", path)], 404
        yield f"{name}-post", [command(path, {})], 404

    # One session through the routes that carry a session.
    opened = yield "open", [command("/open", {"expected_generation": 0, "nonce": "01" * 16})], 200
    generation = (body_of(opened) or {}).get("generation", 0)
    transaction = command(
        "/transactions",
        {
            "generation": generation,
            "sequence": 1,
            "namespace": "ns",
            "operations": [{"key": "ns:flag_1", "value": {"default": 1}}],
        },
    )
    yield "transactions", [transaction], 200
    yield "read", [command("/read", {"namespace": "ns", "keys": ["ns:flag_1"]})], 200
    digest = hashlib.sha256(transaction.partition(b"\r\n\r\n")[2]).hexdigest()
    yield (
        "result",
        [command("/result", {"generation": generation, "sequence": 1, "digest": digest})],
        200,
    )
    yield "close", [command("/close", {"generation": generation})], 200

    # Framing and request-line classes, aimed at /transactions with a valid token.
    yield "head", [request("HEAD", "/health")], None
    yield "options", [request("OPTIONS", "/transactions", headers=bearer(WRITER))], None
    yield "wrong-method", [request("DELETE", "/transactions", headers=bearer(WRITER))], 400
    yield (
        "pipelined",
        [request("GET", "/health") + request("GET", "/health") + request("GET", "/nope")],
        None,
    )
    yield (
        "pipelined-split",
        [
            request("GET", "/health")[:10],
            request("GET", "/health")[10:] + request("GET", "/health"),
        ],
        None,
    )
    yield "connection-close", [request("GET", "/health", headers={"Connection": "close"})], 200
    yield "http10", [b"GET /health HTTP/1.0\r\n\r\n"], 200
    yield "http10-keepalive", [b"GET /health HTTP/1.0\r\nConnection: keep-alive\r\n\r\n"], 200
    yield (
        "expect-continue",
        [request("POST", "/open", b"{", {**bearer(WRITER), "Expect": "100-continue"})],
        None,
    )
    chunk = b'{"generation":1}'
    yield (
        "chunked-post",
        [
            head("/close")
            + b"Transfer-Encoding: chunked\r\n\r\n"
            + hex(len(chunk))[2:].encode()
            + b"\r\n"
            + chunk
            + b"\r\n0\r\n\r\n"
        ],
        None,
    )
    # The smuggling and malformed classes.
    yield "bare-lf-request-line", [b"GET /health HTTP/1.1\nHost: a\r\n\r\n"], None
    yield "bare-lf-header", [b"GET /health HTTP/1.1\r\nHost: a\nX: y\r\n\r\n"], None
    yield "bare-lf-all", [b"GET /health HTTP/1.1\nHost: a\n\n"], None
    yield "obs-fold", [b"GET /health HTTP/1.1\r\nHost: a\r\nX: y\r\n  z\r\n\r\n"], None
    yield "ctl-in-value", [b"GET /health HTTP/1.1\r\nHost: a\r\nX: y\x01z\r\n\r\n"], None
    post = head("/transactions")
    yield "te-gzip", [post + b"Transfer-Encoding: gzip\r\n\r\n0\r\n\r\n"], None
    yield (
        "te-chunked-twice",
        [post + b"Transfer-Encoding: chunked\r\nTransfer-Encoding: chunked\r\n\r\n0\r\n\r\n"],
        None,
    )
    yield (
        "te-and-cl",
        [post + b"Transfer-Encoding: chunked\r\nContent-Length: 5\r\n\r\n0\r\n\r\n"],
        None,
    )
    yield (
        "te-cl-smuggle",
        [
            post
            + b"Content-Length: 4\r\nTransfer-Encoding: chunked\r\n\r\n5c\r\n"
            + b"GET /health HTTP/1.1\r\nHost: a\r\n\r\nx=1\r\n0\r\n\r\n"
        ],
        None,
    )
    yield "cl-plus", [post + b"Content-Length: +5\r\n\r\nhello"], None
    yield "cl-space", [post + b"Content-Length: 5 \r\n\r\nhello"], None
    yield "cl-hex", [post + b"Content-Length: 0x5\r\n\r\nhello"], None
    yield "cl-list", [post + b"Content-Length: 5, 5\r\n\r\nhello"], None
    yield (
        "cl-twice-different",
        [post + b"Content-Length: 5\r\nContent-Length: 6\r\n\r\nhello!"],
        None,
    )
    yield "cl-overflow", [post + b"Content-Length: 99999999999999999999999\r\n\r\nhello"], None
    yield (
        "cl-trailer",
        [post + b"Transfer-Encoding: chunked\r\n\r\n5\r\nhello\r\n0\r\nContent-Length: 9\r\n\r\n"],
        None,
    )
    yield (
        "chunk-bad-size",
        [post + b"Transfer-Encoding: chunked\r\n\r\nzz\r\nhello\r\n0\r\n\r\n"],
        None,
    )
    yield (
        "chunk-bare-lf",
        [post + b"Transfer-Encoding: chunked\r\n\r\n5\nhello\n0\n\n"],
        None,
    )
    yield (
        "chunk-plus-size",
        [post + b"Transfer-Encoding: chunked\r\n\r\n+5\r\nhello\r\n0\r\n\r\n"],
        None,
    )
    yield "version-1.2", [b"GET /health HTTP/1.2\r\nHost: a\r\n\r\n"], None
    yield "version-0.9", [b"GET /health HTTP/0.9\r\nHost: a\r\n\r\n"], None
    yield "version-lower", [b"GET /health http/1.1\r\nHost: a\r\n\r\n"], None
    yield "no-version", [b"GET /health\r\n\r\n"], None
    yield "unknown-method", [b"FOO /health HTTP/1.1\r\nHost: a\r\n\r\n"], None
    yield "space-before-colon", [b"GET /health HTTP/1.1\r\nHost : a\r\n\r\n"], None
    yield "no-colon", [b"GET /health HTTP/1.1\r\nHost a\r\n\r\n"], None
    yield "long-url", [b"GET /" + b"a" * 70000 + b" HTTP/1.1\r\nHost: a\r\n\r\n"], None
    yield (
        "long-header",
        [b"GET /health HTTP/1.1\r\nHost: a\r\nX: " + b"a" * 70000 + b"\r\n\r\n"],
        None,
    )
    yield "garbage", [b"\x16\x03\x01\x02\x00\x01\x00\x01\xfc\x03\x03"], None
    yield (
        "upgrade",
        [b"GET /health HTTP/1.1\r\nHost: a\r\nConnection: Upgrade\r\nUpgrade: websocket\r\n\r\n"],
        None,
    )
    yield "connect", [b"CONNECT a:443 HTTP/1.1\r\nHost: a:443\r\n\r\n"], None


def write_configurations(out: Path, certificates: Path, port: int) -> list[Path]:
    """Writes the three voters' configurations, each beside its private secrets file."""
    voters = [
        {
            "id": index + 1,
            "host": "127.0.0.1",
            "port": port + index,
            "spki_sha256": (certificates / f"{name}.spki").read_text().strip(),
        }
        for index, name in enumerate(("one", "two", "three"))
    ]
    credentials = [
        {"token": WRITER, "producer": "writer", "namespaces": ["ns"]},
        {
            "token": READER,
            "producer": "reader",
            "principal": "reader",
            "publish": False,
            "namespaces": ["ns"],
        },
    ]
    paths = []
    for index, name in enumerate(("one", "two", "three")):
        tls = {
            "certificate": str(certificates / f"{name}.pem"),
            "key": str(certificates / f"{name}.key"),
            "ca": str(certificates / "ca.pem"),
        }
        configuration: dict[str, Any] = CONTEXT | {
            "node": index + 1,
            "voters": voters,
            "directory": str(out / f"state-{index}"),
            "peer_tls": tls,
            "publisher_tls": tls,
            "publisher_bind": "127.0.0.1",
            "publisher_name": "localhost",
        }
        if sys.platform.startswith("linux"):
            configuration["storage_backend"] = "native"
        secrets = out / f"voter-{index}-secrets.json"
        secrets.write_text(json.dumps({"credentials": credentials}))
        secrets.chmod(0o600)
        path = out / f"voter-{index}.json"
        path.write_text(json.dumps(configuration | {"secrets": secrets.name}))
        path.chmod(0o600)
        paths.append(path)
    return paths


def find_leader(
    context: ssl.SSLContext, ports: list[int], daemons: list[subprocess.Popen[bytes]]
) -> int:
    deadline = time.monotonic() + 30
    while time.monotonic() < deadline:
        if all(daemon.poll() is not None for daemon in daemons):
            raise RuntimeError(f"every voter exited, codes {[d.returncode for d in daemons]}")
        for publisher in ports:
            try:
                health = body_of(exchange(context, publisher, [request("GET", "/health")], 0, 1.0))
            except OSError:
                continue
            if isinstance(health, dict) and health.get("role") == 2 and not health.get("fenced"):
                return publisher
        time.sleep(0.1)
    raise RuntimeError("the voters did not elect a leader in 30 seconds")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--daemon", type=Path, required=True)
    parser.add_argument("--certificates", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--port", type=int, default=18317)
    args = parser.parse_args()
    args.daemon = args.daemon.resolve()
    args.certificates = args.certificates.resolve()
    args.out = args.out.resolve()
    if args.out.exists():
        shutil.rmtree(args.out)
    args.out.mkdir(parents=True, mode=0o700)
    configurations = write_configurations(args.out, args.certificates, args.port)
    context = client_context(args.certificates)
    publishers = [args.port + 3 + index for index in range(3)]
    logs = [(args.out / f"voter-{index}.log").open("wb") for index in range(3)]
    daemons = [
        subprocess.Popen(
            [
                str(args.daemon),
                "--config",
                str(configurations[index]),
                "--port",
                str(publishers[index]),
                "--runtime-dir",
                str(args.out / f"runtime-{index}"),
            ],
            stdout=logs[index],
            stderr=subprocess.STDOUT,
            stdin=subprocess.DEVNULL,
            cwd=args.out,
        )
        for index in range(3)
    ]
    mismatches: list[str] = []
    try:
        try:
            leader = find_leader(context, publishers, daemons)
        except RuntimeError as error:
            print(error, file=sys.stderr)
            return 2
        checks = []
        with (args.out / "responses.txt").open("wb") as out:
            replay = cases()
            case = next(replay)
            while True:
                name, payload, want = case
                raw = exchange(context, leader, payload)
                response = normalize(raw)
                if want is not None:
                    got = status_of(response)
                    checks.append(f"{name}: want {want} got {got}")
                    if got != want:
                        mismatches.append(checks[-1])
                out.write(f"=== {name} ({len(response)} bytes)\n".encode())
                out.write(
                    response
                    if len(response) < 3000
                    else response[:1500]
                    + b"\n...["
                    + str(len(response)).encode()
                    + b" bytes]...\n"
                    + response[-1500:]
                )
                out.write(b"\n")
                try:
                    case = replay.send(raw)
                except StopIteration:
                    break
        (args.out / "expectations.txt").write_text("\n".join(checks) + "\n")
    finally:
        for daemon in daemons:
            daemon.terminate()
        for daemon in daemons:
            try:
                daemon.wait(timeout=10)
            except subprocess.TimeoutExpired:
                daemon.kill()
        for log in logs:
            log.close()
    for line in mismatches:
        print(f"MISMATCH {line}", file=sys.stderr)
    print(f"{len(checks)} checked, {len(mismatches)} mismatched")
    return 1 if mismatches else 0


if __name__ == "__main__":
    sys.exit(main())

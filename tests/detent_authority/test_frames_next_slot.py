"""A next whose wait elapsed while another session's answer streams is never answered 204 unseen.

One voter. S1 asks for a ~14 MB full copy and stalls its read, which holds the voter's one answer slot.
S2 (no store of `small`, which has a newer frame) asks a next with wait_ms 0. S2 gets no answer while S1
stalls, and a 200 with `small`'s frame once S1 drains. Without the guard before the idle answer
(service_runtime.cc, `framing && task.looked != applied`) S2 gets 204 at once.
test_frames_next_slot_mutant_no_look.patch removes that guard; test_mutant.sh runs the test against it.
A refusal of a starved authority measures nothing: 503 `not_ready` (its read lease lapsed, counted in /health's
`lease_refusals`; an uncounted one fails) or 503 `outcome_unknown` (its deadline expired; the same request is retried,
docs/AUTHORITY_ARCHITECTURE.md). Setup retries both; the measured step waits for a lease before it asks and repeats
a refused attempt whole. Any other answer to S2 while S1 streams fails.
Usage: test_frames_next_slot.py DETENT_AUTHORITY TLS_FIXTURE_DIR
"""

from __future__ import annotations

import json
import os
import shutil
import socket
import ssl
import subprocess
import sys
import time
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "support"))
from ports import lease_ports  # noqa: E402

CTX = {"cluster": "63" + "00" * 15, "group": "67" + "00" * 15, "epoch": "65" + "00" * 15}
TOKEN = "0123456789abcdef0123456789abcdef"
SEAL = 18446744073709551615
STALL_SECONDS = 3
LEASE_MS = 500  # A lease left to ask under: half of a lease's length.
ATTEMPTS = 5
UNAVAILABLE = (b"source_not_leader", b"not_ready", b"outcome_unknown")


def dechunk(body: bytes) -> bytes:
    out, at = bytearray(), 0
    while True:
        end = body.index(b"\r\n", at)
        n = int(body[at:end].split(b";")[0], 16)
        at = end + 2
        if not n:
            return bytes(out)
        out += body[at : at + n]
        at += n + 2


def parse(raw: bytes) -> tuple[int, dict[str, str], bytes]:
    split = raw.find(b"\r\n\r\n")
    if split < 0:
        return 0, {}, b""
    head = raw[:split].decode("latin-1").split("\r\n")
    headers = {k.strip().lower(): v.strip() for k, v in (line.split(":", 1) for line in head[1:])}
    body = raw[split + 4 :]
    if headers.get("transfer-encoding") == "chunked":
        body = dechunk(body)
    return int(head[0][9:12]), headers, body


class Authority:
    def __init__(self, binary: Path, certificates: Path) -> None:
        self.root = Path.cwd() / ".scratch" / f"frames-next-slot-{os.getpid()}"
        self.root.mkdir(parents=True)
        self.port = lease_ports(1)[0]
        tls = {
            "certificate": str(certificates / "one.pem"),
            "key": str(certificates / "one.key"),
            "ca": str(certificates / "ca.pem"),
        }
        configuration: dict[str, Any] = CTX | {
            "directory": str(self.root / "state"),
            "publisher_tls": tls,
            "publisher_bind": "127.0.0.1",
            "publisher_name": "localhost",
            "delivery_limits": {"timeout_ms": 30000},
            "secrets": "secrets.json",
        }
        if sys.platform.startswith("linux"):
            configuration["storage_backend"] = "native"
        secrets = self.root / "secrets.json"
        secrets.write_text(
            json.dumps({"credentials": [{"token": TOKEN, "producer": "writer", "namespaces": ["big", "small"]}]})
        )
        secrets.chmod(0o600)
        config = self.root / "authority.json"
        config.write_text(json.dumps(configuration))
        config.chmod(0o600)
        self.log = (self.root / "authority.log").open("wb")
        self.child = subprocess.Popen(
            [
                str(binary),
                "--config",
                str(config),
                "--port",
                str(self.port),
                "--runtime-dir",
                str(self.root / "runtime"),
            ],
            stdout=self.log,
            stderr=subprocess.STDOUT,
        )
        self.context = ssl.create_default_context(cafile=str(certificates / "ca.pem"))
        self.sequence = 0
        self.generation = 0

    def close(self) -> None:
        self.child.terminate()
        try:
            self.child.wait(10)
        except subprocess.TimeoutExpired:
            self.child.kill()
        self.log.close()

    def connect(self, small_window: bool = False) -> ssl.SSLSocket:
        raw = socket.socket()
        if small_window:
            raw.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 65536)
        raw.settimeout(10)
        raw.connect(("127.0.0.1", self.port))
        return self.context.wrap_socket(raw, server_hostname="localhost")

    @staticmethod
    def request(s: ssl.SSLSocket, path: str, body: dict[str, Any] | None) -> ssl.SSLSocket:
        if body is None:
            s.sendall(f"GET {path} HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\n\r\n".encode())
        else:
            data = json.dumps(body).encode()
            s.sendall(
                (
                    f"POST {path} HTTP/1.1\r\nHost: localhost\r\nAuthorization: Bearer {TOKEN}\r\n"
                    f"Content-Type: application/json\r\nConnection: close\r\nContent-Length: {len(data)}\r\n\r\n"
                ).encode()
                + data
            )
        return s

    def send(self, path: str, body: dict[str, Any] | None, small_window: bool = False) -> ssl.SSLSocket:
        return self.request(self.connect(small_window), path, body)

    def lease_refusals(self) -> int:
        status, _, body = self.call("/health", None, 10)
        assert status == 200, (status, body)
        return int(json.loads(body)["lease_refusals"])

    def wait_lease(self) -> None:
        """Returns once the authority's read lease has LEASE_MS left."""
        deadline = time.monotonic() + 30
        while True:
            status, _, body = self.call("/health", None, 5)
            if status == 200 and json.loads(body).get("lease_ms", 0) >= LEASE_MS:
                return
            assert time.monotonic() < deadline, "the authority's read lease did not renew"
            time.sleep(0.05)

    @staticmethod
    def drain(s: ssl.SSLSocket, timeout: float) -> bytes:
        s.settimeout(timeout)
        chunks = []
        while True:
            try:
                b = s.recv(1 << 20)
            except (ssl.SSLZeroReturnError, ConnectionResetError):
                break
            if not b:
                break
            chunks.append(b)
        s.close()
        return b"".join(chunks)

    def call(self, path: str, body: dict[str, Any] | None, timeout: float = 30) -> tuple[int, dict[str, str], bytes]:
        return parse(self.drain(self.send(path, body), timeout))

    def retry(self, path: str, body: dict[str, Any], timeout: float = 30) -> tuple[int, dict[str, str], bytes]:
        # A lapsed lease refuses with 503 source_not_leader or not_ready until it renews, and a request that outlasts
        # a starved authority's deadline answers outcome_unknown (its retry is the same request); setup hits both.
        deadline = time.monotonic() + 30
        while True:
            status, headers, answer = self.call(path, body, timeout)
            if status != 503 or not any(name in answer for name in UNAVAILABLE) or time.monotonic() >= deadline:
                return status, headers, answer
            time.sleep(0.1)

    def start(self) -> None:
        deadline = time.monotonic() + 20
        while True:
            assert self.child.poll() is None, "authority exited at startup"
            try:
                status, _, body = self.call("/health", None, 2)
                if status == 200 and json.loads(body).get("role") == 2:
                    break
            except OSError:
                pass
            assert time.monotonic() < deadline, "authority did not lead"
            time.sleep(0.05)
        for _ in range(200):
            status, _, body = self.call("/open", CTX | {"expected_generation": 0, "nonce": "6e" + "00" * 15})
            if status == 200:
                self.generation = json.loads(body)["generation"]  # the open's answer names it (D262)
                return
            time.sleep(0.05)
        raise AssertionError(f"open: {status} {body!r}")

    def write(self, namespace: str, operations: list[dict[str, Any]]) -> None:
        self.sequence += 1
        status, _, body = self.retry(
            "/transactions",
            CTX | {"generation": self.generation, "sequence": self.sequence, "namespace": namespace, "operations": operations},
        )
        assert status == 200, (status, body[:300])

    def open_session(self, names: list[list[str]]) -> str:
        status, _, body = self.retry("/distribution/session/open", {"profile": 1, "coding": "raw", "namespaces": names})
        assert status == 200, (status, body)
        return json.loads(body)["session"]


def next_body(session: str, names: list[list[str]], wait_ms: int) -> dict[str, Any]:
    return {"session": session, "namespaces": names, "wait_ms": wait_ms, "seal": SEAL}


def run(authority: Authority) -> None:
    next_path = "/distribution/session/next"
    authority.start()
    # Positions enabled and sealed: a session on `small` gets a 200.
    s0 = authority.open_session([["small"]])
    status = 0
    for j in range(200):
        authority.write("small", [{"key": f"small:boot{j}", "value": {"default": j}}])
        status, _, _ = authority.retry(next_path, next_body(s0, [["small"]], 200))
        if status == 200:
            break
        assert status == 204, status
    assert status == 200, "small never answered"
    # `big`: 160 x 12 keys, each a definition of 256 distinct overrides, about 14 MB as a raw full copy, more
    # than the answer's socket buffers hold.
    for i in range(160):
        authority.write(
            "big",
            [
                {
                    "key": f"big:{i:03d}{j:03d}",
                    "value": {
                        "default": 0,
                        "overrides": {f"g{i:03d}{j:03d}{k:03d}".ljust(24, "x"): 1 for k in range(256)},
                    },
                }
                for j in range(12)
            ],
        )
    sb = authority.open_session([["big"]])
    size = 0
    for _ in range(50):
        status, _, body = authority.retry(next_path, next_body(sb, [["big"]], 2000), 60)
        if status == 200:
            size = len(body)
            break
    assert size > 10_000_000, f"big's full copy is {size} bytes (status {status}): too small to hold the slot"

    s1 = authority.open_session([["big"]])
    s2 = authority.open_session([["small"]])
    for attempt in range(1, ATTEMPTS + 1):
        try:
            measure(authority, next_path, s1, s2)
            return
        except Refused as refused:
            print(f"attempt {attempt}: {refused}; asking again", flush=True)
    raise AssertionError(f"the authority's read lease lapsed in each of {ATTEMPTS} attempts")


class Refused(Exception):
    """The gate refused (503 `not_ready`): the authority's read lease had lapsed, so the attempt measured nothing."""


def gated(authority: Authority, counted: int, status: int, body: bytes) -> bool:
    """Whether a 503 is the starved authority's refusal, which measures nothing and repeats the attempt.

    `not_ready` must be a lapsed-lease refusal the authority counted; `outcome_unknown` is its expired deadline (the
    same request is retried). Any other answer, or an uncounted `not_ready`, is the caller's to fail on.
    """
    if status != 503:
        return False
    if b"outcome_unknown" in body:
        return True
    if b"not_ready" not in body:
        return False
    assert authority.lease_refusals() > counted, "not_ready refused while the authority counted no lapsed lease"
    return True


def measure(authority: Authority, next_path: str, s1: str, s2: str) -> None:
    authority.wait_lease()
    counted = authority.lease_refusals()
    held = authority.send(next_path, next_body(s1, [["big"]], 0), small_window=True)
    time.sleep(1.5)  # S1's answer streams into buffers its reader does not drain.
    probe = authority.connect()  # The handshake first: a slow build spends its time there, not between lease and ask.
    authority.wait_lease()
    asked = time.monotonic()
    authority.request(probe, next_path, next_body(s2, [["small"]], 0))
    # A TLS socket turns readable on session tickets alone: wait on application bytes instead.
    probe.settimeout(STALL_SECONDS)
    try:
        first: bytes | None = probe.recv(1 << 20)
    except TimeoutError:
        first = None
    if first is not None:
        status, _, body = parse(first + authority.drain(probe, 10))
        held.close()
        if gated(authority, counted, status, body):
            raise Refused("S2's next was refused while S1 streamed")
        raise AssertionError(
            f"S2's next (wait_ms 0, never looked at) got {status} after {time.monotonic() - asked:.3f} s "
            f"while S1 streamed: {body[:100]!r}"
        )
    status1, _, body1 = parse(authority.drain(held, 60))
    if gated(authority, counted, status1, body1):
        probe.close()
        raise Refused("S1's next was refused")
    assert status1 == 200 and len(body1) >= 10_000_000, f"S1 did not drain the full copy: {status1} {len(body1)}"
    status2, headers2, body2 = parse(authority.drain(probe, 30))
    if gated(authority, counted, status2, body2):
        raise Refused("S2's next was refused once the slot freed")
    assert status2 == 200 and headers2.get("content-type") == "application/vnd.detent.frames" and body2, (
        f"S2 was not answered with its frame once the slot freed: {status2} {body2[:200]!r}"
    )
    print(f"frames next slot: S1 drained {len(body1)} bytes; S2 waited, then got {len(body2)} bytes of frames")


def main() -> int:
    authority = Authority(Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve())
    try:
        run(authority)
    except AssertionError as error:
        print(f"FAIL: frames next slot: {error}")
        return 1
    finally:
        authority.close()
        shutil.rmtree(authority.root, ignore_errors=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())

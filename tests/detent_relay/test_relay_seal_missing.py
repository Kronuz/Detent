"""A 204 without a readable seal is a failed wait (row 11 of the seal stamp table,
docs/mechanisms/relay-mirror-wait.md; review R6-2).

A single voter and a relay mirroring "a" only (bench/idle-wakeups' Pair, interval 100 ms, relay
timeout_ms 2000, so each wait parks 1 s). The relay reads the authority through a TLS proxy that
rewrites `X-Detent-Seal` on every 204 answer to a next:
  pass      unchanged (the control, first and last)
  drop      no header
  garbage   "x7"
  overflow  "18446744073709551616" (2^64)
  negative  "-1"
  trailing  "7x"
Each mode starts at rest (Pair.settle) once the proxy has answered a 204 in it. Over 2.5 s at rest
a broken mode's 204s are failed waits: the relay syncs at least once, and at most once per 204 plus
its deadline. Then one write to "b", which moves no head of "a", seals about seal_after later; the
relay must serve that seal within 1.5 s. Read as idle, a broken 204 would leave it to the relay's
deadline sync, 30 s.

    test_relay_seal_missing.py BUILD
"""

from __future__ import annotations

import json
import socket
import ssl
import sys
import threading
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "bench" / "idle-wakeups"))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "support"))
from pair import MIRROR, READER, Pair
from ports import lease_ports

LIMIT_S = 1.5
REST_S = 2.5
NEXT = b"/distribution/session/next"
SEALS: dict[str, list[bytes] | None] = {
    "pass": None,
    "drop": [],
    "garbage": [b"x7"],
    "overflow": [b"18446744073709551616"],
    "negative": [b"-1"],
    "trailing": [b"7x"],
}
MODES = ["pass", "drop", "garbage", "overflow", "negative", "trailing", "pass"]


def check(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def read_head(conn: ssl.SSLSocket) -> bytes:
    data = b""
    while b"\r\n\r\n" not in data and len(data) < 1 << 16:
        chunk = conn.recv(65536)
        if not chunk:
            break
        data += chunk
    return data


class SealProxy:
    """127.0.0.1:port (TLS, the Pair's certificate) to the authority (TLS), one request per
    connection; a next's 204 leaves with its seal header as `mode` says."""

    def __init__(self, target: int, certificate: str, key: str, ca: str) -> None:
        self.target, self.mode = target, "pass"
        self.counts: dict[str, int] = {}
        self.lock = threading.Lock()
        self.server_context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        self.server_context.load_cert_chain(certificate, key)
        self.client_context = ssl.create_default_context(cafile=ca)
        (self.port,) = lease_ports(1)
        self.listener = socket.socket()
        self.listener.bind(("127.0.0.1", self.port))
        self.listener.listen(64)
        threading.Thread(target=self.accept, daemon=True).start()

    def count(self, name: str) -> None:
        with self.lock:
            self.counts[name] = self.counts.get(name, 0) + 1

    def snapshot(self) -> dict[str, int]:
        with self.lock:
            return dict(self.counts)

    def accept(self) -> None:
        while True:
            raw, _ = self.listener.accept()
            threading.Thread(target=self.handle, args=(raw,), daemon=True).start()

    def rewrite(self, head: bytes, mode: str) -> bytes:
        lines = head.split(b"\r\n")
        kept = [
            line for line in lines if not line.lower().startswith(b"x-detent-seal:")
        ]
        values = SEALS[mode]
        if values is None:
            return head
        return b"\r\n".join(kept + [b"X-Detent-Seal: " + value for value in values])

    def handle(self, raw: socket.socket) -> None:
        try:
            client = self.server_context.wrap_socket(raw, server_side=True)
        except (OSError, ssl.SSLError):
            raw.close()
            return
        upstream = None
        try:
            request = read_head(client)
            head, _, body = request.partition(b"\r\n\r\n")
            length = 0
            for line in head.split(b"\r\n")[1:]:
                if line.lower().startswith(b"content-length:"):
                    length = int(line.split(b":", 1)[1])
            while len(body) < length and (chunk := client.recv(65536)):
                body += chunk
            path = head.split(b" ", 2)[1] if b" " in head else b""
            self.count(path.decode(errors="replace").rsplit("/", 1)[-1])
            upstream = self.client_context.wrap_socket(
                socket.create_connection(("127.0.0.1", self.target)),
                server_hostname="localhost",
            )
            upstream.sendall(head + b"\r\n\r\n" + body)
            response = read_head(upstream)
            answer, _, rest = response.partition(b"\r\n\r\n")
            status = answer.split(b" ", 2)[1] if b" " in answer else b""
            if path == NEXT and status == b"204":
                mode = self.mode
                client.sendall(self.rewrite(answer, mode) + b"\r\n\r\n" + rest)
                self.count(f"204 {mode}")
            else:
                client.sendall(response)
                while chunk := upstream.recv(65536):
                    client.sendall(chunk)
        except (OSError, ssl.SSLError, ValueError, IndexError):
            pass
        finally:
            for conn in (client, upstream):
                if conn is not None:
                    try:
                        conn.close()
                    except OSError:
                        pass


class Proxied(Pair):
    def launch(self, name: str, command: list[str]) -> None:
        if name == "relay":
            path = self.root / "detent-relay.json"
            configuration = json.loads(path.read_text())
            self.proxy = SealProxy(
                self.authority_port,
                str(self.certificates / "one.pem"),
                str(self.certificates / "one.key"),
                self.ca,
            )
            configuration["mirror"]["timeout_ms"] = 2000
            configuration["mirror"]["namespaces"] = ["a"]
            configuration["mirror"]["upstreams"] = [
                {"address": "127.0.0.1", "port": self.proxy.port}
            ]
            path.write_text(json.dumps(configuration))
            path.chmod(0o600)
        super().launch(name, command)


def main() -> int:
    with Proxied(Path(sys.argv[1]).resolve(), interval_ms=100) as pair:

        def syncs() -> int:
            return int(
                (pair.health(pair.relay_port) or {}).get("mirror", {}).get("syncs", 0)
            )

        def answered(mode: str) -> int:
            return pair.proxy.snapshot().get(f"204 {mode}", 0)

        for mode in MODES:
            pair.settle()
            pair.proxy.mode = mode
            first = answered(mode)
            deadline = time.monotonic() + 10
            while answered(mode) == first:
                check(
                    time.monotonic() < deadline, f"{mode}: no next answered 204 in 10 s"
                )
                time.sleep(0.01)
            rest, answers = syncs(), answered(mode)
            time.sleep(REST_S)
            synced, answers = syncs() - rest, answered(mode) - answers
            before = pair.settle()
            pair.sequence += 1
            pair.write(
                "/transactions",
                {
                    "generation": pair.generation,
                    "sequence": pair.sequence,
                    "namespace": "b",
                    "operations": [
                        {"key": "b:k0", "value": {"default": pair.sequence}}
                    ],
                },
            )
            deadline = time.monotonic() + 10
            while (target := pair.layouts_seal(pair.authority_port, MIRROR)) in (
                before,
                None,
            ):
                check(
                    time.monotonic() < deadline,
                    f"{mode}: the authority never sealed the write",
                )
                time.sleep(0.005)
            sealed = time.monotonic()
            reached = None
            while reached is None and time.monotonic() - sealed < LIMIT_S:
                if pair.layouts_seal(pair.relay_port, READER) == target:
                    reached = time.monotonic() - sealed
                time.sleep(0.01)
            print(
                f"{mode}: at rest {REST_S} s: {answers} 204s, {synced} syncs; seal {before} -> {target}: "
                + (
                    f"relay in {reached * 1000:.0f} ms"
                    if reached is not None
                    else f"MISS after {LIMIT_S} s"
                ),
                flush=True,
            )
            if mode == "pass":
                check(synced <= 1, f"{mode}: {synced} syncs at rest")
            else:
                check(
                    1 <= synced <= answers + 1,
                    f"{mode}: {synced} syncs for {answers} broken 204s at rest",
                )
            check(
                reached is not None,
                f"{mode}: the relay did not serve seal {target} within {LIMIT_S} s",
            )
    return 0


if __name__ == "__main__":
    sys.exit(main())

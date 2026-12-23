"""The descriptor budget holds at every reactor count: max_clients beside what the daemon opens itself.

usage: test_descriptor_budget.py DETENT_AUTHORITY

Under an open files limit of 200, at --reactors 1, 4, 16 and 64, a single-voter authority:
1. With the default max_clients (1024, which never fits), either shrinks it to K with a warning and then
   serves K connections held at once (a health answer on each, twice, and a transaction on the last), or,
   when not one connection fits beside its own descriptors, exits 78 (EX_CONFIG) naming the limit.
2. Given --max-clients K + 1 explicitly, exits 78; given K, starts.
3. At --reactors 16, given --max-clients 136 (what a reserve of 64 allowed), exits 78.
"""

from __future__ import annotations

import json
import re
import resource
import shutil
import socket
import subprocess
import sys
import time
from pathlib import Path

LIMIT = 200
TOKEN = "authority-test-token-000000000000000000000000"
IDENTITY = {
    "cluster": "63" + "00" * 15,
    "group": "67" + "00" * 15,
    "epoch": "65" + "00" * 15,
}


class Daemon:
    def __init__(self, binary: Path, root: Path, name: str, args: list[str]) -> None:
        self.log = root / f"{name}.log"
        shutil.rmtree(root / "data", ignore_errors=True)
        # Soft and hard alike, so the daemon cannot raise it.
        self.process = subprocess.Popen(
            ["sh", "-c", f'ulimit -n {LIMIT} && exec "$@"', "sh", str(binary)]
            + ["--config", str(root / "config.json"), "--port", "0"]
            + ["--runtime-dir", str(root / f"run-{name}"), *args],
            stdout=self.log.open("wb"),
            stderr=subprocess.STDOUT,
        )

    def text(self) -> str:
        return self.log.read_text(errors="replace")

    def port(self) -> int | None:
        """The bound port, or None once the daemon exited; fails after 10 s of neither."""
        for _ in range(200):
            found = re.search(r"listening( with [A-Z]+)? on [^ ]*:(\d+)", self.text())
            if found:
                return int(found.group(2))
            if self.process.poll() is not None:
                return None
            time.sleep(0.05)
        raise AssertionError(
            f"neither listening nor exited within 10 s: {self.text()[-400:]}"
        )

    def stop(self) -> None:
        if self.process.poll() is None:
            self.process.terminate()
        try:
            self.process.wait(15)
        except subprocess.TimeoutExpired:
            self.process.kill()
            self.process.wait()


def request(
    sock: socket.socket, method: str, path: str, body: dict | None = None
) -> tuple[int, str]:
    data = json.dumps(body).encode() if body is not None else b""
    sock.sendall(
        (
            f"{method} {path} HTTP/1.1\r\nHost: localhost\r\nAuthorization: Bearer {TOKEN}\r\n"
            f"Content-Type: application/json\r\nContent-Length: {len(data)}\r\n\r\n"
        ).encode()
        + data
    )
    buffer = b""
    while b"\r\n\r\n" not in buffer:
        chunk = sock.recv(65536)
        if not chunk:
            return 0, "closed before a response"
        buffer += chunk
    head, rest = buffer.split(b"\r\n\r\n", 1)
    found = re.search(rb"(?i)content-length:\s*(\d+)", head)
    length = int(found.group(1)) if found else 0
    while len(rest) < length:
        chunk = sock.recv(65536)
        if not chunk:
            break
        rest += chunk
    return int(head.split()[1]), rest[:length].decode(errors="replace")


def exits_78(daemon: Daemon, what: str) -> None:
    try:
        code = daemon.process.wait(10)
    except subprocess.TimeoutExpired:
        daemon.stop()
        raise AssertionError(
            f"{what}: expected exit 78 (EX_CONFIG) within 10 s, the daemon is still running"
        )
    assert code == 78, (
        f"{what}: exit {code}, expected 78 (EX_CONFIG): {daemon.text()[-400:]}"
    )
    assert "open files limit" in daemon.text(), (
        f"{what}: the refusal does not name the open files limit"
    )


def serves(daemon: Daemon, port: int, clients: int, reactors: int) -> None:
    """Holds `clients` connections at once, each answering a health request twice, then commits on the last."""
    held: list[socket.socket] = []
    try:
        for index in range(clients):
            sock = socket.create_connection(("127.0.0.1", port), timeout=5)
            held.append(sock)
            try:
                status, body = request(sock, "GET", "/health")
            except OSError as error:
                status, body = 0, repr(error)
            assert status == 200, (
                f"--reactors {reactors}: connection {index + 1} of the {clients} max_clients allows "
                f"was not served: {status} {body[:200]}; log: {daemon.text()[-300:]}"
            )
        for index, sock in enumerate(held):
            try:
                status, body = request(sock, "GET", "/health")
            except OSError as error:
                status, body = 0, repr(error)
            assert status == 200, (
                f"--reactors {reactors}: with {clients} connections held, connection {index + 1} "
                f"lost its answer: {status} {body[:200]}"
            )
        last = held[-1]
        for _ in range(200):
            status, body = request(
                last,
                "POST",
                "/open",
                IDENTITY | {"expected_generation": 0, "nonce": "61" + "00" * 15},
            )
            if '"applied"' in body:
                break
            time.sleep(0.05)
        assert '"applied"' in body, (
            f"--reactors {reactors}: open on the last connection: {status} {body[:200]}"
        )
        generation = json.loads(body)["generation"]  # the open's answer names it (D262)
        status, body = request(
            last,
            "POST",
            "/transactions",
            IDENTITY
            | {
                "generation": generation,
                "sequence": 1,
                "namespace": "ns",
                "operations": [
                    {
                        "key": "ns:k",
                        "value": {"default": 1},
                        "expected_revision": 0,
                        "absent_namespace_revision": 0,
                    }
                ],
            },
        )
        assert '"applied"' in body, (
            f"--reactors {reactors}: transaction on the last connection: {status} {body[:200]}"
        )
        assert daemon.process.poll() is None, (
            f"--reactors {reactors}: the daemon exited {daemon.process.returncode}"
        )
        assert "Too many open files" not in daemon.text(), (
            f"--reactors {reactors}: {daemon.text()[-300:]}"
        )
    finally:
        for sock in held:
            sock.close()


def main() -> int:
    binary = Path(sys.argv[1]).resolve()
    _, hard = resource.getrlimit(resource.RLIMIT_NOFILE)
    resource.setrlimit(resource.RLIMIT_NOFILE, (min(4096, hard), hard))
    scratch = Path.cwd() / ".scratch"
    scratch.mkdir(exist_ok=True)
    root = Path(
        subprocess.check_output(
            ["mktemp", "-d", str(scratch / "descriptor-budget.XXXXXX")], text=True
        ).strip()
    )
    try:
        (root / "config.json").write_text(
            json.dumps(IDENTITY | {"directory": "data", "secrets": "secrets.json"})
        )
        (root / "secrets.json").write_text(
            json.dumps(
                {
                    "credentials": [
                        {"token": TOKEN, "producer": "writer", "namespaces": ["ns"]}
                    ]
                }
            )
        )
        for name in ("config.json", "secrets.json"):
            (root / name).chmod(0o600)
        for reactors in (1, 4, 16, 64):
            flag = ["--reactors", str(reactors)]
            daemon = Daemon(binary, root, f"default-{reactors}", flag)
            try:
                port = daemon.port()
                if port is None:
                    exits_78(daemon, f"--reactors {reactors}, the default max_clients")
                    exits_78(
                        Daemon(
                            binary,
                            root,
                            f"one-{reactors}",
                            [*flag, "--max-clients", "1"],
                        ),
                        f"--reactors {reactors}, --max-clients 1",
                    )
                    print(
                        f"--reactors {reactors}: not one connection fits under {LIMIT}; exit 78"
                    )
                    continue
                lowered = re.search(r"max_clients lowered to (\d+)", daemon.text())
                assert lowered, (
                    f"--reactors {reactors}: the default 1024 was not lowered: {daemon.text()[-300:]}"
                )
                clients = int(lowered.group(1))
                serves(daemon, port, clients, reactors)
            finally:
                daemon.stop()
            exits_78(
                Daemon(
                    binary,
                    root,
                    f"over-{reactors}",
                    [*flag, "--max-clients", str(clients + 1)],
                ),
                f"--reactors {reactors}, --max-clients {clients + 1}",
            )
            fitting = Daemon(
                binary, root, f"fits-{reactors}", [*flag, "--max-clients", str(clients)]
            )
            try:
                assert fitting.port() is not None, (
                    f"--reactors {reactors}, --max-clients {clients}: {fitting.text()[-300:]}"
                )
            finally:
                fitting.stop()
            print(
                f"--reactors {reactors}: max_clients lowered to {clients}, every one served; {clients + 1} exits 78"
            )
        exits_78(
            Daemon(
                binary, root, "review", ["--reactors", "16", "--max-clients", "136"]
            ),
            "--reactors 16, --max-clients 136",
        )
        print(
            "descriptor budget: every reactor count holds its max_clients under an open files limit of 200"
        )
        return 0
    finally:
        shutil.rmtree(root, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())

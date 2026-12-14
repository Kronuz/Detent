"""Voters authenticate by the SPKI pin of their key (A1 of authority-spki-pins).

usage: test_spki_pins.py DETENT_AUTHORITY TLS_FIXTURE
  renewed: node 1 presents a renewed certificate (another certificate, the same key); the three
           voters pin the key and form a cluster, all ready.
  other-key: node 3 presents a CA-signed certificate with three's subject and names on another
             key, and pins that key for itself; nodes 1 and 2 pin three's own key, refuse it,
             form their quorum, and node 3 never reports ready.
"""

from __future__ import annotations

import http.client
import json
import os
import shutil
import ssl
import subprocess
import sys
import time
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "support"))
from ports import lease_ports  # noqa: E402

TOKEN = "0123456789abcdef0123456789abcdef"
CONTEXT = {
    "cluster": "63" + "00" * 15,
    "group": "67" + "00" * 15,
    "epoch": "65" + "00" * 15,
}
HOLD = 6.0


def pin(certificates: Path, name: str) -> str:
    return (certificates / f"{name}.spki").read_text().strip()


def private_authority(path: Path, configuration: dict[str, Any]) -> None:
    """The authority's configuration beside its one private secrets file."""
    secrets = path.with_name(f"{path.stem}-secrets.json")
    secrets.write_text(json.dumps({"credentials": configuration["credentials"]}))
    secrets.chmod(0o600)
    main = {k: v for k, v in configuration.items() if k != "credentials"}
    path.write_text(json.dumps(main | {"secrets": secrets.name}))
    path.chmod(0o600)


def health(port: int, context: ssl.SSLContext) -> dict[str, Any] | None:
    connection = http.client.HTTPSConnection(
        "localhost", port, timeout=2, context=context
    )
    try:
        connection.request("GET", "/v1/health", headers={"Connection": "close"})
        return json.loads(connection.getresponse().read())
    except (OSError, http.client.HTTPException, ValueError):
        return None
    finally:
        connection.close()


class Cluster:
    """Three voters; `presented[i]` names the certificate files voter i+1 presents, and `own[i]`
    the pin that voter lists for itself (`pins[i]` is what the others list for voter i+1)."""

    def __init__(
        self,
        binary: Path,
        certificates: Path,
        directory: Path,
        presented: list[str],
        own: list[str],
    ) -> None:
        self.directory = directory
        directory.mkdir(parents=True)
        self.ports = lease_ports(6)
        names = ["one", "two", "three"]
        for index in range(3):
            voters = [
                {
                    "id": peer + 1,
                    "host": "127.0.0.1",
                    "port": self.ports[peer],
                    "spki_sha256": pin(
                        certificates, own[peer] if peer == index else names[peer]
                    ),
                }
                for peer in range(3)
            ]
            tls = {
                "certificate": str(certificates / f"{presented[index]}.pem"),
                "key": str(certificates / f"{presented[index]}.key"),
                "ca": str(certificates / "ca.pem"),
            }
            configuration: dict[str, Any] = CONTEXT | {
                "node": index + 1,
                "voters": voters,
                "directory": str(directory / f"state-{index}"),
                "peer_tls": tls,
                "publisher_tls": tls,
                "publisher_bind": "127.0.0.1",
                "publisher_name": "localhost",
                "credentials": [
                    {"token": TOKEN, "producer": "writer", "namespaces": ["ns"]}
                ],
            }
            if sys.platform.startswith("linux"):
                configuration["storage_backend"] = "native"
            private_authority(directory / f"node-{index}.json", configuration)
        self.context = ssl.create_default_context(cafile=str(certificates / "ca.pem"))
        self.children: list[subprocess.Popen[bytes]] = []
        for index in range(3):
            log = (directory / f"node-{index}.log").open("ab")
            self.children.append(
                subprocess.Popen(
                    [
                        str(binary),
                        "--config",
                        str(directory / f"node-{index}.json"),
                        "--port",
                        str(self.ports[index + 3]),
                        "--runtime-dir",
                        str(directory / f"runtime-{index}"),
                    ],
                    stdout=log,
                    stderr=subprocess.STDOUT,
                )
            )

    def health(self, index: int) -> dict[str, Any] | None:
        return health(self.ports[index + 3], self.context)

    def ready(self, members: list[int], timeout: float = 30) -> None:
        """Every member reports ready under exactly one leader among them."""
        deadline = time.monotonic() + timeout
        bodies: dict[int, dict[str, Any] | None] = {}
        while time.monotonic() < deadline:
            bodies = {i: self.health(i) for i in members}
            if all(b and b.get("ready") is True for b in bodies.values()):
                if sum(1 for b in bodies.values() if b and b.get("role") == 2) == 1:
                    return
            time.sleep(0.05)
        logs = {
            i: (self.directory / f"node-{i}.log").read_text(errors="replace")[-2000:]
            for i in members
        }
        states = {i: (b or {}).get("ready") for i, b in bodies.items()}
        raise AssertionError(
            f"voters {members} never all ready: {states}, children {[c.poll() for c in self.children]}, logs {logs}"
        )

    def never_ready(self, index: int, seconds: float) -> None:
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            body = self.health(index)
            if body is not None and body.get("ready") is True:
                raise AssertionError(f"voter {index + 1} was admitted: {body}")
            time.sleep(0.1)

    def close(self) -> None:
        for child in self.children:
            if child.poll() is None:
                child.kill()
                child.wait(timeout=10)
        shutil.rmtree(self.directory, ignore_errors=True)


def main() -> int:
    binary = Path(sys.argv[1]).resolve()
    certificates = Path(sys.argv[2]).resolve()
    root = Path.cwd() / ".scratch" / f"spki-pins-{os.getpid()}"

    # The fixtures are what the cases claim: the same key under another certificate, and another
    # key under a certificate with the same subject.
    assert pin(certificates, "one-renewed") == pin(certificates, "one")
    assert (certificates / "one-renewed.pem").read_bytes() != (
        certificates / "one.pem"
    ).read_bytes()
    assert pin(certificates, "three-other") != pin(certificates, "three")

    cluster = Cluster(
        binary,
        certificates,
        root / "renewed",
        presented=["one-renewed", "two", "three"],
        own=["one", "two", "three"],
    )
    try:
        cluster.ready([0, 1, 2])
        print("renewed: a renewed certificate on the same key is admitted", flush=True)
    finally:
        cluster.close()

    cluster = Cluster(
        binary,
        certificates,
        root / "other-key",
        presented=["one", "two", "three-other"],
        own=["one", "two", "three-other"],
    )
    try:
        cluster.ready([0, 1])
        cluster.never_ready(2, HOLD)
        print("other-key: a certificate on another key is refused", flush=True)
    finally:
        cluster.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())

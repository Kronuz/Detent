"""A single-voter detent-authority and a detent-relay mirroring it, on fresh state under .scratch."""

from __future__ import annotations

import http.client
import json
import os
import shutil
import signal
import ssl
import subprocess
import sys
import tempfile
import time
from pathlib import Path
from typing import Any, Self

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tests" / "support"))
from ports import lease_ports

CONTEXT = {
    "cluster": "63" + "00" * 15,
    "group": "67" + "00" * 15,
    "epoch": "65" + "00" * 15,
}
WRITER = "a1" * 16
FIRST = "d4" * 16  # a second producer, which opens first
MIRROR = "b2" * 16
READER = "c3" * 16
NAMES = ["a", "b"]
LAYOUT = {
    "seal_transactions": 3,
    "period": 4,
    "carry_bytes": 64,
    "carry_count": 2,
    "alpha_num": 8,
    "alpha_den": 1,
}


def private(path: Path, value: dict[str, Any]) -> Path:
    path.write_text(json.dumps(value))
    path.chmod(0o600)
    return path


def private_relay(path: Path, configuration: dict[str, Any]) -> Path:
    """The relay's detent-relay.json beside its one private secrets file (`secrets`, by path)."""
    mirror = dict(configuration["mirror"])
    secrets = {
        "credentials": configuration["credentials"],
        "upstream_token": mirror.pop("token"),
    }
    secrets_path = private(path.with_name(f"{path.stem}-secrets.json"), secrets)
    main = {k: v for k, v in configuration.items() if k != "credentials"}
    main |= {"mirror": mirror, "secrets": secrets_path.name}
    path.write_text(json.dumps(main))
    return path


def private_authority(path: Path, configuration: dict[str, Any]) -> Path:
    """The authority's detent-authority.json beside its one private secrets file (`secrets`, by path)."""
    secrets = private(
        path.with_name(f"{path.stem}-secrets.json"),
        {"credentials": configuration["credentials"]},
    )
    main = {k: v for k, v in configuration.items() if k != "credentials"}
    return private(path, main | {"secrets": secrets.name})


class Pair:
    """Starts both processes on enter, writes `transactions` to every name, waits until the relay
    mirrors them, and stops both on exit. The relay syncs every `interval_ms` (its default 250)."""

    def __init__(
        self, build: Path, transactions: int = 12, interval_ms: int = 250
    ) -> None:
        self.source = Path(__file__).resolve().parents[2]
        self.authority = build / "src/detent-authority"
        self.relay = build / "src/detent-relay"
        for binary in (self.authority, self.relay):
            if not binary.is_file():
                raise RuntimeError(f"missing {binary}")
        self.transactions = transactions
        self.interval_ms = interval_ms
        self.children: dict[str, subprocess.Popen[bytes]] = {}
        self.authority_port, self.relay_port = lease_ports(2)
        scratch = self.source / ".scratch"
        scratch.mkdir(exist_ok=True)
        self.root = Path(tempfile.mkdtemp(prefix="idle-pair-", dir=scratch))
        self.certificates = self.root / "certificates"
        self.ca = str(self.certificates / "ca.pem")
        self.sequence = 0
        self.generation = 0  # the writer's, which its open answers

    def __enter__(self) -> Self:
        try:
            self.start()
        except BaseException:
            self.dump()
            self.stop()
            raise
        return self

    def __exit__(self, *_: object) -> None:
        self.stop()

    def connection(self, port: int) -> http.client.HTTPSConnection:
        context = ssl.create_default_context(cafile=self.ca)
        return http.client.HTTPSConnection(
            "localhost", port, context=context, timeout=10
        )

    def call(
        self,
        port: int,
        path: str,
        body: dict[str, Any] | None = None,
        token: str = WRITER,
    ) -> tuple[int, bytes]:
        status, _, answer = self.exchange(port, path, body, token)
        return status, answer

    def exchange(
        self,
        port: int,
        path: str,
        body: dict[str, Any] | None = None,
        token: str = WRITER,
    ) -> tuple[int, dict[str, str], bytes]:
        """call(), with the answer's headers (lowercase names)."""
        connection = self.connection(port)
        try:
            headers = {"Connection": "close"}
            if body is None:
                connection.request("GET", path, headers=headers)
            else:
                headers["Authorization"] = f"Bearer {token}"
                headers["Content-Type"] = "application/json"
                connection.request("POST", path, json.dumps(body), headers)
            response = connection.getresponse()
            answer = response.read()
            return (
                response.status,
                {name.lower(): value for name, value in response.getheaders()},
                answer,
            )
        finally:
            connection.close()

    def health(self, port: int) -> dict[str, Any] | None:
        try:
            status, body = self.call(port, "/health")
        except (OSError, http.client.HTTPException):
            return None
        result: dict[str, Any] | None = json.loads(body) if status == 200 else None
        return result

    def wait(self, name: str, ready: Any, timeout: float = 60) -> dict[str, Any]:
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            child = self.children[name]
            if child.poll() is not None:
                raise RuntimeError(f"{name} exited {child.returncode}")
            port = self.authority_port if name == "authority" else self.relay_port
            health = self.health(port)
            if health and ready(health):
                return health
            time.sleep(0.05)
        raise RuntimeError(f"{name} never became ready")

    def write(
        self, path: str, fields: dict[str, Any], token: str = WRITER
    ) -> dict[str, Any]:
        deadline = time.monotonic() + 30
        while time.monotonic() < deadline:
            status, body = self.call(
                self.authority_port, path, CONTEXT | fields, token
            )
            if status == 200:
                result: dict[str, Any] = json.loads(body)
                return result
            time.sleep(0.05)
        raise RuntimeError(f"{path} was not applied")

    def wait_history(self, timeout: float = 30) -> None:
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            status, _ = self.call(
                self.authority_port,
                "/history/layouts",
                {"namespaces": NAMES},
                token=MIRROR,
            )
            if status == 200:
                return
            time.sleep(0.02)
        raise RuntimeError("the authority's history never became available")

    def layouts_seal(self, port: int, token: str) -> int | None:
        """The seal of the upstream's layouts table, or None while it serves no history. Every
        configuration here mirrors "a"."""
        status, body = self.call(
            port, "/history/layouts", {"namespaces": ["a"]}, token
        )
        return int.from_bytes(body[24:32], "little") if status == 200 else None

    def settle(self, timeout: float = 30) -> int:
        """Waits until the authority owes no seal and the relay serves its seal; returns that seal.
        It owes none once its layouts seal reaches the index it had applied in a health snapshot
        captured after this call began, so after every write that returned before it. D136 seals a
        change seal_after after it, so a check that no seal lands must start here."""
        began = time.monotonic()
        deadline = began + timeout
        while time.monotonic() < deadline:
            asked = time.monotonic()
            health = self.health(self.authority_port) or {}
            applied, age = health.get("applied"), health.get("snapshot_age_ms")
            fresh = (
                applied is not None
                and age is not None
                and asked - (age + 1) / 1000 > began
            )
            seal = self.layouts_seal(self.authority_port, MIRROR) if fresh else None
            if (
                seal is not None
                and seal >= applied
                and self.layouts_seal(self.relay_port, READER) == seal
            ):
                return seal
            time.sleep(0.01)
        raise RuntimeError("the authority's seal never settled at the relay")

    def launch(self, name: str, command: list[str]) -> None:
        with (self.root / f"{name}.log").open("wb") as log:
            self.children[name] = subprocess.Popen(
                command, stdout=log, stderr=subprocess.STDOUT
            )

    def start(self) -> None:
        subprocess.run(
            [
                "cmake",
                f"-DOUTPUT={self.certificates}",
                f"-DOPENSSL={shutil.which('openssl')}",
                "-P",
                str(self.source / "tests/detent_authority/tls_certificates.cmake"),
            ],
            check=True,
            stdout=subprocess.DEVNULL,
            env={
                **os.environ,
                "OPENSSL_CONF": str(
                    self.source / "tests/detent_authority/tls_ambient.cnf"
                ),
            },
        )
        tls = {
            "certificate": str(self.certificates / "one.pem"),
            "key": str(self.certificates / "one.key"),
            "ca": self.ca,
        }
        authority = private_authority(
            self.root / "detent-authority.json",
            CONTEXT
            | {
                "directory": str(self.root / "authority-data"),
                "publisher_tls": tls,
                "publisher_bind": "127.0.0.1",
                "publisher_name": "localhost",
                "application_limits": {"state_bytes": 8 << 20, "layout": LAYOUT},
                "credentials": [
                    {"token": WRITER, "producer": "writer", "namespaces": NAMES},
                    {"token": FIRST, "producer": "first", "namespaces": NAMES},
                    {
                        "token": MIRROR,
                        "producer": "relay",
                        "principal": "relay",
                        "publish": False,
                        "namespaces": ["*"],
                    },
                ],
            },
        )
        self.launch(
            "authority",
            [
                str(self.authority),
                "--config",
                str(authority),
                "--port",
                str(self.authority_port),
                "--runtime-dir",
                str(self.root / "authority-run"),
            ],
        )
        self.wait("authority", lambda health: health.get("ready"))
        # The first producer's open takes generation 1; the writer sends the one its own open answers (D262).
        self.write(
            "/open", {"expected_generation": 0, "nonce": "6f" + "00" * 15}, FIRST
        )
        opened = self.write(
            "/open", {"expected_generation": 0, "nonce": "6e" + "00" * 15}
        )
        self.generation = opened["generation"]
        for step in range(self.transactions):
            self.sequence += 1
            name = NAMES[step % len(NAMES)]
            receipt = self.write(
                "/transactions",
                {
                    "generation": self.generation,
                    "sequence": self.sequence,
                    "namespace": name,
                    "operations": [
                        {"key": f"{name}:k{step % 5}", "value": {"default": step}}
                    ],
                },
            )
            if receipt.get("status") != "applied":
                raise RuntimeError(f"transaction refused: {receipt}")
        # The history answers a few hundred ms after the last write; a relay started before then
        # fails its first sync and retries one interval later, a minute in the idle count.
        self.wait_history()
        relay = private_relay(
            self.root / "detent-relay.json",
            {
                "address": "127.0.0.1",
                "port": self.relay_port,
                "hostname": "localhost",
                "certificate": tls["certificate"],
                "private_key": tls["key"],
                "ca": self.ca,
                "mirror": {
                    "directory": str(self.root / "mirror"),
                    "cluster": CONTEXT["cluster"],
                    "namespaces": NAMES,
                    "upstreams": [
                        {"address": "127.0.0.1", "port": self.authority_port}
                    ],
                    "token": MIRROR,
                    "interval_ms": self.interval_ms,
                },
                "credentials": [
                    {
                        "token": READER,
                        "principal": "reader",
                        "policy_epoch": 1,
                        "namespaces": ["*"],
                    }
                ],
            },
        )
        self.launch(
            "relay",
            [
                str(self.relay),
                "--config",
                str(relay),
                "--runtime-dir",
                str(self.root / "relay-run"),
            ],
        )
        self.wait(
            "relay",
            lambda health: (
                health.get("ready") and health.get("mirror", {}).get("ready")
            ),
        )

    def dump(self) -> None:
        for name in self.children:
            log = self.root / f"{name}.log"
            if log.exists():
                tail = log.read_text(errors="replace")[-4000:]
                print(f"--- {name}.log (end)\n{tail}", flush=True)

    def stop(self) -> None:
        for child in self.children.values():
            if child.poll() is None:
                child.send_signal(signal.SIGTERM)
        for child in self.children.values():
            try:
                child.wait(20)
            except subprocess.TimeoutExpired:
                child.kill()
                child.wait()
        self.children.clear()
        shutil.rmtree(self.root, ignore_errors=True)

"""A three-voter authority at rest wakes only for its deadlines and its peers' frames (D124).

Three daemon processes elect a leader, commit one transaction and then sit idle for 10 s.
Each voter's `/health` gives its owner turns (`owner_turn_ns.count`) and the frames it
admitted (`peer_decoded_to_admitted_ns`), read at both ends of the window:

1. Turns: at most twice the wakes the window owes, its frames plus its deadlines (a health
   report every 250 ms, and the leader's 100 ms heartbeats), plus a margin. An owner that polls
   every 1 ms takes about ten times that.
2. Admission: a frame that arrives while its owner sleeps is admitted by the turn its wake
   starts. At most 5% of the window's frames wait above 16 ms; an owner that only wakes for its
   deadlines leaves most of them waiting tens of milliseconds.

`--persist TEST` runs test_multi_voter_idle_persist.cc's three in-process voters on the same
configurations instead: a follower's input that waits on its Worker's persistence waits for the
write's wake, not a 1 ms poll.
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
from typing import Any, BinaryIO

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "support"))
from ports import lease_ports

TOKEN = "0123456789abcdef0123456789abcdef"
CONTEXT = {
    "cluster": "63" + "00" * 15,
    "group": "67" + "00" * 15,
    "epoch": "65" + "00" * 15,
}
WINDOW = 10.0
HEALTH_MS = 250
HEARTBEAT_MS = 100  # the configuration's default `heartbeat`
# The upper bound of the 16 ms bucket in kronuz::metrics::duration_bounds_ns.
PROMPT_BUCKETS = 8
LATE_SHARE = 0.05


def request(
    port: int,
    context: ssl.SSLContext,
    path: str,
    fields: dict[str, Any] | None = None,
    token: str = TOKEN,
    timeout: float = 2,
) -> tuple[int, dict[str, Any]]:
    connection = http.client.HTTPSConnection(
        "localhost", port, timeout=timeout, context=context
    )
    try:
        if fields is None:
            connection.request("GET", path, headers={"Connection": "close"})
        else:
            connection.request(
                "POST",
                path,
                json.dumps(CONTEXT | fields),
                {"Authorization": f"Bearer {token}", "Connection": "close"},
            )
        response = connection.getresponse()
        return response.status, json.loads(response.read())
    finally:
        connection.close()


def configure(
    directory: Path, certificates: Path, ports: list[int], backend: str = ""
) -> None:
    """Writes node-{0,1,2}.json and their secrets: three voters on `ports`, state under `directory`."""
    names = ["one", "two", "three"]
    voters = []
    for index, name in enumerate(names):
        pin = (certificates / f"{name}.spki").read_text().strip()
        voters.append(
            {
                "id": index + 1,
                "host": "127.0.0.1",
                "port": ports[index],
                "spki_sha256": pin,
            }
        )
    for index, name in enumerate(names):
        tls = {
            "certificate": str(certificates / f"{name}.pem"),
            "key": str(certificates / f"{name}.key"),
            "ca": str(certificates / "ca.pem"),
        }
        configuration: dict[str, Any] = CONTEXT | {
            "node": index + 1,
            "voters": voters,
            "directory": str(directory / f"state-{index}"),
            "peer_tls": tls,
            "publisher_tls": tls,
            "publisher_bind": "0.0.0.0",
            "publisher_name": "localhost",
            "credentials": [
                {"token": TOKEN, "producer": "writer", "namespaces": ["ns"]}
            ],
        }
        if sys.platform.startswith("linux") and backend:
            configuration["storage_backend"] = backend
        # Credentials live in a private secrets file beside the configuration (D175).
        path = directory / f"node-{index}.json"
        secrets = directory / f"node-{index}-secrets.json"
        secrets.write_text(
            json.dumps({"credentials": configuration.pop("credentials")})
        )
        secrets.chmod(0o600)
        path.write_text(json.dumps(configuration | {"secrets": secrets.name}))
        path.chmod(0o600)


def persist(test: Path, certificates: Path) -> int:
    """Runs the in-process persistence test on three configurations and their ports."""
    directory = Path.cwd() / ".scratch" / f"authority-multi-voter-persist-{os.getpid()}"
    directory.mkdir(parents=True)
    # Linux's native queue syncs in the kernel ring, past the sync seam the test holds.
    configure(directory, certificates, lease_ports(3), "fallback")
    status = subprocess.run([str(test), str(directory)], check=False).returncode
    if status == 0:
        shutil.rmtree(directory)
    return status


def main() -> int:
    binary = Path(sys.argv[1]).resolve()
    certificates = Path(sys.argv[2]).resolve()
    directory = Path.cwd() / ".scratch" / f"authority-multi-voter-idle-{os.getpid()}"
    directory.mkdir(parents=True)
    ports = lease_ports(6)
    configure(directory, certificates, ports)
    children: list[subprocess.Popen[bytes]] = []
    logs: list[BinaryIO] = []
    context = ssl.create_default_context(cafile=str(certificates / "ca.pem"))

    def health(index: int) -> dict[str, Any]:
        status, body = request(ports[index + 3], context, "/health")
        assert status in (200, 503), (status, body)
        return body

    def leader() -> int:
        deadline = time.monotonic() + 10
        while time.monotonic() < deadline:
            for index in range(3):
                assert children[index].poll() is None, f"node {index} exited"
                try:
                    body = health(index)
                except (OSError, http.client.HTTPException):
                    continue
                if body.get("role") == 2 and not body.get("fenced"):
                    return index
            time.sleep(0.02)
        raise AssertionError("no leader within 10 s")

    def settled(path: str, fields: dict[str, Any]) -> dict[str, Any]:
        deadline = time.monotonic() + 10
        while time.monotonic() < deadline:
            try:
                status, body = request(ports[leader() + 3], context, path, fields)
            except (OSError, http.client.HTTPException):
                status = 0
            if status == 200:
                return body
            time.sleep(0.02)
        raise AssertionError(f"request failed: {path}")

    failures: list[str] = []
    try:
        for index in range(3):
            log = (directory / f"node-{index}.log").open("ab")
            logs.append(log)
            children.append(
                subprocess.Popen(
                    [
                        str(binary),
                        "--config",
                        str(directory / f"node-{index}.json"),
                        "--port",
                        str(ports[index + 3]),
                        "--runtime-dir",
                        str(directory / f"runtime-{index}"),
                    ],
                    stdout=log,
                    stderr=subprocess.STDOUT,
                )
            )
        # The open's answer names the session's generation (D262).
        opened = settled("/open", {"expected_generation": 0, "nonce": "6e" + "00" * 15})
        settled(
            "/transactions",
            {
                "generation": opened["generation"],
                "sequence": 1,
                "namespace": "ns",
                "operations": [
                    {
                        "key": "ns:key",
                        "value": {"default": 10},
                        "expected_revision": 0,
                        "absent_namespace_revision": 0,
                    }
                ],
            },
        )
        chief = leader()
        time.sleep(1)  # the commit's own traffic settles
        before = [health(index) for index in range(3)]
        started = time.monotonic()
        time.sleep(WINDOW)
        after = [health(index) for index in range(3)]
        # Each report is up to one health interval old: the window spans at most this long.
        window = time.monotonic() - started + 2 * HEALTH_MS / 1000
        for index in range(3):
            turns = (
                after[index]["owner_turn_ns"]["count"]
                - before[index]["owner_turn_ns"]["count"]
            )
            waits = [
                late - early
                for late, early in zip(
                    after[index]["peer_decoded_to_admitted_ns"]["buckets"],
                    before[index]["peer_decoded_to_admitted_ns"]["buckets"],
                    strict=True,
                )
            ]
            frames = sum(waits)
            late = sum(waits[PROMPT_BUCKETS + 1 :])
            deadlines = window * 1000 / HEALTH_MS
            if index == chief:
                deadlines += window * 1000 / HEARTBEAT_MS
            owed = 2 * (frames + deadlines) + 50
            role = "leader" if index == chief else "follower"
            print(
                f"node {index} ({role}): {turns} turns in {window:.2f} s, "
                f"{frames} frames, {deadlines:.0f} deadlines, bound {owed:.0f}; "
                f"{late} frames waited above 16 ms",
                flush=True,
            )
            if not frames:
                failures.append(f"node {index}: no frames admitted in the window")
            if turns > owed:
                failures.append(f"node {index}: {turns} turns, above {owed:.0f}")
            if late > LATE_SHARE * frames:
                failures.append(
                    f"node {index}: {late} of {frames} frames waited above 16 ms"
                )
        # After the per-voter checks, so a run that loses its leader still reports its admissions.
        if leader() != chief:
            failures.append("leadership moved during the idle window")
    finally:
        for child in children:
            child.terminate()
        for child in children:
            try:
                child.wait(timeout=10)
            except subprocess.TimeoutExpired:
                child.kill()
                child.wait()
        for log in logs:
            log.close()
    if failures:
        for failure in failures:
            print(f"multi-voter idle: {failure}", file=sys.stderr)
        for index in range(3):
            print(f"--- node {index} log tail ---", file=sys.stderr)
            text = (directory / f"node-{index}.log").read_text(errors="replace")
            print("\n".join(text.splitlines()[-20:]), file=sys.stderr)
        return 1
    shutil.rmtree(directory)
    print("multi-voter idle: wakes only for deadlines and frames")
    return 0


if __name__ == "__main__":
    if sys.argv[1] == "--persist":
        sys.exit(persist(Path(sys.argv[2]).resolve(), Path(sys.argv[3]).resolve()))
    sys.exit(main())

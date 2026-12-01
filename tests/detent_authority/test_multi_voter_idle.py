"""A three-voter authority at rest wakes only for its deadlines and its peers' frames (D124).

Three daemon processes elect a leader, commit one transaction and then sit idle for 10 s.
Each voter's `/v1/health` gives its owner turns (`owner_turn_ns.count`) and the frames it
admitted (`peer_decoded_to_admitted_ns`), read at both ends of the window:

1. Turns: at most twice the wakes the window owes, its frames plus its deadlines (a health
   report every 250 ms, and the leader's 100 ms heartbeats), plus a margin. An owner that polls
   every 1 ms takes about ten times that.
2. Admission: a frame that arrives while its owner sleeps is admitted by the turn its wake
   starts. At most 5% of the window's frames wait above 16 ms; an owner that only wakes for its
   deadlines leaves most of them waiting tens of milliseconds.
3. Persistence: a frame that arrives while its Worker persists waits for that write's completion,
   which wakes the owner. A burst of concurrent writes lands appends on the followers while they
   persist; no follower polls for such an input (`peer_retained_io_polls` stays 0), where an owner
   that polls takes one turn per millisecond of each write.
"""

from __future__ import annotations

import concurrent.futures
import hashlib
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
BURST_PRODUCERS = 48
BURST_CONCURRENCY = 16
BURST_TOKENS = [f"{index + 65536:032x}" for index in range(BURST_PRODUCERS)]


def request(
    port: int,
    context: ssl.SSLContext,
    path: str,
    fields: dict[str, Any] | None = None,
    token: str = TOKEN,
) -> tuple[int, dict[str, Any]]:
    connection = http.client.HTTPSConnection(
        "localhost", port, timeout=2, context=context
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


def main() -> int:
    binary = Path(sys.argv[1]).resolve()
    certificates = Path(sys.argv[2]).resolve()
    directory = Path.cwd() / ".scratch" / f"authority-multi-voter-idle-{os.getpid()}"
    directory.mkdir(parents=True)
    ports = lease_ports(6)
    names = ["one", "two", "three"]
    voters = []
    for index, name in enumerate(names):
        der = ssl.PEM_cert_to_DER_cert((certificates / f"{name}.pem").read_text())
        voters.append(
            {
                "id": index + 1,
                "host": "127.0.0.1",
                "port": ports[index],
                "certificate_sha256": hashlib.sha256(der).hexdigest(),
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
            ]
            + [
                {
                    "token": token,
                    "producer": f"burst{index}",
                    "namespaces": [f"burst{index}"],
                }
                for index, token in enumerate(BURST_TOKENS)
            ],
        }
        path = directory / f"node-{index}.json"
        path.write_text(json.dumps(configuration))
        path.chmod(0o600)
    children: list[subprocess.Popen[bytes]] = []
    logs: list[BinaryIO] = []
    context = ssl.create_default_context(cafile=str(certificates / "ca.pem"))

    def health(index: int) -> dict[str, Any]:
        status, body = request(ports[index + 3], context, "/v1/health")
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

    def settled(path: str, fields: dict[str, Any]) -> None:
        deadline = time.monotonic() + 10
        while time.monotonic() < deadline:
            try:
                status, _ = request(ports[leader() + 3], context, path, fields)
            except (OSError, http.client.HTTPException):
                status = 0
            if status == 200:
                return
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
                        "--authority",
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
        settled("/v2/open", {"expected_generation": 0, "nonce": "6e" + "00" * 15})
        settled(
            "/v2/transactions",
            {
                "generation": 1,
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
        assert leader() == chief, "leadership moved during the idle window"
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

        def write(index: int) -> int:
            port = ports[chief + 3]
            token = BURST_TOKENS[index]
            try:
                status, reply = request(
                    port,
                    context,
                    "/v2/open",
                    {"expected_generation": 0, "nonce": f"{index + 1:032x}"},
                    token,
                )
                if status != 200:
                    return status
                status, _ = request(
                    port,
                    context,
                    "/v2/transactions",
                    {
                        "generation": reply["generation"],
                        "sequence": 1,
                        "namespace": f"burst{index}",
                        "operations": [
                            {
                                "key": f"burst{index}:key",
                                "value": {"default": index},
                                "expected_revision": 0,
                                "absent_namespace_revision": 0,
                            }
                        ],
                    },
                    token,
                )
                return status
            except (OSError, http.client.HTTPException):
                return 0

        with concurrent.futures.ThreadPoolExecutor(BURST_CONCURRENCY) as executor:
            statuses = list(executor.map(write, range(BURST_PRODUCERS)))
        written = statuses.count(200)
        burst = [health(index) for index in range(3)]
        for index in range(3):
            if index == chief:
                continue
            polls = burst[index]["peer_retained_io_polls"]
            print(
                f"node {index} (follower): {written} of {BURST_PRODUCERS} burst writes, "
                f"{polls} polls for an input retained by a persisting Worker",
                flush=True,
            )
            if polls:
                failures.append(
                    f"node {index}: {polls} polls for an input retained by a persisting Worker"
                )
        if written < BURST_PRODUCERS // 2:
            failures.append(
                f"only {written} of {BURST_PRODUCERS} burst writes landed: {statuses}"
            )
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
    sys.exit(main())

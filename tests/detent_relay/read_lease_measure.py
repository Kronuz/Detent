"""The read lease's cost (voter-read-freshness A3; docs/design/voter-read-freshness.md, "Cost").

Three voters as test_relay_service starts them, with history written. For a follower, then the
leader, each phase runs `--seconds` of open-loop load at `--rate` requests per second from
`--threads` threads on kept connections, latency counted from each request's scheduled time:

1. open: version 2 Open, each closed after; the Open's latency.
2. next: version 2 Next with `wait_ms` 0 on sessions opened before, while a writer commits a
   transaction every 50 ms at the leader; arrival to answer, and each write's latency (`write_`).
3. layouts: `/v2/history/layouts` at 10 per second, a relay sync's first request.

Each phase reports p50 and p99 in ms from the schedule and from the send (`service_`, which a
client behind its schedule does not inflate), every voter's CPU seconds (`ps`), the CPU per request
at the target and at the leader, the target's owner passes (`owner_turn_ns` count), and its lease
refusals and mean lease left at each answer (`lease_refusals`, `lease_left_ns`; absent before the
lease exists). One JSON document goes to stdout and `$JOB_OUT/read_lease.json`.

    read_lease_measure.py DETENT-AUTHORITY CERTIFICATES [--rate N] [--seconds S] [--threads T]
"""

from __future__ import annotations

import argparse
import http.client
import json
import os
import shutil
import ssl
import subprocess
import sys
import threading
import time
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_relay_service as service

NAMES = [["z"]]  # a name nothing writes: each answer is an idle look, no export


class Client:
    """One kept HTTPS connection; reconnects when the authority closes it."""

    def __init__(self, port: int, context: ssl.SSLContext) -> None:
        self.port, self.context = port, context
        self.connection: http.client.HTTPSConnection | None = None

    def call(self, path: str, body: dict[str, Any]) -> tuple[int, bytes]:
        for attempt in range(2):
            if self.connection is None:
                self.connection = http.client.HTTPSConnection(
                    "localhost", self.port, context=self.context, timeout=30
                )
            try:
                self.connection.request(
                    "POST",
                    path,
                    json.dumps(body),
                    {
                        "Authorization": f"Bearer {service.MIRROR}",
                        "Content-Type": "application/json",
                    },
                )
                response = self.connection.getresponse()
                payload = response.read()
                if response.getheader("Connection", "").lower() == "close":
                    self.close()
                return response.status, payload
            except (OSError, http.client.HTTPException):
                self.close()
                if attempt:
                    raise
        raise AssertionError("unreachable")

    def close(self) -> None:
        if self.connection is not None:
            self.connection.close()
            self.connection = None


def cpu_seconds(pid: int) -> float:
    """The process's user and system CPU time, from ps's [[dd-]hh:]mm:ss.ss."""
    text = subprocess.run(
        ["ps", "-o", "time=", "-p", str(pid)],
        capture_output=True,
        text=True,
        check=True,
    ).stdout.strip()
    days, _, clock = text.rpartition("-")
    seconds = 0.0
    for part in clock.split(":"):
        seconds = seconds * 60 + float(part)
    return seconds + (int(days) * 86400 if days else 0)


def percentile(values: list[float], fraction: float) -> float:
    ordered = sorted(values)
    return (
        ordered[min(len(ordered) - 1, int(fraction * len(ordered)))] if ordered else 0.0
    )


class Measure:
    def __init__(
        self, run: service.Run, rate: float, seconds: float, threads: int
    ) -> None:
        self.run, self.rate, self.seconds, self.threads = run, rate, seconds, threads
        self.pids = [run.children[f"voter-{index}"].pid for index in range(3)]
        self.writes = 0

    def counters(self, port: int) -> dict[str, int]:
        """The target's counters, from a health snapshot (every 250 ms) taken after the load."""
        time.sleep(0.6)
        health = self.run.health(port) or {}
        left = health.get("lease_left_ns") or {}
        return {
            "lease_refusals": health.get("lease_refusals") or 0,
            "lease_answers": left.get("count") or 0,
            "lease_left_ns": left.get("sum_ns") or 0,
            "passes": health.get("owner_turn_ns", {}).get("count", 0),
        }

    def load(
        self, port: int, rate: float, request: Any, setup: Any = None
    ) -> tuple[list[float], list[float], dict[int, int], float]:
        """Runs `request(client, state, index)` open-loop at `rate` per second for `seconds`; it
        answers its status and when the measured request ended. Answers each latency in ms from its
        scheduled time and from its send (the service time, which a lagging client's queue does not
        inflate), the statuses and the worst lag."""
        latencies: list[float] = []
        serviced: list[float] = []
        statuses: dict[int, int] = {}
        lag = [0.0]
        lock = threading.Lock()
        began = time.monotonic() + 0.5
        total = int(rate * self.seconds)

        def worker(offset: int) -> None:
            client = Client(port, self.run.context)
            state = setup(client, offset) if setup else None
            try:
                for index in range(offset, total, self.threads):
                    due = began + index / rate
                    pause = due - time.monotonic()
                    if pause > 0:
                        time.sleep(pause)
                    sent = time.monotonic()
                    status, done = request(client, state, index)
                    with lock:
                        latencies.append((done - due) * 1000)
                        serviced.append((done - sent) * 1000)
                        statuses[status] = statuses.get(status, 0) + 1
                        lag[0] = max(lag[0], -pause if pause < 0 else 0.0)
            finally:
                client.close()

        workers = [
            threading.Thread(target=worker, args=(offset,))
            for offset in range(self.threads)
        ]
        for thread in workers:
            thread.start()
        for thread in workers:
            thread.join()
        return latencies, serviced, statuses, lag[0]

    def phase(
        self,
        name: str,
        target: int,
        leader: int,
        rate: float,
        request: Any,
        setup: Any = None,
    ) -> dict[str, Any]:
        port = self.run.http[target]
        before = self.counters(port)
        cpu_before = [cpu_seconds(pid) for pid in self.pids]
        latencies, serviced, statuses, lag = self.load(port, rate, request, setup)
        cpu = [cpu_seconds(pid) - start for pid, start in zip(self.pids, cpu_before)]
        after = self.counters(port)
        requests = len(latencies)
        answers = after["lease_answers"] - before["lease_answers"]
        left_ns = after["lease_left_ns"] - before["lease_left_ns"]
        result = {
            "phase": name,
            "target": "leader" if target == leader else "follower",
            "rate": rate,
            "requests": requests,
            "statuses": {
                str(status): count for status, count in sorted(statuses.items())
            },
            "p50_ms": round(percentile(latencies, 0.50), 3),
            "p99_ms": round(percentile(latencies, 0.99), 3),
            "service_p50_ms": round(percentile(serviced, 0.50), 3),
            "service_p99_ms": round(percentile(serviced, 0.99), 3),
            "worst_client_lag_ms": round(lag * 1000, 3),
            "cpu_s": [round(value, 3) for value in cpu],
            "target_cpu_us_per_request": round(cpu[target] * 1e6 / max(1, requests), 1),
            "leader_cpu_us_per_request": round(cpu[leader] * 1e6 / max(1, requests), 1),
            "passes": after["passes"] - before["passes"],
            "lease_refusals": after["lease_refusals"] - before["lease_refusals"],
            "lease_left_mean_ms": round(left_ns / answers / 1e6, 1)
            if answers
            else None,
        }
        print(json.dumps(result), flush=True)
        return result

    def target(self, target: int, leader: int) -> list[dict[str, Any]]:
        def open_close(client: Client, _: Any, index: int) -> tuple[int, float]:
            status, body = client.call(
                "/v2/distribution/session/open",
                {"version": 2, "profile": 1, "coding": "raw", "namespaces": NAMES},
            )
            done = time.monotonic()
            if status == 200:
                session = json.loads(body)["session"]
                client.call(
                    "/v2/distribution/session/close", {"version": 2, "session": session}
                )
            return status, done

        def sessions(client: Client, _: int) -> list[str]:
            # Every thread opens at once, past `per_principal_controls` (8): a full admission
            # retries, so each side measures all its threads.
            opened: list[str] = []
            deadline = time.monotonic() + 30
            while len(opened) < 4:
                status, body = client.call(
                    "/v2/distribution/session/open",
                    {"version": 2, "profile": 1, "coding": "raw", "namespaces": NAMES},
                )
                if (
                    status == 503
                    and b"admission_full" in body
                    and time.monotonic() < deadline
                ):
                    time.sleep(0.01)
                    continue
                service.check(
                    status == 200, f"session open answered {status}: {body!r}"
                )
                opened.append(json.loads(body)["session"])
            return opened

        def next_idle(
            client: Client, opened: list[str], index: int
        ) -> tuple[int, float]:
            status, _ = client.call(
                "/v2/distribution/session/next",
                {
                    "version": 2,
                    "session": opened[index % len(opened)],
                    "namespaces": NAMES,
                    "wait_ms": 0,
                    "seal": 2**64 - 1,
                },
            )
            return status, time.monotonic()

        def layouts(client: Client, _: Any, index: int) -> tuple[int, float]:
            status, _ = client.call(
                "/v2/history/layouts", {"namespaces": service.NAMES}
            )
            return status, time.monotonic()

        results = [self.phase("open", target, leader, self.rate, open_close)]
        writing = threading.Event()
        written: list[float] = []

        def writer() -> None:
            # Each write's value is new across phases, so none is refused `no_change`.
            while not writing.is_set():
                self.writes += 1
                began = time.monotonic()
                self.run.churn(1, 100 + self.writes)
                written.append((time.monotonic() - began) * 1000)
                time.sleep(0.05)

        thread = threading.Thread(target=writer)
        thread.start()
        try:
            results.append(
                self.phase("next", target, leader, self.rate, next_idle, sessions)
            )
        finally:
            writing.set()
            thread.join()
        results[-1]["write_p50_ms"] = round(percentile(written, 0.50), 3)
        results[-1]["write_p99_ms"] = round(percentile(written, 0.99), 3)
        results.append(self.phase("layouts", target, leader, 10, layouts))
        return results


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("authority", type=Path)
    parser.add_argument("certificates", type=Path)
    parser.add_argument("--rate", type=float, default=333)
    parser.add_argument("--seconds", type=float, default=20)
    parser.add_argument("--threads", type=int, default=16)
    arguments = parser.parse_args()
    authority = arguments.authority.resolve()
    run = service.Run(authority, authority, authority, arguments.certificates.resolve())
    try:
        run.voters()
        run.positioned()
        run.write("/v2/open", {"expected_generation": 0, "nonce": "6e" + "00" * 15})
        run.churn(12, 0)
        leader = run.settled()
        measure = Measure(run, arguments.rate, arguments.seconds, arguments.threads)
        results = measure.target((leader + 1) % 3, leader) + measure.target(
            leader, leader
        )
        service.check(
            run.leader() == leader, "the leader changed during the measurement"
        )
        document = json.dumps(
            {"rate": arguments.rate, "seconds": arguments.seconds, "results": results},
            indent=1,
        )
        print(document)
        if os.environ.get("JOB_OUT"):
            Path(os.environ["JOB_OUT"], "read_lease.json").write_text(document)
        return 0
    except BaseException:
        print(run.diagnosis(), flush=True)
        raise
    finally:
        for name in list(run.children):
            try:
                run.stop(name)
            except AssertionError:
                pass
        shutil.rmtree(run.directory, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())

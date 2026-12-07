"""A voter's read round (voter-read-freshness.md, "Authority" and "Gather"), one check per transition.

Three detent-authority voters, history written, then nothing else:

1. Idle: at a follower, then at the leader, SAMPLES sequential layouts requests and SAMPLES v2 Opens
   (each Closed), GAP_S apart on a kept connection, so each is the only work its voter has: each
   answers 200, at a p50 within IDLE_MS. The owner takes a round's frames and completion in the
   pass after it submits the round, never at an unrelated wake (about 94 ms each before that), and
   it sleeps to the gather's end (without that deadline, an idle task waits for the 250 ms health
   tick). Each takes at least its role's gather: the round waits for it.
2. Gathered: STREAM_RATE Opens per second at the leader, open-loop from STREAM_THREADS threads, for
   STREAM_S: its rounds carry at least GATHERED tasks each (1 + rate x gather is 2; about 1.1 when
   a round leaves with its first task).
3. Behind: with the leader stopped, layouts A at the follower sends a round that waits, and B waits
   behind it. While they wait the follower's owner makes at most BEHIND_PASSES passes in 0.5 s,
   where polling for B made about one per millisecond.
4. Cut off: the two other voters stop, and at once, while the follower still counts its leader
   alive, it answers a v2 Open and a v2 Next 503 `source_not_leader` and layouts 503 `not_ready`,
   each within two rounds of `election_max` (one may be in flight) and a margin: its round, not its
   leader's absence, refuses them.

Then the idle checks at a single voter, whose round completes inside the read.

    test_relay_read_round.py DETENT-AUTHORITY DETENT-RELAY RELAY-PROBE CERTIFICATES
"""

from __future__ import annotations

import http.client
import json
import shutil
import sys
import threading
import time
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_relay_service as t

SAMPLES = 12
GAP_S = 0.3
IDLE_MS = 20.0
BEHIND_PASSES = 50
GATHER_MS = {
    "leader": 5.0,
    "follower": 1.0,
}  # service_runtime.cc leader_gather, follower_gather
STREAM_RATE = 200
STREAM_THREADS = 4
STREAM_S = 2.0
GATHERED = 1.5
REFUSED_S = (
    2 * 2.0 + 1.0
)  # two rounds of election_max (one may be in flight) and a margin

OPEN = {"version": 2, "profile": 1, "coding": "raw", "namespaces": [["z"]]}


def sample(run: t.Run, port: int, kind: str) -> list[float]:
    """SAMPLES requests of `kind` at `port`, GAP_S apart; each must answer 200."""
    connection = http.client.HTTPSConnection(
        "localhost", port, context=run.context, timeout=30
    )

    def call(path: str, body: dict[str, Any]) -> tuple[int, bytes]:
        connection.request(
            "POST",
            path,
            json.dumps(body),
            {"Authorization": f"Bearer {t.MIRROR}", "Content-Type": "application/json"},
        )
        response = connection.getresponse()
        return response.status, response.read()

    samples = []
    try:
        for _ in range(SAMPLES):
            time.sleep(GAP_S)
            began = time.monotonic()
            if kind == "layouts":
                status, body = call("/v2/history/layouts", {"namespaces": t.NAMES})
            else:
                status, body = call("/v2/distribution/session/open", OPEN)
            samples.append((time.monotonic() - began) * 1000)
            t.check(status == 200, f"{kind} at {port} answered {status} {body[:80]!r}")
            if kind == "open":
                call(
                    "/v2/distribution/session/close",
                    {"version": 2, "session": json.loads(body)["session"]},
                )
    finally:
        connection.close()
    return samples


def idle(run: t.Run, where: str, port: int, role: str) -> None:
    for kind in ("layouts", "open"):
        samples = sample(run, port, kind)
        p50 = sorted(samples)[len(samples) // 2]
        run.log(
            f"idle: {where} {kind} p50 {p50:.2f} ms, samples {[round(s, 2) for s in samples]}"
        )
        t.check(p50 <= IDLE_MS, f"{where} {kind}: p50 {p50:.2f} ms above {IDLE_MS} ms")
        t.check(
            min(samples) >= GATHER_MS[role],
            f"{where} {kind}: {min(samples):.2f} ms, under the {role} gather of {GATHER_MS[role]} ms",
        )


def gathered(run: t.Run, port: int) -> None:
    before = run.rounds(port)
    began = time.monotonic() + 0.2
    total = int(STREAM_RATE * STREAM_S)
    statuses: list[int] = []

    def stream(offset: int) -> None:
        connection = http.client.HTTPSConnection(
            "localhost", port, context=run.context, timeout=30
        )
        headers = {
            "Authorization": f"Bearer {t.MIRROR}",
            "Content-Type": "application/json",
        }
        try:
            for index in range(offset, total, STREAM_THREADS):
                pause = began + index / STREAM_RATE - time.monotonic()
                if pause > 0:
                    time.sleep(pause)
                connection.request(
                    "POST", "/v2/distribution/session/open", json.dumps(OPEN), headers
                )
                response = connection.getresponse()
                body = response.read()
                statuses.append(response.status)
                if response.status == 200:
                    connection.request(
                        "POST",
                        "/v2/distribution/session/close",
                        json.dumps(
                            {"version": 2, "session": json.loads(body)["session"]}
                        ),
                        headers,
                    )
                    connection.getresponse().read()
        finally:
            connection.close()

    threads = [
        threading.Thread(target=stream, args=(offset,))
        for offset in range(STREAM_THREADS)
    ]
    for thread in threads:
        thread.start()
    for thread in threads:
        thread.join()
    after = run.rounds(port)
    rounds = after["fresh_rounds"] - before["fresh_rounds"]
    tasks = after["fresh_round_tasks"] - before["fresh_round_tasks"]
    per_round = tasks / max(1, rounds)
    run.log(
        f"gathered: {tasks} tasks in {rounds} rounds at the leader, {per_round:.2f} per round"
    )
    t.check(statuses.count(200) == total, f"gathered: answers {sorted(set(statuses))}")
    t.check(
        per_round >= GATHERED,
        f"gathered: {per_round:.2f} tasks per round at {STREAM_RATE}/s, under {GATHERED}",
    )


def passes(run: t.Run, port: int) -> int:
    return int(((run.health(port) or {}).get("owner_turn_ns") or {}).get("count", 0))


def behind(run: t.Run, leader: int, follower: int) -> None:
    port = run.http[follower]
    rounds = run.rounds(port)["fresh_rounds"]

    def ask() -> None:
        run.call(port, "/v2/history/layouts", {"namespaces": t.NAMES}, t.MIRROR)

    asks = [threading.Thread(target=ask) for _ in range(2)]
    run.pause(leader)
    try:
        asks[0].start()
        deadline = time.monotonic() + 0.5
        while (run.health(port) or {}).get("fresh_rounds", 0) <= rounds:
            t.check(time.monotonic() < deadline, "behind: A's round was never sent")
            time.sleep(0.02)
        asks[1].start()
        time.sleep(0.05)
        first = passes(run, port)
        time.sleep(0.5)
        made = passes(run, port) - first
    finally:
        run.resume(leader)
    for thread in asks:
        thread.join()
    run.log(f"behind: B waited behind A's round; the owner made {made} passes in 0.5 s")
    t.check(
        made <= BEHIND_PASSES,
        f"behind: the owner made {made} passes in 0.5 s while B waited behind a round",
    )


def cut_off(run: t.Run, follower: int) -> None:
    port = run.http[follower]
    status, body = run.call(port, "/v2/distribution/session/open", OPEN, t.MIRROR)
    t.check(
        status == 200, f"cut off: the open before the cut answered {status} {body!r}"
    )
    session = json.loads(body)["session"]
    asks: dict[str, tuple[str, dict[str, Any], bytes]] = {
        "open": ("/v2/distribution/session/open", OPEN, b'"source_not_leader"'),
        "next": (
            "/v2/distribution/session/next",
            {
                "version": 2,
                "session": session,
                "namespaces": [["z"]],
                "wait_ms": 0,
                "seal": 2**64 - 1,
            },
            b'"source_not_leader"',
        ),
        "layouts": ("/v2/history/layouts", {"namespaces": t.NAMES}, b'"not_ready"'),
    }
    answers: dict[str, tuple[int, bytes, float]] = {}

    def ask(name: str) -> None:
        path, fields, _ = asks[name]
        began = time.monotonic()
        status, body = run.call(port, path, fields, t.MIRROR)
        answers[name] = (status, body, time.monotonic() - began)

    others = [index for index in range(3) if index != follower]
    threads = [threading.Thread(target=ask, args=(name,)) for name in asks]
    for index in others:
        run.pause(index)
    try:
        for thread in threads:
            thread.start()
        for thread in threads:
            thread.join()
    finally:
        for index in others:
            run.resume(index)
    for name, (_, _, refusal) in asks.items():
        status, body, took = answers[name]
        t.check(
            status == 503 and refusal in body and took < REFUSED_S,
            f"cut off: {name} answered {status} {body!r} after {took:.2f} s",
        )
    run.log(
        "cut off: open, next and layouts refused "
        + ", ".join(f"{name} after {answers[name][2]:.2f} s" for name in asks)
    )


def group(paths: list[Path], count: int) -> None:
    run = t.Run(*paths)
    try:
        run.voters(count)
        run.positioned()
        run.write("/v2/open", {"expected_generation": 0, "nonce": "6e" + "00" * 15})
        run.churn(12, 0)
        if count == 1:
            idle(run, "single voter", run.http[0], "leader")
            return
        leader = run.settled()
        follower = (leader + 1) % 3
        idle(run, "follower", run.http[follower], "follower")
        idle(run, "leader", run.http[leader], "leader")
        gathered(run, run.http[leader])
        t.check(run.leader() == leader, "the leader changed while idle")
        behind(run, leader, follower)
        cut_off(run, follower)
    except BaseException:
        for log in sorted(run.directory.glob("*.log")):
            print(
                f"--- {log.name}\n{log.read_text(errors='replace')[-3000:]}", flush=True
            )
        raise
    finally:
        for name in list(run.children):
            try:
                run.stop(name)
            except AssertionError:
                pass
        shutil.rmtree(run.directory, ignore_errors=True)


def main() -> int:
    paths = [Path(argument).resolve() for argument in sys.argv[1:5]]
    group(paths, 3)
    group(paths, 1)
    return 0


if __name__ == "__main__":
    sys.exit(main())

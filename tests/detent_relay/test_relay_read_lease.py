"""A member's read lease (voter-read-freshness.md, "Lease", "Answer gate"), one check per transition.

Three detent-authority voters, history written:

1. Idle: at a follower, then at the leader, SAMPLES sequential layouts requests and SAMPLES v2 Opens
   (each Closed), GAP_S apart on a kept connection, and at the leader SAMPLES `/v2/read`s (the
   leader's ReadIndex, whose output the pass makes after its flush): each answers 200 at a p50 within
   IDLE_MS, so no answer waits for an unrelated wake.
2. Behind: a writer commits at the leader while the follower answers STREAM_RATE requests per
   second for STREAM_S, Opens and layouts in turn: every one answers 200, so a follower whose apply
   trails the newest grant answers from an older entry. A poller reads the leader's layouts, whose
   answers are linearizable: each follower layouts answer's seal is at least every seal the leader
   answered more than BOUND_S before it was sent (D191's bound, by value).
3. Stopped: the follower stops for STOP_S while the leader writes; then the leader stops and the
   follower resumes and steps the frames queued during its stop, whose grants echo its answers from
   before it: it refuses layouts for HELD_S. Once the leader resumes the follower answers again.
4. Cut off: a Next parks at the follower (wait_ms PARK_MS) and a poller asks layouts every POLL_S;
   the two other voters stop at T. No layouts answer sent after T + LEASE_S is 200 (the follower's
   lease ends `l_F` after its last answer to its leader, which precedes T); the parked Next answers
   503 `not_ready` by T + LEASE_S + PASS_S; then an Open refuses `source_not_leader`, and a Next
   and layouts `not_ready`.

Then a single voter, before any write: an Open answers 200 within START_S of its start (a lone voter
is leased once its election commits, L1), and the idle checks.

5. Trailing (D221): a writer commits at the lone voter, so each write leaves its apply trailing its
   lease for a moment. One site at a time asks in a loop: an Open, layouts, a file, a Next parked
   for an idle 204 and a Next with frames. Each phase runs until `lease_waits` moved (that site met
   the window and waited) and TRAIL_MIN answers, within TRAIL_S; every answer is the leased one (200,
   404 for an absent file, 204 for the idle Next), none a 503.

`--follower-trailing TEST CERTIFICATES` runs test_relay_follower_trailing.cc's three in-process voters
on this harness's configurations instead: a follower whose apply stays below every live grant refuses
an Open and layouts at the lease end its wait began with, not at the request's deadline.

    test_relay_read_lease.py DETENT-AUTHORITY DETENT-RELAY RELAY-PROBE CERTIFICATES
    test_relay_read_lease.py --follower-trailing TEST CERTIFICATES
"""

from __future__ import annotations

import http.client
import json
import shutil
import subprocess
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
STREAM_RATE = 50
STREAM_S = 3.0
STOP_S = 3.0
HELD_S = 0.5
BACK_S = 5.0
POLL_S = 0.01
PARK_MS = 5000
# l_F = l_L - d = 976 ms (consensus docs/mechanisms/read-lease.md, election_min 1,000 ms, drift 1%),
# and 1 ms for the anchor's truncation to the Core's ms.
LEASE_S = 0.977
# D191: a follower's answer holds every write acknowledged more than 988 ms before it.
BOUND_S = 0.988
PASS_S = 0.25  # the owner's wake at the lease's end, on a loaded host
START_S = 10.0
TRAIL_S = 30.0
TRAIL_MIN = 20

OPEN = {"version": 2, "profile": 1, "coding": "raw", "namespaces": [["z"]]}
READ = {"namespace": "a", "keys": ["a:k0"]}


class Client:
    """One kept HTTPS connection to a voter."""

    def __init__(self, run: t.Run, port: int) -> None:
        self.connection = http.client.HTTPSConnection(
            "localhost", port, context=run.context, timeout=30
        )

    def call(self, path: str, body: dict[str, Any]) -> tuple[int, bytes]:
        self.connection.request(
            "POST",
            path,
            json.dumps(body),
            {"Authorization": f"Bearer {t.MIRROR}", "Content-Type": "application/json"},
        )
        response = self.connection.getresponse()
        return response.status, response.read()

    def open(self) -> tuple[int, bytes]:
        """An Open, Closed at once when it answers."""
        status, body = self.call("/v2/distribution/session/open", OPEN)
        if status == 200:
            self.call(
                "/v2/distribution/session/close",
                {"version": 2, "session": json.loads(body)["session"]},
            )
        return status, body

    def close(self) -> None:
        self.connection.close()


def next_body(
    session: str, wait_ms: int, names: list[list[Any]] | None = None
) -> dict[str, Any]:
    return {
        "version": 2,
        "session": session,
        "namespaces": names or [["z"]],
        "wait_ms": wait_ms,
        "seal": 2**64 - 1,
    }


def lease(run: t.Run, port: int) -> dict[str, Any]:
    """The voter's lease counters from `/v1/health`, for the log."""
    health = run.health(port) or {}
    left = health.get("lease_left_ns") or {}
    return {
        "lease_ms": health.get("lease_ms"),
        "lease_refusals": health.get("lease_refusals"),
        "lease_waits": health.get("lease_waits"),
        "answers": left.get("count"),
        "mean_left_ms": round(left["sum_ns"] / left["count"] / 1e6, 1)
        if left.get("count")
        else None,
    }


def idle(run: t.Run, where: str, port: int, leading: bool) -> None:
    client = Client(run, port)
    try:
        for kind in ("layouts", "open", "read") if leading else ("layouts", "open"):
            samples = []
            for _ in range(SAMPLES):
                time.sleep(GAP_S)
                began = time.monotonic()
                if kind == "layouts":
                    status, body = client.call(
                        "/v2/history/layouts", {"namespaces": t.NAMES}
                    )
                elif kind == "read":
                    status, body = client.call("/v2/read", t.CONTEXT | READ)
                else:
                    status, body = client.open()
                samples.append((time.monotonic() - began) * 1000)
                t.check(
                    status == 200, f"{where} {kind} answered {status} {body[:80]!r}"
                )
            p50 = sorted(samples)[len(samples) // 2]
            run.log(
                f"idle: {where} {kind} p50 {p50:.2f} ms, samples {[round(s, 2) for s in samples]}"
            )
            t.check(
                p50 <= IDLE_MS, f"{where} {kind}: p50 {p50:.2f} ms above {IDLE_MS} ms"
            )
    finally:
        client.close()
    run.log(f"idle: {where} lease {lease(run, port)}")


def seal(body: bytes) -> int:
    """The seal in a layouts answer's DTMIRR01 header (magic, layout, count, sequence, seal)."""
    t.check(body[:8] == b"DTMIRR01", f"layouts answer is no table: {body[:16]!r}")
    return int.from_bytes(body[24:32], "little")


def behind(run: t.Run, leader: int, follower: int) -> None:
    port = run.http[follower]
    writing = threading.Event()
    writes = [0]
    sealed: list[tuple[float, int]] = []  # (received, seal) at the leader

    def writer() -> None:
        while not writing.is_set():
            writes[0] += 1
            run.churn(1, 200 + writes[0])

    def poll_leader() -> None:
        client = Client(run, run.http[leader])
        try:
            while not writing.is_set():
                status, body = client.call(
                    "/v2/history/layouts", {"namespaces": t.NAMES}
                )
                t.check(
                    status == 200, f"behind: the leader's layouts answered {status}"
                )
                sealed.append((time.monotonic(), seal(body)))
                time.sleep(POLL_S)
        finally:
            client.close()

    threads = [threading.Thread(target=writer), threading.Thread(target=poll_leader)]
    for thread in threads:
        thread.start()
    statuses: dict[int, int] = {}
    answered: list[tuple[float, int]] = []  # (sent, seal) at the follower
    client = Client(run, port)
    try:
        began = time.monotonic()
        for index in range(int(STREAM_RATE * STREAM_S)):
            pause = began + index / STREAM_RATE - time.monotonic()
            if pause > 0:
                time.sleep(pause)
            sent = time.monotonic()
            if index % 2:
                status, body = client.call(
                    "/v2/history/layouts", {"namespaces": t.NAMES}
                )
                if status == 200:
                    answered.append((sent, seal(body)))
            else:
                status, body = client.open()
            statuses[status] = statuses.get(status, 0) + 1
            t.check(
                status == 200,
                f"behind: request {index} at the follower answered {status} {body[:80]!r}",
            )
    finally:
        client.close()
        writing.set()
        for thread in threads:
            thread.join()
    # Staleness seen: a follower answer at seal s sent at S trails a newer leader seal received at R
    # by at least S - R.
    stale = [
        sent - min((received for received, newer in sealed if newer > at), default=sent)
        for sent, at in answered
    ]
    for sent, at in answered:
        owed = max(
            (newer for received, newer in sealed if received <= sent - BOUND_S),
            default=0,
        )
        t.check(
            at >= owed,
            f"behind: a follower layouts answer at seal {at} trails seal {owed}, which the leader "
            f"answered more than {BOUND_S} s before it",
        )
    t.check(
        bool(answered) and len(sealed) > 1 and sealed[-1][1] > sealed[0][1],
        f"behind: no seal moved under the writes ({len(answered)} follower layouts, "
        f"leader seals {sealed[:1]}..{sealed[-1:]})",
    )
    run.log(
        f"behind: {statuses} at the follower under {writes[0]} writes; seals {sealed[0][1]}.."
        f"{sealed[-1][1]}; staleness seen max {max(stale) * 1000:.1f} ms over {len(answered)} "
        f"layouts; lease {lease(run, port)}"
    )


def stopped(run: t.Run, leader: int, follower: int) -> None:
    port = run.http[follower]
    run.pause(follower)
    salt = 300
    stop_ends = time.monotonic() + STOP_S
    while time.monotonic() < stop_ends:
        salt += 1
        run.churn(1, salt)
    run.pause(leader)
    answers: list[tuple[int, bytes]] = []
    try:
        run.resume(follower)
        held = time.monotonic() + HELD_S
        while time.monotonic() < held:
            answers.append(
                run.call(port, "/v2/history/layouts", {"namespaces": t.NAMES}, t.MIRROR)
            )
            time.sleep(POLL_S)
    finally:
        run.resume(leader)
    t.check(
        bool(answers)
        and all(status == 503 and b'"not_ready"' in body for status, body in answers),
        f"stopped: the resumed follower answered {sorted({status for status, _ in answers})} "
        f"while only its queued frames reached it",
    )
    resumed = time.monotonic()
    while True:
        status, body = run.call(
            port, "/v2/history/layouts", {"namespaces": t.NAMES}, t.MIRROR
        )
        if status == 200:
            break
        t.check(
            time.monotonic() - resumed < BACK_S,
            f"stopped: the follower never answered once its leader resumed: {status} {body[:80]!r}",
        )
        time.sleep(POLL_S)
    run.log(
        f"stopped: the follower refused {len(answers)} layouts after {STOP_S} s stopped, and answered "
        f"{time.monotonic() - resumed:.2f} s after its leader resumed"
    )


def cut_off(run: t.Run, follower: int) -> None:
    port = run.http[follower]
    status, body = run.call(port, "/v2/distribution/session/open", OPEN, t.MIRROR)
    t.check(
        status == 200, f"cut off: the open before the cut answered {status} {body!r}"
    )
    session = json.loads(body)["session"]
    polled: list[tuple[float, int]] = []  # (sent, status)
    parked: list[tuple[int, bytes, float]] = []
    polling = threading.Event()

    def poll() -> None:
        client = Client(run, port)
        try:
            while not polling.is_set():
                sent = time.monotonic()
                status, _ = client.call("/v2/history/layouts", {"namespaces": t.NAMES})
                polled.append((sent, status))
                time.sleep(POLL_S)
        finally:
            client.close()

    def park() -> None:
        client = Client(run, port)
        try:
            status, body = client.call(
                "/v2/distribution/session/next", next_body(session, PARK_MS)
            )
            parked.append((status, body, time.monotonic()))
        finally:
            client.close()

    poller = threading.Thread(target=poll)
    parker = threading.Thread(target=park)
    poller.start()
    parker.start()
    time.sleep(0.3)  # the Next is parked and the poller answers
    t.check(not parked, f"cut off: the Next answered before the cut: {parked}")
    others = [index for index in range(3) if index != follower]
    cut = time.monotonic()
    for index in others:
        run.pause(index)
    asks = {
        "open": ("/v2/distribution/session/open", OPEN, b'"source_not_leader"'),
        "next": (
            "/v2/distribution/session/next",
            next_body(session, 0),
            b'"not_ready"',
        ),
        "layouts": ("/v2/history/layouts", {"namespaces": t.NAMES}, b'"not_ready"'),
    }
    try:
        parker.join(PARK_MS / 1000 + 5)
        time.sleep(0.3)
        answers = {
            name: run.call(port, path, fields, t.MIRROR)
            for name, (path, fields, _) in asks.items()
        }
    finally:
        polling.set()
        poller.join()
        for index in others:
            run.resume(index)
    late = [status for sent, status in polled if sent > cut + LEASE_S]
    last = max((sent - cut for sent, status in polled if status == 200), default=None)
    run.log(
        f"cut off: the last layouts answered was sent {last} s after the cut; {len(late)} sent past "
        f"{LEASE_S} s; lease {lease(run, port)}"
    )
    t.check(
        bool(late) and all(status == 503 for status in late),
        f"cut off: layouts sent past the lease's end answered {sorted(set(late))}",
    )
    t.check(
        bool(parked) and parked[0][0] == 503 and b'"not_ready"' in parked[0][1],
        f"cut off: the parked Next answered {parked[:1]}",
    )
    took = parked[0][2] - cut
    t.check(
        took <= LEASE_S + PASS_S,
        f"cut off: the parked Next refused {took:.3f} s after the cut, past {LEASE_S + PASS_S} s",
    )
    for name, (_, _, refusal) in asks.items():
        status, body = answers[name]
        t.check(
            status == 503 and refusal in body,
            f"cut off: {name} answered {status} {body!r}",
        )
    run.log(
        f"cut off: the parked Next refused {took:.3f} s after the cut; open, next and layouts refused"
    )


def single(run: t.Run) -> None:
    run.voters(1)
    started = time.monotonic()
    while True:
        try:
            status, body = run.call(
                run.http[0], "/v2/distribution/session/open", OPEN, t.MIRROR
            )
        except (OSError, http.client.HTTPException):
            status, body = 0, b""
        if status == 200:
            break
        t.check(
            time.monotonic() - started < START_S,
            f"single voter: no Open answered within {START_S} s: {status} {body[:80]!r}",
        )
        time.sleep(0.02)
    run.log(
        f"single voter: an Open answered {time.monotonic() - started:.2f} s after its start, "
        f"before any write"
    )
    run.positioned()
    run.write("/v2/open", {"expected_generation": 0, "nonce": "6e" + "00" * 15})
    run.churn(12, 0)
    idle(run, "single voter", run.http[0], True)
    trailing(run)


def trailing(run: t.Run) -> None:
    port = run.http[0]
    writing = threading.Event()
    salt = [400]

    def writer() -> None:
        while not writing.is_set():
            salt[0] += 1
            run.churn(1, salt[0])

    def waits() -> int:
        return int((run.health(port) or {}).get("lease_waits") or 0)

    def session(client: Client, names: list[list[Any]]) -> str:
        status, body = client.call(
            "/v2/distribution/session/open", OPEN | {"namespaces": names}
        )
        t.check(status == 200, f"trailing: an Open answered {status} {body[:80]!r}")
        return str(json.loads(body)["session"])

    def ask_next(
        client: Client, opened: str, wait_ms: int, names: list[list[Any]]
    ) -> tuple[int, bytes]:
        while True:
            status, body = client.call(
                "/v2/distribution/session/next", next_body(opened, wait_ms, names)
            )
            if status != 409:  # session_busy: the last answer is still retiring
                return status, body
            time.sleep(0.001)

    client = Client(run, port)
    idle_session = session(client, [["z"]])
    frames_session = session(client, [["a"]])
    sites = {
        "open": (lambda: client.open(), 200),
        "layouts": (
            lambda: client.call("/v2/history/layouts", {"namespaces": t.NAMES}),
            200,
        ),
        "file": (
            lambda: client.call(
                "/v2/history/file", {"namespace": "a", "name": "absent"}
            ),
            404,
        ),
        "idle next": (lambda: ask_next(client, idle_session, 2, [["z"]]), 204),
        "frames next": (lambda: ask_next(client, frames_session, 0, [["a"]]), 200),
    }
    thread = threading.Thread(target=writer)
    thread.start()
    try:
        for site, (ask, expected) in sites.items():
            before, began, count, moved = waits(), time.monotonic(), 0, 0
            while not moved or count < TRAIL_MIN:
                status, body = ask()
                count += 1
                t.check(
                    status == expected,
                    f"trailing: {site} answered {status} {body[:80]!r} after {count} asks",
                )
                if site == "layouts":
                    seal(body)
                if count % 5 == 0 or moved:
                    moved = waits() - before
                    t.check(
                        moved or time.monotonic() - began < TRAIL_S,
                        f"trailing: {site} met no trailing apply in {count} asks over {TRAIL_S} s",
                    )
            run.log(
                f"trailing: {site} waited {moved} times over {count} asks in "
                f"{time.monotonic() - began:.2f} s, all {expected}"
            )
    finally:
        writing.set()
        thread.join()
        client.close()
    run.log(f"trailing: lease {lease(run, port)} under {salt[0] - 400} writes")


def group(run: t.Run) -> None:
    run.voters()
    run.positioned()
    run.write("/v2/open", {"expected_generation": 0, "nonce": "6e" + "00" * 15})
    run.churn(12, 0)
    leader = run.settled()
    follower = (leader + 1) % 3
    idle(run, "follower", run.http[follower], False)
    idle(run, "leader", run.http[leader], True)
    behind(run, leader, follower)
    t.check(run.leader() == leader, "the leader changed while idle or writing")
    stopped(run, leader, follower)
    leader = run.settled()
    cut_off(run, (leader + 1) % 3)


def follower_trailing(test: Path, certificates: Path) -> int:
    run = t.Run(
        test, test, test, certificates
    )  # its directory, ports and configurations only
    try:
        # Linux's native queue syncs in the kernel ring, past the sync seam the test holds.
        paths = run.configure(backend="fallback")
        return subprocess.run([str(test), *map(str, paths)], check=False).returncode
    finally:
        shutil.rmtree(run.directory, ignore_errors=True)


def main() -> int:
    if sys.argv[1] == "--follower-trailing":
        return follower_trailing(
            Path(sys.argv[2]).resolve(), Path(sys.argv[3]).resolve()
        )
    paths = [Path(argument).resolve() for argument in sys.argv[1:5]]
    for scenario in (group, single):
        run = t.Run(*paths)
        try:
            scenario(run)
        except BaseException:
            for log in sorted(run.directory.glob("*.log")):
                print(
                    f"--- {log.name}\n{log.read_text(errors='replace')[-3000:]}",
                    flush=True,
                )
            raise
        finally:
            for name in list(run.children):
                try:
                    run.stop(name)
                except AssertionError:
                    pass
            shutil.rmtree(run.directory, ignore_errors=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())

"""Seed mixed definitions on three voters and account the seed interval by phase.

usage: run_ingestion_calibration.py --records N [--producers 4] [--batch 128] --run K --out DIR
       [--build-dir .scratch/build] [--repeat R] [--hot-seconds S] [--profile]
       [--expect-seconds LOW,HIGH]

Each repeat starts three fresh voters (the capacity-5000000 profile), takes every voter's
/health at a quiet instant before the seed and again at a capture that follows the final receipt
(snapshot_age_ms places it), seeds through MixedWriters' `prepare`, and verifies the complete
state. `--hot-seconds` then rewrites 20 hot keys for that long and verifies again. `--profile`
samples the leader with macOS `sample` in chunks through each timed interval. The method and
its results: docs/perf/ingestion-calibration.md.
"""

from __future__ import annotations

import argparse
import asyncio
import bisect
import itertools
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import time
from collections import Counter
from pathlib import Path
from typing import Any

HERE = Path(__file__).resolve().parent
TREE = HERE.parents[1]
sys.path.insert(0, str(HERE))

from authority import Authority
from capacity import CapacityProfile
from evidence import file_sha256, host, repository
from http_activity import configure_workers
from mixed import ATOMIC_OPERATIONS, MAXIMUM_GENERATION, MixedWriters
from runtime import Actors, Evidence

HOT_KEYS = 20
# One namespace for every producer: mixed.py's receipt check holds an applied write's namespace
# position equal to its revision, which per-producer namespaces (D3 positions) no longer give.
NAMESPACE = "load"
# Leaf frames of a thread that is blocked, not running: a wait, a poll, a parked worker.
WAITS = re.compile(
    r"^(__psynch_cvwait|__psynch_mutexwait|kevent|kevent64|kevent_id|__semwait_signal|"
    r"__select|__pselect|poll|mach_msg2_trap|mach_msg_trap|__workq_kernreturn|__sigwait|"
    r"__accept|__recvfrom|__read_nocancel|read|__ulock_wait|__ulock_wait2|nanosleep|"
    r"__wait4|semaphore_wait_trap|__psynch_rw_rdlock|__psynch_rw_wrlock) "
)
# Leaf frames inside a storage system call: the time the disk, not the process, spends.
STORAGE_CALLS = re.compile(
    r"^(fsync|__fcntl|fcntl|pwrite|__pwrite_nocancel|write|__write_nocancel|"
    r"__open|__open_nocancel|openat|__openat|rename|__rename|renameat|__renameat|"
    r"renameatx_np|unlink|__unlink|fstat|__fstat|fstat64|ftruncate|__ftruncate) "
)
# Hand-off frames whose running (not waiting) samples would show a spin.
SPINS = re.compile(
    r"(spin|yield|swtch_pri|thread_switch|_os_unfair_lock_lock_slow|pause)",
    re.IGNORECASE,
)


def primitive_names(build: Path) -> list[str]:
    """The completion primitives in the order /health lists them, from the build's own source."""
    source = build / "_deps/completion-src/include/completion/operation.h"
    match = re.search(r"enum class PrimitiveKind \{([^}]*)\}", source.read_text())
    if not match:
        raise RuntimeError(f"no PrimitiveKind in {source}")
    return [name.strip() for name in match.group(1).split(",") if name.strip()]


def cpu_seconds(pid: int) -> float:
    """PID's user plus system CPU seconds, as ps reports them ([[dd-]hh:]mm:ss.cc)."""
    text = subprocess.run(
        ["ps", "-o", "time=", "-p", str(pid)],
        capture_output=True,
        text=True,
        timeout=10,
        check=True,
    ).stdout.strip()
    days, _, clock = text.rpartition("-")
    seconds = 0.0
    for part in clock.split(":"):
        seconds = seconds * 60 + float(part)
    return seconds + (int(days) * 86400 if days else 0)


class Snapshots:
    """Every voter's /health with the client-clock window its capture lies in."""

    def __init__(self, authority: Authority, path: Path) -> None:
        self.authority = authority
        self.stream = path.open("a")

    async def take(self, index: int, label: str) -> dict[str, Any]:
        sent = time.monotonic_ns()
        status, health = await self.authority.request(index, "/health")
        received = time.monotonic_ns()
        if status != 200:
            raise RuntimeError(f"authority-{index} /health answered {status}")
        age = int(health["snapshot_age_ms"]) * 1_000_000
        # The age is whole milliseconds, taken at the reply, which lies between send and receipt.
        shot = {
            "label": label,
            "index": index,
            "sent_ns": sent,
            "received_ns": received,
            "captured_earliest_ns": sent - age - 1_000_000,
            "captured_latest_ns": received - age,
            "health": health,
        }
        self.stream.write(json.dumps(shot) + "\n")
        self.stream.flush()
        return shot

    async def quiet(self, label: str) -> list[dict[str, Any]]:
        """Each voter's snapshot once two in a row, 300 ms apart, show no storage or commit change."""
        keys = (
            "committed",
            "applied",
            "revision",
            "io_fallback_completed",
            "io_native_completed",
        )
        deadline = time.monotonic() + 60
        while True:
            first = [await self.take(index, label) for index in range(3)]
            await asyncio.sleep(0.3)
            second = [await self.take(index, label) for index in range(3)]
            if all(
                a["health"].get(key) == b["health"].get(key)
                and b["health"].get("ready")
                for a, b in zip(first, second, strict=True)
                for key in keys
            ):
                return second
            if time.monotonic() > deadline:
                raise RuntimeError("voters did not go quiet within 60 s")

    async def after(self, boundary_ns: int, label: str) -> list[dict[str, Any]]:
        """Each voter's first snapshot captured after BOUNDARY_NS (the final receipt)."""
        shots = []
        for index in range(3):
            deadline = time.monotonic() + 10
            while True:
                shot = await self.take(index, label)
                if shot["captured_earliest_ns"] >= boundary_ns:
                    shots.append(shot)
                    break
                if time.monotonic() > deadline:
                    raise RuntimeError(
                        f"authority-{index} health never passed the boundary"
                    )
                await asyncio.sleep(0.05)
        return shots

    def close(self) -> None:
        self.stream.close()


def delta(
    before: dict[str, Any], after: dict[str, Any], primitives: list[str]
) -> dict[str, Any]:
    """The counters one voter moved between two snapshots: counts and sums in seconds."""

    def histogram(a: dict[str, Any], b: dict[str, Any]) -> dict[str, float]:
        return {
            "count": b["count"] - a["count"],
            "sum_s": (b["sum_ns"] - a["sum_ns"]) / 1e9,
        }

    result: dict[str, Any] = {}
    reaped_a, reaped_b = (
        before["io_submitted_to_reaped_ns"],
        after["io_submitted_to_reaped_ns"],
    )
    # /health times the primitives through Remove; the later kinds count only by primitive.
    if primitives[len(reaped_b) - 1] != "Remove":
        raise RuntimeError(
            f"/health lists {len(reaped_b)} timed primitives, not through Remove"
        )
    result["io"] = {
        name: histogram(a, b)
        for name, a, b in zip(primitives, reaped_a, reaped_b, strict=False)
        if b["count"] != a["count"]
    }
    for key in ("io_fallback_by_primitive", "io_native_by_primitive"):
        result[key] = {
            name: b - a
            for name, a, b in zip(primitives, before[key], after[key], strict=False)
            if b != a
        }
    for key in (
        "io_original_drive_ns",
        "io_history_drive_ns",
        "publisher_admitted_to_ready_ns",
        "reply_ready_to_retired_ns",
        "append_emit_to_response_ns",
        "owner_turn_ns",
        "owner_turn_cpu_ns",
        "wake_lateness_ns",
        "io_job_settlement_ns",
        "peer_decoded_to_admitted_ns",
    ):
        result[key] = histogram(before[key], after[key])
    for key in (
        "storage_wait_ns",
        "io_write_bytes",
        "io_fallback_completed",
        "io_native_completed",
        "checkpoint_attempts",
        "committed",
        "applied",
        "revision",
        "knobs",
        "append_successful_responses",
    ):
        result[key] = after[key] - before[key]
    result["storage_wait_s"] = result.pop("storage_wait_ns") / 1e9
    for key in ("io_maximum_outstanding", "checkpoint_published_boundary", "role"):
        result[key] = after[key]
    return result


def phases(
    seconds: float, leader: dict[str, Any], client_latency_s: float
) -> dict[str, Any]:
    """The leader's interval split by its storage jobs, which run one at a time.

    Settlement is a job's admission to the owner's observation of its end; the driver runs
    it, issuing timed primitives (Write, Scan, Next, ...) and the sync calls, which the
    journal's seam times while the owner sleeps on them (storage_wait, a lower bound)."""
    io = leader["io"]
    write = io.get("Write", {"sum_s": 0.0})["sum_s"]
    primitives = sum(value["sum_s"] for name, value in io.items() if name != "Write")
    settlement = leader["io_job_settlement_ns"]["sum_s"]
    driver = leader["io_original_drive_ns"]["sum_s"]
    syncs = leader["storage_wait_s"]
    return {
        "seed_s": seconds,
        "jobs": leader["io_job_settlement_ns"]["count"],
        "write_s": write,
        "other_primitives_s": primitives,
        "sync_call_s": syncs,
        "in_job_rest_s": driver - write - primitives - syncs,
        "driver_s": driver,
        "queue_and_reaping_s": settlement - driver,
        "settlement_s": settlement,
        "serial": leader["io_maximum_outstanding"] == 1,
        "residual_s": seconds - settlement,
        "residual_fraction": (seconds - settlement) / seconds,
        "server_request_overlap": leader["publisher_admitted_to_ready_ns"]["sum_s"]
        / seconds,
        "client_request_overlap": client_latency_s / seconds,
        "replication_response_s": leader["append_emit_to_response_ns"]["sum_s"],
        "owner_cpu_s": leader["owner_turn_cpu_ns"]["sum_s"],
        "wake_lateness_s": leader["wake_lateness_ns"]["sum_s"],
        "untimed_kinds": {
            name: count
            for table in ("io_fallback_by_primitive", "io_native_by_primitive")
            for name, count in leader[table].items()
            if name not in io and count
        },
    }


# The round trace a DETENT_ROUND_TRACE build writes beside each voter's journal directory at stop
# (service_runtime.cc, Runtime::write_trace): a header, then 32-byte records (t, kind, detail, a, b).
TRACE_KINDS = {
    1: "job_admitted",
    2: "job_ended",
    3: "send",
    4: "commit",
    5: "receipt",
    6: "turn",
    7: "admitted",
    8: "proposed",
    9: "taken",
}
TRACE_RECORD = struct.Struct("<qIIQQ")
# Kinds every voter records while seeding, and the ones only the leader's proposals add.
TRACE_EVERY = ("job_admitted", "job_ended", "send", "commit", "turn")
TRACE_LEADER = ("receipt", "admitted", "proposed", "taken")
WRITE_KIND = 0  # PrimitiveKind::Write, the first primitive of a journal append job


def trace_path(directory: Path, index: int) -> Path:
    return directory / f"state-{index}.round-trace"


def read_trace(path: Path) -> dict[str, list[tuple[int, int, int, int]]]:
    """One voter's trace by kind, each event (t, detail, a, b) in record order."""
    data = path.read_bytes()
    if data[:8] != b"DETENTRT":
        raise ValueError(f"{path} is not a round trace")
    version, size, count = struct.unpack_from("<IIQ", data, 8)
    if (version, size) != (1, TRACE_RECORD.size) or len(data) != 24 + count * size:
        raise ValueError(f"{path}: version {version}, record {size}, {count} records")
    events: dict[str, list[tuple[int, int, int, int]]] = {
        name: [] for name in TRACE_KINDS.values()
    }
    for t, kind, detail, a, b in TRACE_RECORD.iter_unpack(data[24:]):
        events[TRACE_KINDS[kind]].append((t, detail, a, b))
    return events


class Busy:
    """Disjoint intervals (a process's owner turns, or its serial storage jobs): the busy time
    inside any window."""

    def __init__(self, spans: list[tuple[int, int]]) -> None:
        spans = sorted(spans)
        self.starts = [s for s, _ in spans]
        self.ends = [e for _, e in spans]
        self.prefix = [0]
        for s, e in spans:
            self.prefix.append(self.prefix[-1] + e - s)

    def within(self, low: int, high: int) -> int:
        if high <= low:
            return 0
        first = bisect.bisect_right(self.ends, low)
        last = bisect.bisect_left(self.starts, high)
        if last <= first:
            return 0
        total = self.prefix[last] - self.prefix[first]
        total -= max(0, low - self.starts[first])
        total -= max(0, self.ends[last - 1] - high)
        return max(0, total)


def jobs(
    events: dict[str, list[tuple[int, int, int, int]]],
) -> list[tuple[int, int, int, int]]:
    """Each settled job as (admitted, ended, settled, first primitive): one is in flight at a time,
    so admissions and ends alternate in record order."""
    admitted, ended = events["job_admitted"], events["job_ended"]
    if len(ended) not in (len(admitted), len(admitted) - 1):
        raise ValueError(f"{len(admitted)} jobs admitted, {len(ended)} ended")
    return [(a[0], e[0], e[2], a[1]) for a, e in zip(admitted, ended, strict=False)]


def first_at_least(times: list[int], values: list[int], index: int) -> int | None:
    """The first time whose running maximum value reaches INDEX (values in time order)."""
    position = bisect.bisect_left(values, index)
    return times[position] if position < len(times) else None


class Chain:
    """One voter's events indexed for the walk from a commit back to its proposal."""

    def __init__(self, events: dict[str, list[tuple[int, int, int, int]]]) -> None:
        self.events = events
        self.busy = Busy([(t, t + a) for t, _, a, _ in events["turn"]])
        self.jobs = jobs(events)
        self.storage = Busy([(job[0], job[2]) for job in self.jobs])
        self.writes = [job for job in self.jobs if job[3] == WRITE_KIND]
        self.write_starts = [job[0] for job in self.writes]
        for detail, name in ((0, "requests"), (1, "responses")):
            sends = sorted((t, b) for t, d, _, b in events["send"] if d == detail)
            running, times, values = 0, [], []
            for t, b in sends:
                if b > running:
                    running = b
                    times.append(t)
                    values.append(b)
            setattr(self, name, (times, values))
        self.commits = sorted((t, a) for t, _, a, _ in events["commit"])
        self.receipts = sorted(t for t, *_ in events["receipt"])
        self.proposed = sorted((t, a) for t, _, a, _ in events["proposed"])
        self.proposed_times = [t for t, _ in self.proposed]
        self.admissions: dict[int, int] = {}
        for t, _, a, _ in events["admitted"]:
            self.admissions[a] = min(t, self.admissions.get(a, t))
        self.taken = sorted(a for _, _, a, _ in events["taken"])
        self.taken_at = {a: t for t, _, a, _ in events["taken"]}

    def write_after(self, time: int) -> tuple[int, int, int, int] | None:
        position = bisect.bisect_left(self.write_starts, time)
        return self.writes[position] if position < len(self.writes) else None


SEGMENTS = (
    "receipt",  # previous commit to the first receipt after it
    "client_and_http",  # that receipt to the proposal's first admission (client, TLS, HTTP)
    "batch_hold",  # admission to the owner taking it from the queue
    "encode_and_seal",  # taken to proposed
    "leader_queue",  # proposed to the leader's append job admitted
    "leader_write",  # that job's drive
    "leader_reaping",  # its end to the owner's settlement
    "leader_send",  # proposed to the AppendRequest send
    "to_follower",  # the send to the follower's append job admitted
    "follower_write",
    "follower_reaping",
    "follower_ack",  # the follower's settlement to its AppendResponse send
    "to_commit",  # the quorum's last step to the leader's commit advance
    "unplaced",  # a round whose path misses an event: the residual
)


def attribute(
    leader: Chain, followers: list[Chain], low: int, high: int
) -> dict[str, Any]:
    """Tiles each leader commit round between two commits with index in (LOW, HIGH] (the first
    such commit starts the first round, so no round spans the quiet before) along its critical path:
    the previous commit, the receipt, the proposal's admission, hold and encoding, then the quorum's
    second-completing branch (the leader's own append or a follower's append and ack). Each segment
    also reports the time inside it that its process's owner turns, its process's storage jobs and
    the leader's storage jobs were busy (overlapping measures, never added)."""
    commits = [(t, index) for t, index in leader.commits if low < index <= high]
    totals = dict.fromkeys(SEGMENTS, 0)
    measures = ("owner", "storage", "leader_storage")
    busy = {measure: dict.fromkeys(SEGMENTS, 0) for measure in measures}
    rounds = []
    for (t0, _), (t1, index) in itertools.pairwise(commits):
        parts: list[tuple[str, int, Chain]] = []
        request = first_at_least(*leader.requests, index)
        position = (
            bisect.bisect_left(leader.proposed_times, request) - 1 if request else -1
        )
        if request is None or position < 0:
            parts = [("unplaced", t1, leader)]
        else:
            proposed, proposal = leader.proposed[position]
            admitted = leader.admissions.get(proposal)
            taken = leader.taken_at.get(admitted) if admitted is not None else None
            receipt_at = bisect.bisect_left(leader.receipts, t0)
            receipt = (
                leader.receipts[receipt_at]
                if receipt_at < len(leader.receipts)
                else None
            )
            pre = [
                ("receipt", receipt),
                ("client_and_http", admitted),
                ("batch_hold", taken),
                ("encode_and_seal", proposed),
            ]
            parts = [(name, at, leader) for name, at in pre if at is not None]
            branches: list[tuple[int, list[tuple[str, int, Chain]]]] = []
            own = leader.write_after(proposed)
            if own is not None:
                branches.append(
                    (
                        own[2],
                        [
                            ("leader_queue", own[0], leader),
                            ("leader_write", own[1], leader),
                            ("leader_reaping", own[2], leader),
                        ],
                    )
                )
            for follower in followers:
                ack = first_at_least(*follower.responses, index)
                job = follower.write_after(request)
                if ack is None or job is None:
                    continue
                branches.append(
                    (
                        ack,
                        [
                            ("leader_send", request, leader),
                            ("to_follower", job[0], follower),
                            ("follower_write", job[1], follower),
                            ("follower_reaping", job[2], follower),
                            ("follower_ack", ack, follower),
                        ],
                    )
                )
            if len(branches) < 2:
                parts = [("unplaced", t1, leader)]
            else:
                parts += sorted(branches, key=lambda branch: branch[0])[1][1]
                parts.append(("to_commit", t1, leader))
        row = dict.fromkeys(SEGMENTS, 0)
        at = t0
        for name, end, chain in parts:
            end = min(max(end, at), t1)
            row[name] += end - at
            busy["owner"][name] += chain.busy.within(at, end)
            busy["storage"][name] += chain.storage.within(at, end)
            busy["leader_storage"][name] += leader.storage.within(at, end)
            at = end
        for name in SEGMENTS:
            totals[name] += row[name]
        rounds.append({"index": index, "ns": t1 - t0, **row})
    interval = sum(r["ns"] for r in rounds)
    return {
        "rounds": len(rounds),
        "interval_s": interval / 1e9,
        "segments_s": {name: totals[name] / 1e9 for name in SEGMENTS},
        "segments_busy_s": {
            measure: {name: busy[measure][name] / 1e9 for name in SEGMENTS}
            for measure in measures
        },
        "segments_fraction": {
            name: totals[name] / interval if interval else 0.0 for name in SEGMENTS
        },
        "residual_fraction": totals["unplaced"] / interval if interval else 1.0,
        "round_ms": percentiles([r["ns"] / 1e6 for r in rounds]),
        "segment_ms": {
            name: percentiles([r[name] / 1e6 for r in rounds]) for name in SEGMENTS
        },
        "per_round": rounds,
    }


def percentiles(values: list[float]) -> dict[str, float]:
    if not values:
        return {}
    ordered = sorted(values)

    def pick(q: float) -> float:
        return ordered[min(len(ordered) - 1, int(q * len(ordered)))]

    return {
        "p10": round(pick(0.1), 3),
        "p50": round(pick(0.5), 3),
        "p90": round(pick(0.9), 3),
        "mean": round(sum(ordered) / len(ordered), 3),
    }


def check_trace(
    directory: Path, leader: int | None, expect: str
) -> dict[str, dict[str, int]] | None:
    """EXPECT present: every voter's trace holds every kind it records while seeding (the leader's
    proposal kinds on the leader); absent: no voter wrote one (a default build)."""
    paths = [trace_path(directory, index) for index in range(3)]
    if expect == "absent":
        written = [str(path) for path in paths if path.exists()]
        if written:
            raise RuntimeError(f"a default build wrote round traces: {written}")
        return None
    counts = {}
    for index, path in enumerate(paths):
        if not path.exists():
            raise RuntimeError(
                f"no round trace at {path}: build without DETENT_ROUND_TRACE?"
            )
        events = read_trace(path)
        counts[str(index)] = {name: len(value) for name, value in events.items()}
        wanted = (
            ()
            if leader is None
            else TRACE_EVERY + (TRACE_LEADER if index == leader else ())
        )
        missing = [name for name in wanted if not events[name]]
        if missing:
            raise RuntimeError(f"authority-{index} trace lacks {missing}")
    return counts


class Profiler:
    """macOS `sample` of one pid in back-to-back chunks, each parsed into per-thread leaf counts."""

    def __init__(
        self, pid: int, directory: Path, chunk: int = 20, interval_ms: int = 2
    ) -> None:
        self.pid = pid
        self.directory = directory
        self.chunk = chunk
        self.interval_ms = interval_ms
        self.stop = asyncio.Event()
        self.files: list[tuple[Path, float]] = []
        self.task: asyncio.Task[None] | None = None
        self.processes: list[asyncio.subprocess.Process] = []

    def start(self, label: str) -> None:
        self.label = label
        self.stop.clear()
        self.files = []
        self.task = asyncio.create_task(self._run())

    async def _run(self) -> None:
        pending: list[asyncio.Task[int]] = []
        ordinal = 0
        while not self.stop.is_set():
            path = self.directory / f"{self.label}-{ordinal:03}.txt"
            began = time.monotonic()
            process = await asyncio.create_subprocess_exec(
                "sample",
                str(self.pid),
                str(self.chunk),
                str(self.interval_ms),
                "-mayDie",
                "-file",
                str(path),
                stdout=asyncio.subprocess.DEVNULL,
                stderr=asyncio.subprocess.DEVNULL,
            )
            self.processes.append(process)
            pending.append(asyncio.create_task(process.wait()))
            self.files.append((path, began))
            ordinal += 1
            try:
                await asyncio.wait_for(self.stop.wait(), self.chunk)
            except TimeoutError:
                pass
        await asyncio.gather(*pending)

    async def finish(self) -> dict[str, Any]:
        self.stop.set()
        assert self.task is not None
        await self.task
        return summarize(
            [parse_sample(path) for path, _ in self.files if path.exists()], self.chunk
        )


LINE = re.compile(r"^([ +!:|]*)(\d+) (.*)$")


def parse_sample(path: Path) -> dict[str, Any]:
    """Per thread: its samples and its leaf frames' self counts, from a `sample` call graph."""
    threads: dict[str, dict[str, Any]] = {}
    in_graph = False
    stack: list[list[Any]] = []  # [depth, count, name, children]
    thread = ""

    def pop(depth: int) -> None:
        while stack and stack[-1][0] >= depth:
            _depth, count, name, children = stack.pop()
            if stack:
                stack[-1][3] += count
                if count > children:
                    threads[thread]["leaves"][name] += count - children
                    if STORAGE_CALLS.match(name):
                        # A storage call's site: its nearest caller in the service's own code.
                        site = next(
                            (
                                n
                                for *_, n, _ in reversed(stack)
                                if "kronuz::" in n or "detent::" in n
                            ),
                            "?",
                        )
                        threads[thread]["sites"][
                            f"{name.split()[0]} <- {site[:160]}"
                        ] += count - children

    for raw in path.read_text(errors="replace").splitlines():
        if raw.startswith("Call graph:"):
            in_graph = True
            continue
        if in_graph and (not raw.strip() or raw.startswith("Total number in stack")):
            pop(0)
            in_graph = False if raw.startswith("Total") else in_graph
            continue
        if not in_graph:
            continue
        match = LINE.match(raw)
        if not match:
            continue
        depth, count, text = len(match.group(1)), int(match.group(2)), match.group(3)
        name = re.sub(r"\s+\+ [\d,.]+\s+\[.*$|\s+\[0x.*$", "", text).strip()
        name = re.sub(r"\s+\(in ([^)]+)\)", r" (\1)", name)
        pop(depth)
        if text.startswith("Thread_"):
            thread = re.sub(r"^Thread_\d+\s*", "", text).strip() or text.split()[0]
            thread = f"{thread} [{text.split()[0]}]"
            threads[thread] = {
                "samples": count,
                "leaves": Counter(),
                "sites": Counter(),
            }
            stack.append([depth, count, thread, 0])
            continue
        stack.append([depth, count, name, 0])
    pop(0)
    return threads


def summarize(chunks: list[dict[str, Any]], chunk_seconds: int) -> dict[str, Any]:
    """Per thread over every chunk: busy and storage-call seconds (samples scaled to each
    chunk's length), the top running leaves, and any running hand-off frames."""
    threads: dict[str, dict[str, Any]] = {}
    for chunk in chunks:
        for name, value in chunk.items():
            samples = value["samples"]
            if not samples:
                continue
            scale = chunk_seconds / samples
            entry = threads.setdefault(
                name,
                {
                    "seconds": 0.0,
                    "busy_s": 0.0,
                    "storage_call_s": 0.0,
                    "sites": Counter(),
                    "leaves": Counter(),
                },
            )
            entry["seconds"] += chunk_seconds
            for site, count in value["sites"].items():
                entry["sites"][site] += count * scale
            for leaf, count in value["leaves"].items():
                if STORAGE_CALLS.match(leaf):
                    entry["storage_call_s"] += count * scale
                elif not WAITS.match(leaf):
                    entry["busy_s"] += count * scale
                    entry["leaves"][leaf] += count * scale
    report = {}
    for name, entry in sorted(threads.items(), key=lambda item: -item[1]["busy_s"]):
        report[name] = {
            "sampled_s": entry["seconds"],
            "busy_s": round(entry["busy_s"], 3),
            "storage_call_s": round(entry["storage_call_s"], 3),
            "storage_sites": [
                (site, round(s, 3)) for site, s in entry["sites"].most_common(8)
            ],
            "top_running": [
                (leaf, round(s, 3)) for leaf, s in entry["leaves"].most_common(12)
            ],
            "running_spin_frames": [
                (leaf, round(s, 3))
                for leaf, s in entry["leaves"].items()
                if SPINS.search(leaf)
            ],
        }
    return {"chunks": len(chunks), "chunk_seconds": chunk_seconds, "threads": report}


async def hot(writers: MixedWriters, producer: int, deadline: float) -> None:
    """Rewrites PRODUCER's share of the 20 hot keys, one transaction each turn, until DEADLINE."""
    ordinals = [
        ordinal
        for ordinal in range(HOT_KEYS)
        if ordinal % writers.producers == producer
    ]
    while time.monotonic() < deadline:
        counter = (writers.sequences[producer] + 1) * writers.producers + producer + 1
        if counter > MAXIMUM_GENERATION:
            raise RuntimeError("hot generation counter exhausted")
        receipt = await writers.submit(
            producer, [(ordinal, counter) for ordinal in ordinals]
        )
        if receipt["status"] != "applied":
            raise RuntimeError(f"hot rewrite was not applied: {receipt}")


async def timed_interval(
    name: str,
    authority: Authority,
    writers: MixedWriters,
    snapshots: Snapshots,
    profiler: Profiler | None,
    pids: list[int],
    primitives: list[str],
    work: Any,
) -> dict[str, Any]:
    """Runs WORK between a quiet snapshot and one captured after its final receipt."""
    before = await snapshots.quiet(f"{name}-before")
    cpu_before = [cpu_seconds(pid) for pid in pids]
    counts_before = writers.counts.copy()
    latency_before = writers.latency_total
    if profiler is not None:
        profiler.start(name)
    began = time.monotonic_ns()
    await work()
    ended = time.monotonic_ns()
    cpu_after = [cpu_seconds(pid) for pid in pids]
    after = await snapshots.after(ended, f"{name}-after")
    profile = await profiler.finish() if profiler is not None else None
    seconds = (ended - began) / 1e9
    counts = writers.counts - counts_before
    voters = [
        delta(b["health"], a["health"], primitives)
        for b, a in zip(before, after, strict=True)
    ]
    leader = authority.leader_index
    if voters[leader]["role"] != 2:
        raise RuntimeError("leader changed during the timed interval")
    latency = writers.latency_total - latency_before
    return {
        "seconds": seconds,
        "receipts": counts["acknowledged"],
        "receipts_per_s": counts["acknowledged"] / seconds,
        "operations": counts["atomic_operation_intents"],
        "operations_per_s": counts["atomic_operation_intents"] / seconds,
        "client_latency_s": latency,
        "leader": leader,
        "leader_committed": [
            before[leader]["health"]["committed"],
            after[leader]["health"]["committed"],
        ],
        "capture_after_boundary_ms": [
            (shot["captured_latest_ns"] - ended) / 1e6 for shot in after
        ],
        "voter_cpu_s": [a - b for b, a in zip(cpu_before, cpu_after, strict=True)],
        "phases": phases(seconds, voters[leader], latency),
        "voters": voters,
        "profile": profile,
    }


def binary_file(binary: Path) -> str:
    """`file`'s answer for BINARY: its architecture, checked before any number counts."""
    return subprocess.run(
        ["file", str(binary)], capture_output=True, text=True, check=True, timeout=10
    ).stdout.strip()


def tls_fixture(certificates: Path) -> None:
    """The three voters' certificates, made by the test suite's own script."""
    subprocess.run(
        [
            "cmake",
            f"-DOUTPUT={certificates}",
            "-DOPENSSL=/usr/local/bin/openssl",
            "-P",
            str(TREE / "tests/detent_authority/tls_certificates.cmake"),
        ],
        check=True,
        env=os.environ
        | {"OPENSSL_CONF": str(TREE / "tests/detent_authority/tls_ambient.cnf")},
        timeout=120,
    )


ORACLE = "oracle.json"


def save_oracle(writers: MixedWriters, path: Path) -> None:
    """What `verify` needs after a restart: every producer's session, last transaction and
    receipt, and each namespace's position. Every seeded definition is generation 0."""
    if any(value != 0 for value in writers.values):
        raise RuntimeError("a seeded definition is not generation 0")
    path.write_text(
        json.dumps(
            {
                "records": writers.records,
                "producers": writers.producers,
                "generations": writers.generations,
                "sequences": writers.sequences,
                "receipts": writers.receipts,
                "transactions": writers.transactions,
                "positions": writers.positions,
                "namespace_revisions": writers.namespace_revisions,
            }
        )
    )


def load_oracle(writers: MixedWriters, path: Path) -> None:
    oracle = json.loads(path.read_text())
    if (oracle["records"], oracle["producers"]) != (writers.records, writers.producers):
        raise ValueError("the saved seed has other records or producers")
    for ordinal in range(writers.records):
        writers.values[ordinal] = 0
    for name in ("generations", "sequences", "receipts", "transactions", "positions"):
        setattr(writers, name, oracle[name])
    writers.namespace_revisions = oracle["namespace_revisions"]


def clone_state(kept: Path, directory: Path) -> None:
    """An APFS clone of the kept seed (copy on write: no data copied)."""
    subprocess.run(
        ["cp", "-c", "-R", str(kept), str(directory)], check=True, timeout=600
    )


def state_bytes(directory: Path) -> list[int]:
    return [
        sum(
            p.stat().st_size
            for p in (directory / f"state-{index}").rglob("*")
            if p.is_file()
        )
        for index in range(3)
    ]


async def one(arguments: argparse.Namespace, repeat: int, out: Path) -> dict[str, Any]:
    """One repeat: `all` seeds, verifies and removes the state; `seed` seeds and keeps the
    voters' state and the oracle in --state; `verify` restarts the voters on that state,
    runs any hot rewrites, verifies the complete state and removes it."""
    build = arguments.build_dir.resolve()
    binary = build / "src/detent-authority"
    primitives = primitive_names(build)
    phase = arguments.phase
    if phase == "all":
        directory = out / f"repeat-{repeat}"
        directory.mkdir(mode=0o700)
    else:
        directory = arguments.state.resolve()
    if phase == "seed":
        if directory.exists():
            shutil.rmtree(directory)
        directory.mkdir(parents=True, mode=0o700)
    kept = directory
    if phase == "verify":
        if not (kept / ORACLE).is_file():
            raise ValueError(f"no saved seed in {kept}")
        # Each attempt restarts on its own clone, so a retried job finds the seed unconsumed.
        directory = kept.parent / f"{kept.name}.verify"
        if directory.exists():
            shutil.rmtree(directory)
        clone_state(kept, directory)
        for path in directory.glob("runtime-*"):
            shutil.rmtree(path)
    else:
        tls_fixture(directory / "tls")
    capacity = CapacityProfile.load(
        TREE / "tests/detent_system/presets/capacity-5000000.json"
    )
    evidence = Evidence(out / f"events-{phase}-{repeat}.jsonl", 64 * 1024 * 1024)
    snapshots: Snapshots | None = None
    profiler: Profiler | None = None
    result: dict[str, Any] = {"repeat": repeat, "phase": phase, "state": str(directory)}
    try:
        async with Actors(evidence, 60) as actors:
            authority = Authority(
                binary,
                directory / "tls",
                directory,
                actors,
                arguments.producers,
                shared_namespace=NAMESPACE,
                http_workers=arguments.producers,
                capacity=capacity,
            )
            began = time.monotonic()
            try:
                await authority.start()
            except RuntimeError as error:
                # Voters restarted on a large state replay it first; wait up to 5 minutes.
                if str(error) != "authority did not elect an available leader":
                    raise
                while True:
                    try:
                        await authority.leader()
                        break
                    except RuntimeError:
                        if time.monotonic() - began > 300:
                            raise
            result["start_seconds"] = time.monotonic() - began
            snapshots = Snapshots(authority, out / f"snapshots-{phase}-{repeat}.jsonl")
            pids = [member.process.pid for member in authority.members]
            profiler = (
                Profiler(pids[authority.leader_index], out)
                if arguments.profile
                else None
            )
            writers = MixedWriters(
                authority,
                arguments.records,
                arguments.producers,
                17,
                shared_namespace=NAMESPACE,
                maximum_records=max(arguments.records, 500000),
            )
            if phase == "verify":
                load_oracle(writers, directory / ORACLE)
            else:

                async def seed() -> None:
                    await writers.phase("prepare")

                result["seed"] = await timed_interval(
                    "seed",
                    authority,
                    writers,
                    snapshots,
                    profiler,
                    pids,
                    primitives,
                    seed,
                )
            if phase == "seed":
                save_oracle(writers, directory / ORACLE)
            else:
                began = time.monotonic()
                await writers.phase("verify")
                result["verify_seconds"] = time.monotonic() - began
                result["verified_records"] = arguments.records
            if arguments.hot_seconds and phase != "seed":

                async def rewrite() -> None:
                    deadline = time.monotonic() + arguments.hot_seconds
                    async with asyncio.TaskGroup() as group:
                        for producer in range(arguments.producers):
                            group.create_task(hot(writers, producer, deadline))

                result["hot"] = await timed_interval(
                    "hot",
                    authority,
                    writers,
                    snapshots,
                    profiler,
                    pids,
                    primitives,
                    rewrite,
                )
                began = time.monotonic()
                await writers.phase("verify")
                result["hot_verify_seconds"] = time.monotonic() - began
            result["counts"] = dict(writers.counts)
            result["state_bytes"] = state_bytes(directory)
            result["disk_free_bytes"] = shutil.disk_usage(directory).free
            authority.release_ports()
    finally:
        if snapshots is not None:
            snapshots.close()
        evidence.close()
        for process in profiler.processes if profiler is not None else ():
            if process.returncode is None:
                process.kill()
    if arguments.trace:
        result["trace"] = traced(arguments.trace, directory, result)
    if phase == "verify":
        shutil.rmtree(directory)
    if phase != "seed" and not arguments.keep_state:
        for path in kept.glob("state-*"):
            if path.is_dir():
                shutil.rmtree(path, ignore_errors=True)
            else:
                path.unlink()
    return result


def traced(expect: str, directory: Path, result: dict[str, Any]) -> dict[str, Any]:
    """The voters' round traces, written at their stop: checked, then each timed interval's commit
    rounds attributed along their critical path."""
    intervals = [name for name in ("seed", "hot") if name in result]
    counts = check_trace(
        directory, result[intervals[0]]["leader"] if intervals else None, expect
    )
    if counts is None:
        return {"expect": expect}
    chains = [Chain(read_trace(trace_path(directory, index))) for index in range(3)]
    report: dict[str, Any] = {"expect": expect, "counts": counts}
    for name in intervals:
        low, high = result[name]["leader_committed"]
        leader = result[name]["leader"]
        followers = [chain for index, chain in enumerate(chains) if index != leader]
        report[name] = attribute(chains[leader], followers, low, high)
        report[name]["seed_s"] = result[name]["seconds"]
    return report


def line(name: str, value: dict[str, Any]) -> str:
    p = value["phases"]
    return (
        f"{name}: {value['seconds']:.3f} s, {value['receipts']} receipts "
        f"({value['receipts_per_s']:.1f}/s, {value['operations_per_s']:.0f} ops/s); leader "
        f"{p['jobs']} storage jobs: write {p['write_s']:.3f} + other primitives "
        f"{p['other_primitives_s']:.3f} + sync calls {p['sync_call_s']:.3f} + in-job rest "
        f"{p['in_job_rest_s']:.3f} = driver {p['driver_s']:.3f}; + queue and reaping "
        f"{p['queue_and_reaping_s']:.3f} = settlement {p['settlement_s']:.3f} s (serial "
        f"{p['serial']}); residual {p['residual_s']:.3f} s ({100 * p['residual_fraction']:.1f}%); "
        f"overlap server {p['server_request_overlap']:.2f} client "
        f"{p['client_request_overlap']:.2f}; untimed kinds {p['untimed_kinds']}"
    )


async def run(arguments: argparse.Namespace) -> int:
    if arguments.batch != ATOMIC_OPERATIONS:
        raise ValueError(
            f"MixedWriters seeds transactions of {ATOMIC_OPERATIONS} operations"
        )
    if (arguments.phase == "all") == (arguments.state is not None) or (
        arguments.phase != "all" and arguments.repeat != 1
    ):
        raise ValueError(
            "--state names a seed/verify phase's one repeat, and only then"
        )
    if arguments.phase == "seed" and arguments.hot_seconds:
        raise ValueError("hot rewrites run in the verify phase")
    if not 1 <= arguments.producers <= 256 or arguments.records < arguments.producers:
        raise ValueError("records and producers out of range")
    configure_workers(arguments.producers, None)
    job = os.environ.get("JOB_OUT")
    base = Path(job) if job else arguments.out
    out = (
        base / f"ingestion-{arguments.records}-r{arguments.run}-{arguments.phase}-"
        f"{time.strftime('%Y%m%dT%H%M%S')}"
    )
    out.mkdir(parents=True, mode=0o700)
    binary = arguments.build_dir.resolve() / "src/detent-authority"
    summary: dict[str, Any] = {
        "configuration": {
            "records": arguments.records,
            "producers": arguments.producers,
            "batch": arguments.batch,
            "run": arguments.run,
            "repeat": arguments.repeat,
            "hot_seconds": arguments.hot_seconds,
            "hot_keys": HOT_KEYS if arguments.hot_seconds else 0,
            "profile": arguments.profile,
            "trace": arguments.trace,
            "phase": arguments.phase,
            "state": str(arguments.state) if arguments.state else None,
            "capacity": "tests/detent_system/presets/capacity-5000000.json",
            "writers": "MixedWriters (mixed definitions, prepare then verify)",
        },
        "source": repository(TREE),
        "binary": str(binary),
        "binary_sha256": file_sha256(binary),
        "binary_file": binary_file(binary),
        "host": host(),
        "repeats": [],
    }
    print(
        json.dumps(
            {
                "effective_configuration": summary["configuration"],
                "source": summary["source"],
                "binary_file": summary["binary_file"],
            }
        ),
        flush=True,
    )
    for repeat in range(arguments.repeat):
        result = await one(arguments, repeat, out)
        summary["repeats"].append(result)
        print(
            f"repeat {repeat} {arguments.phase}: voters up in {result['start_seconds']:.3f} s"
        )
        if "seed" in result:
            print(line(f"repeat {repeat} seed", result["seed"]), flush=True)
        if "verify_seconds" in result:
            print(
                f"repeat {repeat} verified {result['verified_records']} records "
                f"in {result['verify_seconds']:.3f} s",
                flush=True,
            )
        if "hot" in result:
            print(line(f"repeat {repeat} hot", result["hot"]), flush=True)
        for name in ("seed", "hot"):
            rounds = result.get("trace", {}).get(name)
            if rounds:
                print(
                    f"repeat {repeat} {name} rounds: {rounds['rounds']} over "
                    f"{rounds['interval_s']:.3f} s of the {rounds['seed_s']:.3f} s interval, round ms {rounds['round_ms']}, residual "
                    f"{100 * rounds['residual_fraction']:.1f}%",
                    flush=True,
                )
                for segment in SEGMENTS:
                    print(
                        f"  {segment}: {rounds['segments_s'][segment]:.3f} s "
                        f"({100 * rounds['segments_fraction'][segment]:.1f}%; busy owner "
                        f"{rounds['segments_busy_s']['owner'][segment]:.3f}, storage "
                        f"{rounds['segments_busy_s']['storage'][segment]:.3f}, leader storage "
                        f"{rounds['segments_busy_s']['leader_storage'][segment]:.3f} s) per round "
                        f"{rounds['segment_ms'][segment]}",
                        flush=True,
                    )
        if "trace" in result:
            print(
                f"repeat {repeat} trace {result['trace']['expect']}: "
                f"{result['trace'].get('counts')}",
                flush=True,
            )
        for name in ("seed", "hot"):
            if result.get(name, {}).get("profile"):
                for thread, value in list(result[name]["profile"]["threads"].items())[
                    :8
                ]:
                    print(
                        f"  {name} profile {thread}: busy {value['busy_s']} s, storage calls "
                        f"{value['storage_call_s']} s {value['storage_sites'][:3]}, spin frames {value['running_spin_frames']}, "
                        f"top {value['top_running'][:4]}",
                        flush=True,
                    )
        (out / "summary.json").write_text(json.dumps(summary, indent=1, default=str))
    status = 0
    if arguments.expect_seconds:
        low, high = (float(value) for value in arguments.expect_seconds.split(","))
        seeds = [result["seed"]["seconds"] for result in summary["repeats"]]
        spread = max(seeds) - min(seeds)
        reproduced = min(seeds) - spread <= high and max(seeds) + spread >= low
        summary["baseline"] = {
            "low": low,
            "high": high,
            "seeds": seeds,
            "spread": spread,
            "reproduced": reproduced,
        }
        print(
            f"baseline {low}..{high} s: seeds {seeds}, A/A spread {spread:.3f} s, "
            f"{'REPRODUCED' if reproduced else 'NOT REPRODUCED'}",
            flush=True,
        )
        status = 0 if reproduced else 1
        (out / "summary.json").write_text(json.dumps(summary, indent=1, default=str))
    print(f"summary {out / 'summary.json'}", flush=True)
    return status


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--records", type=int, required=True)
    parser.add_argument("--producers", type=int, default=4)
    parser.add_argument("--batch", type=int, default=ATOMIC_OPERATIONS)
    parser.add_argument("--run", type=int, required=True)
    parser.add_argument("--out", type=Path, default=Path(".scratch/ingestion"))
    parser.add_argument("--build-dir", type=Path, default=Path(".scratch/build"))
    parser.add_argument("--repeat", type=int, default=1)
    parser.add_argument("--hot-seconds", type=float, default=0)
    parser.add_argument("--profile", action="store_true")
    parser.add_argument(
        "--trace",
        choices=("present", "absent"),
        help="present: a DETENT_ROUND_TRACE build's traces, checked and attributed; absent: none",
    )
    parser.add_argument("--keep-state", action="store_true")
    parser.add_argument("--phase", choices=("all", "seed", "verify"), default="all")
    parser.add_argument(
        "--state", type=Path, help="seed/verify: the kept voters' directory"
    )
    parser.add_argument(
        "--expect-seconds", help="LOW,HIGH: fail unless the A/A pair reaches it"
    )
    sys.exit(asyncio.run(run(parser.parse_args())))


if __name__ == "__main__":
    main()

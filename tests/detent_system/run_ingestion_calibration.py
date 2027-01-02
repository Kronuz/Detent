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
import json
import os
import re
import shutil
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
    if phase == "verify":
        if not (directory / ORACLE).is_file():
            raise ValueError(f"no saved seed in {directory}")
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
    if phase != "seed" and not arguments.keep_state:
        for path in directory.glob("state-*"):
            shutil.rmtree(path, ignore_errors=True)
    return result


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

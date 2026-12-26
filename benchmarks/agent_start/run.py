"""The agent's start at scale: `detent-agent --daemonize` against an authority holding KNOBS knobs,
timed by phase (docs/mechanisms/agent-start-at-scale.md).

  run.py prepare KNOBS ROOT          founds an authority in ROOT/KNOBS in a sandboxed HOME,
                                     loads KNOBS knobs through the HTTP API, times the agent's
                                     start against the authority that just loaded them, then
                                     stops both and removes the agent's store, so the kept
                                     authority serves cold starts
  run.py probe ROOT OUT KNOBS,... [REPS]
                                     per size, on a clone of ROOT/KNOBS: starts the authority, then
                                     times a cold agent start REPS times (OUT "-" is $JOB_OUT);
                                     DELIVERY_HEAP sets the authority's delivery heap bytes;
                                     BOUND (seconds) fails the probe when a start takes longer

BUILD (the environment variable; default build-as) is the release build build.sh makes. The corpus
and the load are benchmarks/user_paths' (knob i is `n<i % 100>:k<i>`, a plain integer holding
3i + 1). Each start records the agent's log lines by time since its spawn, its phases, and the
authority's /health every POLL seconds; probe writes OUT/result.json and prints one SUMMARY line.
"""

from __future__ import annotations

import datetime
import http.client
import json
import os
import queue
import re
import secrets
import shutil
import signal
import socket
import ssl
import statistics
import subprocess
import sys
import threading
import time
from collections.abc import Callable
from pathlib import Path
from typing import Any

TREE = Path(__file__).resolve().parents[2]
BUILD = Path(os.environ.get("BUILD", TREE / "build-as")).resolve()
NAMESPACES = 100
OPERATIONS = 128  # the authority's operations per transaction
LOADERS = 64  # producers grouped into one Raft entry
# The 5M store needs this capacity profile; the smaller ones run at the defaults.
CAPACITY = TREE / "tests/detent_system/presets/capacity-5000000.json"
START_LIMIT = 240.0  # past the agent's own 180 s preparation bound
POLL = 0.25
STAMP = "%Y-%m-%d %H:%M:%S.%f"  # the log's local time
LOG_LINE = re.compile(r"^\S*\s*(\d{4}-\d\d-\d\d \d\d:\d\d:\d\d\.\d+) (.*)$")


def name(i: int) -> str:
    return f"n{i % NAMESPACES:03d}:k{i:07d}"


class Sandbox:
    """One founded authority's HOME: the Quick-start's commands, with HOME and XDG_* inside it."""

    def __init__(self, root: Path) -> None:
        self.root = root
        self.home = root / "home"
        self.state = self.home / "state" / "detent"
        self.founded = self.state / "founded"
        self.store = self.state / "agent"
        self.log = self.home / "run" / "detent" / "agent.log"
        self.env = dict(
            os.environ,
            HOME=str(self.home),
            TMPDIR=str(self.home / "tmp"),
            XDG_CONFIG_HOME=str(self.home / "config"),
            XDG_STATE_HOME=str(self.home / "state"),
            XDG_RUNTIME_DIR=str(self.home / "run"),
        )
        self.port = 0
        self.process: subprocess.Popen[bytes]

    def make(self) -> None:
        for sub in ("tmp", "config", "state", "run"):
            (self.home / sub).mkdir(parents=True, mode=0o700, exist_ok=True)
        self.home.chmod(0o700)

    def run(self, *args: object, timeout: float = 120) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            [str(a) for a in args],
            env=self.env,
            capture_output=True,
            text=True,
            timeout=timeout,
            check=False,
        )

    def authority(self) -> float:
        """Starts the authority in the foreground on a free port (its restart is not bound by
        --daemonize's 30 s) and returns the seconds until /health answers ready."""
        self.port = free_port()
        for file in ("managed.json", "producer.json"):
            if (self.founded / file).exists():
                edit(self.founded / file, lambda d: d.update(port=self.port))
        log = self.home / "run" / "detent" / f"detent-authority-{self.port}.log"
        log.parent.mkdir(parents=True, exist_ok=True)
        begun = time.perf_counter()
        with log.open("ab") as out:
            command = [str(BUILD / "src/detent-authority"), "--port", str(self.port)]
            self.process = subprocess.Popen(
                command, env=self.env, stdin=subprocess.DEVNULL, stdout=out, stderr=out
            )
        deadline = time.monotonic() + 900
        while time.monotonic() < deadline:
            if self.process.poll() is not None:
                raise RuntimeError(
                    f"detent-authority exited {self.process.returncode}: {log.read_text()[-2000:]}"
                )
            if (health := self.health()) and health.get("ready"):
                ready = time.perf_counter() - begun
                for file in (
                    "managed.json",
                    "producer.json",
                ):  # founded now, if it was not before
                    edit(self.founded / file, lambda d: d.update(port=self.port))
                return ready
            time.sleep(0.2)
        raise RuntimeError("detent-authority did not become ready")

    def health(self) -> dict[str, Any] | None:
        """The authority's /health through --status, or None while it does not answer."""
        out = self.run(BUILD / "src/detent-authority", "--status", "--port", self.port)
        if out.returncode:
            return None
        for line in out.stdout.splitlines():
            if line.startswith("{"):
                return json.loads(line)
        return None

    def stop_authority(self) -> None:
        self.process.send_signal(signal.SIGTERM)
        if self.process.wait(timeout=300):
            raise RuntimeError(f"detent-authority stopped with {self.process.returncode}")

    def stop_agent(self) -> None:
        out = self.run(BUILD / "src/detent-agent", "--status").stdout
        if out.startswith("running (pid "):
            stop(int(out.split("pid ")[1].split(")")[0]))

    def credential(self) -> dict[str, Any]:
        return json.loads((self.founded / "producer.json").read_text())


def free_port() -> int:
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return int(s.getsockname()[1])


def edit(path: Path, change: Callable[[dict[str, Any]], None]) -> None:
    """Rewrites a private JSON file in place, keeping it 0600."""
    document = json.loads(path.read_text())
    change(document)
    staged = path.with_suffix(".staged")
    fd = os.open(staged, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
    with os.fdopen(fd, "w") as f:
        json.dump(document, f, indent=1)
    staged.replace(path)


def stop(pid: int, timeout: float = 120) -> None:
    os.kill(pid, signal.SIGTERM)
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            os.kill(pid, 0)
        except ProcessLookupError:
            return
        time.sleep(0.1)
    raise RuntimeError(f"pid {pid} did not stop")


class Producer:
    """A producer session over the authority's HTTP API: one keep-alive HTTPS connection."""

    def __init__(self, sandbox: Sandbox, token: str) -> None:
        credential = sandbox.credential()
        self.identity = {k: credential[k] for k in ("cluster", "group", "epoch")}
        self.token, self.port = token, sandbox.port
        self.context = ssl.create_default_context(cafile=str(sandbox.founded / credential["ca"]))
        self.connection: http.client.HTTPSConnection | None = None
        opened = self.post("/open", {"expected_generation": 0, "nonce": secrets.token_hex(16)})
        self.generation, self.sequence = int(opened["generation"]), 0

    def connect(self) -> http.client.HTTPSConnection:
        if self.connection is None:
            connection = http.client.HTTPSConnection(
                "localhost", self.port, context=self.context, timeout=120
            )
            raw = socket.create_connection(("127.0.0.1", self.port), timeout=120)
            connection.sock = self.context.wrap_socket(raw, server_hostname="localhost")
            self.connection = connection
        return self.connection

    def post(self, path: str, fields: dict[str, Any]) -> dict[str, Any]:
        body = json.dumps(self.identity | fields, separators=(",", ":")).encode()
        for attempt in range(50):
            try:
                connection = self.connect()
                connection.request(
                    "POST",
                    path,
                    body,
                    {
                        "Authorization": f"Bearer {self.token}",
                        "Content-Type": "application/json",
                    },
                )
                response = connection.getresponse()
                payload = response.read()
                if response.getheader("Connection", "").lower() == "close":
                    connection.close()
                    self.connection = None
            except (OSError, http.client.HTTPException):
                self.connection = None
                time.sleep(min(0.01 * 2**attempt, 1))
                continue
            if (
                response.status in (409, 429) or response.status >= 500
            ):  # busy: the same bytes again
                time.sleep(min(0.01 * 2**attempt, 1))
                continue
            answer = json.loads(payload)
            if answer.get("status") not in ("applied", "no_change"):
                raise RuntimeError(f"{path}: HTTP {response.status} {payload[:300]!r}")
            return answer
        raise RuntimeError(f"{path}: no answer")

    def transaction(self, namespace: str, operations: list[dict[str, Any]]) -> None:
        self.sequence += 1
        fields = {
            "generation": self.generation,
            "sequence": self.sequence,
            "namespace": namespace,
        }
        self.post("/transactions", fields | {"operations": operations})


def batches(knobs: int) -> list[tuple[str, list[dict[str, Any]]]]:
    """Transactions of up to OPERATIONS knobs, each within one namespace."""
    work = []
    for ns in range(NAMESPACES):
        members = range(ns, knobs, NAMESPACES)
        for start in range(0, len(members), OPERATIONS):
            chunk = members[start : start + OPERATIONS]
            work.append(
                (
                    f"n{ns:03d}",
                    [{"key": name(i), "value": {"default": 3 * i + 1}} for i in chunk],
                )
            )
    return work


def publish(producers: list[Producer], work: list[tuple[str, list[dict[str, Any]]]]) -> float:
    """Sends every transaction, each producer taking the next from one queue; returns seconds."""
    pending: queue.Queue[tuple[str, list[dict[str, Any]]]] = queue.Queue()
    for item in work:
        pending.put(item)
    errors: list[BaseException] = []

    def drain(producer: Producer) -> None:
        try:
            while True:
                try:
                    namespace, operations = pending.get_nowait()
                except queue.Empty:
                    return
                producer.transaction(namespace, operations)
        except BaseException as error:  # reported below
            errors.append(error)

    threads = [threading.Thread(target=drain, args=(p,)) for p in producers]
    start = time.perf_counter()
    for t in threads:
        t.start()
    for t in threads:
        t.join()
    elapsed = time.perf_counter() - start
    if errors:
        raise RuntimeError(f"publish: {errors[0]}")
    return elapsed


def add_producers(sandbox: Sandbox, prefix: str, count: int) -> list[str]:
    tokens = [secrets.token_hex(32) for _ in range(count)]
    edit(
        sandbox.founded / "authority-secrets.json",
        lambda d: d["credentials"].extend(
            {"token": t, "producer": f"{prefix}{n:02d}", "namespaces": ["*"]}
            for n, t in enumerate(tokens)
        ),
    )
    return tokens


def agent_counts(sandbox: Sandbox) -> int:
    out = sandbox.run(BUILD / "src/detent-agent", "--status").stdout
    return sum(int(part.split("=")[1]) for part in out.split() if part.startswith("knob_count="))


# The phases, each the first log line that matches its pattern; a phase's time is since the spawn.
PHASES = (
    (
        "open",
        "detent-agent: residency",
    ),  # configuration loaded, store opened, monitor running
    ("frames", "start phase frames"),  # the first image's frames arriving
    (
        "build",
        "start phase build",
    ),  # the frames received; the worker builds the generation
    (
        "built",
        re.compile(r"builds since start: [1-9]"),
    ),  # the generation built and verified
    ("published", "publication synced"),  # its files synced and selected
    ("ready", "managed local store ready"),
)
HEALTH_KEYS = (
    "ready",
    "applied",
    "knobs",
    "checkpoint_busy",
    "frames_sessions",
    "frames_answers",
    "frames_idle",
    "frames_held_back",
    "frames_errors",
    "distribution_export_expired",
    "distribution_export_disconnected",
    "distribution_export_limits",
    "lease_refusals",
    "lease_waits",
)


def log_lines(path: Path, offset: int, spawned: float) -> list[tuple[float, str]]:
    """The agent log's lines past OFFSET, each with its seconds since SPAWNED."""
    lines = []
    with path.open("rb") as f:
        f.seek(offset)
        for raw in f.read().decode(errors="replace").splitlines():
            if m := LOG_LINE.match(raw):
                stamp = datetime.datetime.strptime(m[1], STAMP).astimezone()
                lines.append((round(stamp.timestamp() - spawned, 3), m[2]))
    return lines


def agent_start(sandbox: Sandbox, knobs: int) -> dict[str, Any]:
    """Spawns `detent-agent --daemonize`: its return and phases, the authority's /health polled."""
    offset = sandbox.log.stat().st_size if sandbox.log.exists() else 0
    authority_log = sandbox.home / "run" / "detent" / f"detent-authority-{sandbox.port}.log"
    authority_offset = authority_log.stat().st_size if authority_log.exists() else 0
    samples: list[dict[str, Any]] = []
    done = threading.Event()

    def poll() -> None:
        previous: dict[str, Any] = {}
        while not done.is_set():
            at = time.time() - spawned
            health = sandbox.health()
            sample = {k: health.get(k) for k in HEALTH_KEYS} if health else {"answered": False}
            if sample != previous:
                samples.append({"t": round(at, 3)} | sample)
                previous = sample
            done.wait(POLL)

    spawned = time.time()
    begun = time.perf_counter()
    poller = threading.Thread(target=poll)
    poller.start()
    try:
        agent = sandbox.run(
            BUILD / "src/detent-agent",
            "--daemonize",
            timeout=START_LIMIT,
        )
        returned: float | None = time.perf_counter() - begun
        exit_code: int | None = agent.returncode
        output = agent.stdout + agent.stderr
    except subprocess.TimeoutExpired:
        returned, exit_code, output = None, None, f"no return within {START_LIMIT} s"
    held = agent_counts(sandbox) if exit_code == 0 else 0
    done.set()
    poller.join()
    lines = log_lines(sandbox.log, offset, spawned) if sandbox.log.exists() else []
    authority = (
        log_lines(authority_log, authority_offset, spawned) if authority_log.exists() else []
    )
    phases: dict[str, float] = {}
    for phase, pattern in PHASES:
        for at, text in lines:
            if (
                pattern.search(text) if isinstance(pattern, re.Pattern) else pattern in text
            ) and phase not in phases:
                phases[phase] = at
    failures = [
        text.split("selection: ", 1)[-1] for _, text in lines if "managed delivery failures" in text
    ]
    return {
        "knobs": knobs,
        "daemonize_seconds": returned,
        "exit": exit_code,
        "output": output.strip()[-2000:],
        "held_knobs": held,
        "phases": phases,
        "failures": len(failures),
        "failure_reasons": sorted(set(failures)),
        "log": [[at, text] for at, text in lines if "managed publication of response" not in text][
            :200
        ],
        "authority_log": [[at, text] for at, text in authority][:200],
        "health": samples,
    }


def prepare(knobs: int, root: Path) -> None:
    sandbox = Sandbox(root / str(knobs))
    if (
        sandbox.root / "prepared.json"
    ).exists():  # a finished store is kept: a rerun measures the same one
        print(
            "SUMMARY " + (sandbox.root / "prepared.json").read_text().replace("\n", ""),
            flush=True,
        )
        return
    shutil.rmtree(sandbox.root, ignore_errors=True)  # an unfinished one starts over
    sandbox.make()
    marks: dict[str, Any] = {"knobs": knobs, "commit": git_commit()}
    sandbox.authority()  # founds
    sandbox.stop_authority()
    if knobs > 500_000:
        profile = json.loads(CAPACITY.read_text())
        edit(
            sandbox.founded / "detent-authority.json",
            lambda d: d.update(
                application_limits=profile["application"],
                journal_limits=profile["journal"],
                delivery_limits=profile["delivery"],
            ),
        )
        edit(
            sandbox.founded / "managed.json",
            lambda d: d.update(
                image_limits=profile["image"],
                heap_bytes=profile["heap_bytes"],
                mapping_bytes=profile["mapping_bytes"],
                disk_bytes=profile["disk_bytes"],
            ),
        )
        marks["capacity_profile"] = str(CAPACITY.relative_to(TREE))
    tokens = add_producers(sandbox, "load", LOADERS)
    marks["authority_ready_seconds"] = sandbox.authority()
    producers = [Producer(sandbox, t) for t in tokens]
    marks["load_seconds"] = publish(producers, batches(knobs))
    print(f"loaded {knobs} knobs in {marks['load_seconds']:.1f} s", flush=True)
    for p in producers:
        if p.connection:
            p.connection.close()
    marks["loaded_start"] = agent_start(sandbox, knobs)
    print("loaded start " + json.dumps(summary(marks["loaded_start"])), flush=True)
    sandbox.stop_agent()
    sandbox.stop_authority()
    shutil.rmtree(sandbox.store)  # probes start cold
    (sandbox.root / "prepared.json").write_text(json.dumps(marks, indent=1))
    print(
        "SUMMARY " + json.dumps({k: v for k, v in marks.items() if k != "loaded_start"}),
        flush=True,
    )


def summary(start: dict[str, Any]) -> dict[str, Any]:
    keys = (
        "knobs",
        "authority_ready_seconds",
        "daemonize_seconds",
        "exit",
        "held_knobs",
        "phases",
    )
    return {k: start[k] for k in keys if k in start} | {
        "failures": start["failures"],
        "failure_reasons": start["failure_reasons"],
    }


def git_commit() -> str:
    return subprocess.run(
        ["git", "-C", TREE, "rev-parse", "HEAD"],
        capture_output=True,
        text=True,
        check=True,
    ).stdout.strip()


def clone(source: Path, target: Path) -> None:
    shutil.rmtree(target, ignore_errors=True)
    target.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(["cp", "-cR", source, target], check=True)
    # The founded configuration names its authority directory by absolute path.
    state = Sandbox(target).state
    edit(
        state / "founded" / "detent-authority.json",
        lambda d: d.update(directory=str(state / "authority")),
    )


def probe(root: Path, out: Path, sizes: list[int], reps: int) -> int:
    results: list[dict[str, Any]] = []
    ok = True
    for knobs in sizes:
        if not (root / str(knobs) / "prepared.json").exists():
            raise RuntimeError(f"{root / str(knobs)} is not prepared")
        sandbox = Sandbox(out / "work" / str(knobs))
        clone(root / str(knobs), sandbox.root)
        if heap := os.environ.get("DELIVERY_HEAP"):  # the authority's delivery_limits.heap_bytes
            edit(
                sandbox.founded / "detent-authority.json",
                lambda d: d.setdefault("delivery_limits", {}).update(heap_bytes=int(heap)),
            )
        restart = sandbox.authority()
        print(f"{knobs}: authority ready in {restart:.2f} s", flush=True)
        try:
            for rep in range(reps):  # each a cold start: the agent's store removed before it
                shutil.rmtree(sandbox.store, ignore_errors=True)
                try:
                    start = agent_start(sandbox, knobs)
                finally:
                    sandbox.stop_agent()
                start |= {"rep": rep, "authority_ready_seconds": restart}
                results.append(start)
                ok = ok and start["exit"] == 0 and start["held_knobs"] == knobs
                print(json.dumps(summary(start)), flush=True)
        finally:
            sandbox.stop_authority()
        shutil.rmtree(out / "work" / str(knobs))
    by_size: dict[str, Any] = {}
    for knobs in sizes:
        runs = [r for r in results if r["knobs"] == knobs]
        times = [r["daemonize_seconds"] for r in runs if r["daemonize_seconds"] is not None]
        by_size[str(knobs)] = {
            "daemonize_seconds": statistics.median(times) if times else None,
            "range": [min(times), max(times)] if times else None,
            "phases": {
                phase: statistics.median(r["phases"][phase] for r in runs if phase in r["phases"])
                for phase, _ in PHASES
                if any(phase in r["phases"] for r in runs)
            },
        }
    if bound := os.environ.get("BOUND"):  # every start, at every size, ready within BOUND s
        slow = [
            r["daemonize_seconds"]
            for r in results
            if r["daemonize_seconds"] is None or r["daemonize_seconds"] > float(bound)
        ]
        print(
            f"bound {float(bound):.1f} s: {len(slow)} of {len(results)} starts over it", flush=True
        )
        ok = ok and not slow
    document = {"commit": git_commit(), "reps": reps, "sizes": by_size, "runs": results}
    (out / "result.json").write_text(json.dumps(document, indent=1))
    print("SUMMARY " + json.dumps({"ok": ok, "sizes": by_size}), flush=True)
    if not ok:
        print("FAIL agent start: a start failed or missed BOUND", flush=True)
    return 0 if ok else 1


def main() -> None:
    command = sys.argv[1] if len(sys.argv) > 1 else ""
    if command == "prepare" and len(sys.argv) == 4:
        prepare(int(sys.argv[2]), Path(sys.argv[3]).resolve())
    elif command == "probe" and len(sys.argv) in (5, 6):
        out = Path(os.environ["JOB_OUT"]) if sys.argv[3] == "-" else Path(sys.argv[3])
        out.mkdir(parents=True, exist_ok=True)
        sizes = [int(k) for k in sys.argv[4].split(",")]
        sys.exit(
            probe(
                Path(sys.argv[2]).resolve(),
                out.resolve(),
                sizes,
                int(sys.argv[5]) if len(sys.argv) == 6 else 3,
            )
        )
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()

"""User-path benchmarks for the site's Benchmarks page: `detent set` at scale, and cold and warm
reads through the C reader, the Python binding, the Rust binding and `detent get`.

  run.py prepare KNOBS ROOT            founds an authority in ROOT/KNOBS (as the Quick-start does,
                                       in a sandboxed HOME), loads KNOBS knobs through the HTTP API,
                                       lets the agent publish them, and stops both
  run.py set KNOBS ROOT OUT [REPS]     on a clone of ROOT/KNOBS: `detent set` end to end, and
                                       update throughput through the HTTP API
  run.py read KNOBS ROOT OUT [REPS]    cold and warm reads of ROOT/KNOBS's agent store, per API
                                       (OUT "-" is $JOB_OUT/set or $JOB_OUT/read)
  run.py artifact OUT.json RESULT...   one artifact from the measurement jobs' result files

BUILD (the environment variable; default build-up) is the release build: build.sh makes it. Every
measurement command writes OUT/result.json and prints one SUMMARY line; it exits nonzero on any
failed or unexpected answer. The corpus: knob i is `n<i % 100>:k<i>`, a plain integer holding 3i + 1.
"""

from __future__ import annotations

import fcntl
import http.client
import json
import os
import platform
import queue
import re
import resource
import secrets
import shutil
import socket
import ssl
import statistics
import subprocess
import sys
import threading
import time
from pathlib import Path
from typing import Any

TREE = Path(__file__).resolve().parents[2]
BUILD = Path(os.environ.get("BUILD", TREE / "build-up")).resolve()
NAMESPACES = 100
OPERATIONS = 128  # the authority's operations per transaction
LOADERS = 64  # producers grouped into one Raft entry
# The 5M store needs the capacity profile tests/detent_system/presets/capacity-5000000.json; the
# smaller ones run at the defaults.
CAPACITY = TREE / "tests/detent_system/presets/capacity-5000000.json"
MAPPING_5M = 3 << 30


def name(i: int) -> str:
    return f"n{i % NAMESPACES:03d}:k{i:07d}"


def scattered(knobs: int) -> list[int]:
    """The draw every probe shares: xorshift64 from 0x4c4d52, modulo the knob count."""
    state, mask, keys = 0x4C4D52, (1 << 64) - 1, []
    for _ in range(10_000):
        state ^= (state << 13) & mask
        state ^= state >> 7
        state ^= (state << 17) & mask
        keys.append(state % knobs)
    return keys


def median_range(values: list[float]) -> dict[str, Any]:
    return {"median": statistics.median(values), "range": [min(values), max(values)], "values": values}


class Sandbox:
    """One founded authority's HOME: the Quick-start's commands, run with HOME and XDG_* inside it."""

    def __init__(self, root: Path) -> None:
        self.root = root
        self.home = root / "home"
        self.state = self.home / "state" / "detent"
        self.founded = self.state / "founded"
        self.store = self.state / "agent"
        self.env = dict(
            os.environ,
            HOME=str(self.home),
            TMPDIR=str(self.home / "tmp"),
            XDG_CONFIG_HOME=str(self.home / "config"),
            XDG_STATE_HOME=str(self.home / "state"),
            XDG_RUNTIME_DIR=str(self.home / "run"),
        )
        self.port = 0
        self.process: subprocess.Popen[bytes] | None = None
        self.startup_seconds = 0.0

    def make(self) -> None:
        for sub in ("tmp", "config", "state", "run"):
            (self.home / sub).mkdir(parents=True, mode=0o700, exist_ok=True)
        self.home.chmod(0o700)

    def run(self, *args: object, timeout: float = 120) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            [str(a) for a in args], env=self.env, capture_output=True, text=True, timeout=timeout, check=False
        )

    def authority(self) -> None:
        """Starts the authority in the foreground on a free port (`--daemonize` bounds startup at 30 s,
        which a 5M-knob recovery exceeds) and waits until --status answers; returns the seconds it took."""
        self.port = free_port()
        for file in ("managed.json", "producer.json"):
            if (self.founded / file).exists():
                edit(self.founded / file, lambda d: d.update(port=self.port))
        start = time.perf_counter()
        log = (self.root / "authority.log").open("a")
        self.process = subprocess.Popen(
            [str(BUILD / "src/detent-authority"), "--port", str(self.port)], env=self.env, stdout=log, stderr=log
        )
        deadline = time.monotonic() + 600
        while time.monotonic() < deadline:
            if self.process.poll() is not None:
                raise RuntimeError(f"detent-authority exited {self.process.returncode}; see {log.name}")
            if self.run(BUILD / "src/detent-authority", "--status", "--port", self.port).returncode == 0:
                for file in ("managed.json", "producer.json"):  # founded now, if it was not before
                    edit(self.founded / file, lambda d: d.update(port=self.port))
                self.startup_seconds = time.perf_counter() - start
                return
            time.sleep(0.2)
        raise RuntimeError("detent-authority did not become ready")

    def stop_authority(self) -> None:
        self.process.terminate()
        if self.process.wait(timeout=120):
            raise RuntimeError(f"detent-authority stopped with {self.process.returncode}")

    def credential(self) -> dict[str, Any]:
        return json.loads((self.founded / "producer.json").read_text())


def free_port() -> int:
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return int(s.getsockname()[1])


def edit(path: Path, change: Any) -> None:
    """Rewrites a private JSON file in place, keeping it 0600."""
    document = json.loads(path.read_text())
    change(document)
    staged = path.with_suffix(".staged")
    fd = os.open(staged, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
    with os.fdopen(fd, "w") as f:
        json.dump(document, f, indent=1)
    os.replace(staged, path)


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
            connection = http.client.HTTPSConnection("localhost", self.port, context=self.context, timeout=120)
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
                    {"Authorization": f"Bearer {self.token}", "Content-Type": "application/json"},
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
            if response.status in (409, 429) or response.status >= 500:  # busy: the same bytes again
                time.sleep(min(0.01 * 2**attempt, 1))
                continue
            answer = json.loads(payload)
            if answer.get("status") not in ("applied", "no_change"):
                raise RuntimeError(f"{path}: HTTP {response.status} {payload[:300]!r}")
            return answer
        raise RuntimeError(f"{path}: no answer")

    def transaction(self, namespace: str, operations: list[dict[str, Any]]) -> None:
        self.sequence += 1
        fields = {"generation": self.generation, "sequence": self.sequence, "namespace": namespace}
        self.post("/transactions", fields | {"operations": operations})


def batches(indexes: list[int], value: Any) -> list[tuple[str, list[dict[str, Any]]]]:
    """Transactions of up to OPERATIONS knobs, each within one namespace."""
    by_namespace: dict[int, list[int]] = {}
    for i in indexes:
        by_namespace.setdefault(i % NAMESPACES, []).append(i)
    work = []
    for ns, members in sorted(by_namespace.items()):
        for start in range(0, len(members), OPERATIONS):
            chunk = members[start : start + OPERATIONS]
            work.append((f"n{ns:03d}", [{"key": name(i), "value": {"default": value(i)}} for i in chunk]))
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
        except BaseException as error:  # noqa: BLE001 - reported below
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
            {"token": t, "producer": f"{prefix}{n:02d}", "namespaces": ["*"]} for n, t in enumerate(tokens)
        ),
    )
    return tokens


def updates(knobs: int, transactions: int, base: int) -> list[tuple[str, list[dict[str, Any]]]]:
    """TRANSACTIONS updates of OPERATIONS distinct knobs each, round-robin over the namespaces; every
    operation writes a value no earlier transaction wrote, so each one applies."""
    members = knobs // NAMESPACES
    work = []
    for t in range(transactions):
        ns, chunk = t % NAMESPACES, t // NAMESPACES
        indexes = [ns + NAMESPACES * ((chunk * OPERATIONS + j) % members) for j in range(OPERATIONS)]
        work.append((f"n{ns:03d}", [{"key": name(i), "value": {"default": base + t}} for i in indexes]))
    return work


def agent_counts(sandbox: Sandbox) -> int:
    out = sandbox.run(BUILD / "src/detent-agent", "--status").stdout
    return sum(int(part.split("=")[1]) for part in out.split() if part.startswith("knob_count="))


def prepare(knobs: int, root: Path) -> None:
    sandbox = Sandbox(root / str(knobs))
    if (sandbox.root / "prepared.json").exists():  # a finished store is kept: a rerun measures the same one
        print("SUMMARY " + (sandbox.root / "prepared.json").read_text().replace("\n", ""), flush=True)
        return
    shutil.rmtree(sandbox.root, ignore_errors=True)  # an unfinished one starts over
    sandbox.make()
    marks: dict[str, Any] = {"knobs": knobs, "commit": git_commit()}
    sandbox.authority()  # founds
    sandbox.stop_authority()
    marks["founding_seconds"] = sandbox.startup_seconds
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
    sandbox.authority()
    producers = [Producer(sandbox, t) for t in tokens]
    marks["load_seconds"] = publish(producers, batches(list(range(knobs)), lambda i: 3 * i + 1))
    print(f"loaded {knobs} knobs in {marks['load_seconds']:.1f} s", flush=True)
    start = time.perf_counter()
    log = (sandbox.root / "agent.log").open("a")
    agent = subprocess.Popen([str(BUILD / "src/detent-agent")], env=sandbox.env, stdout=log, stderr=log)
    deadline = time.monotonic() + 1200
    while agent_counts(sandbox) != knobs:
        if time.monotonic() > deadline or agent.poll() is not None:
            raise RuntimeError(f"agent holds {agent_counts(sandbox)} of {knobs} knobs; see {log.name}")
        time.sleep(0.5)
    marks["agent_seconds"] = time.perf_counter() - start
    assert sandbox.process is not None
    marks["authority_rss_kib"] = rss(sandbox.process.pid)
    agent.terminate()
    agent.wait(timeout=120)
    sandbox.stop_authority()
    marks["store_bytes"] = tree_bytes(sandbox.store)
    marks["authority_bytes"] = tree_bytes(sandbox.state / "authority")
    (sandbox.root / "prepared.json").write_text(json.dumps(marks, indent=1))
    print("SUMMARY " + json.dumps(marks), flush=True)


def rss(pid: int) -> int:
    return int(subprocess.run(["ps", "-o", "rss=", "-p", str(pid)], capture_output=True, text=True, check=True).stdout)


def tree_bytes(path: Path) -> int:
    return sum(p.stat().st_size for p in path.rglob("*") if p.is_file())


def git_commit() -> str:
    return subprocess.run(
        ["git", "-C", TREE, "rev-parse", "HEAD"], capture_output=True, text=True, check=True
    ).stdout.strip()


def clone(source: Path, target: Path) -> None:
    shutil.rmtree(target, ignore_errors=True)
    subprocess.run(["cp", "-cR", source, target], check=True)


def spawn(command: list[object], env: dict[str, str]) -> tuple[int, str, int, float]:
    """Spawn to exit: (exit status, stdout, the child's major faults, nanoseconds)."""
    start = time.perf_counter_ns()
    child = subprocess.Popen([str(c) for c in command], env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    assert child.stdout is not None and child.stderr is not None
    out, err = child.stdout.read(), child.stderr.read()
    _, status, usage = os.wait4(child.pid, 0)
    elapsed = time.perf_counter_ns() - start
    child.returncode = os.waitstatus_to_exitcode(status)
    if child.returncode:
        raise RuntimeError(f"{command[:3]} exit {child.returncode}: {err.decode()[-400:]}")
    return child.returncode, out.decode(), usage.ru_majflt, elapsed


def flush_floor(directory: Path, count: int = 20) -> float:
    """Median nanoseconds of one 4 KiB write and F_FULLFSYNC, the full flush the authority's storage uses."""
    path, samples = directory / "flush-probe", []
    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
    try:
        for n in range(count):
            start = time.perf_counter_ns()
            os.pwrite(fd, bytes([n]) * 4096, 0)
            fcntl.fcntl(fd, fcntl.F_FULLFSYNC)
            samples.append(time.perf_counter_ns() - start)
    finally:
        os.close(fd)
        path.unlink()
    return statistics.median(samples)


def measure_set(knobs: int, root: Path, out: Path, reps: int) -> dict[str, Any]:
    out.mkdir(parents=True, exist_ok=True)
    sandbox = Sandbox(out / "run")
    clone(root / str(knobs), sandbox.root)
    edit(sandbox.founded / "detent-authority.json", lambda d: d.update(directory=str(sandbox.state / "authority")))
    loaders = add_producers(sandbox, "bench", LOADERS)
    sandbox.authority()
    try:
        keys = scattered(knobs)
        detent = BUILD / "src/detent"
        counter = 0

        def one_set() -> float:
            nonlocal counter
            counter += 1
            i = keys[counter % len(keys)]
            _, stdout, _, ns = spawn([detent, "set", name(i), json.dumps({"default": 10**9 + counter})], sandbox.env)
            if not stdout.startswith("applied revision="):
                raise RuntimeError(f"detent set: {stdout!r}")
            return ns

        one_set()  # the first set also opens detent set's producer session
        floor = [spawn(["/usr/bin/true"], sandbox.env)[3] for _ in range(50)]
        flush = flush_floor(out)
        per_rep, rate = [], []
        for _ in range(reps):
            start = time.perf_counter()
            samples = [one_set() for _ in range(40)]
            rate.append(40 / (time.perf_counter() - start))
            per_rep.append(statistics.median(samples))
            (out / "set-samples.jsonl").open("a").write(json.dumps(samples) + "\n")
        throughput: dict[str, Any] = {}
        producers = [Producer(sandbox, t) for t in loaders]
        base = 2 * 10**9
        for count, transactions in ((1, 100), (LOADERS, 640)):
            tx_rate, knob_rate = [], []
            for _ in range(reps):
                work = updates(knobs, transactions, base)
                base += transactions
                seconds = publish(producers[:count], work)
                tx_rate.append(len(work) / seconds)
                knob_rate.append(sum(len(ops) for _, ops in work) / seconds)
            throughput[f"producers_{count}"] = {
                "transactions": transactions,
                "transactions_per_s": median_range(tx_rate),
                "knobs_per_s": median_range(knob_rate),
            }
        result = {
            "case": "set",
            "knobs": knobs,
            "repetitions": reps,
            "detent_set": {
                "sets_per_repetition": 40,
                "latency_ns_p50": median_range(per_rep),
                "sequential_sets_per_s": median_range(rate),
                "spawn_floor_ns_p50": statistics.median(floor),
                "full_flush_ns_p50": flush,
            },
            "http_api": throughput,
            "authority_rss_kib": rss(sandbox.process.pid) if sandbox.process else 0,
            "authority_startup_seconds": sandbox.startup_seconds,
        }
    finally:
        sandbox.stop_authority()
    shutil.rmtree(sandbox.root, ignore_errors=True)
    return result


APIS = ("c", "python", "rust", "detent_get")


def probe_command(api: str, store: Path, knobs: int, mode: str, arg: int) -> list[object]:
    if api == "c":
        return [BUILD / "benchmarks/detent_user_paths_read", mode, store, knobs, arg]
    if api == "python":
        return [sys.executable, "-I", Path(__file__).parent / "read_probe.py", mode, store, knobs, arg]
    if api == "rust":
        return [BUILD / "rust/user_paths", mode, store, knobs, arg]
    raise ValueError(api)


def measure_read(knobs: int, root: Path, out: Path, reps: int) -> dict[str, Any]:
    out.mkdir(parents=True, exist_ok=True)
    source = Sandbox(root / str(knobs))
    store = out / "store"
    clone(source.store, store)
    env = dict(os.environ, UP_PYTHON=str(BUILD / "bindings/python"))
    mapping = MAPPING_5M if knobs > 500_000 else 0
    if mapping:
        env["UP_MAPPING_BYTES"] = str(mapping)
    keys = scattered(knobs)
    config = out / "detent-agent.json"
    config.write_text("{}")

    def get_command(path: Path, i: int) -> list[object]:
        command: list[object] = [BUILD / "src/detent", "get", name(i), "--config", config, "--generation-dir", path]
        command += ["--publisher-user", os.getuid()]
        return command + (["--reader-mapping-bytes", mapping] if mapping else [])

    def first(api: str, path: Path, i: int) -> dict[str, Any]:
        if api == "detent_get":
            _, stdout, faults, ns = spawn(get_command(path, i), env)
            if stdout.strip() != str(3 * i + 1):
                raise RuntimeError(f"detent get {name(i)}: {stdout!r}")
            return {"total_ns": ns, "child_major_faults": faults}
        _, stdout, faults, ns = spawn(probe_command(api, path, knobs, "first", i), env)
        return json.loads(stdout) | {"process_ns": ns, "child_major_faults": faults}

    for file in store.rglob("*"):  # resident: the cached-cold cases read a store in the page cache
        if file.is_file():
            file.read_bytes()
    for api in APIS:
        first(api, store, keys[0])
    reads = 20
    cases: dict[str, dict[str, list[Any]]] = {api: {"cached": [], "uncached": [], "warm": []} for api in APIS}
    counter = 0
    for rep in range(reps):
        for api in APIS:
            cached = [first(api, store, keys[(counter := counter + 1) % len(keys)]) for _ in range(reads)]
            uncached = []
            for n in range(reads):
                fresh = out / f"clone-{api}-{rep}-{n}"
                clone(store, fresh)  # an APFS clone nothing has read: its file data is not in the cache
                uncached.append(first(api, fresh, keys[(counter := counter + 1) % len(keys)]))
                shutil.rmtree(fresh)
            cases[api]["cached"].append(cached)
            cases[api]["uncached"].append(uncached)
            if api != "detent_get":
                _, stdout, _, _ = spawn(probe_command(api, store, knobs, "warm", 1_000_000), env)
                cases[api]["warm"].append(json.loads(stdout))
    summary: dict[str, Any] = {}
    for api, by_state in cases.items():
        entry: dict[str, Any] = {}
        for state in ("cached", "uncached"):
            p50s = [statistics.median(s["total_ns"] for s in rep) for rep in by_state[state]]
            pooled = sorted(s["total_ns"] for rep in by_state[state] for s in rep)
            faults = [s["child_major_faults"] for rep in by_state[state] for s in rep]
            entry[f"first_read_{state}"] = {
                "reads_per_repetition": reads,
                "p50_ns": median_range(p50s),
                "p99_ns_pooled": pooled[len(pooled) * 99 // 100],
                "major_faults_median": statistics.median(faults),
            }
            if api == "python":
                entry[f"first_read_{state}"]["import_ns_median"] = statistics.median(
                    s["import_ns"] for rep in by_state[state] for s in rep
                )
        for label in ("hot", "scattered"):
            if by_state["warm"]:
                entry[f"warm_{label}"] = {
                    "calls_per_repetition": 1_000_000,
                    "p50_ns": median_range([w[label]["p50_ns"] for w in by_state["warm"]]),
                    "p99_ns": median_range([w[label]["p99_ns"] for w in by_state["warm"]]),
                }
        summary[api] = entry
    (out / "read-samples.json").write_text(json.dumps(cases))
    floor = [spawn(["/usr/bin/true"], env)[3] for _ in range(50)]
    shutil.rmtree(store)
    return {
        "case": "read",
        "knobs": knobs,
        "repetitions": reps,
        "mapping_bytes": mapping or "default (512 MiB)",
        "store_bytes": tree_bytes(source.store),
        "spawn_floor_ns_p50": statistics.median(floor),
        "apis": summary,
    }


def job_id() -> str:
    """The campaign job's id, from its output directory's path ($JOB_OUT); empty outside a job."""
    found = re.search(r"\d{6}-\d{6}-[0-9a-f]{6}", os.environ.get("JOB_OUT", ""))
    return found.group(0) if found else ""


def host() -> dict[str, Any]:
    def sysctl(key: str) -> str:
        return subprocess.run(["sysctl", "-n", key], capture_output=True, text=True, check=True).stdout.strip()

    cache = (BUILD / "CMakeCache.txt").read_text().splitlines()
    setting = {line.split(":", 1)[0]: line.split("=", 1)[1] for line in cache if "=" in line and ":" in line}
    return {
        "cpu": sysctl("machdep.cpu.brand_string"),
        "logical_cpus": int(sysctl("hw.ncpu")),
        "memory_bytes": int(sysctl("hw.memsize")),
        "arch": platform.machine(),
        "os": f"macOS {platform.mac_ver()[0]}",
        "build_type": setting.get("CMAKE_BUILD_TYPE"),
        "compiler": setting.get("CMAKE_CXX_COMPILER"),
        "python": platform.python_version(),
        "rustc": subprocess.run(["rustc", "--version"], capture_output=True, text=True, check=True).stdout.strip(),
    }


def artifact(target: Path, results: list[Path]) -> None:
    """One artifact from result.json files: the host and build once, each job's result by case and size."""
    loaded = [json.loads(p.read_text()) for p in results]
    hosts = {json.dumps(r["host"], sort_keys=True) for r in loaded}
    commits = {r["commit"] for r in loaded}
    if len(hosts) != 1 or len(commits) != 1:
        raise RuntimeError(f"results differ in host or commit: {hosts} {commits}")
    document = {
        "benchmark": "user paths: detent set at scale, cold and warm reads per API",
        "source": "benchmarks/user_paths/run.py",
        "commit": commits.pop(),
        "host": loaded[0]["host"],
        "coordination": "each job under quiet exclusive, one store size per job",
        "jobs": sorted(r["job"] for r in loaded),
        "set": {str(r["knobs"]): r for r in loaded if r["case"] == "set"},
        "read": {str(r["knobs"]): r for r in loaded if r["case"] == "read"},
    }
    for case in ("set", "read"):
        for entry in document[case].values():
            del entry["host"], entry["commit"]
    target.write_text(json.dumps(document, indent=1) + "\n")


def main() -> None:
    command = sys.argv[1] if len(sys.argv) > 1 else ""
    if command == "artifact" and len(sys.argv) > 3:
        artifact(Path(sys.argv[2]), [Path(p) for p in sys.argv[3:]])
        return
    if command == "prepare" and len(sys.argv) == 4:
        prepare(int(sys.argv[2]), Path(sys.argv[3]).resolve())
        return
    if command in ("set", "read") and len(sys.argv) in (5, 6):
        knobs, root = int(sys.argv[2]), Path(sys.argv[3]).resolve()
        out = Path(os.environ["JOB_OUT"]) / command if sys.argv[4] == "-" else Path(sys.argv[4]).resolve()
        reps = int(sys.argv[5]) if len(sys.argv) == 6 else 5
        prepared = json.loads((root / str(knobs) / "prepared.json").read_text())
        measure = measure_set if command == "set" else measure_read
        result = measure(knobs, root, out, reps)
        result |= {
            "commit": git_commit(),
            "store_commit": prepared["commit"],
            "prepared": prepared,
            "host": host(),
            "job": job_id(),
            "date": time.strftime("%Y-%m-%d"),
        }
        (out / "result.json").write_text(json.dumps(result, indent=1))
        print("SUMMARY " + json.dumps(result), flush=True)
        return
    sys.exit(__doc__)


if __name__ == "__main__":
    resource.setrlimit(resource.RLIMIT_NOFILE, (4096, resource.getrlimit(resource.RLIMIT_NOFILE)[1]))
    main()

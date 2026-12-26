"""Phase probe for `detent set`: where one set's time goes, CLI and authority on one clock.

  probe.py KNOBS STORES OUT [REPS]

Founds and loads STORES/KNOBS if it is not there (benchmarks-user-paths' corpus: knob i is
`n<i % 100>:k<i>`, holding 3i + 1), then on a clone of it:

  plain    REPS x 40 sequential `detent set`s, nothing loaded into either process: the
           benchmark's row, the arm the probed one is checked against
  probed   the same with BUILD/libsetprobe.dylib (interpose.c) in the CLI and the authority, and
           one HTTP producer's keep-alive transactions of 1 and 128 operations

and writes OUT/result.json (per-repetition p50s, the phase table, typical timelines) and the raw
probe logs under OUT/probe. OUT "-" is $JOB_OUT. BUILD (default build-sl) is build.sh's build.
"""

from __future__ import annotations

import fcntl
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
from collections import defaultdict
from pathlib import Path
from typing import Any

TREE = Path(__file__).resolve().parents[2]
BUILD = Path(os.environ.get("BUILD", TREE / "build-sl")).resolve()
NAMESPACES, OPERATIONS, LOADERS, SETS = 100, 128, 64, 40


def clock() -> int:
    return time.clock_gettime_ns(time.CLOCK_UPTIME_RAW)  # the interposer's clock


def name(i: int) -> str:
    return f"n{i % NAMESPACES:03d}:k{i:07d}"


def scattered(knobs: int) -> list[int]:
    state, mask, keys = 0x4C4D52, (1 << 64) - 1, []
    for _ in range(10_000):
        state ^= (state << 13) & mask
        state ^= state >> 7
        state ^= (state << 17) & mask
        keys.append(state % knobs)
    return keys


def median_range(values: list[float]) -> dict[str, Any]:
    return {"median": statistics.median(values), "range": [min(values), max(values)], "values": values}


def edit(path: Path, change: Any) -> None:
    document = json.loads(path.read_text())
    change(document)
    staged = path.with_suffix(".staged")
    with os.fdopen(os.open(staged, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600), "w") as f:
        json.dump(document, f, indent=1)
    os.replace(staged, path)


def free_port() -> int:
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return int(s.getsockname()[1])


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


class Sandbox:
    """A founded authority's HOME, the Quick-start's commands run with HOME and XDG_* inside it."""

    def __init__(self, root: Path) -> None:
        self.root, self.home = root, root / "home"
        self.state = self.home / "state" / "detent"
        self.founded = self.state / "founded"
        self.env = dict(
            os.environ,
            HOME=str(self.home),
            TMPDIR=str(self.home / "tmp"),
            XDG_CONFIG_HOME=str(self.home / "config"),
            XDG_STATE_HOME=str(self.home / "state"),
            XDG_RUNTIME_DIR=str(self.home / "run"),
        )
        self.port = 0

    def make(self) -> None:
        for sub in ("tmp", "config", "state", "run"):
            (self.home / sub).mkdir(parents=True, mode=0o700, exist_ok=True)
        self.home.chmod(0o700)

    def run(self, *args: object, env: dict[str, str] | None = None) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            [str(a) for a in args], env=env or self.env, capture_output=True, text=True, timeout=600, check=False
        )

    def authority(self, env: dict[str, str] | None = None) -> None:
        self.port = free_port()
        for file in ("managed.json", "producer.json"):
            if (self.founded / file).exists():
                edit(self.founded / file, lambda d: d.update(port=self.port))
        started = self.run(BUILD / "src/detent-authority", "--daemonize", "--port", self.port, env=env)
        if started.returncode:
            raise RuntimeError(f"detent-authority: {started.stdout}{started.stderr}")
        for file in ("managed.json", "producer.json"):
            edit(self.founded / file, lambda d: d.update(port=self.port))
        deadline = time.monotonic() + 600
        while time.monotonic() < deadline:
            if self.run(BUILD / "src/detent-authority", "--status", "--port", self.port).returncode == 0:
                return
            time.sleep(0.2)
        raise RuntimeError("detent-authority did not become ready")

    def pid(self, *command: object) -> int:
        for line in self.run(*command).stdout.splitlines():
            if line.startswith("running (pid "):
                return int(line.split("pid ")[1].rstrip(")"))
        raise RuntimeError(f"no pid from {command}")

    def stop_authority(self) -> None:
        stop(self.pid(BUILD / "src/detent-authority", "--status", "--port", self.port))

    def credential(self) -> dict[str, Any]:
        return json.loads((self.founded / "producer.json").read_text())


class Producer:
    """One producer session over the HTTP API on one keep-alive HTTPS connection."""

    def __init__(self, sandbox: Sandbox, token: str) -> None:
        credential = sandbox.credential()
        self.identity = {k: credential[k] for k in ("cluster", "group", "epoch")}
        self.token, self.port = token, sandbox.port
        self.context = ssl.create_default_context(cafile=str(sandbox.founded / credential["ca"]))
        self.connection: http.client.HTTPSConnection | None = None
        opened = self.post("/open", {"expected_generation": 0, "nonce": secrets.token_hex(16)})
        self.generation, self.sequence = int(opened["generation"]), 0

    def post(self, path: str, fields: dict[str, Any]) -> dict[str, Any]:
        body = json.dumps(self.identity | fields, separators=(",", ":")).encode()
        for attempt in range(50):
            try:
                if self.connection is None:
                    connection = http.client.HTTPSConnection("localhost", self.port, context=self.context, timeout=120)
                    raw = socket.create_connection(("127.0.0.1", self.port), timeout=120)
                    connection.sock = self.context.wrap_socket(raw, server_hostname="localhost")
                    self.connection = connection
                headers = {"Authorization": f"Bearer {self.token}", "Content-Type": "application/json"}
                self.connection.request("POST", path, body, headers)
                response = self.connection.getresponse()
                payload = response.read()
            except (OSError, http.client.HTTPException):
                self.connection = None
                time.sleep(min(0.01 * 2**attempt, 1))
                continue
            if response.status in (409, 429) or response.status >= 500:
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


def add_producers(sandbox: Sandbox, prefix: str, count: int) -> list[str]:
    tokens = [secrets.token_hex(32) for _ in range(count)]
    edit(
        sandbox.founded / "authority-secrets.json",
        lambda d: d["credentials"].extend(
            {"token": t, "producer": f"{prefix}{n:02d}", "namespaces": ["*"]} for n, t in enumerate(tokens)
        ),
    )
    return tokens


def load(producers: list[Producer], knobs: int) -> None:
    pending: queue.Queue[tuple[str, list[dict[str, Any]]]] = queue.Queue()
    by_namespace: dict[int, list[int]] = defaultdict(list)
    for i in range(knobs):
        by_namespace[i % NAMESPACES].append(i)
    for ns, members in sorted(by_namespace.items()):
        for start in range(0, len(members), OPERATIONS):
            chunk = members[start : start + OPERATIONS]
            pending.put((f"n{ns:03d}", [{"key": name(i), "value": {"default": 3 * i + 1}} for i in chunk]))
    errors: list[BaseException] = []

    def drain(producer: Producer) -> None:
        try:
            while True:
                try:
                    item = pending.get_nowait()
                except queue.Empty:
                    return
                producer.transaction(*item)
        except BaseException as error:  # noqa: BLE001 - raised below
            errors.append(error)

    threads = [threading.Thread(target=drain, args=(p,)) for p in producers]
    for t in threads:
        t.start()
    for t in threads:
        t.join()
    if errors:
        raise RuntimeError(f"load: {errors[0]}")


def prepare(knobs: int, stores: Path) -> dict[str, Any]:
    sandbox = Sandbox(stores / str(knobs))
    if (sandbox.root / "prepared.json").exists():
        return json.loads((sandbox.root / "prepared.json").read_text())
    shutil.rmtree(sandbox.root, ignore_errors=True)
    sandbox.make()
    sandbox.authority()  # founds
    sandbox.stop_authority()
    tokens = add_producers(sandbox, "load", LOADERS)
    sandbox.authority()
    start = time.perf_counter()
    load([Producer(sandbox, t) for t in tokens], knobs)
    marks: dict[str, Any] = {"knobs": knobs, "commit": git_commit(), "load_seconds": time.perf_counter() - start}
    sandbox.stop_authority()
    (sandbox.root / "prepared.json").write_text(json.dumps(marks, indent=1))
    return marks


def git_commit() -> str:
    return subprocess.run(
        ["git", "-C", TREE, "rev-parse", "HEAD"], capture_output=True, text=True, check=True
    ).stdout.strip()


def spawn(command: list[object], env: dict[str, str]) -> tuple[str, int, int]:
    """Runs COMMAND to its exit: (stdout, start, end) on the probe's clock."""
    start = clock()
    child = subprocess.Popen([str(c) for c in command], env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    out, err = child.communicate()
    end = clock()
    if child.returncode:
        raise RuntimeError(f"{command[:3]} exit {child.returncode}: {err.decode()[-400:]}")
    return out.decode(), start, end


# Probe logs: "start duration thread kind fd arg result [image@base@address ...]".
def parse(path: Path) -> list[dict[str, Any]]:
    events = []
    for line in path.read_text().splitlines():
        parts = line.split(" ")
        if len(parts) < 7:
            continue
        start, duration, thread = int(parts[0]), int(parts[1]), int(parts[2])
        frames = [tuple(p.split("@")) for p in parts[7:]]
        events.append(
            {
                "start": start,
                "end": start + duration,
                "thread": thread,
                "kind": parts[3],
                "fd": int(parts[4]),
                "arg": int(parts[5]),
                "result": int(parts[6]),
                "frames": frames,
            }
        )
    events.sort(key=lambda e: e["start"])
    return events


def symbolize(frames: list[tuple[str, ...]], cache: dict[tuple[str, ...], str]) -> list[str]:
    names = []
    for frame in frames:
        if frame not in cache:
            image, base, address = frame
            if "libsetprobe" in image:
                cache[frame] = ""
            else:
                done = subprocess.run(
                    ["atos", "-o", image, "-l", base, address], capture_output=True, text=True, check=False
                )
                cache[frame] = done.stdout.strip() or address
        if cache[frame]:
            names.append(cache[frame])
    return names[:5]


DEVICE = ("fullfsync", "barrierfsync")  # the calls that reach the drive on macOS; fsync stops at its cache
SOCKET_IO = ("read", "write", "readv", "writev", "recvmsg", "sendmsg", "recv", "send", "recvfrom", "sendto")


def socket_fds(events: list[dict[str, Any]]) -> set[int]:
    return {e["fd"] for e in events if e["kind"] == "connect"} | {e["result"] for e in events if e["kind"] == "accept"}


def phases(set_span: tuple[int, int], cli: list[dict[str, Any]], authority: list[dict[str, Any]]) -> dict[str, float]:
    """One set's phases in ms. Boundaries: the spawn; detent's exec of detent-agent; the agent's first flush (its state save); its
    connect; the authority's accept; the authority's read of the request (its last socket read before
    its first flush of the window); its first flush; the end of its last flush before its response
    write; that write; the CLI's next flush (its settle save); the CLI's exit."""
    spawned, exited = set_span
    ms = lambda a, b: (b - a) / 1e6
    cli_flushes = [e for e in cli if e["kind"] in DEVICE]
    connect = next(e for e in cli if e["kind"] == "connect")
    exec_ = next((e for e in cli if e["kind"] == "exec"), cli[0])
    before = [e for e in cli_flushes if e["end"] <= connect["start"]]
    after = [e for e in cli_flushes if e["start"] >= connect["start"]]
    window = [e for e in authority if connect["start"] <= e["start"] <= exited]
    accept = next((e for e in window if e["kind"] == "accept"), None)
    fd = accept["result"] if accept else None
    io = [e for e in window if e["fd"] == fd and e["kind"] in SOCKET_IO and e["result"] > 0]
    reads = [e for e in io if e["kind"] in ("read", "readv", "recvmsg", "recv", "recvfrom")]
    writes = [e for e in io if e not in reads]
    a_flushes = [e for e in window if e.get("turn")]
    response = next(
        (w for w in writes if a_flushes and w["start"] >= a_flushes[0]["end"]), writes[-1] if writes else None
    )
    flushes_before_answer = [e for e in a_flushes if response and e["end"] <= response["start"]]
    request = [r for r in reads if not flushes_before_answer or r["end"] <= flushes_before_answer[0]["start"]]
    request_read = request[-1] if request else None
    first_flush = flushes_before_answer[0] if flushes_before_answer else None
    last_flush = flushes_before_answer[-1] if flushes_before_answer else None
    settle = after[0] if after else None
    result = {
        "total": ms(spawned, exited),
        "cli_start": ms(spawned, exec_["start"]),
        "agent_handoff": ms(exec_["start"], before[0]["start"] if before else connect["start"]),
        "cli_save_before_send": ms(before[0]["start"], connect["start"]) if before else 0.0,
        "cli_save_flushes": len(before),
        "connect_tls_request": ms(connect["start"], request_read["end"]) if request_read else float("nan"),
        "authority_admit": ms(request_read["end"], first_flush["start"])
        if request_read and first_flush
        else float("nan"),
        "durable_flush": ms(first_flush["start"], last_flush["end"]) if first_flush else float("nan"),
        "authority_flushes": len(flushes_before_answer),
        "authority_flush_busy": sum(ms(e["start"], e["end"]) for e in flushes_before_answer),
        "authority_between_flushes": (
            ms(first_flush["start"], last_flush["end"]) - sum(ms(e["start"], e["end"]) for e in flushes_before_answer)
            if first_flush
            else float("nan")
        ),
        "answer": ms(last_flush["end"], response["start"]) if last_flush and response else float("nan"),
        "answer_to_cli": ms(response["start"], settle["start"]) if response and settle else float("nan"),
        "cli_settle_and_exit": ms(settle["start"], exited) if settle else float("nan"),
        "cli_settle_flushes": len(after),
        "cli_flush_busy": sum(ms(e["start"], e["end"]) for e in cli_flushes),
    }
    return result


def timeline(
    set_span: tuple[int, int],
    cli: list[dict[str, Any]],
    authority: list[dict[str, Any]],
    cache: dict[tuple[str, ...], str],
) -> list[str]:
    spawned, exited = set_span
    fds = socket_fds(cli) | socket_fds(authority)
    rows = []
    for who, events in (("cli", cli), ("authority", authority)):
        for e in events:
            if not spawned <= e["start"] <= exited:
                continue
            if (
                e["kind"] in SOCKET_IO + ("pread", "pwrite", "preadv", "pwritev")
                and e["fd"] not in fds
                and e["end"] - e["start"] < 500_000
            ):
                continue  # file I/O shorter than 0.5 ms: off the critical path
            where = " < ".join(symbolize(e["frames"], cache)) if e["frames"] else ""
            rows.append(
                (
                    e["start"],
                    (
                        f"{(e['start'] - spawned) / 1e6:8.3f} +{(e['end'] - e['start']) / 1e6:7.3f} {who:9} "
                        f"t{e['thread'] % 100000:05d} {e['kind']} fd={e['fd']} arg={e['arg']} r={e['result']} {where}"
                    ),
                )
            )
    rows.sort()
    return [r for _, r in rows]


def flush_ns(directory: Path, command: int, count: int = 20) -> float:
    """Median ns of one 4 KiB pwrite and COMMAND (F_FULLFSYNC 51, F_BARRIERFSYNC 85) in DIRECTORY."""
    path, samples = directory / "flush-probe", []
    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
    try:
        for n in range(count):
            start = clock()
            os.pwrite(fd, bytes([n]) * 4096, 0)
            fcntl.fcntl(fd, command)
            samples.append(clock() - start)
    finally:
        os.close(fd)
        path.unlink()
    return statistics.median(samples)


def floors(out: Path, sandbox: Sandbox, detent: Path) -> dict[str, float]:
    """What a set cannot go below: a spawn, the CLI's start to its first check (a NAME without a
    namespace, refused after the credential is read, before any write or connection), and one flush."""

    def refused(command: list[object]) -> int:
        start = clock()
        done = subprocess.run([str(c) for c in command], env=sandbox.env, capture_output=True, check=False)
        if done.returncode != 1 or b"NAMESPACE:KEY" not in done.stderr:
            raise RuntimeError(f"{command[:2]}: {done.returncode} {done.stderr[-300:]!r}")
        return clock() - start

    true_ns = []
    for _ in range(30):
        start = clock()
        subprocess.run(["/usr/bin/true"], check=True)
        true_ns.append(clock() - start)
    return {
        "spawn_ns": statistics.median(true_ns),
        "detent_set_start_ns": statistics.median(refused([detent, "set", "bare", "{}"]) for _ in range(30)),
        "detent_agent_set_start_ns": statistics.median(
            refused([detent.parent / "detent-agent", "set", "bare", "{}"]) for _ in range(30)
        ),
        "full_flush_ns": flush_ns(out, 51),
        "barrier_flush_ns": flush_ns(out, 85),
    }


def measure(knobs: int, stores: Path, out: Path, reps: int) -> dict[str, Any]:
    prepared = prepare(knobs, stores)
    sandbox = Sandbox(out / "run")
    shutil.rmtree(sandbox.root, ignore_errors=True)
    subprocess.run(["cp", "-cR", stores / str(knobs), sandbox.root], check=True)
    edit(sandbox.founded / "detent-authority.json", lambda d: d.update(directory=str(sandbox.state / "authority")))
    token = add_producers(sandbox, "probe", 1)[0]
    logs = out / "probe"
    shutil.rmtree(logs, ignore_errors=True)
    logs.mkdir(parents=True)
    probed_env = dict(sandbox.env, DYLD_INSERT_LIBRARIES=str(BUILD / "libsetprobe.dylib"), SETPROBE_OUT=str(logs))
    keys, counter = scattered(knobs), 0
    detent = BUILD / "src/detent"

    def one_set(env: dict[str, str]) -> tuple[int, int]:
        nonlocal counter
        counter += 1
        i = keys[counter % len(keys)]
        stdout, start, end = spawn([detent, "set", name(i), json.dumps({"default": 10**9 + counter})], env)
        if not stdout.startswith("applied revision="):
            raise RuntimeError(f"detent set: {stdout!r}")
        return start, end

    arms: dict[str, Any] = {"floors": floors(out, sandbox, detent)}
    spans: list[tuple[int, int]] = []
    for arm, env in (("plain", sandbox.env), ("probed", probed_env)):
        sandbox.authority(env)
        one_set(sandbox.env)  # the first set opens detent set's producer session
        per_rep = []
        for _ in range(reps):
            samples = [one_set(env) for _ in range(SETS)]
            per_rep.append(statistics.median(e - s for s, e in samples))
            if arm == "probed":
                spans += samples
        arms[arm] = {"latency_ns_p50": median_range(per_rep)}
        if arm == "probed":
            producer = Producer(sandbox, token)
            for ops in (1, OPERATIONS):
                times = []
                for t in range(50):
                    ns = t % NAMESPACES
                    operations = [
                        {"key": name(ns + NAMESPACES * j), "value": {"default": 3 * 10**9 + counter}}
                        for j in range(ops)
                    ]
                    counter += 1
                    start = clock()
                    producer.transaction(f"n{ns:03d}", operations)
                    times.append(clock() - start)
                arms[arm][f"http_keepalive_{ops}op_ns"] = median_range(times)
        sandbox.stop_authority()
    # The interposer's files: the authority's is the daemonized child's (the --daemonize parent exits).
    authority_logs = [p for p in logs.glob("detent-authority.*.log") if any("accept" in line for line in p.open())]
    authority = sorted((e for p in authority_logs for e in parse(p)), key=lambda e: e["start"])
    cache: dict[tuple[str, ...], str] = {}
    for e in authority:  # the journal's turn barriers (the consensus log), not history's syncs
        if e["kind"] in DEVICE:
            e["turn"] = any("sync_data_files" in f for f in symbolize(e["frames"], cache))
    # One set is one pid: detent, then the detent-agent it execs (producer-state.md, D252).
    by_pid: dict[str, list[dict[str, Any]]] = defaultdict(list)
    for p in [*logs.glob("detent.*.log"), *logs.glob("detent-agent.*.log")]:
        by_pid[p.name.split(".")[1]] += parse(p)
    cli_logs = [sorted(events, key=lambda e: e["start"]) for events in by_pid.values()]
    by_span = []
    for span in spans:
        cli = next((c for c in cli_logs if c and span[0] <= c[0]["start"] <= span[1]), None)
        if cli is None:
            raise RuntimeError(f"no probe log for the set spawned at {span[0]}")
        by_span.append((span, cli))
    table = [phases(span, cli, authority) for span, cli in by_span]
    summary = {k: statistics.median(row[k] for row in table) for k in table[0]}
    ranges = {k: [min(row[k] for row in table), max(row[k] for row in table)] for k in table[0]}
    middle = sorted(range(len(table)), key=lambda n: table[n]["total"])[len(table) // 2]
    typical = timeline(by_span[middle][0], by_span[middle][1], authority, cache)
    (out / "phases.jsonl").write_text("".join(json.dumps(row) + "\n" for row in table))
    (out / "timeline.txt").write_text("\n".join(typical) + "\n")
    return {
        "case": "set phases",
        "knobs": knobs,
        "repetitions": reps,
        "sets_per_repetition": SETS,
        "arms": arms,
        "phases_ms_median": summary,
        "phases_ms_range": ranges,
        "typical_set_timeline": typical,
        "prepared": prepared,
    }


def main() -> None:
    if len(sys.argv) not in (4, 5):
        sys.exit(__doc__)
    knobs, stores = int(sys.argv[1]), Path(sys.argv[2]).resolve()
    out = Path(os.environ["JOB_OUT"]) if sys.argv[3] == "-" else Path(sys.argv[3]).resolve()
    reps = int(sys.argv[4]) if len(sys.argv) == 5 else 5
    out.mkdir(parents=True, exist_ok=True)
    stores.mkdir(parents=True, exist_ok=True)
    result = measure(knobs, stores, out, reps) | {
        "commit": git_commit(),
        "job": job_id(),
        "date": time.strftime("%Y-%m-%d"),
    }
    (out / "result.json").write_text(json.dumps(result, indent=1))
    print("\n".join(result.pop("typical_set_timeline")))
    print("SUMMARY " + json.dumps(result), flush=True)
    shutil.rmtree(out / "run", ignore_errors=True)


def job_id() -> str:
    found = re.search(r"\d{6}-\d{6}-[0-9a-f]{6}", os.environ.get("JOB_OUT", ""))
    return found.group(0) if found else ""


if __name__ == "__main__":
    main()

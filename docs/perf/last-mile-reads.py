"""Last-mile read cells (docs/design/last-mile-reads.md): six A/A pairs per cell, interleaved.

  measure OUT CELL...   each cell's runs; prints one `LMR run` line per run and one `LMR cell` per cell
  (with LMR_BASE=DIR, a before/after: each round runs base, head, head' and base', the base arms with
  DIR's probes, binding and stores and the head arms with OUT's)
  smoke OUT [CELL...]   every cell (or the named ones) with one pair of the smallest runs

A cell is PATH-STATE:SHAPE[:stopped|publishing]. Both arms run the same binaries (A and A'); their
difference is the A/A spread every comparison is read against. Pooled statistics are over every
sample of an arm. Samples are nanoseconds per read."""

from __future__ import annotations

import json
import os
import shutil
import statistics
import subprocess
import sys
import time
from array import array
from pathlib import Path

KNOBS = 100_000
SHAPES = {"S4": (4, "load", 1), "S1000": (1000, "n", 3)}
KEYS = [(j * 7919) % KNOBS for j in range(40)]
PYTHON = "/usr/local/bin/python3"
CELLS = [
    "core-warm:S4:stopped",
    "core-warm:S4:publishing",
    "core-first:S4:stopped",
    "core-first:S4:publishing",
    "core-evict:S4",
    "core-pageout:S4",
    "core-oracle:S4",
    "core-locked:S4",
    "core-resident:S4",
    "core-replace:S4",
    "core-touch:S4",
    "core-warm:S1000:stopped",
    "core-warm:S1000:publishing",
    "core-first:S1000:stopped",
    "core-first:S1000:publishing",
    "core-evict:S1000",
    "core-pageout:S1000",
    "core-oracle:S1000",
    "core-locked:S1000",
    "core-resident:S1000",
    "core-replace:S1000",
    "python-warm:S4",
    "python-first:S4",
    "rust-warm:S4",
    "rust-first:S4",
    "cli-get:S4",
    "cli-evict:S4",
    "cli-help:S4",
    "spawn-true:S4",
    "spawn-first:S4",
]
# The profile build's spawn hook (last-mile-reads.sh profile): process cells run under it.
HOOK = os.environ.get("LMR_HOOK")


def name(shape: str, i: int) -> str:
    namespaces, prefix, width = SHAPES[shape]
    return f"{prefix}{i % namespaces:0{width}d}:k{i:07d}"


def hooked(line: str) -> dict[str, object]:
    """One `lmr_probe hook` run: the spans between spawn, the hook's constructor, the child's marks, the
    hook's exit handler and the reap, each named by the point that ends it."""
    run = json.loads(line)
    hook, frp = run["hook"], run["frp"] or []
    points = [("exec", hook["init"]), *((label, t) for label, t in frp), ("exit", hook["exit"]), ("reap", run["t1"])]
    marks: dict[str, int] = {}
    previous = run["t0"]
    for label, t in points:
        marks[label] = marks.get(label, 0) + t - previous
        previous = t
    return {
        "total_ns": run["t1"] - run["t0"],
        "user_us": run["user_us"],
        "system_us": run["system_us"],
        "minor": run["minor"],
        "major": run["major"],
        "exec_minor": hook["init_minor"],
        "exec_major": hook["init_major"],
        "marks": marks,
    }


def slowest(records: list[dict[str, object]], key: str) -> list[dict[str, object]]:
    """The five slowest reads at or over 1 ms, with their phases and marks (the tail's profile)."""
    slow = [r for r in records if r.get(key, 0) >= 1_000_000]
    return sorted(slow, key=lambda r: r[key], reverse=True)[:5]


def quantile(sorted_samples: list[int], q: float) -> int:
    return sorted_samples[min(len(sorted_samples) - 1, int(len(sorted_samples) * q))]


def summary(samples: list[int]) -> dict[str, int]:
    s = sorted(samples)
    return {"n": len(s), "p50": quantile(s, 0.50), "p99": quantile(s, 0.99), "p999": quantile(s, 0.999), "max": s[-1]}


class Cell:
    def __init__(self, out: Path, spec: str, smoke: bool) -> None:
        self.out, self.spec, self.smoke = out, spec, smoke
        parts = spec.split(":")
        self.kind, self.shape = parts[0], parts[1]
        self.publisher = parts[2] if len(parts) > 2 else "stopped"
        self.bin, self.store = Path(os.environ.get("LMR_BIN", out / "bin")), out / f"store-{self.shape}"
        # Each arm runs its own build's probes and binding on the stores that build wrote: a store is in
        # its build's format, which another build may refuse.
        base = os.environ.get("LMR_BASE")
        head = (self.bin, out)
        self.arms = {"a": head, "b": head}
        if base:
            before = (Path(base) / "bin", Path(base))
            self.arms = {"base": before, "head": head, "head2": head, "base2": before}
        self.runs = out / "runs"
        self.env = dict(os.environ, LMR_PYTHON=str(out / "python"))

    def probe(self, *args: object, capture: bool = True, env: dict[str, str] | None = None) -> str:
        result = subprocess.run(
            [str(a) for a in args], capture_output=True, text=True, env=env or self.env, timeout=300, check=False
        )
        if result.returncode:
            raise RuntimeError(f"{args[0]} exit {result.returncode}: {result.stderr[-600:]}")
        return result.stdout

    def clone(self, tag: str) -> Path:
        path = self.runs / tag
        shutil.rmtree(path, ignore_errors=True)
        subprocess.run(["cp", "-cR", self.store, path], check=True)
        return path

    @staticmethod
    def resident(store: Path) -> None:
        for path in store.rglob("*"):
            if path.is_file():
                path.read_bytes()

    def first_command(self, store: Path, i: int) -> list[object]:
        key, low = name(self.shape, i), 3 * i + 1
        if self.kind == "python-first":
            return [
                PYTHON,
                "-I",
                Path(__file__).parent / "last-mile-reads-python.py",
                "first",
                store,
                key,
                low,
                low + 1,
            ]
        if self.kind == "rust-first":
            return [self.bin / "lmr_rust", "first", store, key, low, low + 1]
        return [self.bin / "lmr_probe", "first", store, key, low, low + 1]

    def cli(self, store: Path, i: int) -> list[object]:
        return [
            self.bin / "detent",
            "get",
            name(self.shape, i),
            "--config",
            self.out / "detent-agent.json",
            "--generation-dir",
            store,
            "--publisher-user",
            os.getuid(),
        ]

    def run(self, arm: str, index: int) -> dict[str, object]:
        reads = 20 if self.smoke else 200
        self.bin, root = self.arms[arm]
        self.store = root / f"store-{self.shape}"
        self.env = dict(os.environ, LMR_PYTHON=str(root / "python"))
        tag = f"{self.kind}-{self.shape}-{self.publisher}-{arm}{index}"
        store = self.clone(tag)
        publisher = locker = None
        records: list[dict[str, int]] = []
        samples: dict[str, list[int]] = {}
        started = time.monotonic()
        try:
            if self.publisher == "publishing":
                publisher = subprocess.Popen(
                    [self.bin / "lmr_probe", "publish", store, self.shape, "100"], stdout=subprocess.PIPE, text=True
                )
                if publisher.stdout.readline().strip() != "publishing":
                    raise RuntimeError("publisher did not start")
            if self.kind in ("core-first", "python-first", "rust-first"):
                if self.kind == "python-first":
                    reads //= 2
                self.resident(store)
                for i in KEYS[:5]:
                    self.probe(*self.first_command(store, i))
                for r in range(reads):
                    records.append(json.loads(self.probe(*self.first_command(store, KEYS[r % len(KEYS)]))))
                samples["read"] = [rec["total_ns"] for rec in records]
            elif self.kind == "core-evict":
                # Each sample clones the whole store: S1000's 1,000 namespaces take seconds a clone.
                for r in range(reads // 2 if self.shape == "S4" else max(2, reads // 33)):
                    fresh = self.clone(f"{tag}-{r}")
                    records.append(json.loads(self.probe(*self.first_command(fresh, KEYS[r % len(KEYS)]))))
                    shutil.rmtree(fresh)
                samples["read"] = [rec["total_ns"] for rec in records]
            elif self.kind == "core-oracle":
                # The bound of overlapping C3's page-in: a cold read on one clone (`cold`, as C3), the
                # ranges it pulled in, then the same read on a second clone with every range preread by
                # its own thread from the timed start (`oracle`).
                ranges = self.runs / f"{tag}.ranges"
                for r in range(reads // 2 if self.shape == "S4" else max(2, reads // 33)):
                    key = KEYS[r % len(KEYS)]
                    fresh = self.clone(f"{tag}-{r}")
                    cold = json.loads(self.probe(*self.first_command(fresh, key)))
                    self.probe(self.bin / "lmr_probe", "resident", fresh, ranges)
                    shutil.rmtree(fresh)
                    fresh = self.clone(f"{tag}-{r}o")
                    env = dict(self.env, LMR_PREFETCH=str(ranges))
                    records.append(json.loads(self.probe(*self.first_command(fresh, key), env=env)))
                    shutil.rmtree(fresh)
                    samples.setdefault("cold", []).append(cold["total_ns"])
                    samples.setdefault("oracle", []).append(records[-1]["total_ns"])
                    samples.setdefault("prefetch", []).append(records[-1]["prefetch_ns"])
            elif self.kind == "core-pageout":
                # C3p: the same store's pages evicted before each sample; its vnodes stay cached.
                self.resident(store)
                for i in KEYS[:2]:
                    self.probe(*self.first_command(store, i))
                for r in range(reads // 2 if self.shape == "S4" else reads // 8):
                    evicted = json.loads(self.probe(self.bin / "lmr_probe", "pageout", store))
                    if evicted["resident_after"] * 10 > evicted["pages"]:
                        print(f"FAIL pageout: {evicted['resident_after']} of {evicted['pages']} pages stayed", flush=True)
                        raise RuntimeError("pageout left the store resident")
                    record = json.loads(self.probe(*self.first_command(store, KEYS[r % len(KEYS)])))
                    record["evicted_pages"], record["resident_after"] = evicted["pages"], evicted["resident_after"]
                    records.append(record)
                samples["read"] = [rec["total_ns"] for rec in records]
            elif self.kind == "core-locked":
                # Residency: C3p with every store file wired by another process (the agent holding its
                # index); each sample's page-out finds the pages locked, then the first read runs.
                self.resident(store)
                locker = subprocess.Popen(
                    [self.bin / "lmr_probe", "lock", store], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True
                )
                lock = json.loads(locker.stdout.readline())
                for i in KEYS[:2]:
                    self.probe(*self.first_command(store, i))
                for r in range(reads // 2 if self.shape == "S4" else reads // 8):
                    evicted = json.loads(self.probe(self.bin / "lmr_probe", "pageout", store))
                    if evicted["resident_after"] != evicted["pages"]:
                        print(f"FAIL lock: {evicted['resident_after']} of {evicted['pages']} pages stayed", flush=True)
                        raise RuntimeError("the locked store was paged out")
                    record = json.loads(self.probe(*self.first_command(store, KEYS[r % len(KEYS)])))
                    record.update(evicted_pages=evicted["pages"], refused=evicted["refused"], **lock)
                    records.append(record)
                samples["read"] = [rec["total_ns"] for rec in records]
            elif self.kind == "core-resident":
                # C3p beside the agent store's residency (store-residency.md): DIR held by `lmr_probe agent`.
                # A build without residency holds nothing, so its arm is C3p: the before of a compare.
                self.resident(store)
                locker = subprocess.Popen(
                    [self.bin / "lmr_probe", "agent", store], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True
                )
                held = json.loads(locker.stdout.readline())
                wired = held["state"] == "on"
                if held["state"] not in ("on", "absent"):
                    print(f"FAIL agent: residency {held}", flush=True)
                    raise RuntimeError("the agent store did not wire the store")
                for i in KEYS[:2]:
                    self.probe(*self.first_command(store, i))
                for r in range(reads // 2 if self.shape == "S4" else reads // 8):
                    evicted = json.loads(self.probe(self.bin / "lmr_probe", "pageout", store))
                    stayed = evicted["resident_after"]
                    # Wired: only the files it does not wire (`.live`, owner records) leave; absent: all leave.
                    if (wired and stayed * 2 < evicted["pages"]) or (not wired and stayed * 10 > evicted["pages"]):
                        print(f"FAIL resident: {stayed} of {evicted['pages']} pages stayed, residency {held['state']}", flush=True)
                        raise RuntimeError("the page-out did not match the residency")
                    record = json.loads(self.probe(*self.first_command(store, KEYS[r % len(KEYS)])))
                    record.update(evicted_pages=evicted["pages"], resident_after=stayed, residency=held["state"])
                    records.append(record)
                samples["read"] = [rec["total_ns"] for rec in records]
            elif self.kind in ("core-warm", "python-warm", "rust-warm"):
                self.resident(store)
                calls = 2_000 if self.smoke else 100_000
                base = self.runs / f"{tag}.samples"
                if self.kind == "core-warm":
                    command = [self.bin / "lmr_probe", "warm", store, self.shape, calls, base]
                elif self.kind == "rust-warm":
                    command = [self.bin / "lmr_rust", "warm", store, self.shape, calls, base]
                else:
                    command = [
                        PYTHON,
                        "-I",
                        Path(__file__).parent / "last-mile-reads-python.py",
                        "warm",
                        store,
                        self.shape,
                        calls,
                        base,
                    ]
                records.append(json.loads(self.probe(*command)))
                for case in ("hot", "scattered", "hashed"):
                    path = Path(f"{base}.{case}")
                    if path.exists():
                        data = array("I")
                        data.frombytes(path.read_bytes())
                        samples[case] = data.tolist()
                        path.unlink()
            elif self.kind == "core-replace":
                self.resident(store)
                out = self.probe(self.bin / "lmr_probe", "replace", store, self.shape, reads // 2)
                records = [json.loads(line) for line in out.splitlines()]
                for kind in ("changed", "unchanged"):
                    samples[kind] = [rec["first_ns"] for rec in records if rec["kind"] == kind]
                samples["second"] = [rec["second_ns"] for rec in records]
            elif self.kind == "core-touch":
                self.resident(store)
                out = self.probe(self.bin / "lmr_probe", "touch", store, self.shape, reads * 2)
                records = [json.loads(line) for line in out.splitlines()]
                samples["first_touch"] = [rec["first_ns"] for rec in records]
            elif self.kind in ("cli-get", "cli-help", "spawn-true", "spawn-first"):
                self.resident(store)
                if self.kind == "cli-get":
                    i = KEYS[index % len(KEYS)]
                    value = self.probe(*self.cli(store, i)).strip()
                    if value not in (str(3 * i + 1), str(3 * i + 2)):
                        raise RuntimeError(f"detent get printed {value!r}")
                    command = self.cli(store, i)
                elif self.kind == "cli-help":
                    command = [self.bin / "detent", "--help"]
                elif self.kind == "spawn-first":
                    command = self.first_command(store, KEYS[index % len(KEYS)])
                else:
                    command = ["/usr/bin/true"]
                path = self.runs / f"{tag}.spawn"
                if HOOK and self.kind != "spawn-true":
                    # /usr/bin/true is a platform binary: dyld ignores the inserted hook there.
                    self.probe(self.bin / "lmr_probe", "hook", 5, HOOK, "--", *command)
                    out = self.probe(self.bin / "lmr_probe", "hook", reads, HOOK, "--", *command)
                    records = [hooked(line) for line in out.splitlines()]
                    samples["process"] = [rec["total_ns"] for rec in records]
                else:
                    self.probe(self.bin / "lmr_probe", "spawn", 5, path, "--", *command)
                    self.probe(self.bin / "lmr_probe", "spawn", reads, path, "--", *command)
                    data = array("I")
                    data.frombytes(path.read_bytes())
                    samples["process"] = data.tolist()
                    path.unlink()
            elif self.kind == "cli-evict":
                for r in range(reads // 4):
                    fresh = self.clone(f"{tag}-{r}")
                    path = self.runs / f"{tag}.spawn"
                    if HOOK:
                        out = self.probe(
                            self.bin / "lmr_probe", "hook", 1, HOOK, "--", *self.cli(fresh, KEYS[r % len(KEYS)])
                        )
                        records.append(hooked(out))
                        samples.setdefault("process", []).append(records[-1]["total_ns"])
                    else:
                        self.probe(
                            self.bin / "lmr_probe", "spawn", 1, path, "--", *self.cli(fresh, KEYS[r % len(KEYS)])
                        )
                        data = array("I")
                        data.frombytes(path.read_bytes())
                        samples.setdefault("process", []).extend(data.tolist())
                    shutil.rmtree(fresh)
            else:
                raise ValueError(f"unknown cell {self.spec}")
        finally:
            if publisher:
                publisher.kill()
                publisher.wait()
            if locker:
                locker.stdin.close()
                if locker.wait(timeout=60):
                    raise RuntimeError("lmr_probe lock failed")
            shutil.rmtree(store, ignore_errors=True)
        result: dict[str, object] = {
            "cell": self.spec,
            "arm": arm,
            "index": index,
            "seconds": round(time.monotonic() - started, 2),
            "cases": {case: summary(s) for case, s in samples.items()},
        }
        if records and ("open_ns" in records[0] or "exec_minor" in records[0]):
            # Phase medians, and the reads at or over 1 ms with their phases.
            result["phase_medians"] = {
                k: statistics.median(r[k] for r in records)
                for k in records[0]
                if isinstance(records[0][k], (int, float))
            }
            result["slow"] = slowest(records, "total_ns")
        elif self.kind == "core-replace":
            result["publish_ns_median"] = statistics.median(r["publish_ns"] for r in records)
            result["first_minor_median"] = statistics.median(r["minor"] for r in records)
            result["slow"] = slowest(records, "first_ns")
            # The unchanged reads split by whether the writer collected right before them, with the
            # calibration loop's time beside each (0 unless LMR_CALIBRATE is set).
            unchanged = [r for r in records if r["kind"] == "unchanged"]
            result["unchanged_by_collect"] = {
                side: {
                    "first": summary([r["first_ns"] for r in group]),
                    "calibration": summary([r["calibration_ns"] for r in group]),
                    "system_us_median": statistics.median(r["system_us"] for r in group),
                }
                for side, group in (
                    ("after", [r for r in unchanged if r["after_collect"]]),
                    ("other", [r for r in unchanged if not r["after_collect"]]),
                )
                if group
            }
            result["calibration_slow_vs_fast"] = [
                (r["first_ns"], r["calibration_ns"], r["after_collect"], r["index"])
                for r in sorted(unchanged, key=lambda r: r["first_ns"])[-5:]
            ]
        elif self.kind in ("core-warm", "python-warm", "rust-warm"):
            result["timing"] = records[0]
        if records and "marks" in records[0]:
            # Profile build: each mark's median and p90 over the run's reads, in microseconds; per kind
            # where the reads have kinds (C2's changed and unchanged knobs).
            def medians(group: list[dict[str, object]]) -> dict[str, list[float]]:
                labels = list(dict.fromkeys(k for r in group for k in r["marks"]))
                table = {}
                for label in labels:
                    values = sorted(r["marks"].get(label, 0) for r in group)
                    table[label] = [
                        round(statistics.median(values) / 1e3, 1),
                        round(values[int(len(values) * 0.9)] / 1e3, 1),
                    ]
                return table

            kinds = list(dict.fromkeys(r.get("kind", "") for r in records))
            result["marks_us"] = (
                medians(records)
                if kinds == [""]
                else {k: medians([r for r in records if r.get("kind") == k]) for k in kinds}
            )

        def tallies(group: list[dict[str, object]], field: str) -> dict[str, dict[str, int]]:
            # How many reads saw each value of each count: {"label": {"value": reads}}.
            table: dict[str, dict[str, int]] = {}
            for label in dict.fromkeys(k for r in group for k in r[field]):
                for r in group:
                    value = str(r[field].get(label, 0))
                    table.setdefault(label, {})[value] = table.get(label, {}).get(value, 0) + 1
            return table

        for field in ("mark_counts", "counters"):
            if records and field in records[0]:
                kinds = list(dict.fromkeys(r.get("kind", "") for r in records))
                result[field] = {k: tallies([r for r in records if r.get("kind", "") == k], field) for k in kinds}
        result["_samples"] = samples
        return result


def measure(out: Path, specs: list[str], smoke: bool) -> int:
    pairs = 1 if smoke else 6
    out = out.resolve()
    output = Path(os.environ.get("JOB_OUT", out))
    (out / "runs").mkdir(exist_ok=True)
    print(
        json.dumps(
            {
                "host": os.uname().nodename,
                "load": os.getloadavg(),
                "commit": (out / "commit.txt").read_text().strip(),
                "pairs": pairs,
            }
        ),
        flush=True,
    )
    for spec in specs:
        cell = Cell(out, spec, smoke)
        order = list(cell.arms)
        runs = []
        for pair in range(pairs):
            for arm in order if pair % 2 == 0 else order[::-1]:
                result = cell.run(arm, pair)
                runs.append(result)
                print("LMR run " + json.dumps({k: v for k, v in result.items() if k != "_samples"}), flush=True)
        report: dict[str, object] = {"cell": spec, "pairs": pairs, "cases": {}}
        for case in runs[0]["_samples"]:
            arms = {}
            for arm in order:
                mine = [r for r in runs if r["arm"] == arm]
                pooled = [x for r in mine for x in r["_samples"][case]]
                arms[arm] = dict(
                    summary(pooled),
                    run_p50=[r["cases"][case]["p50"] for r in mine],
                    run_p99=[r["cases"][case]["p99"] for r in mine],
                )
            if "base" in arms:
                # Before/after: each build's A/A, and head minus base pooled and per round.
                pooled = {
                    side: summary([x for r in runs if r["arm"] in (side, side + "2") for x in r["_samples"][case]])
                    for side in ("base", "head")
                }
                rounds = [
                    (arms["head"]["run_p50"][k] + arms["head2"]["run_p50"][k]) / 2
                    - (arms["base"]["run_p50"][k] + arms["base2"]["run_p50"][k]) / 2
                    for k in range(pairs)
                ]
                report["cases"][case] = {
                    **arms,
                    "pooled_base": pooled["base"],
                    "pooled_head": pooled["head"],
                    "aa_base_p50_ns": arms["base2"]["p50"] - arms["base"]["p50"],
                    "aa_base_p99_ns": arms["base2"]["p99"] - arms["base"]["p99"],
                    "aa_head_p50_ns": arms["head2"]["p50"] - arms["head"]["p50"],
                    "aa_head_p99_ns": arms["head2"]["p99"] - arms["head"]["p99"],
                    "head_minus_base_p50_ns": pooled["head"]["p50"] - pooled["base"]["p50"],
                    "head_minus_base_p99_ns": pooled["head"]["p99"] - pooled["base"]["p99"],
                    "round_p50_diff_ns": [round(d) for d in rounds],
                    "head_under_1ms": pooled["head"]["p50"] < 1_000_000 and pooled["head"]["p99"] < 1_000_000,
                }
                continue
            both = summary([x for r in runs for x in r["_samples"][case]])
            report["cases"][case] = {
                "pooled": both,
                "a": arms["a"],
                "b": arms["b"],
                "aa_p50_ns": arms["b"]["p50"] - arms["a"]["p50"],
                "aa_p99_ns": arms["b"]["p99"] - arms["a"]["p99"],
                "under_1ms": both["p50"] < 1_000_000 and both["p99"] < 1_000_000,
            }
        print("LMR cell " + json.dumps(report), flush=True)
        with open(output / "cells.jsonl", "a") as f:
            f.write(json.dumps(report) + "\n")
    shutil.rmtree(out / "runs", ignore_errors=True)
    return 0


if __name__ == "__main__":
    mode, out = sys.argv[1], Path(sys.argv[2])
    specs = sys.argv[3:] or CELLS
    if mode not in ("measure", "smoke"):
        sys.exit(__doc__)
    sys.exit(measure(out, specs, mode == "smoke"))

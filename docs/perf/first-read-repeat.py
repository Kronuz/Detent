"""RC-2 first-read repeatability on main (docs/results/first-read-repeat.md, reader.md T2).

  prepare OUT PART...   light, in the tree's checkout: a Release build of the tree (pinned LLVM
      23.1.2, DETENT_READ_COUNTERS=OFF, the first-read gate's checks) and the stores PART names:
      10k, the gate's 10,000 int knobs in 1 and in 1,000 namespaces; 5m, the pinned r12 corpus
      converted to the paged varint body and exported as one namespace, with 40 integer keys.
  measure OUT CELL      strict: RUNS runs (default 2, an A/A pair) of 200 fresh-process first reads
      of CELL: stopped:1, running:1, stopped:1000, running:1000, 5m-stopped or 5m-running.
  probe OUT             light: the publisher on the 5M store, its 40 keys read by value while it runs
  verify OUT             light, after prepare OUT 5m: detent_get of the 40 sampled keys on the 1-namespace
      store, then on the 5m corpus exported as 1,000 namespaces (primary and side1..side999, one table
      entry each): the 40 keys again and one knob of each side namespace, by value.
  selftest              the counting rule on fixed numbers.
  report LOG...         the cell lines of the jobs' logs as the results note's rows.

A sample is `first_read_core --core`: `detent_open` entry to the first checked value, in its own
process. A run below 200/200 is a result: the job passes when every read returned its value.
"""

from __future__ import annotations

import hashlib
import itertools
import json
import math
import os
import platform
import random
import re
import resource
import shutil
import statistics
import subprocess
import sys
import time
from pathlib import Path
from typing import Any

LLVM = Path("/usr/local/opt/llvm/bin")
PYTHON = "/usr/local/bin/python3"
CORPUS = Path("/Users/kronuz/code/Kronuz/Detent/.scratch/dense/corpus-5m.bin")
CORPUS_SHA256 = "bb87ae5d3a30f666e06bb236f1f826d7afd0ba8d942f9fffcec1db76152bc835"
BUILD = Path(".scratch/first-read-repeat-build")
BOUND_NS = 1_000_000  # below 1 ms: strictly less
READS, WARMUP, KNOBS, SLOWEST = 200, 5, 10_000, 5
SEED = 0x524541444552  # reader.md T1/T5's key sample
CELLS = ("stopped:1", "running:1", "stopped:1000", "running:1000", "5m-stopped", "5m-running")

Row = dict[str, Any]


def summary(totals: list[int]) -> Row:
    """The counting rule: count below 1 ms, the median, the nearest-rank p99 and the maximum."""
    ordered = sorted(totals)
    if not ordered:
        raise ValueError("no samples")
    return {
        "samples": len(ordered),
        "below_1ms": sum(t < BOUND_NS for t in ordered),
        "p50_ns": int(statistics.median(ordered)),
        "p99_ns": ordered[math.ceil(0.99 * len(ordered)) - 1],
        "max_ns": ordered[-1],
    }


def aa(first: Row, second: Row) -> Row:
    """An A/A pair's difference, second minus first, on each counted statistic."""
    return {f"{k}_diff": second[k] - first[k] for k in ("below_1ms", "p50_ns", "p99_ns", "max_ns")}


def selftest() -> None:
    ramp = [1000 * i for i in range(1, 201)]
    cases: list[tuple[list[int], Row]] = [
        (ramp, {"samples": 200, "below_1ms": 200, "p50_ns": 100_500, "p99_ns": 198_000, "max_ns": 200_000}),
        (ramp[::-1], {"samples": 200, "below_1ms": 200, "p50_ns": 100_500, "p99_ns": 198_000, "max_ns": 200_000}),
        # The bound is strict: exactly 1 ms is not below it.
        (
            [500_000] * 199 + [1_000_000],
            {"samples": 200, "below_1ms": 199, "p50_ns": 500_000, "p99_ns": 500_000, "max_ns": 1_000_000},
        ),
        # Three slow reads of 200: p99 (the 198th) is the first of them.
        (
            [400_000] * 197 + [1_200_000, 1_100_000, 999_999],
            {"samples": 200, "below_1ms": 198, "p50_ns": 400_000, "p99_ns": 999_999, "max_ns": 1_200_000},
        ),
        ([700_000, 900_000], {"samples": 2, "below_1ms": 2, "p50_ns": 800_000, "p99_ns": 900_000, "max_ns": 900_000}),
    ]
    for totals, expected in cases:
        got = summary(totals)
        assert got == expected, (got, expected)
    pair = aa(summary(ramp), summary([t + 50_000 for t in ramp]))
    expected_pair = {"below_1ms_diff": 0, "p50_ns_diff": 50_000, "p99_ns_diff": 50_000, "max_ns_diff": 50_000}
    assert pair == expected_pair, pair
    try:
        summary([])
    except ValueError:
        pass
    else:
        raise AssertionError("an empty run must not count")
    print(f"selftest PASS: {len(cases)} summaries and one A/A difference")


def sha256(path: Path) -> str:
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def output(command: list[str]) -> str:
    return subprocess.run(command, check=True, capture_output=True, text=True).stdout.strip()


def host() -> Row:
    sysctl = output(["sysctl", "-n", "machdep.cpu.brand_string", "hw.ncpu", "hw.memsize"]).splitlines()
    return {
        "node": platform.node(),
        "macos": platform.mac_ver()[0],
        "machine": platform.machine(),
        "cpu": sysctl[0],
        "cpus": int(sysctl[1]),
        "memory_bytes": int(sysctl[2]),
    }


def toolchain() -> Row:
    version = output([str(LLVM / "clang++"), "--version"])
    if "clang version 23.1.2" not in version:
        raise SystemExit(f"prepare: clang++ is not 23.1.2: {version.splitlines()[0]}")
    config = re.search(r"^Configuration file: (.+)$", version, re.MULTILINE)
    sdk = re.search(r"^-isysroot (.+)$", Path(config.group(1)).read_text(), re.MULTILINE) if config else None
    if not sdk or not Path(sdk.group(1)).is_dir():
        raise SystemExit("prepare: no SDK from the LLVM config file")
    return {
        "clang": version.splitlines()[0],
        "sdk": sdk.group(1),
        "cmake": output(["cmake", "--version"]).splitlines()[0],
    }


def check(build: Path, tools: Row) -> None:
    """The first-read gate's cache checks (docs/perf/first-read-gate.sh `check`)."""
    cache = (build / "CMakeCache.txt").read_text()
    wanted = [
        rf"^CMAKE_CXX_COMPILER:[A-Z]+={re.escape(str(LLVM / 'clang++'))}$",
        rf"^CMAKE_OSX_SYSROOT:[A-Z]+={re.escape(tools['sdk'])}$",
        r"^CMAKE_BUILD_TYPE:[A-Z]+=Release$",
        r"^DETENT_READ_COUNTERS:[A-Z]+=OFF$",
    ]
    for pattern in wanted:
        if not re.search(pattern, cache, re.MULTILINE):
            raise SystemExit(f"check: cache lacks {pattern}")
    records = list(build.glob("CMakeFiles/*/CMakeCXXCompiler.cmake"))
    if not records or not all(re.search(r'CMAKE_CXX_COMPILER_VERSION "23\.1\.2[".]', r.read_text()) for r in records):
        raise SystemExit("check: compiler version not 23.1.2")


TARGETS = """add_executable(first_read_phases "{tree}/tests/detent_system/first_read_phases.cc")
target_include_directories(first_read_phases PRIVATE "${{PROJECT_SOURCE_DIR}}/src/detent_local")
target_link_libraries(first_read_phases PRIVATE detent::local_view detent::testing_store)
add_executable(first_read_core "{tree}/tests/detent_system/first_read_phases.cc")
target_compile_definitions(first_read_core PRIVATE FIRST_READ_CORE=1)
target_link_libraries(first_read_core PRIVATE detent::reader)
"""
# Only a 5m prepare builds the exporter, so a 10k job never reads its source.
EXPORT = """add_executable(first_read_export "{tree}/tests/detent_system/first_read_export.cc")
target_include_directories(first_read_export PRIVATE "${{PROJECT_SOURCE_DIR}}/src/detent_local"
  "${{PROJECT_SOURCE_DIR}}/tests/detent_local")
target_link_libraries(first_read_export PRIVATE detent::local_publication)
"""


def build(tree: Path, out: Path, tools: Row, export: bool) -> Row:
    # The targets join the tree after its top-level CMakeLists.txt, which stays untouched.
    (out / "targets.cmake").write_text((TARGETS + (EXPORT if export else "")).format(tree=tree))
    (out / "defer.cmake").write_text(f'cmake_language(DEFER CALL include "{out / "targets.cmake"}")\n')
    directory = tree / BUILD
    subprocess.run(
        [
            "cmake",
            "-S",
            tree,
            "-B",
            directory,
            "-G",
            "Ninja",
            "-DCMAKE_BUILD_TYPE=Release",
            f"-DCMAKE_PROJECT_detent_INCLUDE={out / 'defer.cmake'}",
            f"-DCMAKE_CXX_COMPILER={LLVM / 'clang++'}",
            f"-DCMAKE_C_COMPILER={LLVM / 'clang'}",
            f"-DCMAKE_OSX_SYSROOT={tools['sdk']}",
            "-DDETENT_BUILD_AUTHORITY=OFF",
            "-DDETENT_BUILD_RELAY=OFF",
            "-DDETENT_BUILD_EXAMPLES=OFF",
            "-DDETENT_BUILD_BENCHMARKS=OFF",
            "-DDETENT_BUILD_TESTS=ON",
            "-DDETENT_READ_COUNTERS=OFF",
        ],
        check=True,
        stdout=subprocess.DEVNULL,
    )
    check(directory, tools)
    names = ("first_read_phases", "first_read_core", *(("first_read_export",) if export else ()))
    subprocess.run(["cmake", "--build", directory, "-j4", "--target", *names], check=True)
    binaries: Row = {}
    (out / "bin").mkdir(exist_ok=True)
    for name in names:
        shutil.copy2(directory / name, out / "bin" / name)
        binaries[name] = {"sha256": sha256(out / "bin" / name), "file": output(["file", "-b", str(out / "bin" / name)])}
        if platform.machine() not in binaries[name]["file"]:
            raise SystemExit(f"prepare: {name} is not {platform.machine()}: {binaries[name]['file']}")
    return binaries


def corpus_keys(path: Path, count: int) -> list[tuple[str, int]]:
    """`count` integer knobs of the pinned corpus (main's body before one-knob-type: kind 2, type byte 2,
    no override), sampled with SEED, as the 1-namespace export names them, with their defaults."""
    data = path.read_bytes()
    total, key_bytes, body_bytes = (int.from_bytes(data[at : at + 8], "big") for at in (8, 16, 24))
    key_at = 32 + 4 * (total + 1)
    body_offsets = key_at + key_bytes
    body_at = body_offsets + 4 * (total + 1)
    kinds = body_at + body_bytes

    def u32(at: int) -> int:
        return int.from_bytes(data[at : at + 4], "big")

    picked: list[tuple[str, int]] = []
    for ordinal in random.Random(SEED).sample(range(total), 50 * count):
        body = data[body_at + u32(body_offsets + 4 * ordinal) : body_at + u32(body_offsets + 4 * ordinal + 4)]
        if data[kinds + ordinal] != 2 or body[8] != 2 or len(body) != 24:
            continue
        key = data[key_at + u32(32 + 4 * ordinal) : key_at + u32(36 + 4 * ordinal)]
        local = key[key.index(b"\0") + 1 : -1].decode()
        picked.append((f"primary:{local}", int.from_bytes(body[16:24], "big", signed=True)))
        if len(picked) == count:
            return picked
    raise SystemExit("prepare: too few integer knobs in the corpus sample")


def prepare(out: Path, parts: list[str]) -> None:
    tree = Path.cwd()
    out.mkdir(parents=True, exist_ok=True)
    tools = toolchain()
    manifest: Row = {
        "commit": output(["git", "-C", str(tree), "rev-parse", "HEAD"]),
        "code_trees": {
            d: output(["git", "-C", str(tree), "rev-parse", f"HEAD:{d}"]) for d in ("src", "include", "tests")
        },
        "toolchain": tools,
        "host": host(),
        "binaries": build(tree, out, tools, "5m" in parts),
    }
    print("REPEAT manifest " + json.dumps(manifest), flush=True)
    (out / "manifest.json").write_text(json.dumps(manifest, indent=1))
    phases = out / "bin" / "first_read_phases"
    if "10k" in parts:
        for namespaces in (1, 1000):
            store = out / f"store-{namespaces}ns"
            shutil.rmtree(store, ignore_errors=True)
            print(output([str(phases), "--generate", str(store), str(namespaces), str(KNOBS)]), flush=True)
    if "5m" in parts:
        export = manifest["binaries"]["first_read_export"]["sha256"]
        stamp = out / "store-5m.json"
        if stamp.exists() and json.loads(stamp.read_text()).get("export_sha256") == export:
            print("REPEAT 5m store unchanged: " + stamp.read_text(), flush=True)
        else:
            if sha256(CORPUS) != CORPUS_SHA256:
                raise SystemExit(f"prepare: {CORPUS} is not the pinned r12 corpus")
            varint = out / "corpus-5m-varint.bin"
            subprocess.run(
                [PYTHON, "-I", tree / "docs/perf/one-knob-type-corpus.py", "convert", CORPUS, varint, "--varint"],
                check=True,
            )
            shutil.rmtree(out / "store-5m", ignore_errors=True)
            started = time.monotonic()
            exported = json.loads(
                output([str(out / "bin" / "first_read_export"), str(varint), str(out / "store-5m"), "1"])
            )
            if exported["records"] < 5_000_000:
                raise SystemExit(f"prepare: export holds {exported['records']} records")
            record = {
                "export_sha256": export,
                "corpus_sha256": CORPUS_SHA256,
                "varint_sha256": sha256(varint),
                "export": exported,
                "export_s": round(time.monotonic() - started, 1),
                "keys": corpus_keys(CORPUS, 40),
            }
            varint.unlink()
            stamp.write_text(json.dumps(record))
            print("REPEAT 5m store " + json.dumps(record), flush=True)


def verify(out: Path) -> None:
    core = out / "bin" / "first_read_core"
    manifest = json.loads((out / "manifest.json").read_text())
    keys = [(name, value) for name, value in json.loads((out / "store-5m.json").read_text())["keys"]]
    for name, value in keys:
        sample(core, out / "store-5m", name, value)
    varint, store = out / "corpus-5m-varint.bin", out / "store-5m-1000"
    convert = [PYTHON, "-I", Path.cwd() / "docs/perf/one-knob-type-corpus.py", "convert", CORPUS, varint, "--varint"]
    subprocess.run(convert, check=True)
    shutil.rmtree(store, ignore_errors=True)
    exported = json.loads(output([str(out / "bin" / "first_read_export"), str(varint), str(store), "1000"]))
    varint.unlink()
    side = [(f"side{i}:key{i % 100}", 17) for i in range(1, 1000)]
    for name, value in [*keys, *side]:
        sample(core, store, name, value)
    done = {"commit": manifest["commit"], "export": exported, "values": len(keys) + len(keys) + len(side)}
    print("REPEAT verify " + json.dumps(done), flush=True)


def probe(out: Path) -> None:
    """Starts the publisher on a copy of the 5M store and reads its 40 keys by value while it publishes."""
    store = out / "runs" / "probe"
    shutil.rmtree(store, ignore_errors=True)
    store.parent.mkdir(exist_ok=True)
    subprocess.run(["cp", "-cR", out / "store-5m", store], check=True)
    keys = json.loads((out / "store-5m.json").read_text())["keys"]
    publish = [out / "bin" / "first_read_phases", "--publish-into", store, "primary"]
    agent = subprocess.Popen(publish, stdout=subprocess.PIPE, text=True)
    try:
        if not agent.stdout or agent.stdout.readline().strip() != "publishing":
            raise RuntimeError("the publisher did not start")
        time.sleep(2)
        for name, value in keys:
            sample(out / "bin" / "first_read_core", store, name, value)
    finally:
        agent.kill()
        agent.wait()
        shutil.rmtree(store, ignore_errors=True)
    print(f"REPEAT probe values {len(keys)} read while publishing", flush=True)


def sample(core: Path, store: Path, name: str, expected: int) -> Row:
    result = subprocess.run(
        [core, "--core", store, name, str(expected)], capture_output=True, text=True, timeout=10, check=False
    )
    if result.returncode:
        raise RuntimeError(f"read {name} exit {result.returncode}: {result.stderr[-400:]}")
    return json.loads(result.stdout.strip().splitlines()[-1])


def run(out: Path, cell: str, index: int) -> Row:
    big = cell.startswith("5m")
    publisher = "running" if cell.endswith("running") else "stopped"
    namespaces = 1 if big else int(cell.partition(":")[2])
    if big:
        source = out / "store-5m"
        keys = [(name, value) for name, value in json.loads((out / "store-5m.json").read_text())["keys"]]
    else:
        source = out / f"store-{namespaces}ns"
        keys = [(f"n{i % namespaces}:k{i}", 3 * i + 1) for i in ((j * 7919) % KNOBS for j in range(40))]
    store = out / "runs" / f"{cell.replace(':', '-')}-{index}"
    shutil.rmtree(store, ignore_errors=True)
    store.parent.mkdir(exist_ok=True)
    marks: Row = {"start": time.time(), "load_start": os.getloadavg()[0]}
    subprocess.run(["cp", "-cR", source, store], check=True)
    agent = None
    core = out / "bin" / "first_read_core"
    try:
        if publisher == "running":
            # The 5M store's one namespace is `primary`; the gate's stores publish to `n0`.
            publish = ["--publish-into", store, "primary"] if big else ["--publish", store, str(namespaces)]
            agent = subprocess.Popen(
                [out / "bin" / "first_read_phases", *publish],
                stdout=subprocess.PIPE,
                text=True,
            )
            if not agent.stdout or agent.stdout.readline().strip() != "publishing":
                raise RuntimeError(f"{cell}: the publisher did not start")
        for path in store.rglob("*"):  # resident data
            if path.is_file():
                path.read_bytes()
        marks["setup_s"] = round(time.time() - marks["start"], 3)
        for name, value in keys[:WARMUP]:
            sample(core, store, name, value)
        marks["warmup_s"] = round(time.time() - marks["start"] - marks["setup_s"], 3)
        timed = time.time()
        samples = [sample(core, store, *keys[r % len(keys)]) for r in range(READS)]
        marks["timed_s"] = round(time.time() - timed, 3)
    finally:
        if agent:
            before = resource.getrusage(resource.RUSAGE_CHILDREN)
            agent.kill()
            agent.wait()
            after = resource.getrusage(resource.RUSAGE_CHILDREN)
            marks["publisher_cpu_s"] = round(after.ru_utime + after.ru_stime - before.ru_utime - before.ru_stime, 3)
        shutil.rmtree(store, ignore_errors=True)
    marks["load_end"] = os.getloadavg()[0]
    totals = [s["total_ns"] for s in samples]
    phase_keys = [k for k in samples[0] if k.endswith(("_ns", "_us", "_faults")) and k != "total_ns"]
    slowest = sorted(samples, key=lambda s: -s["total_ns"])
    misses = [s for s in slowest if s["total_ns"] >= BOUND_NS]
    return {
        "cell": cell,
        "index": index,
        "components": samples[0]["components"],
        **summary(totals),
        "marks": marks,
        "phase_medians": {k: int(statistics.median(s[k] for s in samples)) for k in phase_keys},
        "slowest": [{k: v for k, v in s.items() if k != "components"} for s in slowest[: max(SLOWEST, len(misses))]],
        "totals": totals,
    }


def measure(out: Path, cell: str) -> None:
    if cell not in CELLS:
        raise SystemExit(f"measure: cell {cell} is not one of {', '.join(CELLS)}")
    runs = int(os.environ.get("RUNS", "2"))
    manifest = json.loads((out / "manifest.json").read_text())
    print(
        "REPEAT manifest " + json.dumps({**manifest, "measured_on": host(), "repeat": os.environ.get("REPEAT")}),
        flush=True,
    )
    results = []
    for index in range(runs):
        results.append(run(out, cell, index))
        print("REPEAT run " + json.dumps({k: v for k, v in results[-1].items() if k != "totals"}), flush=True)
    stats = [{k: r[k] for k in ("below_1ms", "p50_ns", "p99_ns", "max_ns")} for r in results]
    line = {
        "cell": cell,
        "commit": manifest["commit"],
        "repeat": os.environ.get("REPEAT"),
        "runs": stats,
        "all_200": all(r["below_1ms"] == READS for r in results),
        "aa": [aa(a, b) for a, b in itertools.pairwise(stats)],
    }
    print("REPEAT cell " + json.dumps(line), flush=True)


def report(logs: list[Path]) -> None:
    for log in logs:
        for text in log.read_text().splitlines():
            if text.startswith("REPEAT cell "):
                cell = json.loads(text[len("REPEAT cell ") :])
                runs = "; ".join(
                    f"{r['below_1ms']}/200 {r['p50_ns'] / 1000:.0f}/{r['p99_ns'] / 1000:.0f}/{r['max_ns'] / 1000:.0f}"
                    for r in cell["runs"]
                )
                diffs = "; ".join(f"{d['p50_ns_diff'] / 1000:+.0f}/{d['p99_ns_diff'] / 1000:+.0f}" for d in cell["aa"])
                print(f"| {cell['cell']} | {log.stem} | {runs} | {diffs} |")


def main() -> None:
    command = sys.argv[1] if len(sys.argv) > 1 else ""
    if command == "selftest":
        selftest()
    elif command == "prepare" and len(sys.argv) > 3 and set(sys.argv[3:]) <= {"10k", "5m"}:
        prepare(Path(sys.argv[2]).resolve(), sys.argv[3:])
    elif command == "verify" and len(sys.argv) == 3:
        verify(Path(sys.argv[2]).resolve())
    elif command == "probe" and len(sys.argv) == 3:
        probe(Path(sys.argv[2]).resolve())
    elif command == "measure" and len(sys.argv) == 4:
        measure(Path(sys.argv[2]).resolve(), sys.argv[3])
    elif command == "report":
        report([Path(p) for p in sys.argv[2:]])
    else:
        raise SystemExit(__doc__)


if __name__ == "__main__":
    main()

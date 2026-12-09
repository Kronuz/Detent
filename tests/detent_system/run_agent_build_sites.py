"""R1 (agent-no-tree-builds C2): detent-agent builds only at its listed sites, checked by value.

`run_relay_pages.py`'s cohort: one namespace, a direct (records) agent beside a relayed (pages)
one, on its widened history. After each phase the test reads each agent's build-sites line
(docs/design/agent-no-tree-builds.md D2) and checks its counts and D2's invariant: the bytes hashed
to build equal the build sites' sum (`records_delta`, `records_full_copy`, `compaction`), and the
verifying sites (`pages_full_copy`, `pages_delta`) hash nothing to build. Phases: cold boot, a
clustered rewrite while the relay is paused (a pages delta), scattered updates, a compaction phase
at a 1 s interval, and a restart at the 60 s default, where only the start's check can compact.
"""

from __future__ import annotations

import argparse
import asyncio
import json
import os
import random
import re
import signal
import ssl
import time
from dataclasses import dataclass
from pathlib import Path

from authority import Authority
from managed import ManagedCohort
from run_relay_pages import (
    Reported,
    check,
    health,
    phase,
    rewrite,
    seed,
    survive_stopped_children,
    widen,
)
from runtime import Actors, Evidence
from writers import Writers

LINE = re.compile(
    rb"builds since start: (\d+) bytes hashed to build; ([^;\n]*); "
    rb"(\d+) plans, (\d+) unchanged, (\d+) failed; (\d+) tables \((\d+) bytes\)"
)
SITE = re.compile(rb"(\w+) (\d+) \((\d+) bytes\)")
BUILD_SITES = ("records_delta", "records_full_copy", "compaction")
VERIFYING_SITES = ("pages_full_copy", "pages_delta")
SETTLE_S = 15.0


@dataclass(frozen=True)
class Builds:
    """One build-sites line: the process-wide build bytes, each site's (count, bytes), the jobs'
    outcomes, the tables."""

    built: int
    sites: dict[str, tuple[int, int]]
    plans: int
    unchanged: int
    failed: int
    tables: int
    table_bytes: int

    def count(self, site: str) -> int:
        return self.sites[site][0]

    def bytes(self, site: str) -> int:
        return self.sites[site][1]

    def holds(self) -> bool:
        """D2's invariant; each job counts one site and one outcome."""
        return (
            self.built == sum(self.bytes(site) for site in BUILD_SITES)
            and all(self.bytes(site) == 0 for site in VERIFYING_SITES)
            and self.plans + self.unchanged + self.failed
            == sum(count for count, _ in self.sites.values())
        )

    def __str__(self) -> str:
        sites = ", ".join(
            f"{site} {n} ({b} bytes)" for site, (n, b) in self.sites.items()
        )
        return (
            f"built {self.built}; {sites}; {self.plans} plans, {self.unchanged} unchanged, "
            f"{self.failed} failed; {self.tables} tables ({self.table_bytes} bytes)"
        )


class Logs:
    """Each agent's output, by cohort label, from its current process's start."""

    def __init__(self) -> None:
        self.text: dict[str, bytearray] = {}
        self.since: dict[str, int] = {}

    def observer(self, label: str):
        def observe(index: int, payload: bytes) -> None:
            self.text.setdefault(f"{label}{index}", bytearray()).extend(payload)

        return observe

    def restarted(self, agent: str) -> None:
        """Lines before this point belong to the previous process."""
        self.since[agent] = len(self.text.get(agent, b""))

    def builds(self, agent: str) -> Builds | None:
        text = bytes(self.text.get(agent, b""))[self.since.get(agent, 0) :]
        found = LINE.findall(text)
        if not found:
            return None
        built, sites, plans, unchanged, failed, tables, table_bytes = found[-1]
        parsed = {
            name.decode(): (int(count), int(size))
            for name, count, size in SITE.findall(sites)
        }
        missing = set(BUILD_SITES + VERIFYING_SITES) - parsed.keys()
        if missing:
            raise RuntimeError(f"{agent}: build-sites line lacks {sorted(missing)}")
        return Builds(
            int(built),
            parsed,
            int(plans),
            int(unchanged),
            int(failed),
            int(tables),
            int(table_bytes),
        )

    async def expect(self, agent: str, what: str, predicate) -> Builds:
        """Waits up to SETTLE_S for the agent's latest line to satisfy `predicate` and D2's invariant
        (the line follows the diagnostic a poll later), then fails with the last line."""
        deadline = time.monotonic() + SETTLE_S
        while True:
            builds = self.builds(agent)
            if builds is not None and builds.holds() and predicate(builds):
                print(f"{agent} {what}: {builds}", flush=True)
                return builds
            if time.monotonic() >= deadline:
                failed = (
                    "no line"
                    if builds is None
                    else ", ".join(
                        name
                        for name, ok in (
                            ("D2 invariant", builds.holds()),
                            ("phase counts", predicate(builds)),
                        )
                        if not ok
                    )
                )
                raise RuntimeError(f"{agent} {what} ({failed}): {builds}")
            await asyncio.sleep(0.1)


def compaction_interval(cohort: ManagedCohort, milliseconds: int) -> None:
    """The agent reads its managed source file at start; `restart_agent` reuses it."""
    path = cohort.source_paths[0]
    source = json.loads(path.read_text())
    source["compaction_interval_ms"] = milliseconds
    path.write_text(json.dumps(source))


async def run(arguments: argparse.Namespace) -> None:
    output = arguments.output.resolve()
    output.mkdir(parents=True, mode=0o700, exist_ok=False)
    evidence = Evidence(output / "events.jsonl", 64 * 1024 * 1024)
    certificates = arguments.certificates.resolve()
    context = ssl.create_default_context(cafile=str(certificates / "ca.pem"))
    logs = Logs()
    rng = random.Random(arguments.seed)
    async with Actors(evidence, 30) as actors, Reported():
        authority = Authority(
            arguments.binary.resolve(), certificates, output, actors, 1
        )
        widen(output)
        await authority.start()
        writers = Writers(authority, arguments.records, 1, 1)
        await seed(writers)
        cohorts = {}
        for label, relay in (
            ("direct-", None),
            ("relayed-", arguments.relays.resolve()),
        ):
            directory = output / label.rstrip("-")
            directory.mkdir(mode=0o700)
            cohorts[label] = ManagedCohort(
                authority,
                actors,
                directory,
                arguments.agents.resolve(),
                arguments.local_oracle.resolve(),
                certificates,
                1,
                1,
                relay=relay,
                relay_count=1,
                source_timeout_ms=60000,
                selection_timeout=120,
                label=label,
                observe=logs.observer(label),
            )
        direct, relayed = cohorts["direct-"], cohorts["relayed-"]

        # Cold boot: the relayed agent verifies one page transfer; the direct one builds from records.
        await direct.start()
        await direct.verify(writers)
        await relayed.start()
        await relayed.verify(writers)
        boot = await logs.expect(
            "relayed-0",
            "boot",
            lambda b: (
                b.count("pages_full_copy") == 1
                and b.count("records_full_copy") == 0
                and b.count("records_delta") == 0
                and b.built == 0
                and b.tables > 0
            ),
        )
        await logs.expect(
            "direct-0",
            "boot",
            lambda b: (
                b.count("records_full_copy") == 1
                and b.bytes("records_full_copy") > 0
                and b.count("pages_full_copy") == 0
            ),
        )

        # A clustered rewrite while the relay is paused reaches the relayed agent as one pages delta.
        # It runs from the cold boot's position: the relay's page window holds the full copy there,
        # and a base the window lacks gets records (the relay builds a head only for a large delta).
        clustered = [i for i in range(arguments.records) if str(i)[0] in "12345"]
        relay_pages = health(context, authority.address, relayed.relay_ports[0])[
            "mirror"
        ]["pages"]
        os.kill(relayed.relays[0].process.pid, signal.SIGSTOP)
        try:
            began = time.monotonic()
            await rewrite(writers, clustered)
            await direct.wait_selected(direct.positions(writers))
            phase(began, "clustered rewrite selected by the direct agent")
        finally:
            os.kill(relayed.relays[0].process.pid, signal.SIGCONT)
        await relayed.verify(writers)
        after = health(context, authority.address, relayed.relay_ports[0])["mirror"][
            "pages"
        ]
        check(
            after["deltas"] == relay_pages["deltas"] + 1,
            f"the relay did not send the delta as pages: {relay_pages} then {after}",
        )
        delta = await logs.expect(
            "relayed-0",
            "pages delta",
            lambda b: (
                b.count("pages_delta") == 1
                and b.count("records_delta") == boot.count("records_delta")
            ),
        )

        # Scattered updates: records deltas on both arms, each building the changed paths (B1).
        ordinals = rng.sample(range(arguments.records), 200)
        for offset in range(0, len(ordinals), 10):
            await rewrite(writers, ordinals[offset : offset + 10])
        await direct.verify(writers)
        await relayed.verify(writers)
        for agent in ("direct-0", "relayed-0"):
            await logs.expect(
                agent,
                "scattered updates",
                lambda b: b.count("records_delta") > 0 and b.bytes("records_delta") > 0,
            )
        steady = logs.builds("relayed-0")
        check(
            steady is not None and steady.tables > delta.tables,
            f"no table per publication: {steady}",
        )

        # Compaction, the only phase at 1 s: scattered updates until a compaction is counted (B4).
        compaction_interval(relayed, 1000)
        logs.restarted("relayed-0")
        await relayed.restart_agent(0)
        await relayed.verify(writers)
        deadline = time.monotonic() + arguments.compaction_timeout
        while True:
            await rewrite(writers, rng.sample(range(arguments.records), 2000))
            await relayed.verify(writers)
            builds = logs.builds("relayed-0")
            if builds is not None and builds.count("compaction") > 0:
                break
            check(time.monotonic() < deadline, f"no compaction counted: {builds}")
        await logs.expect(
            "relayed-0",
            "compaction",
            lambda b: b.count("compaction") > 0 and b.bytes("compaction") > 0,
        )

        # Restart at the 60 s default: only the start's check (one namespace) can compact.
        compaction_interval(relayed, 60000)
        logs.restarted("relayed-0")
        await relayed.restart_agent(0)
        await relayed.verify(writers)
        await asyncio.sleep(arguments.restart_settle)
        restart = await logs.expect(
            "relayed-0",
            "restart",
            lambda b: (
                all(
                    b.count(site) == 0
                    for site in ("records_delta", "records_full_copy")
                )
                and all(b.count(site) == 0 for site in VERIFYING_SITES)
                and b.count("compaction") <= 1
            ),
        )
        evidence.record("restart", builds=str(restart))
        await relayed.close()
        await direct.close()
    print("agent build sites: ok", flush=True)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, required=True, help="detent-authority")
    parser.add_argument("--agents", type=Path, required=True, help="detent-agent")
    parser.add_argument("--relays", type=Path, required=True, help="detent-relay")
    parser.add_argument("--local-oracle", type=Path, required=True)
    parser.add_argument("--certificates", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--records", type=int, default=50000)
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--compaction-timeout", type=float, default=90.0)
    parser.add_argument("--restart-settle", type=float, default=3.0)
    arguments = parser.parse_args()
    if not 1000 <= arguments.records <= 500000:
        raise SystemExit("records must be 1,000 to 500,000")
    survive_stopped_children()
    try:
        asyncio.run(run(arguments))
    except Exception as error:
        print(f"FAIL agent build sites: {error}", flush=True)
        raise SystemExit(1) from error


if __name__ == "__main__":
    main()

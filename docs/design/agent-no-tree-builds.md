> Status: DRAFT (2026-12-08). Release item R1 (PLAN.md D193): what detent-agent builds from fetched data on the release workload, what each costs, and the change that removes it or the reason it stays. Quest: agent-no-tree-builds, task T1. Code read and measured at `Detent:b6368ffd` (main).

# detent-agent builds no trees: the inventory

PENDING: the summary, from the probe jobs.

## The workload

last-mile-reads' A1 (`docs/design/last-mile-reads.md`) defines the release workload and has not landed. Until it does, this inventory assumes:

| Part | Assumed | Why |
| --- | --- | --- |
| Store | 1,000,000 keys in 4 namespaces (`load0`..`load3`), the capacity fixture `1000000-main` | The scale target is 1M knobs (`docs/SCALE_TARGETS.md`); the fixture is the one warm-relay-agent-boot measured |
| Topology | Authority (3 voters) -> one mirror relay -> one agent, the agent opened with `"pages":true` | Relays are the build tier (dense-distribution D7, PLAN.md D160); this is what `test_system_relay_pages` and `docs/perf/warm-relay-agent-boot.md` run |
| Relay-less arm | The agent on the authority (records), priced beside it | A supported deployment; D160 keeps the authority page-free, so this arm builds |
| Events | Cold boot; steady 1- and 10-key transactions from every producer; one clustered rewrite while the relay is paused (100K store); agent restart | Cold, warm update, rare bulk change, restart: every path the coordinator takes (`src/detent_delivery/coordinator.cc:425-548`) |
| Host | Intel Core i9-9980HK, 8 cores, 32 GiB, macOS 15, x86_64 release build | The campaign's measurement host |

If last-mile-reads defines another workload, the probes rerun on it (Checks, below).

## How it was measured

One harness, `probe.py` with `row.sh` and `attrib.py`, run as `campaign job submit --commit main --level strict` jobs of at most 10 minutes. It clones the fixture's voters, starts the cohort through `tests/detent_system` (`ManagedCohort`, compaction at its 60 s default), and runs the phases in order. Each phase runs macOS `sample` on the agent at 1 ms and records the agent's CPU (`ps`), peak RSS (every 0.25 s), the store's files and bytes, and the agent's own counters from its log ("hashed N bytes: B to build, C to check", page transfers, files and device flushes). `attrib.py` counts, per pattern, the samples whose stack holds that frame (its outermost occurrence): one sample is one millisecond of one thread, so a build's samples are its thread time.

PENDING: job ids.

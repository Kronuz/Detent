# agent-no-tree-builds: journal

State: waiting on jobs 261208-092922-c40a38 261208-092922-a4187a
Quest: .campaign/detent/quests/agent-no-tree-builds.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

T1 (design) done: docs/design/agent-no-tree-builds.md holds B1-B7 with P1-P3 and both smokes folded
in (no PENDING), D1-D7, C1-C4, Q1-Q2 ruled. Every build stays (D194, D195): none is avoidable, so
no code removes one. Probe harness in .scratch/agent-no-tree-builds/ (probe.py, row.sh, attrib.py
pinned by the jobs; read/ holds the readers who.py, site.py, under.py used on the samples).

## Next

1. Design review of the inventory (lens design), then the lead widens the file set for D2-C3.
2. D2's per-site counters (coordinator diagnostic, agent log line), C2's system test and its
   `--fails-without` mutant (A2, A3), C3's exclusive A/B with an A/A (A4).

## Messages

- Lead (Q1, Q2 rulings): recorded as PLAN.md D194 (B1 stays) and D195 (direct arm stays, B2
  listed); cited in the doc's D3, D4, inventory verdicts and "Questions ruled". A2's avoidable set
  is what the inventory shows after the 1M probes; none so far, so A2 reads the listed builds.

## Blocked on

Lead: A2-A4 need code outside the file set (docs/design/agent-no-tree-builds.md only). D2 and C2
name src/detent_delivery/coordinator.cc, include/detent_delivery/coordinator.hh (the diagnostic),
src/detent_agent/managed_host.cc (the log line) and a new test under tests/detent_system (plus
its CMakeLists.txt). Recommendation: accept the design, widen to those files, and continue as
the doc's First steps; the counters change no byte on disk or on the wire.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | `docs/design/agent-no-tree-builds.md`; jobs 261208-074440-ae7065, 261208-074453-a81dab (light smokes), 261208-074457-077091 (P1), 261208-074501-69b46e (P2), 261208-074505-ffc2ca (P3), all exit 0 at `Detent:b6368ffd` |
| A2 | Pending: no build is avoidable (D194, D195); D2's counter and C2's test wait on the file set |
| A3 | Pending: C2 (same) |
| A4 | Pending: C3's exclusive A/B (same) |

Read whole (summary.json, attrib.txt, events.jsonl, each phase's sample through read/site.py):
P1's steady 45.5 MB jump in "to build" is B1 (1,309 ms under PagedDeltaPlanBuilder::Work::step,
compaction 5 ms); restart's ~300 KB "to build" is B4 (first compaction check due at start,
coordinator.cc:189), run before `sample` attached. P3's 25,000-key bulk rewrote all of load0 and
came as a pages full copy after one delivery failure while the relay was SIGSTOPped (expected);
no probe took `receive_delta`.

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- Hash-line readings are running totals printed only when a publication's sync shape changes;
  the doc quotes them as lower bounds and uses the samples as the per-phase measure.
- B3's pages-delta receive is left unmeasured for R1 (C4 reruns with a partial bulk): it is not a
  build, and D3's saving is bounded without it (660 ms a minute at 1M, an upper bound).

## Hunt row suggestions (not R1 work)

1. Publication file work is 94% of the agent's busy samples at 1M steady (linkat, unlinkat,
   F_FULLFSYNC, fsync; P1): last-mile-reads or the durability quests.
2. The store grows from 67 files, 24.8 MB to 685 files, 44.8 MB after one minute of 1M steady
   updates (P1): does compaction (one namespace a minute) keep up?
3. The first compaction check is due at start, so every restart compacts one namespace at once.
4. The direct arm logs "managed local store ready, 0 namespaces selected" before selecting (P2).

- Release workload, until last-mile-reads' A1 lands: the capacity fixture `1000000-main` (1M keys,
  4 namespaces), authority -> mirror relay (pages) -> one agent, steady 1- and 10-key
  transactions; the relay-less arm (agent on the authority, records) priced beside it.
- The probe harness lives in the worktree's .scratch (outside the quest's file set, a doc only);
  jobs name it by absolute path, so their identity holds its bytes.

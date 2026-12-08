# agent-no-tree-builds: journal

State: ready for review
Quest: .campaign/detent/quests/agent-no-tree-builds.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

T1 (design) done: docs/design/agent-no-tree-builds.md holds B1-B7 with P1-P3 and both smokes folded
in (no PENDING), D1-D7, C1-C4, Q1-Q2 ruled. Every build stays (D194, D195): none is avoidable, so
no code removes one. Probe harness in .scratch/agent-no-tree-builds/ (probe.py, row.sh, attrib.py
pinned by the jobs; read/ holds the readers who.py, site.py, under.py used on the samples).

Design review r1 (CHANGES, F1-F4, N1-N6) folded into the doc, fix round 1 of 2; branch merged
with main (338c3037). F1's S1000 number from ae167a (strict, read whole): the table step is
478.6 us at 1,000 entries (147,840 bytes), 3.09 us at 4, 49.6 ms at 100,000; in B8's row and D8.
Listing D2/C2's files corrected C2: system tests drive real processes in Python, so the test is
run_agent_build_sites.py + test_agent_build_sites.sh, not a .cc; `CoordinatorAccess` is
in-process, and managed cohorts disable compaction (managed.py:208), so C2 sets 1,000 ms and
checks restart by D2's invariant; the site counts get a log line of their own on change.

## Next

1. The design reviewer re-reads r1's fixes; then the lead widens the file set (Blocked on).
2. D2's per-site counters (coordinator diagnostic, agent log line), C2's system test and its
   `--fails-without` mutant (A2, A3), C3's exclusive A/B with an A/A (A4).

## Messages

- Lead, design review r1 CHANGES (.campaign/detent/reviews/agent-no-tree-builds-design.md):
  F1 B8 row (the `selected` table) and D8 (stays: names this agent's generations), D1 lists the
  structures outside `count_build_hash` with reasons, S1000 bench job ae167a; F2 C2's restart
  expects B4 (forced via `CoordinatorAccess::request_compaction`: compaction 1, bytes equal),
  Q3 records the B4-at-restart ruling; F3 D2's invariant (built bytes = build sites' sum,
  verifying sites 0), C2 adds the direct-arm boot and a partial rewrite for `pages_delta`, a
  second mutant composing outside the sites; F4 B1 is ~26% of the agent's CPU and 2.2% of a core,
  syscall samples labelled wall time. Nits N1-N3, N5, N6 fixed in the doc; N4 in B4's row and Q3.

- Lead (Q1, Q2 rulings): recorded as PLAN.md D194 (B1 stays) and D195 (direct arm stays, B2
  listed); cited in the doc's D3, D4, inventory verdicts and "Questions ruled". A2's avoidable set
  is what the inventory shows after the 1M probes; none so far, so A2 reads the listed builds.

## Blocked on

Lead: A2-A4 need code outside the file set (docs/design/agent-no-tree-builds.md only). D2 and C2
need exactly:
- include/detent_delivery/coordinator.hh, src/detent_delivery/coordinator.cc (site counts, bytes,
  the copied table count)
- include/detent_local/agent_store.hh, src/detent_local/agent_store.cc (B8's count at
  `encode_table`'s caller; store_table.cc stays unchanged)
- src/detent_agent/managed_host.cc (the build-sites log line)
- tests/detent_system/run_agent_build_sites.py, tests/detent_system/test_agent_build_sites.sh
  (new), tests/detent_system/CMakeLists.txt (registration)
- tests/detent_system/mutants/agent-relay-boot-records.patch,
  tests/detent_system/mutants/agent-build-outside-sites.patch (new, the two mutants)
C3 adds .scratch only. Recommendation: accept the design, widen to those files, continue as the
doc's First steps; the counters change no byte on disk or on the wire.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | `docs/design/agent-no-tree-builds.md`; jobs 261208-093804-ae167a (B8 table step at 4..100,000 entries, strict, exit 0 at `Detent:338c3037`), 261208-074440-ae7065, 261208-074453-a81dab (light smokes), 261208-074457-077091 (P1), 261208-074501-69b46e (P2), 261208-074505-ffc2ca (P3), those five exit 0 at `Detent:b6368ffd` |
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

- B8 at S1000 stays in R1 (D8) and goes to the hunt list: 0.48% of a core at 10/s, but a fifth
  of B1's per-transaction cost at 1M and 148 KB rewritten per update.
- C2's restart: no deterministic force from a process test; expected `compaction` 0 or 1 with
  build bytes equal to compaction's (F2's first form), plus a 1,000 ms compaction phase that must
  count one.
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
5. B8 (D8): the `selected` table is re-encoded whole per publication, 478.6 us and 147,840 bytes
   written at S1000 per one-knob update (ae167a): an incremental table reusing unchanged pages.

- Release workload, until last-mile-reads' A1 lands: the capacity fixture `1000000-main` (1M keys,
  4 namespaces), authority -> mirror relay (pages) -> one agent, steady 1- and 10-key
  transactions; the relay-less arm (agent on the authority, records) priced beside it.
- The probe harness lives in the worktree's .scratch (outside the quest's file set, a doc only);
  jobs name it by absolute path, so their identity holds its bytes.

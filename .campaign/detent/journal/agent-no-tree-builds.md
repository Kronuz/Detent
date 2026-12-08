# agent-no-tree-builds: journal

State: ready for review (round 5: correctness r1 F1-F3 at Detent:e49cf175)
Quest: .campaign/detent/quests/agent-no-tree-builds.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Design: B1-B9, D1-D9, C1-C4, Q1-Q3 in docs/design/agent-no-tree-builds.md. Review r1 (F1-F4) and
r2 (F5, F6, N7-N9; no third review) folded. B9 (records full copy at the base's own cursor:
encodes the namespace, then discards it as unchanged) is the one avoidable build: D9 compares
through StateCursor before encoding. Probe harness in .scratch/agent-no-tree-builds/.

Code so far: C2's test (tests/detent_system/run_agent_build_sites.py, test_agent_build_sites.sh,
registered DISABLED in tests/detent_system/CMakeLists.txt until D2's line exists), written against
D2's pinned log line. Mutant 1 is the existing forcing/relay-root-forced.patch (no new file).

Round 3 (lead widened the set, 2026-12-08): D9 and B8 built at Detent:3e29ac3b.
- D9: `PagedSnapshotPlanBuilder` over a `ValidatedSnapshot` at the base's own cursor (not a
  repair) checks profile and counts, then `compare()` walks the base's `StateCursor` beside a new
  `StateCursor(shared_ptr<const ValidatedSnapshot>)` row by row under the budget; equal returns
  unchanged with the proof bound to the base and the name it would build; any difference throws
  as before. Nothing is encoded or validated.
- C2b in test_paged_snapshot_plan.cc, by value: `built_hash_counts()` page+pack bytes unchanged
  across the unchanged plan; > 0 across the forward plan and each repair; an override-only
  difference ("beta" -> "betz") refused.
- B8: `SyncCounters::tables`, `table_bytes`, counted at agent_store.cc's table write; the same
  test checks one table per publication, `table_bytes` == size of `selected`, total = startup + 1,
  and +1 after the forward publication.
- Mutant: local branch `mutant/agent-no-tree-builds-d9-r4` (Detent:fdda799e) = Detent:d358be97
  with paged_snapshot_plan.{hh,cc} at main's encode-first order (round 3's was Detent:7dfb2da8).

Round 4 (lead, 2026-12-08: http-client-adoption landed, coordinator.{hh,cc} in the set): main
merged (Detent:69ebd12a, no conflict). D2 at Detent:f4c522aa: `build(site, work)` takes the site
as a `BuildStatus` member at each of the five submissions; the worker takes
`hash_stats().built_bytes()` before and after the job into `BuildResult::built_bytes`; the owner
counts site count, bytes and outcome after `settle` (which returns or throws only once the job is
ready), a throw as `failed`. `CoordinatorStatus::builds`. managed_host.cc logs D2's line when the
tuple (builds, built bytes, tables, table bytes) changes and no worker job is pending. C2 enabled;
it and test_paged_snapshot_plan print `FAIL <what>` on a failed check. Mutant 2 at Detent:d358be97
packs one page inside the pages full-copy job.

Round 5 (correctness review r1 CHANGES at Detent:368bb1cf, .campaign/detent/reviews/
agent-no-tree-builds-correctness.md): Detent:e49cf175.
- F1 (blocking): mutant 2 packs its page in the pages-delta job (coordinator.cc's
  PagedTransferPlanBuilder lambda), not the pages full copy: the relay boot's `built == 0` masked
  the invariant. The pages-delta phase checks counts only, so D2's invariant is the one check
  that fails. `Logs.expect` names the failing check in its FAIL line: `(D2 invariant)` or
  `(phase counts)`.
- F2: `holds()` also checks plans + unchanged + failed == the sites' counts summed.
- F3: `tables`/`table_bytes` counted after `replace` (the rename), before its primitive.
- C3: fixture `1000000-main` is authority storage format 1, refused since main's format bump
  (both arms failed). seed.sh/seed.py (docs/measurements/dense-sync-stack-20261118/seed.py with
  `src/detent-authority`) seed .scratch/agent-no-tree-builds/fixtures/1000000 in a job at head;
  ab.sh reads fixtures/ beside itself.

## Next

0. Read whole (grep FAIL): suite 261208-144103-868ba7 (pins 261208-144103-b53a9b passed);
   C2 261208-144111-72d898 (A2, A3); its fails-without 261208-144112-5639cf (relay-root-forced,
   A2) and 261208-144114-583d89 (agent-build-outside-sites, A3); C2b 261208-144123-653272 and
   its fails-without 261208-144126-c9552c at mutant Detent:fdda799e (A2); A1's reruns
   261208-144134-d92b47, -144137-db395b, -144140-ec6ac8, -144144-bc586d, -144147-af07d5,
   -144150-778bab; CI attribution 261208-144159-641091 (head) and 261208-144207-581867 (main),
   test_authority_frames_service x100 each. CI at Detent:368bb1cf (pushed).
1. Paste `campaign brief`'s evidence table into Evidence.
2. C3 (A4), exclusive, 1M relay, steady 60 s, 3 runs each, no sampler, convergence taken before
   the phase stops (.scratch/agent-no-tree-builds/ab.sh, ab_probe.py = probe.py with those two
   changes): 261208-144331-6c37fc (main), 261208-144338-9bb206 (head), 261208-144347-b35b46 (main
   again, the A/A, after both). Compare agent CPU, peak RSS, converge_after_writes_s, store bytes
   and page-transfer bytes per phase; write the table into the doc's C3.

## Messages

- Lead, design review r2 CHANGES (F5, F6; N7-N9), fix round 2 of 2: F5 B5 split by frame (pages
  only); B9 row (records full copy at own cursor, B2's cost by code from P2, no probe took it),
  ruled avoidable (D9: StateEquivalence over a StateCursor on the snapshot before encoding); D2
  attributes each build() job's bytes to the site fixed at submission, outcomes counted beside,
  exact by the single worker (managed_host.cc:175). F6: only C2's compaction phase runs at 1 s;
  the restart rewrites managed.json to 60,000 first. N7 sum over the three build sites, tables
  separate; N8 skipped (optional; the invariant plus mutant 2 cover a duplicated build outside
  B2's job); N9 C2 reuses run_relay_pages.py's widen. Code: C2's test, wrapper, registration.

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

Nothing. Outside the set, for the lead: docs/mechanisms/sync-groups.md describes SyncCounters'
fields and does not yet name `tables`/`table_bytes`.

CI at Detent:125530fa (run 48133838081): two failures, neither this quest's. bindings-macos-15:
"not acquired by Runner of type hosted" (main's run 48133001544 failed the same way). macos-arm64:
test_authority_frames_service, `frames service invariant at 309` (the first `next` answered
neither 200 nor 204); the quest touches no authority or session code, and the test is the known
flake of the dropped quest frames-session-busy-flake (journal authority-restart-wake:130). Jobs
261208-144207-581867 (main) and 261208-144159-641091 (head) run it 100 times each.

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
| A2 | D9 (B9 avoidable, now gone): 261208-104417-bf45f2 (test_local_paged_snapshot_plan at head: 0 build bytes unchanged, > 0 forward and repair); 261208-104415-5ecadf (fails-without at mutant/agent-no-tree-builds-d9, Detent:7dfb2da8). D2's counter and C2 wait on coordinator.{cc,hh} |
| A3 | Pending: C2 (same) |
| A4 | Pending: C3's exclusive A/B (same) |

Job 261208-104135-5616fa (light, exit 0 at 3e29ac3b, read whole): iterate build; snapshot-plan,
state-equivalence, publication-artifacts, store-startup tests 4/4 passed; no warning from the
changed files.

Job 261208-103131-01d5fb (light, exit 0 at 7f548e82, read whole): the tree configures, C2's
test is registered (#238) and disabled with a 420 s timeout, and the runner imports.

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
  build bytes equal to compaction's (F2's first form), at the 60 s default (F6), after a 1,000 ms
  compaction phase that must count one.
- B9's cost is given by code identity with B2 (P2's encoder and validator) rather than a new
  strict job: no probe took the path, and D9 removes it; C2b measures its bytes (0 against B2's).
- B8's count goes in SyncCounters rather than a new AgentStore accessor: the counters already
  flow store -> DiskStore -> coordinator status -> agent log, so no coordinator change is needed.
- D9's walk sits in `PagedSnapshotPlanBuilder::compare`, not `StateEquivalence`: that class
  compares state commitments, which a snapshot's rows do not carry (computing one hashes the
  namespace, D9's rejected alternative), and state_equivalence.{hh,cc} are outside the set. The
  proof is minted by the builder (a friend of `StateEquivalenceProof`), its target the derived
  name with no checksum, as `PagedPlanState::derive` names a plan before its root.
- D9 rejects a different profile or row count before walking; a copy out of key order differs
  from the base at its first misplaced row, so the encoder's order check is not lost.
- B8's check rides test_paged_snapshot_plan.cc (in the set; it publishes three times through a
  DiskStore) rather than a new agent-store test.
- The D9 mutant is a local branch built with plumbing (head plus main's two plan files), not a
  patch file: tests/detent_local/mutants/ is outside the set.
- C2 uses one namespace (run_relay_pages.py's cohort), so boot counts are 1, not 4.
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

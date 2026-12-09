# agent-no-tree-builds: journal

State: ready to land; every criterion has evidence at its head.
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

Round 6 (read round 5 whole, 2026-12-08): Detent:013bfdfe.
- Read whole at Detent:3da2befa: C2 0faba5 passed; C2b f868ed passed; F1 1080bc FAIL line
  `relayed-0 pages delta (D2 invariant)` (pages_delta 4133 bytes; phase counts held): F1
  confirmed; relay-root-forced 3ea8ae `relayed-0 boot (phase counts)`; pins 3afaeb 0 mismatches;
  B8 1b0cde S1000 435.78 us, 147,840 bytes. Reviewer probes f69fba / 31281d: outcome columns
  identical on all 124 lines (built 0 at head, 1 at the D9 mutant); `mutant2 snippet built 4133
  bytes, no throw`. Frames flake: 641091 (head) and 581867 (main) 100/100 each.
- False passes: P1 03d0b0, P2 c32b77, P3 1000af and the smokes 0c6d12, e9a654 (and d92b47, db395b
  at 368bb1cf) all exited 0 with `every authority member exited, codes [1, 1, 1]`: the
  capacity-trials fixtures are storage format 1, and row.sh piped the probe into grep | tee
  without pipefail. None is evidence.
- C3's timeout was not cost: arm A 83bae3 never started a run. ab_probe.py cloned state-N but not
  state-N.history (format 2 keeps the history table beside the state), so authority-0 refused
  the copy ("the history table is missing") and the probe waited out its 600 s election retry.
  The arm's own estimate holds: P1 077091 (sampled, 1M relay) ran 143 s.
- Harness (worktree .scratch, not committed): probe.py and ab_probe.py clone state-N.history
  too and stop at the first exited authority; row.sh, ab.sh and seed.sh run with pipefail; row.sh
  reads fixtures/ beside itself; scenario-100000.json seeds the 100K fixture.
- Suite 45ebb7 (exit 8): test_authority_service (test_service.cc:381) and
  test_authority_transport_peers_completion (test_transport_peers.cc:246) are main's macOS native
  counts after the completion pin bump (Detent:7532da52; quest macos-native-counts fixes them);
  test_authority_restart_wake's stop bound (657 ms stop, 457 ms blocks: `stop_ms - block_ms >=
  200`) is load-timed and failed on last-mile-reads too (261208-141829-f50551). The quest touches
  no authority code; the main job below shows them there.
- CI 48182789898 at Detent:2a86693d: macos-arm64 fails the same two native-count tests (main's).
  linux-tsan and linux-asan-ubsan fail C2: `the relay did not send the delta as pages`. The
  artifacts' events show the relayed agent took the clustered rewrite as records_delta 12: the
  relay answers pages only from a base its window holds and builds a head only when a delta's
  records could lose (`NamespaceRelay::Impl::delta`), so after the scattered updates the agent's
  base (position 33) was never built on sanitizer timing. Fix: the clustered rewrite runs right
  after the boot, from the full copy's position (run_relay_pages.py's order, which passes under
  both sanitizers in the same run); the check names the relay's counts. Same predicates; the
  pages-delta phase now requires records_delta equal to the boot's (0).

## Next

0. Head is Detent:d7b78572 (journal Detent:6805bdbe): origin/main merged (Detent:07cc2307,
   macos-native-counts' two authority test files; no conflict). Cancelled as superseded: P2
   192210-8c2685 (running at f59dff0a) and the 100K re-seed 192411-3dc9f0 (it would rewrite the
   fixture the smokes read). `campaign job rerun` at the merged head (all 261208-): suite
   204242-0ff774, B8 204245-c0c78b, smokes 204246-264859 and 215647-3288c9 (the direct one rerun after a slot race), P1 204248-22418d,
   P2 204249-cc903f, P3 204250-ce5d34. Reused at this code (the merge changes nothing they
   build): pins 192409-7ce621, C2 192408-b88517, C2b 192409-93f37b. The two mutants were not
   resubmitted: the tool rules a1dbad and ba5bc3 still hold (the code they revert is
   unchanged). C3's A/B stands as cost evidence, not rerun.
1. Read each whole (grep FAIL): suite, pins, C2, C2b, B8, smokes, P1-P3, both mutants.
2. Refresh the doc's B1 and B4 cost cells from the merged head's P1-P3 build-sites lines (exact
   bytes per site; the B1 row still quotes the hash line's lower bound, 48,182,236, from a
   format-1 run) and write C3's table (step 2 of the old Next) into the doc and the Result.
3. Push once the code jobs pass.

## Messages

- msg-1 (lead: P1 261208-192205-2c89e2's build line, records_delta and compaction in steady
  relay). Answered; every build in it is a listed row with its reason, A1 holds, no code change.
  - Which agent: agent-0, the only detent-agent in P1. Relay mode is authority -> warm mirror
    relay-0 -> agent-0 on the relay (probe.py's MODE); relay-0 is detent-relay, which has no
    coordinator and logs no build line. P1 has no direct agent (that is P2). So these are the
    relayed agent's builds; main's agent does the same work but has no D2 line to show it.
  - records_delta 288 (171,857,132 bytes, 596,726 a delta) is B1: the relay sends scattered
    steady updates as records (Entries/Blocks over the agent's base; 624 transactions, 3,432
    keys in 288 deltas), built by `PagedDeltaPlanBuilder` under `BuildStatus::records_delta`
    (coordinator.cc:515). Row B1: "every warm update the source sends as records: both arms,
    every steady update". Reason D3, ruled PLAN.md D194: pages for scattered updates cost 2 to
    135 times the records' bytes on the wire, and a pages receiver hashes the same new pages.
  - Steady compaction 1 (355,618 bytes) is B4: `compact()` (coordinator.cc:759-788) found no
    selected namespace at the start check (the boot lines read compaction 0), so the next check
    fell 60 s later, inside the 61 s steady phase, on one namespace. Row B4, reason D6: files
    and segment layout are per-agent, so no source can ship them compacted.
  - Restart compaction 1 (512,946 bytes) is B4's start check (row B4, ruled keep in Q3).
  - The line is exact: 172,212,750 built = 171,857,132 + 355,618 (D2's invariant), verifying
    sites 0 bytes; 293 plans = 288 + 4 pages full copies + 1 compaction, 0 unchanged, 0 failed.
    C3 head 261208-192227-bab9d8's 160,969,351 bytes over records_delta 264 is the same B1 path.
  - Stale, not wrong: B1's cost cell quotes the hash line's lower bound (48,182,236 bytes, a
    format-1 run); Next 2 replaces it with the merged head's exact site bytes.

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

The lead: `campaign brief` still counts the failed suite 261208-192411-dae438 against A4 at this
code, though the row names only 261208-204242-0ff774 (passed 243 of 243). Its two failures were
main's macOS native counts, fixed by the merge; it clears by the lead's `land --waive
261208-192411-dae438`. Outside the set: docs/mechanisms/sync-groups.md does not yet name
`tables`/`table_bytes`.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | `docs/design/agent-no-tree-builds.md`; its probes, passed at Detent:6805bdbe: 261208-204246-264859 (smoke, relay), 261208-204248-22418d (P1), 261208-204249-cc903f (P2), 261208-204250-ce5d34 (P3), 261208-204245-c0c78b (B8 table step); 261208-220107-3fac93 (smoke, direct, at Detent:1ccdb9e2, after a fresh 100K seed 261208-220104-3dd2f9; the earlier seed was older code that later jobs in the slot overtook) |
| A2 | 261208-192408-b88517 (C2), 261208-192409-93f37b (C2b), passed, reused at Detent:6805bdbe; fails without: 261208-144126-c9552c (D9 mutant Detent:fdda799e, `FAIL snapshot plan invariant at 151`), 261208-150046-3ea8ae (relay-root-forced, `relayed-0 boot (phase counts)`) |
| A3 | 261208-192408-b88517 (C2, passed, reused); fails without: 261208-150037-1080bc (mutant 2 in the pages-delta job, `relayed-0 pages delta (D2 invariant)`), 261208-192302-a1dbad (agent-build-outside-jobs), 261208-192308-ba5bc3 (agent-build-outcome-uncounted), both exit 8 on the D2 invariant alone and still holding |
| A4 | 261208-204242-0ff774 (suite, passed 243 of 243 at Detent:6805bdbe), 261208-192409-7ce621 (pins, passed, reused); C3 exclusive, interleaved, passed: 261208-192221-c0954a, 261208-192231-742d56, 261208-192242-e85701 (main Detent:7a5d9197) against 261208-192227-bab9d8, 261208-192237-e8b1ca, 261208-192247-530979 (head Detent:f59dff0a): steady agent CPU 5.07/5.24/5.15 s against 5.11/5.25/5.26 s, medians 5.15 against 5.25, gap 0.10 s inside main's A/A range 0.17 s |

- 261208-215949-078183 failed by design: seed.sh refuses a fixture that exists (`FAIL seed: ... fixtures/100000 already seeded`); the old fixture moved to `fixture-100000-be588f-old` and 3dd2f9 reseeded.

A1's probes read the format-2 fixtures in the worktree's .scratch: 1M seeded by
261208-150155-666719 (at Detent:3da2befa; a fixture, not proof), 100K by 261208-191028-be588f.

Review r1 (correctness, CHANGES at Detent:368bb1cf), confirmations:
- F1 (blocking): confirmed by 261208-150037-1080bc: its FAIL line reads `relayed-0 pages delta (D2
  invariant)`, pages_delta 1 with 4133 bytes against a verifying site's 0, the phase counts
  holding. Its class (masked phase predicates) is in Rulings.
- F2: `holds()` checks plans + unchanged + failed == the sites' counts in every phase; 261208-150019-0faba5
  (C2 at Detent:3da2befa) passed it, and 261208-190952-aa5c99 reruns it at head. Its mutant,
  agent-build-outcome-uncounted (a plan's outcome left uncounted): 261208-192308-ba5bc3 (queued).
- F1's class, clause 1 alone (a build outside every job): agent-build-outside-jobs packs a page on
  the owner before the pages-delta job: 261208-192302-a1dbad (queued).
- F3: the table count follows `replace`; 261208-150023-f868ed (C2b at Detent:3da2befa) passed its
  table checks (`table_bytes` == the file's size, one table per publication), and
  261208-190953-0ea61f reruns it at head.
- Reviewer's probes: 261208-145006-f69fba (head) and 261208-145008-31281d (D9 mutant): outcome
  columns identical on all 124 lines; `mutant2 snippet built 4133 bytes, no throw`.

Examined and not evidence: 261208-192411-dae438 (suite at Detent:799115be, exit 8: only the two macOS native-count tests, fixed on main and merged); 261208-192210-8c2685 and 261208-192411-3dc9f0 (cancelled, superseded); 261208-192155-5a7139, 261208-192200-a7b815, 261208-192205-2c89e2, 261208-192215-38c4a4 (A1 probes at Detent:f59dff0a, passed; rerun at the merged head); 261208-150012-45ebb7 (suite at Detent:3da2befa, exit 8: the three
pre-existing authority failures, see Round 6); 261208-150104-03d0b0, 261208-150112-c32b77,
261208-150121-1000af, 261208-150056-0c6d12, 261208-150100-e9a654, 261208-144134-d92b47,
261208-144137-db395b (exit 0, but every authority member exited on a format-1 fixture: false
passes); 261208-150130-1b0cde (B8 at Detent:3da2befa, passed: S1000 435.78 us, 147,840 bytes);
261208-150217-83bae3 (C3 arm A, timeout: history table not cloned), 261208-150227-58aba3 and
261208-150237-7d5255 (skipped behind it); 261208-144159-641091 and 261208-144207-581867
(frames service 100/100 at head and main).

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
- F1's class (a mutant whose phase predicate also fails, masking the invariant): relay boot
  (`built == 0`: masked, so mutant 2 moved out), pages delta (counts only: the invariant alone),
  scattered updates, compaction and restart (counts and site bytes, never `built`: the invariant
  alone). Mutant 2 adds bytes to a verifying site, so both invariant clauses fail; a build outside
  every job (clause 1 alone) has no mutant: a new patch file is outside the set.
- F2 has no mutant of its own (a new patch file is outside the set); the outcome sum is checked in
  every phase of C2's head run.
- F3 moves two lines (the count after `replace`, before its fault primitive), not one: done anyway,
  since it is the whole fix and C2b's table checks cover it.
- C3 runs 2 per arm, not 3: P1's 1M run took 4.9 min with 125 s of sampling, so 3 unsampled runs
  (about 2.8 min each) would graze the 10-minute exclusive bound.
- The old smokes 261208-144134-d92b47 and 261208-144137-db395b stay queued: `rerun` kept them
  because the P1-P3 reruns wait on them.

- C3 is one run per exclusive job, six jobs interleaved main, head, main, head, main, head,
  chained after P1 (which proves the fixed harness on the 1M fixture at head), 8 minutes each:
  a run is about 2.5 minutes (P1 077091, sampled, ran 143 s). Steady stays 60 s; the claim is
  unchanged. Main and head build in their own slots (agent-no-tree-builds-ab-main, -ab-head), so
  no exclusive window waits on a rebuild; the A1 probes take agent-no-tree-builds-probe.
- C2's phase order is the fix for the sanitizer failure, not a looser check: run_relay_pages.py
  proves the boot-position pages delta under both sanitizers; the scattered phase keeps its
  records checks after it.

- The two new mutant jobs are `--fails-without`, so a nonzero exit with a FAIL line counts as the
  kill. The wrapper therefore exits with ctest's code only when C2's FAIL line names
  `(D2 invariant)` alone; a surviving mutant or another killing assertion prints `MUTANT NOT
  KILLED <what>` and exits 0, which the tool judges as "passed without the fix" (a failed job).
  An exit-nonzero `FAIL` for those cases, as the lead's prompt worded it, would have counted as a
  kill.
- agent-build-outside-jobs packs on the owner in `build_delta`, before the pages-delta job: the
  boot and its `built == 0` never see it (F1's masking), and the job's before/after window does
  not hold it, so clause 1 fails alone. agent-build-outcome-uncounted drops `++builds.plans`:
  the relayed boot's plan goes uncounted, and the boot's predicates read no outcome.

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

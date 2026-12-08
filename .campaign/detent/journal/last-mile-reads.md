# last-mile-reads: journal

State: waiting on jobs 261208-141813-13df91 261208-141813-5994ca 261208-141813-72fad4 261208-141813-99536c 261208-141818-427436 261208-141820-6ee97f 261208-141829-f50551
Quest: .campaign/detent/quests/last-mile-reads.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Session 6. fork_adoption failed in native cee6fc and probe 9f0712 (both at Detent:c9769788's code,
status 768: the child's exit 3). Diagnosis job 261208-141320-bb1348 (Detent:a5334ef5, diag branch,
every count printed): fork waited (ForkWaiting 1), values right, and both processes ended at 6 store
mappings after close against a baseline of 5. The extra is the in-process writer's: it maps each
namespace's newest image and segments, and the delta swapped gen 1's image for gen 2's and added the
delta segment. The handle released everything; the adoption already runs inside the miss's
preparation admission. Fix (Detent:1942a75c): the writer is gone before the fork; both processes must
map no store file after close (0, stricter than the old baseline); the parent ends the park after the
fork so a fork that does not wait fails on the child's mappings instead of hanging. New mutant
mutant/lmr-adopt-unadmitted (Detent:6764f2fc: adoption outside the admission) for its fails-without.
Class swept: every store-mapping baseline in tests/detent_reader (switch 244/318, cold_forks 586/672/696,
capacity 710/724, core fork_adoption): only fork_adoption publishes in-process between its baseline and
its check (the switch stress publishes from a child process).
Docs CI (run 48164865475) failed on reader-core.md:97 "ACL" outside the file-permissions table (this
quest's line): reworded to `check_generation_file` (Detent:f320e4fe). C3 attribution (966a98, 4ec5e1,
d1d32a read whole) recorded in the perf note: page-in, not vnodes.
Round 1's dependent jobs (d34eb4, 3eac27, e9dd46, acece6, 16c7df) were skipped when 9f0712 failed:
rerun this round. Round jobs at Detent:bc51db1d: gate 13df91 (reader core whole, switch); exclusive
compares against Detent:aeaf2bd2, after the gate: 5994ca (C2 S4, W S4), 72fad4 (C2 S1000), 99536c (C4,
C1, C3 S4); fails-without 427436 (shared_segments, Detent:d0947958), 6ee97f (shared_chain,
Detent:d2e1532d), 7e7390 (fork_adoption, Detent:6764f2fc); native f50551, pins 84b844; docs 7e27c9.
Done: 7e7390 FAIL fork_adoption at the mutant ("the child maps 1 files of the store after close"),
as a fails-without should; pins 84b844 "0 mismatches"; docs 7e27c9 "0 unlisted" (logs read whole).
fdbea4 (moved_together at mutant Detent:e3649f95): FAIL line 213, passes as
fails-without.

msg-1 (lead: step 6 approved with four conditions; file set widened): done at Detent:c9769788.
1. Identity: adoption `fstatat`s the segment's name and requires the device, inode and size recorded at
   the donor's open; ids can be reused (derived from the generation id, so a collected generation
   published again rewrites the same names): stated in reader-core.md; test shared_segments "replaced"
   (every .pack replaced by a copy under its name: re-verifies, values checked).
2. Chains: offers are the donor's slots only; bound stated (own segments plus the donor's mapped ones);
   test shared_chain (twenty deltas; the first generation's full segment leaves when the second is
   freed; mutant lmr-chain-offers must fail it).
3. Kept only on the exclusive before/after beyond the A/A (jobs below); dropped otherwise.
4. fork_adoption checks both processes' values and store mappings at baseline; ASan/TSan via CI on push.
msg-2 (owner D200: `detent get`'s bar is the in-process read): recorded in the perf note (Verdict, the
`detent get` section, plan step 5). That read is the core's detent_open + first detent_get, which the C1
and C3 cells time; spawn to exit (5.19 / 7.06 ms) reported beside it. Step 5 needs no code.

## Next

1. Read the round's jobs whole (grep FAIL). Step 6 keeps or reverts on 5994ca, 72fad4, 99536c (wins
   beyond A/A on C2 unchanged, no row regressing).
2. Record the compares and the step 6 verdict in the perf note; A4's gap and cause for C3 (attribution
   recorded).
3. A3 table at the final head.

Ranked plan (expected gains are estimates from the marks):
1. C2 S1000: refresh only entries whose slot sequence moved, merge instead of sort: walk 0.80 ms -> tens
   of us, C2 S1000 ~0.35 ms p50. core.cc, docs/mechanisms/reader-core.md (lifecycle table, design check).
2. C3: overlap the cold reads (advise change+selected together; .image+.lease+.read together; the
   segment page once the root names it): 0.5 to 0.9 ms. core.cc, generation.cc, prepared_reader.cc,
   lazy_page_access.cc, store_table.cc.
3. C3: `.read` folded into `.image` (format change: design review): 0.2 to 0.25 ms. With 2, C3 S4 ~1.2
   to 1.4 ms: C3's CPU alone is ~1.0 ms, the likely A4 gap.
4. C2 S4 p99: probe the slow mode's cause first (record index, collect, calibration loop); then cut
   100 to 150 us of the fixed per-publish path.
5. `detent get`: meets the bar in process resident; spawn to exit cannot (true 1.93 ms). If the bar
   includes spawn: no teardown after the print (~70 us), split exec with a minimal binary first.
   main.cc, src/CMakeLists.txt.

## Blocked on

- Nothing. (Step 5 ruled by D200; step 6 approved, msg-1.)
- Pushed at the round's head; its CI replaces the run at Detent:13fb3ecb.

msg (lead, mid-session): file set widened to tests/detent_reader/test_reader_core.cc: done at
Detent:8fbe4de8 (`moved_together`, `refresh_pages`).

## Evidence

msg (lead, smoke 2's rpath failure): fixed at e119516b (RUSTFLAGS rpath); smoke 3 and the four
baselines resubmitted behind it.

| Criterion | Evidence |
|---|---|
| A1 | [artifact] docs/design/last-mile-reads.md |
| A2 | [artifact] `docs/perf/last-mile-reads.md`: "\| Path \| State \| Shape \| Publisher \| Case \| n \| p50 \| p99 \| p99.9 \| max \| A/A p50 / p99 \| Bar \| Job \|" (baselines ran at main with --ref PROBE by design: fe0fc1, 0a601b, 50b50f, 104a2d; profiles 28056a, 3c4120, 731a64) |
| A3 | <no evidence yet> |
| A4 | <no evidence yet> |
| A5 | suite: native 261208-141829-f50551, pins 261208-141829-84b844 (at Detent:bc51db1d); fails without: 261208-141818-427436 (shared_segments), 261208-141820-6ee97f (shared_chain), 261208-141826-7e7390 (fork_adoption, mutant Detent:6764f2fc), 261208-113953-c37899 (selected_reads), 261208-113958-cabf87 (refresh_pages), 261208-131357-fdbea4 (moved_together alone, mutant Detent:e3649f95) |

Other jobs examined: 261208-101859-127c8e (light smoke of the profile instrument, exit 0; loaded host,
numbers not used); 261208-080523-734423 (marked C1 smoke). Cancelled as superseded: 261208-101739-aeda72,
261208-101753-60f460, 261208-101759-862100, 261208-101804-b884e5.

## Result

T1 (A1, A2): docs/design/last-mile-reads.md defines the workload and paths; docs/perf/last-mile-reads.md
holds the exclusive baseline (27 of 34 cells meet 1 ms), where the time goes in each of the 7 over-bar
cells, and the ranked plan. No product code changed. Open: A3 to A5, which need the file set above.

## Rulings I made

- fork_adoption's check is "no store file mapped after close" with the writer gone, not the baseline
  before the delta: the baseline counted the writer's mappings, which the delta publish changes
  (diagnosis bb1348). Stricter than before (0), not loosened (D152). The parent ends the reader's park
  after the fork so the mutant that does not wait fails rather than hangs.
- 2a reverted on the decision rule (wins beyond the A/A spread, no row regressing): no row won.
- The reader test's runner takes test names so a fails-without reaches its target; the full run is
  unchanged (same order, atfork_refused first), and a failure prints `FAIL <test>: <what>`.
- Every lookup checks a reference's length and key count against its own generation's bounds before
  using a mark (two compares), so a mark set under the donor answers within the adopter's bounds.
- An offered segment whose file changed is opened as an ordinary miss, never refused: the table's
  generation is still valid.
- C3p (page-out) is a measurement cell, not a redefinition of C3: A1's C3 stays the clone; C3p splits
  its cost.

- Lead ruling 3 sequences step 1's code right after its lifecycle table, so the design check of the
  table runs with the quest's review rather than as a stop.
- The carry rule: not `detent_refresh`; same `change` file (device and inode); the entry watches its
  own generation's slot; its sequence loaded before the new table equals `seen`. A failed attach at
  its generation's slot is carried without retrying until its slot moves or `detent_refresh`, as
  reader-core.md already states; before, every refresh retried it.
- Before/after jobs measure the quest head against its base in one exclusive job, four arms a round
  (base, head, head', base'), so each build has its own A/A beside the difference.
- Step 4's probe runs at the quest head: the slow mode is the same at main (the baseline), and the
  probe changes only the probe.

- Release workload: 100K int64 knobs in two shapes, S4 (4 x 25,000, the pinned 100K corpus's shape)
  and S1000 (1,000 x 100); 5M is after release (D193). Written by GenerationWriter, the agent's own
  paged publication.
- The agent serves no local read socket in the release (no listener in src/detent_agent); that path
  is recorded as absent, not measured.
- C3 (eviction) uses a fresh APFS clone per sample: `purge` needs root, and a clone's data is not in
  the page cache under its new vnodes.
- Probes live beside the perf note as docs/perf/last-mile-reads{.sh,.py,-probe.cc,-python.py,-rust.rs}
  (the quest allows probes that change no behaviour to land early); they are outside the named file
  set, which the lead may widen to them. Jobs run at main with the probes from this branch.
- Profile instrument: the marked build also marks `detent get`'s main.cc (main, config, args, open,
  lookup, print) in the job's checkout, restored after the build like first-read-probe.py's marks, and
  dumps marks with absolute times; a hook library (the probe built with LMR_HOOK, inserted with
  DYLD_INSERT_LIBRARIES) gives exec and exit times on the same clock. /usr/bin/true is a platform
  binary (dyld ignores the hook), so it stays an unhooked reference.
- design note: Python is 3.15.2 (what /usr/local/bin/python3 is and the binding was built for), not 3.14.
- Reused: first-read-probe.py's marks (the core's phase profile) and the first-read gate's toolchain
  and build settings. reader_bench and first_read_core do not cover p99.9, C2-C4, the bindings or
  `detent get`, so the probe is new.

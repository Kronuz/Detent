# resource-admission-cost: journal

State: ready for review
Quest: .campaign/detent/quests/resource-admission-cost.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Head allocators:82657e4 (pushed; docs only over 254f7ac); its code is 0f963e9's (254f7ac changes only docs/perf). Round 4,
the correctness review's CHANGES (Detent:1212a05d):
- R1 (class: the 2^63 - 1 clamp, the one bound that keeps ORPHAN out of `used`): `ceiling()` in
  `test/resources.cc` checks the values: an unlimited account takes 2^63 - 1 and refuses 1 more,
  2^63 and SIZE_MAX, keeps `limit()`; limit 2^63 - 1 takes all of it; limit 2^63 refuses 2^63.
  Mutants `ceiling-unclamped`, `ceiling-off-by-one` (bench/admission/mutants/). Local smoke: both
  fail (134, resource invariant). Jobs: 261130-194846-620009, 261130-194850-81d5a4 (fails-without).
- R2 (class: every free-path order: the leaf refund's acq_rel, fetch_or's acquire and release,
  drop's handle decrement acq_rel): `orders()` in `test/resources.cc`, the reviewer's five
  interleavings, 50 rounds. `bench/admission/vm-tsan.sh [MUTANT]` runs the test under clang 18
  TSan in the Linux gate VM (setarch -R for the shadow mapping); harness failures exit 126, a
  non-applying mutant exits 0, so neither reads as a kill. `sanitize.sh` notes macOS TSan's blind
  spot. Local probe: head passes in the VM; handles-release reports a data race in operator delete
  (exit 1). Jobs, chained with --after: head 261130-194859-32475a; fails-without leaf-release
  261130-194903-14b0ce, fetchor-release 261130-194906-a2b352, fetchor-acquire 261130-194910-4ddb9d,
  handles-release 261130-194913-3fdc6c.
- Suite and macOS sanitizers at 0f963e9: 261130-194836-fa5c8a, -25346c, -43771e; earlier mutants
  -b9e715, -3ae92b, -bf3d96, -78ca7a.
- N1 and N2 (nits, the owner's): not changed; listed under Blocked on.
- A1 counts 261130-184606-a18d16 passed: D167 condition 2 holds (first read: 1 account core, 3
  Client; warm read 0; publisher cycle 0; durable write 0).
- A2 thermal rerun 261130-185448-78cb05 (48e2c90; headers unchanged since): account construction
  +54.7 ns, inside D167's 23.8-95.2 ns (condition 1 holds). Single-page arena +21.0 ns (1.31x),
  beyond its A/A band (0.23): a new gap, below. Root and depth-eight within A/A. Tables in
  `docs/perf/resource-admission-cost.md`.

## Next

1. Review: correctness accepted at allocators:254f7ac (R1 620009, R2 32475a, --fix-scope); A2 is a
   [decision] (D167, D168).
2. Detent re-pins after resource-adoption lands (not mine).

## Blocked on

Nothing; D168's contract narrowing is the owner's, with 4b7f27 and 07dec5.

D168 follow-up, probe 261130-195231-07dec5 (allocators:254f7ac vs probe 59ef82f, local branch
`probe/detent/resource-admission-cost-arena`, never on the quest branch). It exited 1: no row cleared
its A/A noise (0.18-0.28 ratios). Single-page arena: before/main 1.050, after (no handle)/main 1.010.
Account construction is unchanged by the handle (59.5 vs 60.2 ns). The attribution job 4b7f27 puts
the handle at 21.3 ns of the arena's 19.3 ns gap; narrowing `PagedStorage`'s contract is the owner's.

Nits for the owner (review N1, N2): N1, a zero-byte charge of a freed account can `absorb` from a
new account at the reused address (accounting stays right); N2, an unlimited account now throws
`ResourcePressure` for requests of 2^63 bytes or more where main threw `bad_alloc`.


Tool note for the lead: `campaign brief` lists files outside the set that came from allocators main
(51da477) because the local `main` ref in allocators lags origin/main.

## Messages

- D168 (arena keeps its handle; gap recorded; contract narrowing to the owner): taken as stated; probe 07dec5 ended (exit 1, no row above its A/A) and is recorded under Blocked on.

- Review CHANGES (Detent:1212a05d), R1 and R2: fixed in 0f963e9 with tests and mutant jobs (Doing).

- D167 (lead ruling, account-construction gap): taken as stated. Conditions checked when they land:
  (1) the thermal exclusive A/B at the final head shows account construction after-minus-main in
  23.8-95.2 ns; (2) c26ae7 shows <= 3 accounts per first read and 0 per warm read. Either failing goes
  back to the lead. A2's row cites D167 beside the rerun's job.

- msg-1 (lead design go, required evidence): taken as stated. Implementation = the lifecycle table
  (`include/allocators/resources.h`); the 2^63-1 edge is documented beside `limit()`. Evidence plan:
  (1) `orphans()` in `test/resources.cc`: per level 1..8 of a depth-8 chain, a charge outliving every
  handle keeps exactly `level` states (live-block count), freed by its refund; a zero-byte charge keeps
  none; then 64 rounds per level of 4 threads refunding and absorbing (and admitting through their own
  shares, dropped midway) while the main thread drops the chain's last handles; live blocks back to base.
  Run under TSan and ASan+UBSan (`bench/admission/sanitize.sh`). (2) Mutants `bench/admission/mutants/`:
  fetch-or-unchecked, leaf-first, zero-byte-retains, each run with `--fails-without`. (3) `hierarchy()`
  (the outlives-the-account checks) unchanged. (4) exclusive A/B, priority 1, with A/A.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 [manual] | lead (2026-11-30): attribution from one-change A/Bs at allocators:f09112d (probes over 51da477), job 185454-4b7f27: account construction is the shared state's allocation; root and depth-eight admission are the charge copy; the single-page arena gap is its account handle. Call counts from Detent's first-read workload, job 184606-a18d16 at allocators:48e2c90 (library code unchanged since): at most 3 account constructions per first read, 0 per warm read. |
| A2 [decision] | D167, D168; their numbers: exclusive jobs 185448-78cb05 (allocators:48e2c90, the gaps) and 185454-4b7f27 (allocators:f09112d, attribution), tables in docs/perf/resource-admission-cost.md |
| A3 | at 0f963e9 (code of 254f7ac), all passed: suite 261130-194836-fa5c8a, ASan -25346c, TSan (macOS) -43771e, Linux TSan (VM) -32475a; every mutant killed (fails-without): -b9e715, -3ae92b, -bf3d96, -78ca7a, ceiling -620009, -81d5a4, Linux TSan orders -14b0ce, -a2b352, -4ddb9d, -3fdc6c; CI run 46571320118 at 254f7ac green (all jobs passed; headers matrix skipped); at 48e2c90 all passed and CI run 46563544692 green |

## Result

## Rulings I made

1. "Main's pre-adoption cost" is Detent's own copies at the adoption's merge base Detent:553d5b90; the
   three headers are unchanged from there to Detent main.
2. Hot paths counted: the reader's first read (core and Client), warm reads (reader_bench core and
   pinned), the publisher's cycle as `first_read_phases --publish` runs it (its deltas go through the
   agent store's admission), a full publication, the authority's durable writes.
3. `test/resources.cc` is outside the file set; msg-1 requires the stress test, and the resources test
   is where the library tests accounts, so it goes there. Existing test functions are unchanged.
4. Implemented before the A1 jobs finished (they queue behind light holds); the mechanism is one change
   for all rows and the counts decide only what the doc says per row, not whether the change exists.
5. The publisher cycle count runs at 1 and 300 namespaces, not 1,000: Detent's test writer refuses
   1,000 at the adoption head; a workload change of the probe, not of any check.
6. Under TSan the orphan checks count blocks through the sanitizer's allocation hooks (malloc too,
   not only operator new); a thread warm-up precedes the base. The checks' values are unchanged.
7. counts.patch is regenerated per head rather than adding a counting option to the shipped
   header; the patch fails loudly when stale.
8. A1's attribution reruns at f09112d, not the final head: it attributes the pre-fix costs, and its
   one-change patches apply only to 51da477's headers. The A2 A/B runs at the final head.

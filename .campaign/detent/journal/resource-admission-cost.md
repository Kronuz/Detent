# resource-admission-cost: journal

State: blocked on lead: the single-page arena's handle carries a documented guarantee (Blocked on); probe A/B 261130-195231-07dec5 queued; R1/R2 jobs pending
Quest: .campaign/detent/quests/resource-admission-cost.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Head allocators:254f7ac (pushed); its code is 0f963e9's (254f7ac changes only docs/perf). Round 4,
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

1. Read the pending jobs; any VM job exiting 126 is the harness: rerun it. A surviving mutant
   stops the --after chain: report it.
2. A1 attribution 261130-185454-4b7f27 (exclusive, f09112d): replace the interim attribution table.
3. Detent re-pins after resource-adoption lands (not mine).

## Blocked on

Lead decision, single-page arena (ruling asked: drop the arena's handle, let the page charge carry
the lifetime). Not implemented: the handle is not redundant under the stated contract.
- docs/API.md: "`PagedStorage` also retains state and can continue allocating after the initiating
  facade is gone", and `hierarchy()` in `test/resources.cc` checks exactly that: a storage built
  from a local account, the account destroyed, then `allocate(256)`. An empty storage holds no
  charge, so without a handle that `allocate` is a use-after-free; and once every handle is gone a
  state is orphaned, so a second page would need admission through an orphaned state (a new
  lifecycle-table event).
- Keeping the guarantee costs two atomics per arena (publish at construction, retract at the end)
  whatever anchors the pages; a single-word state (handles beside bytes in `used`) could merge the
  retract into the last refund (one atomic) at the price of the 2^63 - 1 ceiling and a redesign.
Options:
  (a) Keep the guarantee and accept the gap, as D167.
  (b) Narrow the contract to Detent's own: a `PagedStorage` refers to its account, which outlives
      it (Detent's copies required this; Detent satisfies it). No handle, no atomics. Changes
      API.md and replaces `hierarchy()`'s outlive check with the narrowed one; the zero-byte and
      orphan tests are unaffected.
  (c) (b) plus admission through an orphaned leaf by a holder of charged bytes, so a storage with
      pages can still grow after its account: a lifecycle-table delta and a design check first.
Numbers for the choice: probe A/B 261130-195231-07dec5 (exclusive, p1, one change: allocators:254f7ac
vs probe 59ef82f = 254f7ac with the arena holding a plain account pointer, `arena-ref.patch`),
which bounds what (b) recovers. Recommendation: (b) if the probe recovers most of the +21 ns, else
(a). 4b7f27 kept: it is A1's attribution of all four rows, not only this question.

Nits for the owner (review N1, N2): N1, a zero-byte charge of a freed account can `absorb` from a
new account at the reused address (accounting stays right); N2, an unlimited account now throws
`ResourcePressure` for requests of 2^63 bytes or more where main threw `bad_alloc`.


Tool note for the lead: `campaign brief` lists files outside the set that came from allocators main
(51da477) because the local `main` ref in allocators lags origin/main.

## Messages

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
| A1 [manual] | counts 261130-184606-a18d16 (D167 condition 2 met), 261130-140913-d63ffa; attribution 261130-185454-4b7f27 pending (interim b7c200, throttled) |
| A2 | 261130-185448-78cb05 (exclusive, 48e2c90): account construction +54.7 ns, accepted under D167 (Detent:90edf5b7), condition 1 met; single-page arena +21.0 ns beyond A/A, with the lead; interim 261130-143033-4baa7a (throttled) |
| A3 | at 0f963e9: suite 261130-194836-fa5c8a, ASan -25346c, TSan (macOS) -43771e, Linux TSan (VM) -32475a; fails-without -b9e715, -3ae92b, -bf3d96, -78ca7a, ceiling -620009, -81d5a4, Linux TSan orders -14b0ce, -a2b352, -4ddb9d, -3fdc6c (all pending), CI run 46571320118 at 254f7ac pending; at 48e2c90 all passed and CI run 46563544692 green |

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

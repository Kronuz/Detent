# journal-found-power-atomic review: durability (and correctness)

Commit: journal:6e7d1ad26be701351ca8ba094269df18d538fe40
Verdict: CHANGES
Date: 2026-12-02

## Evidence I relied on

- 261202-065831-8c9cea (strata `crash plain two power distinct` at the pins, journal:dbd0dc4): fails
  at journal cuts 53-55 (`the journal holds no group`) and 56-74 (`storage fenced outside
  worker`), as the quest says. A1's reproduction holds.
- 261202-075359-4ccfae (strata `crash full`, journal at the fix) and 261202-075401-7d0632 (strata's
  other cases) pass.
- 261202-075304-ea1953 (strata `crash plain`, journal at the fix): the filter keeps every name
  holding " plain ", so it runs one and two disks, kill and power, distinct and equal ids, both
  ack levels. Every distinct-id case passes, including `plain one power distinct none` and
  `quorum`, the one-device case the lead named (msg-628). Both equal-id power cases fail (F3).
- 261202-075351-ff3a20 (suite at the fix) and CI 46920288294 failed, all eight platforms (F1).
- The cited 261202-075223-ccce53, -075225-76ccf8 and -075234-dc3fe9 were still queued when I
  finished. My fresh-checkout reruns stand in for the first two (below). I did not rerun dc3fe9
  (the parent).

## What I checked myself

The scripts are under `.scratch/detent/review-journal-found-power-atomic-durability/`. `build.sh`
builds `store_found_test` and `probe_flush_test.cc` with at most one flush removed (MUT m1-m4).
`mutant.sh` passes when `power` kills the mutant. `placement.sh` runs `repartition_damaged` three
times.

- 261202-092236-aa5afc: `store_found_test power` at the fix, fresh checkout. 16,138 checks, 0
  failures. The counts match the docs table (plain alone 720 absent and 72 whole; plain neighbor
  763 and 29; 57 old-group tears each). Q1 journal side: every cut is absent or whole by value,
  and the uncut run is whole.
- 261202-092241-01139b: the same test at the mutant ref journal:9e29910. 412 failures at cuts
  20-39 of 39 in plain mode only. The founded id reads `lost` (status 3), a re-found throws
  `File exists`, a recover fails, and the uncut run reopens absent. It fails for the right
  reason: the new test's torn-delete exemption covers the old group in every cut there, so each
  failure is the founded group's.
- Single-flush mutants. Each one is killed in plain mode for the reason its doc line gives, and
  full mode passes:
  - 261202-080022-d958c1 (m1, the commit flush before the renames): cuts 20-21, the founded id
    `lost`.
  - 261202-080024-d8044e (m2, the commit flush after the directory sync): cuts 23-38, a re-found
    throws `create: File exists`.
  - 261202-080025-6105d1 (m3, the turn flush before the write): cuts 38-41, the record survives
    without its artifacts.
  - 261202-080027-7035ad (m4, the flush after the barrier): cut 42, the uncut run reopens
    absent.

  None of the four flushes is redundant in plain mode, and none is missing from the found's path.
- 261202-081907-5074ab (flush-count probe), plain and full. Q2: no leak into the steady path.
  - A found makes exactly 4 device flushes.
  - Create, append, checkpoint, close, settle and park make 0.
  - After a found's publication returns, its group's appends, checkpoint and close make 0, and
    so does a same-slot neighbor.
  - While a founding is held, another slot's turns and commits make 0.
  - Once a released founding settles, its slot's commits make 0.
- 261202-081859-286034, -081902-c6ab65 and -081905-600b00 attribute F1. At the fix the test
  segfaults 3 of 3 times; at the parent it passes 3 of 3; ASan gives the stack.
- 261202-090017-eaf906 runs strata `crash plain power equal` at the pins, the baseline for F3.
- 261202-090047-90d88a is a journal-side probe for equal ids: the founded id closed, then deleted
  and founded again, cut at each of 41 mutations with 18 endings each.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | `Host::commit` reads `founding_[loop]` (host.h:539-542) before `open()` sizes it (host.h:695). `repartition()` calls `mark_bounds` and `mark_lost`, which commit at host.h:776 and :789, while `founding_` is still empty. The read is out of bounds. Any Host reopen that changes its loop count and bounds or loses a group crashes. | Suite 261202-075351-ff3a20: `journal_placement_repartition_damaged` SEGFAULT. CI 46920288294: the same test fails on all 8 platforms (TSan: `SEGV host.h:541:20`). 286034: 3 of 3 SEGV at the fix. c6ab65: 3 of 3 pass at the parent. ASan 600b00: `Host::commit host.h:541` ← `mark_bounds host.h:776` ← `repartition host.h:839` ← `open host.h:694`. | Size `founding_` before anything in `open()` can commit. Or make it one flat `std::set<std::uint64_t>` of foundings rather than per loop: `commit` already filters by slot, which removes the index hazard. The fails-without already exists: `journal_placement_repartition_damaged` fails at 6e7d1ad. |
| F2 | yes | gap | A3's cost is not stated. group-lifetime.md item 4 says "the cost is under 'Cost'", and the CHANGELOG links `#cost`, but the Cost section has no found numbers. The four strict benches had not finished (2cb8ae running; e07b55, 17654b, 081850 queued). | `docs/mechanisms/group-lifetime.md:89-90, 211-220`; `campaign job list --quest journal-found-power-atomic` | A docs commit with each bench's median and p90, before and after, in both modes, from those four jobs. Say what the numbers do not cover: macOS APFS only, while on Linux each flush is a `syncfs` of the whole filesystem (N2). |
| F3 | yes | gap | A4 ("equal ids still pass") is not met. At the fix, ea1953 fails `plain two power equal` (journal cuts 47-50 and index cut 17, both ack levels) and `plain one power equal` (index cuts 53-67 with `none`, 53-57 and on with `quorum`). **Two disks:** these fail at the pins too (eaf906: cuts 47-50, 55-74 and index 17); the fix removes 55-74 and leaves 47-50. The journal probe 90d88a explains the residue: in plain mode, a delete then a found of one id leaves the id `lost` at cuts 5-19 of 41 (57 of 270 outcomes). Every such outcome is before the found's first flush and has entry incarnation 0: the delete tore the shard both ids share. That is journal-delete-power-atomic's defect, not the found's. **One disk:** this case passes at the pins (eaf906) and fails at the fix, so it is a regression. Its 15-cut window matches the delete-tear window, but I have not shown that cause. | ea1953 vs eaf906 logs; 90d88a (`equal plain: ... lost before the first found flush 57, after 0; lost at cuts: 5-19`) | Root-cause the one-disk regression first. Run strata `crash plain power equal` with JOURNAL at the fix plus an ordering point in `Host::commit` (the contributor's option (a), or journal-delete-power-atomic's fix). If both equal cases pass, the cause is the delete tear. Then the lead picks one: (a) fold that ordering point into this quest, with the equal-id journal case (90d88a's `equal_ids`) as its fails-without; or (b) land this quest after journal-delete-power-atomic and pin both. |
| N1 | no | gap | The flush after the barrier has two roles. Only "durable on return" is tested. Its other role, "the record durable before any later turn" (item 4), is not: no turn follows the publication inside the cut window, and m4 dies only at the uncut cut. | 7035ad (killed at cut 42 only) | Append a neighbor's batch after the publication in `power`, before the run ends. |
| N2 | no | nit | In full mode, and on Linux in either mode, all four flushes are redundant: full syncs already make `F_FULLFSYNC`, and Linux's `fsync` already reaches the cache. On Linux each one is a `syncfs` of the whole filesystem, unmeasured under a busy index. In plain mode, three of the four only order writes, and only the flush after the barrier must be a full flush. | sync-mode.md table; m1-m4 | Owner's call: the lead accepted a flush in every mode. At least state the Linux cost (strata C6 measures ext4). |
| N3 | no | gap | No suite case counts flushes. The 4-per-found count and Q2's steady-path 0 rest only on this review's probe. | 5074ab | Fold `probe_flush_test.cc`'s three cases into `store_found_test`. |
| N4 | no | nit | `bench/found_bench.cc` is outside the quest's file set. | `campaign status` | Lead adds `bench/**`. |
| N5 | no | gap | After a found returns, a later plain-mode commit of its slot (its own close, a neighbor's create or park) can still tear the shard and lose it: the same mechanism as the delete's tear. The found's "durable on return" therefore lasts only until the next such commit. This is plain mode's general promise, but journal-delete-power-atomic's scope names only `delete_group`. | 90d88a (same mechanism); contributor's journal, "Blocked on" | Lead: widen journal-delete-power-atomic to every `Host::commit`, as the contributor recommends. |
| N6 | no | nit | Each cut samples 16 seeded endings plus 2 fixed ones, not every ending. The single-flush mutants show the samples still catch each flush's removal. | d958c1, d8044e, 6105d1, 7035ad | None needed. |

## Answers to the lead's questions

1. Journal side, yes: every cut is absent or whole by value with or without a neighbor batch.
   Each flush sits where it is needed and none is redundant in plain mode (aa5afc; m1-m4). The
   host table agrees: no cut leaves the founded id `lost`. Strata at the fix: every distinct-id
   case passes, one disk and two disks, both ack levels (ea1953). Equal ids do not (F3).
2. No leak: 0 flushes outside a founding's lifetime in every probed path (5074ab).
3. The cut model is faithful. It cuts every mutation, flushes included. faultfs keeps a rename
   over torn sectors, and the checks are by value. Gaps: N1, N6. On one device, the journal
   test models no flush from another writer; strata's `crash plain one` covers that case at
   the fix.
4. The mutant ref fails for the right reason (01139b). The parent run (dc3fe9) is unread and
   still queued. strata `group_refound_test` passes `crash full` and its other cases with
   journal at the fix, but not `crash plain` (F3). The suite fails (F1).
5. The cost is not stated yet, and the benches are still pending (F2).

## Not run

- The four strict benches: they were not finished, so I read no number from them.
- dc3fe9 at the parent.
- Sanitizers beyond CI's failing round and my one ASan build of `placement_test`.
- Root cause of the one-disk equal-id regression (F3).
- The `run()` driver path: the probes and tests use the blocking `commit()`, which shares
  `completed()` with `run()`; strata's runs exercise `run()`.
- This reviewer ran as a subagent, not as a session titled
  `detent · reviewer journal-found-power-atomic durability`.

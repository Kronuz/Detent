# journal-rule5-power-cut review: correctness

Commit: journal:c5260a689f7d920cf7c0772b439823063aad3d7b
Verdict: APPROVE
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261201-170901-6264c9 (check suite at c5260a6): 120 of 120, `journal_lost_bound` 3.03 s
  (Release).
- CI 46781040219 at c5260a6: success on every job, linux-asan-ubsan and linux-tsan included.
- 261201-163918-0fbf46 (A1, Debug `first_open` at bc4ea96): 2,156 checks, 0 failures. The status
  says "ran other code", but `git diff bc4ea96 c5260a6` touches only CMakeLists.txt (the timeout),
  so the test and headers are identical. The lead must still rerun it for the record.
- 261201-163922-204a90 (A2 at bc4ea96, same tree apart from CMakeLists): `KILLED`, 257 failures.
  Every failure line shown reads "stored ... next 2" where the uncut open bounds both groups at 3:
  a silent prefix, which is the rule-5 loss. Rerun at the head for the record.
- 261201-164038-bde929 (ASan+UBSan at 7773747, CMakeLists only): 120 of 120, lost_bound 13.99 s.
- 261201-162053-51ba40 (trace) and 261201-161635-34fa46 / 261201-162038-6faa76 (full and plain
  sweeps) at journal:0163834, whose `include/` equals the head's.

## What I checked myself

Scripts are in `.scratch/detent/review-journal-rule5-power-cut-correctness/` (home checkout).
`run.sh` builds `probe.cc` once per mutant. `probe.cc` includes the branch's own
`lost_bound_test.cc` and reruns `first_open`'s sweep with both reopens on all 18 outcomes, plus four
extra layouts. `mutate.py` writes each mutant into a copy of `include/`.

1. 261201-171541-9bc98c (full mode, c5260a6, exit 0), per mutant, over 1,656 suite states and
   1,224 extra states:

| Mutant | Suite layouts failing | Extra layouts failing | Failing only on the 2nd reopen |
|---|---|---|---|
| none (head) | 0 | 0 | 0 |
| open-record-before-table (mutants.py's) | 202 states, all in "gap, later turn, zeroed" | 202, all in "W+1 header zeroed" | 0 |
| bounds-after-open-record (settle marks lost only) | 202 | 202 | 0 |
| lost-after-open-record (settle stores bounds only) | 0 (survives) | 0 | 0 |
| settle-after-segment (a correct order, control) | 0 | 0 | 0 |
| table-no-directory-sync | 716 | 864 | 0 |

   The last mutant also breaks the layouts' own construction (failures from cut 0, one cut fewer),
   so it is confounded and says nothing about ordering.
2. 261201-171543-72d710 (plain mode, macOS, c5260a6, exit 0): 131 of 1,656 suite states, 262
   reopens, which matches 6faa76 and the docs at the head. 6faa76's log has 262 FAIL lines. In 260
   of them a group is `lost` where the uncut open bounds or stores it. The other 2 are one crash
   (cut 16, outcome 13, "gap, later turn, zeroed") reopened twice, with both groups `stored` and
   next 2: a prefix of the log. This is within sync-mode.md:40 ("each group keeps a prefix of its
   log, or is reported lost").
3. Q1, reach. Trace 51ba40 puts 17 mutations in the two-shard layouts. Ops 1-11 are the table
   commit: remove, create and write each `.pending`, two syncs, two replaces, then the directory
   sync. Ops 12-15 build the new segment and ops 16-17 write and sync the open record. There is no
   op 18, because the host's destructor writes nothing. `cut` runs 0..total-1, so each op is the
   failing op once. Each cut is ended 18 ways (16 coin seeds, then `none/durable/durable/old` and
   `all/all/current/fresh`). The reopen compares status, bound and next sequence of both groups, by
   value, against a reference that is itself asserted against fixed expected values.
4. Q1, trim. Across 6 mutants and 10 layouts, no crash state fails only on its second reopen
   (row 1), so keeping the second reopen for seeds 0, 6, 12 and the two policy crashes loses no
   case this probe can produce.
5. Q4, timeouts. lost_bound runs 3 s in Release, 14 s under ASan and about 20 s in Debug against
   ctest's 120 s. The `--timeout 600` on the suite's ctest line does not override a test's TIMEOUT
   property. In `mutants.py`, a timeout counts as KILLED, so raising it to 180 s makes a false kill
   less likely, not a hang more hidden, and 204a90 completed with failures, not a timeout. Neither
   bound can let a hang pass.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| C1 | no | nit | The docs' cut table mislabels cut 0. The mutation it precedes is the table commit's `remove` of the `.pending` name (host.h:532), not "the open's setup (earlier generations' cleanup)". Rows 1-10 also leave out each shard's remove. The cut count (17) and the "a cut before it leaves" column are right. | trace 51ba40; docs/mechanisms/lost-bound.md "The first open's cuts" | Row 0 becomes "the first shard's stale `.pending` removed"; rows 0-10 are the table commit (remove, create, write per shard, the syncs, the replaces, the directory sync). |
| C2 | no | nit | The docs say "each reopen (twice) must equal"; the test reopens twice only on outcomes 0, 6, 12, 16 and 17. | lost_bound_test.cc:433 | "each reopen, and a second on five of the 18". |
| C3 | no | nit | The docs say the four layouts come "each with a flipped byte or a zeroed sector"; only "dropped turns" and "gap, later turn" have zeroed variants (six layouts in all). | lost_bound_test.cc:394-399 | Name the six. |
| C4 | no | gap | A subtler reorder survives. Settling only the bounds before the open record, with the lost marks left to the post-driver pass, fails 0 of 2,880 states. No layout I built makes a `lost` verdict depend on a lost write: the flipped-byte lost layouts stay visible past a new epoch, and zeroing W+1's header still bounds at 3. The order of the lost marks is unguarded, and as far as I can show it is not needed today. A1 names bounds only. | 9bc98c `lost-after-open-record` | Optional: a layout whose `lost` comes from a zeroed sector a later turn proves, if one exists, kills it. |
| C5 | no | gap | The suite's teeth against the reorder sit in one layout. Only "gap, later turn, zeroed" fails under the mutant (202 of 306 states), and the "dropped turns" layouts agree under it. If `gap()` stops fitting, the test fails loudly ("a filler lays the gap"), so the teeth cannot silently vanish. | 9bc98c per-layout lines | None needed. |
| C6 | no | gap | Multi-loop ordering is still argued in the journal, not tested in the suite (the earlier durability review's R1). A loop-k-only reorder would survive the one-loop `first_open`. | journal "Rulings"; review journal-bound-first-open R1 | Optional: run "gap, later turn, zeroed" in loop 1 of a two-loop host. |

## Not run

- Reruns of A1, A2 and ASan at c5260a6. The trees differ only in CMakeLists.txt, but `campaign
  status` wants them rerun (`campaign job rerun ...`, plus a fresh mutant job), and that is the
  lead's.
- Multi-loop hosts, EIO and ENOSPC in the first open, nested cuts: the durability review covered
  these at a2d65da and this quest changes no header.
- This reviewer ran as a subagent, not a session titled `detent · reviewer journal-rule5-power-cut
  correctness`.

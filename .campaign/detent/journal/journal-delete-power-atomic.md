# journal-delete-power-atomic: journal

State: waiting on jobs 092944-8e458d 092948-1e81d0 092953-ed1868 092958-d9ccf7 093003-c1b6f0 093007-e218bf 093012-f4f0f0 093017-1b9505 093022-90a2f0 093040-de489f 093040-851527 093041-2eb26f 093041-ee3101
Quest: .campaign/detent/quests/journal-delete-power-atomic.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 3 (correctness review CHANGES at 909f158: C1 blocking; C2-C5 notes), fix at
journal:518a209.

- C1: `delete_group` withdraws a staged close after its first flush (host.h), so a failed flush
  keeps the caller's deferred close. Class: a delete step that changes memory before a mutation
  that can fail with nothing written; the only such step before the flush was the erase (`load`
  leaves the entry as it was, the `deleted` copy is local). Test `failed_flush` (in `refused`),
  closed and released with a deferred close: EIO, entry not in doubt, artifacts kept, exactly
  one mutation (the faulted flush); released: still staged, `commit_closes` 1, closed, reopen
  recovers it closed; closed: a retry deletes. Mutant: mutant/dpa-c1 (journal:4963964, the erase
  back before the flush). Closes C4.
- C3: `verify` no longer admits a lost late close (a's `stored` for close/deferred, c's for
  mate): the late kinds sweep from cut 1, after the flush; crash_finish reaches a recorded delete
  only past the flush. Mutant: mutant/dpa-c3 (journal:73333d7, head without the first flush).
- C2: sync-mode.md's delete row names the flush and `Order::ordered` (before and after the
  renames) against `Order::none`. C5/N6: the delete_group comment names the flush.
- Round 3 jobs (journal:518a209 unless named; branch pushed for CI):
  A1: 261207-092944-8e458d crash_plain, -092948-1e81d0 crash_finish_plain, -092953-ed1868
  crash_split_plain, -092958-d9ccf7 store_found delete_tear; fails-without C3: -093017-1b9505
  crash_plain at mutant/dpa-c3 (b4be76 had 114 failing checks with the loose verify).
  A2: -093003-c1b6f0 full crash, crash_finish, refused (failed_flush); -093007-e218bf
  store_found power, power_one; fails-without C1: -093012-f4f0f0 refused at mutant/dpa-c1.
  A3 reruns (strict): -093040-de489f, -093040-851527, -093041-2eb26f, -093041-ee3101.
  A4: suite -093022-90a2f0.
- Local (quiet light, build/): refused 45 checks, crash_plain 6642, crash 2892,
  crash_finish_plain 43421, crash_finish 8092: 0 failures.

Round 2 (durability review CHANGES at 226ccee: D1, D2, G1 blocking; N1, N2): journal main
merged (journal:c02e032, turn_log.h only), fix at journal:416c509.

- D1 (lead's ruling, review option 1): `delete_group` flushes the device as its first mutation,
  so no cut of the delete keeps an earlier unflushed commit of its slot torn. Class: an unordered
  table commit of the slot, unflushed, right before step 2. Transitions and tests (host_delete
  `crash`/`crash_plain`/`crash_finish*` kinds): the group's own close (`closed late`), its deferred
  close by `commit_closes` (`closed late deferred`), a slot mate's close (`closed, mate closed
  late`). Each sweeps cuts 1..20 (cut 0 is before the delete's first mutation: the close's own
  cut, see Rulings 7). Local: 0 failures at the fix; at mutant/dpa-d1 (journal:370af35, no flush)
  all three fail at cuts 1-6, 9-11, 17, 19 (114 checks). Reviewer probe close_then_delete
  unflushed at the fix: 0 lost of 210 (was 19 of 200).
- D2: `Host::Order` is `none` or `ordered`; an ordered commit's files' sync and its directory
  sync are both ordering points, so a split node's removal (and step 2's artifact removals)
  never reach the disk ahead of the renames. Class: an ordered commit followed by a removal.
  Transitions: step 2 with artifacts, step 2 without (test `crash_split_plain`, closed and
  released, both split the root: 0 failures), step 4 and the finishing open's commit (Rulings 8).
  mutant/dpa-d2 (journal:9f9dab6): 226ccee's before/around plus the flush.
- G1: group-lifetime.md power table remeasured (store_found power/power_one at the fix: 46/48/55/57
  mutations, torn 0); delete_tear text no longer says it fails. CHANGELOG and host-delete.md Cost
  wait on the A3 benches (docs-only commit).
- N1: host-delete.md Ordering now says the open needs no other order only after a power cut, and
  names the kill-then-power-cut open as open and pre-existing (261207-041454-4cd435 at the parent,
  full mode). No mechanism change. N2: the full-mode directory fsync is stated.
- failed_commit's fault stays the second sync_directory-kind op (the ordering point after the
  rename); the flush is op::flush_device.

Round 1 (226ccee) jobs: cancelled by the lead except 261207-033916-01819e (fails-without at
1c7dab5) and the A3 before benches at 1c7dab5 (0fb335, fbd39b, bdd0c8, e9dc87).

Round 2 jobs (journal at 416c509 unless named; strata at strata:55d559d8, journal ref 416c509):
- A1: 261207-044217-c779fc (crash_plain), -044220-c94271 (crash_finish_plain), -044223-7fc15c
  (crash_split_plain), -044226-3a0d51 (store_found delete_tear).
- A2: -044236-b4be76 (fails-without crash_plain at mutant/dpa-d1, journal:370af35),
  -044240-f9d424 (fails-without crash_split_plain at mutant/dpa-d2, journal:9f9dab6),
  -044243-34fb26 (full crash, crash_finish, refused), -044247-4c6afa (store_found power,
  power_one).
- A3 after (strict, 50 deletes): -044301-486b77 plain 1, -044306-694b0f full 1, -044310-6ecd28
  plain 2, -044313-17455b full 2; before at 1c7dab5: 261207-034053-0fb335, -034055-fbd39b,
  -034058-bdd0c8, -034100-e9dc87.
- A4: suite -044319-a5fdc7; CI on the pushed branch (416c509).
- Probes (strata, not criterion evidence): -044331-78598b plain power equal (A1b), -044335-a08f83
  plain power distinct, -044340-7953c4 plain kill, -044346-3ff6d4 full power, -044353-87bdb5 full
  kill, -044359-7ebfcd seeds 1-41 annotated (N3: count `marker 1`). Reviewer probes from my copy
  (.scratch/dpa/psrc, slot_files renamed): -044403-45d48d close_then_delete unflushed, -044410-b18ced
  split_before.

## Next

Round 2 attribution (this session), strata at 55d559d8 throughout:
- Round 2 journal jobs all passed or hold (c779fc c94271 7fc15c 3a0d51 34fb26 4c6afa a5fdc7;
  fails-without b4be76 f9d424), read whole; A3 benches read whole (host-delete.md Cost).
- The five strata probes 78598b a08f83 7953c4 3ff6d4 87bdb5 ran NO case ("refound: 0 cases",
  exit 1: the words went as one quoted argument): void, not failures; d6d638 45c18e cd3563
  ffcbcc void the same way (zsh kept "$w" one word). Rerun with the words split, journal at
  416c509, all ok: 261207-075410-e6fedc (A1b plain power equal, 4 cases), -075657-89e682 (plain
  power distinct, 4), -075659-a85650 (plain kill, 8), -075702-e5ddf9 (full power, 8),
  -075705-a6859e (full kill, 8). Full kill and full power pass: nothing to attribute.
- N3, seeds 1-41 annotated: 7ebfcd (416c509) has 0 `marker 1` refusals, against 365 at journal
  main (261207-075511-2caadb, a2f10bf) and 115 at 226ccee (1a83ce). Its 88 refusals are all
  `[status 3, incarnation 0, marker 0]`: cuts before the marker is durable, the close's tear
  (main has 70). Aborts (exit 134): the same 9 seeds' cases at every commit.
- Per-cut against main, 7ebfcd shows 363 refusals gone and 132 new failures (49 "records equal
  a replay", 37 "turn log lost", 20 ENOENT, 18 marker-0 refusals, 6 "artifact metadata", 2
  "durable head below base"), all at cuts before the delete. Cause: strata's crash test depends
  on the process's history (earlier cases and earlier cuts in the same process). Proof, local
  (.scratch/detent/journal-delete-power-atomic): seed 3 one none index 4-8 fails at main run
  alone and passes at main after the other three cases. Each case alone (164 processes per
  commit): main and fix identical except 650 refusals gone at the fix and seed 17 two
  none/quorum index cuts 1-5 and 14-18; traced, those cuts never reach the delete (journal at
  33 mutations at the cut, the delete's flush is the 34th) and no delete or ordered commit runs
  in them; each run alone after only the uncut run, main fails them with the same messages
  (cut 1 replay, 2 turn log lost, 14 marker-0 refusal P_H 5) and fails cut 19 (P_H 7) where the
  fix passes. Jobs recording this: 261207-085752-dd5aa2 (main) and -085745-def655 (fix),
  `strata_isolated.sh`.
- The delete's first cut: at seed 17 journal cuts 32-33 are the last before the marker; both
  commits refuse there identically (marker 0, the close's own tear, Rulings 7); cut 34 (the
  flush done, step 2's first op cut) refuses at main (P_H 7, D1) and passes at the fix. Over 41
  seeds no refusal at the fix reads the marker: none falls at or after the delete's start.

1. Read dd5aa2 and def655 whole; then State ready for review (the lead sends the durability
   reviewer back for the whole mechanism, Host::Order changed).

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261207-044217-c779fc, 261207-044220-c94271, 261207-044226-3a0d51, 261207-044223-7fc15c (journal 416c509; head 909f158 is docs-only); A1b: 261207-075410-e6fedc (strata 55d559d8, journal 416c509) |
| A2 | 261207-044243-34fb26, 261207-044247-4c6afa; fails without: 261207-044236-b4be76, 261207-044240-f9d424; strata probes at 416c509: 261207-075657-89e682, -075659-a85650, -075702-e5ddf9, -075705-a6859e |
| A3 | 261207-044301-486b77, 261207-044306-694b0f, 261207-044310-6ecd28, 261207-044313-17455b (before at 1c7dab5: 261207-034053-0fb335, -034055-fbd39b, -034058-bdd0c8, -034100-e9dc87); docs/mechanisms/host-delete.md Cost, group-lifetime.md power table, CHANGELOG 2026-12-07 |
| A4 | 261207-044319-a5fdc7; CI on the pushed branch |

Examined, not evidence: strata probes 78598b a08f83 7953c4 3ff6d4 87bdb5 d6d638 45c18e cd3563
ffcbcc (void, 0 cases); N3 sweeps 7ebfcd (fix), 2caadb (main), reviewer's 1a83ce 69a1bb
e99a0d; reviewer probes 45d48d (D1, passed) and b18ced (D2, passed) at 416c509.

## Result

`Host::delete_group` flushes the device first and makes both its commits ordered (`Host::Order`
none/ordered: the files' sync and the directory sync are ordering points), as is the open's
commit finishing a recorded delete. Plain-mode power cuts at every mutation leave the group whole
or gone (c779fc c94271 7fc15c 3a0d51), strata's two-disk sweep holds over 41 seeds (0 marker-1
refusals, 365 at main). Cost on macOS APFS: plain 1.40 -> 27.5 ms per delete, full 106 -> 128
ms (strict, 50 deletes x 2 runs each). Docs: docs/mechanisms/host-delete.md (Ordering, Cost),
docs/mechanisms/group-lifetime.md, CHANGELOG.md. Open: N1 (kill then power cut in the
finishing open, pre-existing in full mode); the close's own plain tear before strata's marker
(strata's, marker-0 refusals at every commit); strata's crash test depends on process history.

## Rulings I made

1. Xapiand's journal-delete-released (journal:cf2bebb) is an ancestor of journal:13f7578, already
   on journal main: no overlap left, no message sent.
2. Scope: order only the delete's commits (steps 2 and 4) and the open's commit finishing a
   recorded delete, not every `Host::commit` (review N5). Ordering every commit orders the close's
   commit too, which is what broke strata two-disk (a9da74, 1b6497).
3. Order enum on `Host::commit`, per call, not per-slot state like `founding_`: only the delete's
   own commits and `mark_lost`'s finishing commit (when it holds a deleted entry) pass it.
   `around` replaces step 2's directory sync with an ordering point only when artifacts follow;
   step 3's or step 4's directory sync makes the rename durable before the delete returns, so
   full mode pays no extra flush.
4. `journal_delete_bench` lives in test/delete_bench.cc: bench/ is outside the file set.
5. failed_commit now fails the second sync_directory-kind op (faultfs counts an ordering point as
   one), which is the one after the rename, as the case describes.
6. Not measured, for the lead: at journal main a plain cut may still keep the close's checkpoint
   record without strata's unflushed index commit at P_b (faultfs drops or keeps unordered pushes
   by coin; strata sweeps one draw, seed 1). If so, strata's D3 needs an index flush before the
   close; that is strata's, not this quest's. A probe needs strata's crash seed varied.
7. D1 is held from the delete's first mutation on. A cut before it, right after an unflushed
   close, is the close's own cut: plain mode promises no unordered commit, and ordering or
   flushing the close is what broke strata two-disk. The late-close kinds sweep cuts 1..total;
   the reviewer's probe still sweeps 0..total and passed at the fix (its seeds). Flushing inside
   step 2's commit (after the .pending sync) would leave cuts 1-4 reading the close's tear
   (seen locally), so the flush comes first and step 2 keeps its ordering point.
8. Step 4 never splits: entries encode fixed-width (host_table.h encode_shard) and step 4
   rewrites the shard step 2 wrote with only `mark` changed. The finishing open's commit splits
   only an oversized stored root; it takes the same `ordered` path as step 2, so it gets the same
   ordering point after its renames. No separate test.
9. The flush runs in every flush mode: Host cannot see the IO's mode (no IO query; completion is
   outside the file set). Full mode pays one more F_FULLFSYNC per delete; measured in A3.
10. Not taken (pre-existing, for the lead): the open's own unordered commits (lost marking,
    `settle_damage`) before the finishing commit can tear a slot under a plain cut, the deleted
    entry with it; and N1's kill-then-power-cut open. Both are documented in host-delete.md.
11. The strata probes' "failures" at 416c509 were void runs (0 cases); the rerun is the record.
    strata's crash sweep is order-dependent within a process, so per-cut comparison across
    commits uses each case in its own process; the remaining differences fail at main alone.
    No new journal fix: nothing at 416c509 fails that main does not fail under the same history.
    For the lead (strata's, not this quest's): the test's process-history dependence, the 9
    aborting seeds, and the pre-marker close tear (marker-0 refusals).
12. A1b is tagged `--for A1` (the quest file's criteria are A1-A4; A1b is not one).


## Durability re-review probes (lead)

The re-review (APPROVE at journal:909f158) ran these probes; each fails by design:
- 261207-091113-b4fcd5: a barrier in place of the delete's first flush fails the late-close cases (108 checks): the flush is the minimum on macOS plain mode.
- 261207-091116-147392: a directory fsync in its place fails the same way (114 checks).
- 261207-091123-949acf, 261207-091126-cca8f6: kill then power cut in the finishing open, plain and full: N1, pre-existing, documented, follow-up quest.

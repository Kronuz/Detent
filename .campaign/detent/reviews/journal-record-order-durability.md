# journal-record-order review: durability

Commit: journal:81b07da45b46
Verdict: APPROVE
Date: 2026-12-07

The verdict is the fix review's (section "Fix review" at the end): R1-R6 fixed, each with a test,
code at journal:8ffd0ea (81b07da adds docs only). The first review below was at
journal:a257e79f92b647c0d6fde52bfdbe66637eab5214, verdict CHANGES; its rows stand as written.

The whole mechanism, at a257e79: record-order.md (the three orders, rows T1-T13, L1-L6, O1-O3, the
fixes and tests tables); `Host::commit` (host.h:541-605), `update`, `close_into_table`,
`delete_group`, `create_group`, `open` (host.h:673-729), `mark_lost`, `repartition`, `replace_file`
(host_table.h); `TurnDriver::start`, `stage`, `seal`, `seal_turn` and `completed`
(turn_driver.h); the TurnLog constructor, `write`, `reclaim`, `preallocate` and `recover`
(turn_log.h); `enqueue_turn`, the owned `create`, `recover`, `publish` and `create_shared`
(journal.h); `PublicationSteps` (mutation.h) and `ReclaimMutation` (reclamation.h); the IO
contract (completion:9ca83cc io.h:300-306), PosixIO's ordering point (posix.h:268-277,
posix_sync.h `files_sync_devices`) and faultfs's (faultlab:0d1d33d faultfs/io.h:152-179);
record_order_test.cc whole, the a257e79 diff, the mutant refs (each a257e79 minus one fix), and
strata:9748b770's sealed checkpoint (index.hh:586-600, index_turns.hh:40-90 and 245-262,
index_commit.hh:300-320, manifest_log.hh:1284-1298, turn_seal.hh:200-230). I ran as a subagent of the
lead, so no session of my own carries a title.

Answers to the lead's questions, in order:

1. The table is not complete. It has no row for a sealed or a default-staged turn record (R2),
   for the turn log's open record, which names the last turn the open kept (R1), and its O1 row
   names the owned create but nothing tests it, and the create fails (R5). The rows it has match
   the code they describe (at 518a209, as the table says), and each fix sits where its row says.
2. One ordered path is right: `commit` has one shape (order the `.pending` files, renames, order
   the directory; a found's flushes around the renames), no `Order` is left, the delete keeps
   its first flush. Two things still skip ordering: sealed records (TurnOrder none, no way to ask
   for more; R2) and the open record (R1). And the ordered path changed what a commit promises
   on return in full mode under the IO contract (R4).
3. At a257e79 no sweep of the suite leaves a record naming a missing or torn file in either mode
   (job 261207-160828-acb417, CI run 47951021647), strata's two cases included at the journal
   level (close, block, checkpoint, reclaim). The open after a kill still does, when the kill
   lands inside a turn: the open builds on the dead process's unsynced turn and a cut then loses
   whole groups, in both modes (R1). Strata's own sweep (A3) has not run.
4. The bounds/lose fix is legitimate: before it the base never built (the whole 3,000-byte run
   is split by block headers), and the check is unchanged. The created-and-empty admission is a
   loosened check (D152): it admits a lost acknowledged batch at the last cut in full mode. The
   strict check passes for those two cases at a257e79, but fails for close, commit_closes and
   park (R3, R4).
5. Evidence: below. None of the 18 fails-without, the A3 strata sweeps or the A4 after benches
   has run; the suite and CI are red (R6).

## Evidence I relied on

Read whole (grep FAIL, every line), all at journal:a257e79 unless named:

- 261207-160828-acb417, the check suite (macOS, Release): 161 of 164 pass, every one of the 32
  `journal_record_order_*` cases among them; `journal_sync_seam`, `journal_host_close_in_doubt`
  and `journal_host_split_orphan` fail (R6). It runs the same cases as the head probe
  261207-155422-4dc4e4 (still running when I finished), so I did not wait for that one.
- CI run 47951021647 (GitHub, branch pushed at a257e79): 256 `journal_record_order_*` results,
  32 cases on 8 platforms (linux gcc, clang, arm64, TSan, ASan/UBSan, FreeBSD, macOS x86_64 and
  arm64), all passed; every platform fails the same three suite tests, and ASan's
  `journal_shared_store` times out at 600 s (529.86 s at main's run 47935933234).
- 261207-145858-09b2a6 at journal:aad3de8 (the test, no fix): every plain row fails past its
  operation's commit (layout_new from cut 5, close, commit_closes and park at 11-12, transition,
  block, checkpoint, segment and reclaim from 11), full fails only open_killed at kill 7 (cuts
  1-4) and the created-and-empty harness cuts; bounds and lose never built their base there.
  So each sweep fails without the fixes taken together; one-fix-at-a-time isolation is the 18
  queued fails-without jobs.

## What I checked myself

Scripts in `.scratch/detent/review-journal-record-order-durability/` of the home checkout:
`run.sh PROBE "CASE [MODE]"...` builds a probe inside record_order_test.cc's translation unit
(its Node, Group, sweep, crash draws and bases) and tallies FAIL lines by class. `probe.cc` has
the cases below; `probe_base.cc` is the same without the sealed and staged cases, which need
TurnOrder, so it builds at aad3de8.

- `killed_checkpoint` / `killed_reclaim`: b's checkpoint killed after each of its mutations
  (`power_off_after` then `power_on`: the drive keeps every byte), then the open that recovers b
  (and reclaims) swept under the twelve draws; checks the host opens, b recovers b-state or
  b-new with its files, a and c intact.
- `sealed`, `staged_none`, `staged_ordered`: a new group's checkpoint record naming a 4 KiB file
  written and `sync`ed just before its turn, in another directory of the same disk (strata's
  index, one device), through `TurnDriver::seal`, `stage` with its default order, and `stage`
  with `TurnOrder::ordered`; checks the record never survives without its file whole.
- `owned_create`: the owned journal's create and first append, swept; checks the directory is
  absent or recovers.
- `ack` (full mode): the suite's operations, each sweep tracking how far the act returned; an
  acknowledged step is required (a returned append's batch, a returned close's `closed`).

Results:

- 261207-164420-a09747 (a257e79): `killed_checkpoint` full, kill 23 (the turn written, its sync
  not): cuts 6-7 of 7, 13 crashes lose a and b ("the turn log lost this group"); plain passes.
  `killed_reclaim` kill 23: plain cuts 8-11 (5 crashes) and full cuts 6-11 (34 crashes) lose a and
  b. Every other kill index passes in both modes (49 and 48 of 50 sweeps clean). R1.
- 261207-164420-616ba7 (a257e79): `sealed` and `staged_none`, plain: cut 12 draw 3 "names a
  missing f-2", cut 14 draw 0 "names a torn f-2", each; `staged_ordered` plain 0 failures; all
  three pass in full. R2. `owned_create`: 203 of 504 crashes fail, plain cuts 1-20, full cuts
  1-10: "invalid manifest size" (169) or the owner lock missing (34). R5. `ack`: layout_new,
  transition, checkpoint, reclaim, owned_append and owned_checkpoint pass the strict check;
  close, commit_closes and park fail at cut 14 of 14, after the act returned, in draws 1, 2, 6,
  7 and 8: "a's acknowledged close is durable". R3, R4.
- Attribution. 261207-164907-c673a5 at the F1 mutant (journal:1e53a11, a257e79 without F1):
  `ack full` 0 failures in 11,120 checks, so R4 is F1's. 261207-164907-969bfe at journal:aad3de8
  (main's code and the test, `probe_base.cc`): `ack full` 0 failures; `killed_checkpoint` full
  fails at kill 21 (that commit's turn sync), cuts 5-6, a and b lost, and `killed_reclaim` full
  at kill 21, cuts 5-9, so R1's full-mode loss predates the quest and F6 leaves it; plain fails
  at every kill from 5 there, which the fixes close but for R1's one kill. `owned_create` fails
  there too (plain cuts 1-18, full 1-9): R5 predates the quest.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| R1 | yes | defect | The open after a kill builds on a turn the dead process wrote and never synced (order 3, "names and bytes", record-order.md:26-28, is half done). Recovery keeps that turn because it reads back whole; the new epoch's open record names it (turn_log.h:69, always in a fresh segment, turn_log.h:67) and is synced, but nothing syncs or orders the old segment: F6's point (host.h:676) passes no file, and an ordering point stages only the files it names (completion io.h:300-305; faultfs io.h:152-179). A cut then drops the turn and keeps the open record, so recovery counts the named turn missing as damage (turn_log.h:674) and loses every group the damaged block names: here a and b, acknowledged state, both modes. The table has no row for the open record. It predates the quest in full mode (aad3de8, kill 21); T13's fix closes the names half only. | probes 261207-164420-a09747, 261207-164907-969bfe | Before the TurnLog writes its open record, order the segment holding the last kept turn (`order_files_and_directory` over that file: a turn never crosses a segment and only the newest epoch's last turn can be unsynced, so one file, one sync per open per loop). A row for the open record (condition 8) in record-order.md. Test: `killed_checkpoint` and `killed_reclaim` as record_order cases, both modes; they fail at a257e79. |
| R2 | yes | gap | Sealed records skip ordering and the table does not say so. `seal_turn` pushes each sealed record with TurnOrder none (turn_driver.h:663, `Pending`'s default at 705), `seal` takes no order, and `stage` defaults to none (272). Strata seals its index checkpoint (index.hh:586-600, staged at index_turns.hh:257), whose payload names the head at X: an edit synced with a plain `sync_data` (index_commit.hh:318, manifest_log.hh:1291), with no ordering point before the turn (turn_seal.hh:218-220 drives `commit()`). In plain mode the record survives a cut without its file; strata then refuses the index ("head is older than its turn-log checkpoint", index_turns.hh:79) and the batches the checkpoint superseded are gone. The journal itself never seals (no `seal` call in include/journal), so the files are the caller's, but the API gives a sealer no way to ask for an order. | probe 261207-164420-616ba7 (`sealed`, `staged_none` fail plain; `staged_ordered` passes) | Either (a) `seal` takes the order its records need (or the sealer returns one), and strata's checkpoint seals `ordered` (one device) or `flushed` (two); or (b) record-order.md rows a sealed or default-staged record as the caller's to order, and strata orders its edit (`order_files_and_directory` over the manifest log in place of `sync_data`) in a strata quest. Either way, A1 gets the row and the probe's `sealed` case becomes a test (fails with none, passes with the order). |
| R3 | yes | gap | A2 checks "every acknowledged record", but no sweep can see one lost: each verify admits the pre-operation state at every cut, the last cut (the operation returned) included, and a257e79 widened layout_new and transition to admit a created and empty group there too (record_order_test.cc:249, 309), where at aad3de8 a full-mode loss of the acknowledged batch failed. That is a loosened check (D152); ruling 3's reason holds only before the batch returned. The strict check finds R4. | record_order_test.cc:192-199 (`expect`), 216-220, 249, 309; probe 261207-164420-616ba7 (`ack`) | The sweep records how far the act returned (the probe's `acked`) and, in full mode, requires every returned step: a returned batch, checkpoint or close. Admit created-and-empty only before the batch returned. |
| R4 | yes | gap | In full mode a returned close, `commit_closes` or park is no longer durable under the IO contract. At main an unordered commit ended with `sync_directory()` (518a209 host.h:584); F1 ends every commit with `order_files_and_directory({})` (host.h:580), which the contract says is "not necessarily durable on return" (io.h:300-305), and faultfs models exactly that. So host.h:272's "Close and park are durable when they return" no longer holds in the suite's own model: a power cut after the close returned reopens a open (`stored`). PosixIO's full mode makes its ordering point an F_FULLFSYNC (posix.h:270-276, record-order.md:85), so the shipped backend is still durable; the journal now relies on that, which the contract does not promise. | probe 261207-164420-616ba7 (`ack` close, commit_closes, park: cut 14 of 14, 5 of 12 draws); the same `ack full` passes at the F1 mutant (261207-164907-c673a5) and at aad3de8 (261207-164907-969bfe) | One of: (a) acknowledged commits end with a durable step per the contract (`sync_directory()` after the post-rename point; in full mode a second device flush per commit, measured in A4); (b) the IO contract states that in a durable flush mode an ordering point is durable, as PosixIO already does, and faultfs models it (completion and faultlab, the owner's call); (c) the promise narrows to "ordered on return" (owner's call). Test: R3's strict sweep, full mode. |
| R5 | yes | defect | The owned create leaves a journal that neither recovers nor can be created again. It reserves `manifest` empty (`create_exclusive`, journal.h:236) and makes that name durable (`sync_directory`, journal.h:241) before `publish` writes its bytes; a cut in between, or in plain mode any cut before a device flush, keeps the empty name (recover: "invalid manifest size", journal.h:273) or keeps it without the owner lock `acquire_owner(false)` needs, and `create_exclusive` refuses the existing name. O1 names create (record-order.md:69), F7 does not reach the reservation, and no case sweeps a create. The create was not acknowledged, so no acknowledged data is lost; the directory needs an operator. It predates the quest. | probes 261207-164420-616ba7 (`owned_create`), 261207-164907-969bfe (the same at aad3de8) | (a) Publish the first manifest under a pending name, ordered with the data file and the lock, then link it to `manifest` with a no-replace primitive (`link`, `renamex_np` RENAME_EXCL, `renameat2` RENAME_NOREPLACE), so the name never exists without its bytes and a damaged store still refuses a create; a retried create removes its own leftovers. Or (b), the owner's call: keep the reservation, row it as an interrupted create needing its directory removed, and pin the refusal in a test. Test: `owned_create`, both modes. |
| R6 | yes | gap | The suite and CI are red at a257e79 (A4). `journal_sync_seam` pins one directory sync per table commit (sync_seam_test.cc:117 and the commit_closes checks; now 2 and 32 for 16). `journal_host_close_in_doubt` and `journal_host_split_orphan` arm `RecordingIO::sync_fails` for the directory sync after the renames; RecordingIO does not override `order_files_and_directory`, so IO's default (io.h:306) spends the fault at F1's pre-rename point (host.h:571): the close never renames ("after a restart the group is closed", host_test.cc:270) and the park leaves no children (host_idle_test.cc:415). The code's in-doubt handling covers both points (`close_into_table`), but neither test reaches the after-rename failure it exists for. ASan's `journal_shared_store` timed out. | job 261207-160828-acb417; CI run 47951021647 (8 platforms) | Arm the fault for the post-rename ordering point (a countdown on `sync_fails`, or an override of `order_files_and_directory` with its own hook) so both tests reach their scenario again; update sync_seam's pins to the new shape with A4's cost; give ASan's `journal_shared_store` headroom or find its slowdown. |
| N1 | no | gap | msg-1 (lead, 16:04) is unanswered: record-order.md does not list the delete's ordering points in order for consensus-journal-pin. | `campaign status journal-record-order` | Name them in order in record-order.md; answer msg-1 in the journal. |
| N2 | no | gap | A4: record-order.md has no Cost section yet and the after benches (261207-160829-931294, 261207-160831-e6aaa4) have not run; R1, R2 (option a), R4 (option a) and R5 add cost to measure. | journal "Next" 2 | As planned, after the fixes. |
| N3 | no | gap | bounds (T8) and lose (T9-T10) have no run that fails without F1: before a257e79 they failed on the harness; their fails-without (261207-160744-3db5f4, 261207-160746-97b659) are queued. | job 261207-145858-09b2a6 | Read them when they run. |

## Not run

- The 18 A2 fails-without jobs (261207-160728-0f726e through 261207-160804-36ddd0), the A3 strata
  sweeps (261207-160815-409be6, 261207-160817-82f700) and the A4 after benches: all queued when I
  finished; I read none. A3 is the only run of strata's plain rows on this journal.
- TSan on the record_order cases beyond CI's linux-tsan job; no exclusive or strict measurement.
- Strata's sealed checkpoint end to end: R2 rests on a journal-level probe and a reading of
  strata:9748b770, not on a strata power sweep that cuts after a sealed checkpoint's turn.
- A two-device layout (strata's index or artifacts on another device than the turn log): no
  ordering point orders across devices; I did not probe `flushed` there.
- Real hardware: every result is faultfs's model of the IO contract; R4 is exactly where the
  model and PosixIO's full mode differ.
- Kills inside the open itself (a kill during its own writes, then a cut) and inside a table
  commit: the kills I swept are the delete's (open_killed) and a checkpoint's (my probe).

## Fix review

Commit: journal:81b07da45b46 (code at journal:8ffd0ea; 81b07da is record-order.md only).
Verdict: APPROVE

A second reviewer, fresh context, run as a subagent of the lead (no session title of its
own). Read: the whole a257e79..81b07da diff (include/journal/host.h, host_table.h, journal.h,
store.h, turn_driver.h, turn_log.h; test/record_order_test.cc, host_idle_test.cc, host_support.h,
journal_test.cc, sync_seam_test.cc; CMakeLists.txt; record-order.md), `Host::commit` and
`Host::open` whole, the TurnLog constructor and `recover`, `TurnDriver::start`, the owned
`create`, `recover` and `publish`/`PublicationSteps`, `Store::create`, and the mutant commits'
diffs against 8ffd0ea. Lead rulings respected: R3's created-and-empty admission holds only while
no batch was acknowledged, and only in full mode (ruling 10; plain promises no acknowledged batch
across a power cut, record-order.md's per-mode table).

### Evidence I relied on (read whole, grep FAIL)

- Suite 261207-181404-0f06db at 8ffd0ea: 175 of 175, 0 FAIL lines; every new case (killed_*,
  sealed, staged, owned_create, both modes), sync_seam, close_in_doubt, split_orphan and the split
  shared_store_sync/_tasks among them.
- A2 head 261207-181009-777c40 at 8ffd0ea: 42 of 42 record_order cases, 0 FAIL lines.
- CI run 47969125234 at 8ffd0ea (checked with `gh run view`): success on all 9 platforms,
  linux-tsan and linux-asan-ubsan included (R6's ASan timeout gone).
- A3 261207-181251-321206 (strata:9748b770, journal 8ffd0ea, crash seed=1-41 plain): "820 cases:
  ok", 0 FAIL lines, 0 "holds no group" refusals. It runs strata's sealed index checkpoint end to
  end on R2's fix, which the first review left as "Not run".
- Fails without: the first review's probes are the same cases run at a257e79 (every fix but
  R1-R6) and failed there: killed_checkpoint/killed_reclaim (a09747, R1), sealed and staged_none
  plain (616ba7, R2), the strict `ack` check on close/commit_closes/park full (616ba7, R3/R4),
  owned_create both modes (616ba7, R5), and the three R6 tests red in 160828-acb417. The tagged
  fails-without jobs per finding (journal "Finding to job") are still queued; I checked each
  mutant's diff against 8ffd0ea instead: R1 bb9e297 drops only the L7 ordering point and
  `newest_segment_`; R4 687aae8 drops only the two `sync_directory()` calls; R5 92ce773 reverts
  both R5 commits; F3 83c1f24 makes `turn_order` return none (R2's raise and L3's both); R6a
  493eb50 drops the close's in-doubt mark; R6b 34bb50a drops `remove_orphans`; F1 7a576b7 is the
  rebuilt one. Each is head minus exactly its fix. F2's two read failed-as-expected
  (181021-694ac1, 181026-397842, exit 1).

### Each finding

- R1 fixed. The TurnLog constructor orders the segment holding the newest epoch's last item
  (turn_log.h:68, found in `recover` at turn_log.h:565) before `begin_segment` writes the open
  record; one turn is in flight, so that segment holds the only bytes a killed process may not have
  synced. Row L7 and order 3's wording ("an ordering point that covers them") added. Tests:
  killed_checkpoint, killed_reclaim, both modes. My probe killed_open (below) adds a second kill
  inside the next open: clean.
- R2 fixed by option (a) without an API change: `TurnDriver::start` raises a turn to at least
  `ordered` when it carries any Checkpoint record, staged or sealed (`turn_order`,
  turn_driver.h:60 and 524); `enqueue_turn` keeps only `flushed` for a founding. Row L8 added.
  Tests: sealed, staged (plain fails at a257e79). A3 confirms strata's sealed checkpoint.
- R3 fixed. `held()` (record_order_test.cc:170) requires in full mode the state the last returned
  step acknowledged or the step in flight's; plain admits any prefix (ruling 10). layout_new and
  transition admit created-and-empty only before the batch returned in full; close, commit_closes
  and park require `closed` once the close returned; lose requires lost once it returned.
- R4 fixed by option (a): `Host::commit` (host.h:582) and `replace_file` (host_table.h:183) end
  with `sync_directory()` after the post-rename ordering point; `sync_directory` is the contract's
  durable step. A failure there lands inside `close_into_table`'s in-doubt handling (the commit
  throws, host.h:370 and 499). Cost (a third device flush per full-mode commit) is A4's, pending.
- R5 fixed by option (a) without `link` (ruling 8): `create` reserves nothing; the owner lock
  excludes other creators, the scan refuses a `manifest`, leftovers (lock, initial data file,
  pending manifests) are removed and the manifest's rename is the commit point, ordered after the
  data file's sync and the directory (PublicationSteps' OrderFiles). `Store::create` admits only
  leftover names. Tests: owned_create both modes; journal_test's interrupted-initialization pin
  now checks both sides. My probe takeover (below) sweeps the takeover itself: clean.
- R6 fixed. RecordingIO forwards `order_files_and_directory` unfaulted, so `sync_fails` reaches the
  post-rename `sync_directory()` (close_in_doubt); split_orphan faults the second directory call
  (the post-rename ordering point); sync_seam pins two ordering points and one directory sync per
  commit; shared_store split per driver (ASan green in CI).

### What I checked myself

Scripts in `.scratch/detent/review-journal-record-order-durability/fix/` (`run.sh` as the first
review's; `probe_fix.cc` inside record_order_test.cc's TU). Job 261207-232702-818122 at 81b07da
(fresh checkout), log read whole: 0 failures in every case.

- `killed_open` plain and full: b's checkpoint killed after each of its 25 mutations, the next
  open killed after each of its own (216 double kills), then a third open cut after each mutation
  under the twelve draws (120 crashes each); the host opens, b holds b-state or b-new (b-new in full
  once the checkpoint returned), a and c whole. 156,312 checks, 0 failures per mode. This is the
  first review's "Not run" kill inside the open itself, on L7's mechanism.
- `takeover` plain and full: every cut of a create (identity 7) and its first append that leaves
  no `manifest`, under six draws (74 leftover sets plain, 46 full: the lock alone, the data file
  alone, the lock, data file and a pending manifest, or nothing), then a create under identity 9
  and its first append swept (1,411 cuts plain, 876 full, twelve draws each). Checks: with no
  manifest, a third create succeeds and recovers empty under its own identity; with one, it
  recovers identity 9's held state (never identity 7's data under 9's manifest) and a create over
  it is refused. 0 failures.

### Findings of the fix review

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F-N1 | no | gap | The tagged fails-without jobs for R1-R6 (181153-fe4de5 through 181222-0c234a, 224636-29fd50, 224639-040ba4, 224643-99ab36) and F1's (224425-1c43ea onward) are queued; `land` waits on them. The first review's runs at a257e79 already show each case failing without its fix. | `campaign status journal-record-order` | Read them whole when they end. |
| F-N2 | no | gap | A4's Cost section is still pending (the first review's N2): R4 adds a device flush per full-mode commit and R1 one ordering point per loop per open. | journal "Next" 2 | As planned. |
| F-N3 | no | nit | `Journal::create` takes the lock (`acquire_owner(true)` when none exists) before it scans for `manifest`, so a refused create over a store that lost its lock leaves a fresh `owner.lock` there; and called directly (not through `Store::create`) with no manifest, it proceeds past names that are not leftovers. Neither is a crash outcome. | journal.h:241-246 | Optional: scan before taking the lock, and refuse a non-leftover name in `Journal::create` as `Store::create` does. |
| F-N4 | no | gap | The TurnLog runs `known.settle` (the host's `settle_damage`: mark_bounds and mark_lost commits) before L7's ordering point, so a mark can rest on a killed process's unsynced last turn. It is conservative (it loses or bounds, never names a missing file) and outside the quest's class; I did not probe a kill whose last turn is what makes earlier damage count. | turn_log.h:59 and 68, host.h:757 | Optionally order before `settle`; a probe with damage plus a kill if the owner wants it settled. |

## Not run (fix review)

- The queued fails-without jobs (F-N1) and A4's strict benches; I read none of their results.
- A two-device layout (a caller's files on another device than the turn log): `ordered` does not
  order across devices; ruling 7 states it, nothing probes `flushed` there.
- Real hardware: every result is faultfs's model of the IO contract.
- Strata's close-cut A3 job (261207-181256-760a42), queued.

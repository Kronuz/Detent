# journal-delete-tail: journal

State: ready for review
Quest: .campaign/detent/quests/journal-delete-tail.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2026-12-26: confirm the tail at main (journal:d24d2f7) with exclusive 261226-224642-441cce (stock bench, full, head/pre/head2 x5 rounds, pre = journal:1c7dab5; scripts in Detent/.scratch/detent/journal-delete-tail/confirm.sh). Queued exp1 at once: strict 261226-224715-3739a8 traces every sync syscall (fsync/F_FULLFSYNC/F_BARRIERFSYNC, file, duration) of each delete via PosixIO::replace_sync_calls (probe.sh, delete_probe.cc overlaid on the bench in a copy). Hypothesis 1: slow deletes make more full syncs than fast ones (e.g. turn-log work in forget), not slower ones.
- Confirmed (441cce): head means 113-157 ms, p90 126-202 over 10 runs; pre 108-115, p90 112-137.
- Exp1 (3739a8, 200 deletes): hypothesis 1 wrong in form, right in place. Every delete makes the same 16 sync calls, 7 F_FULLFSYNC. Five always cost a flush (median 20.4-20.7 ms). #3 and #7 (the `sync_directory()` right after each commit's post-rename `order_files_and_directory({})`, both F_FULLFSYNC of the directory back to back) cost 0.01 ms median, or a whole flush in 86 and 78 of 200. Deletes paying 0/1/2 of them: 89/58/53, median 106.2/127.8/148.4 ms. journal:1c7dab5 made 5 flushes. The pair was added by journal:226ccee at host.h commit() and host_table.h replace_file(), the only two sites (swept every order_files_and_directory call).
- Pushed quest/detent/journal-delete-tail at fa03f5b for CI. Queued: A/B f094d7 (exclusive, --for A1,A2, scripts ab.sh), fails-without fa0306, verify 3db59f.
- Fix journal:fa03f5b: post-rename ordering point only where `IO::syncs_need_device_flush()` (macOS plain); elsewhere the following sync_directory persists the renames before return, so later writes cannot overtake them (io.h contract of syncs_need_device_flush). Test: host_delete flush_by_mode counts op::sync_directory (ordering points + directory syncs) for the delete and for replace_file in 6 faultfs models, plus replace_file survives a durable-only crash. Locally: 0 failures with the fix, 10 without (2 sites x 5 non-flushing models); ctest host_delete/store_found/host 87/87 pass. Mutant commit journal:07d39ae (branch quest/detent/journal-delete-tail-mutant). Docs: host-delete.md (Ordering, Cost: the cause with numbers), record-order.md, sync-mode.md, CHANGELOG.
- A/B f094d7 at fa03f5b (exclusive, 5 rounds x 50): full mean of means fix 107.7 ms (runs 105.9-109.0, p90 109.0-111.2); journal:1c7dab5 A/A: pre2 107.7 (106.4-108.3, p90 110.0-121.3), pre 112.6 with one noisy run at 130.7 (others 107.5-108.5, p90 110.1-164.3); main 121.6 (113.0-145.6, p90 126.0-151.8). Plain: fix 28.2 vs main 28.3. Inside the A/A band; 13.9 ms (11%) under main. Docs commit fe57932 puts it in host-delete.md Cost.
- fails-without fa0306 at mutant 07d39ae: exit 1, 10 FAIL lines (holds).
- Suite 3db59f at fa03f5b: 253/254; journal_sync_seam pinned two ordering points per table commit (host_table, commit_closes) in faultfs's default (full) model. Fixed in 57dcb85: host_table runs macOS full (1) and plain (2); commit_closes by syncs_need_device_flush(). Local ctest sync_seam passes. Same class as the fix's sweep: every test counting a commit's ordering points (grep counts.orders / op::sync_directory): host_delete flush_by_mode, sync_seam host_table/commit_closes; no other test pins them (suite otherwise green).
- Rerun A/B and verify at 57dcb85 (test/docs commits count as code): A/B 9a705b agrees with f094d7 (numbers in Evidence); suite 1172eb 254/254.

## Next

1. Nothing: every criterion has passing evidence at journal:57dcb85; the lead reviews or lands. The mutant branch quest/detent/journal-delete-tail-mutant (journal:07d39ae, local only) backs fails-without 261226-232350-fa0306.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Other jobs: confirmation 261226-224642-441cce (exclusive, tail present at d24d2f7); suite 261226-232356-3db59f at fa03f5b failed journal_sync_seam (fixed in 57dcb85). Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | exclusive A/B 261226-234641-9a705b at journal:57dcb85 (passed; removing the step moves full mean 116.4 -> 107.6 ms, p90 125.1-154.9 -> 109.2-114.0); cause traced by strict probe 261226-224715-3739a8 at journal:d24d2f7 (200 deletes: the two redundant F_FULLFSYNCs) |
| A2 | 261226-234641-9a705b: fix full mean 107.6 ms (107.0-108.0), p90 109.2-114.0, inside journal:1c7dab5's A/A band (pre/pre2 means 106.3-111.6, p90 109.8-121.8); plain unchanged (28.0 vs 28.5). fails-without 261226-232350-fa0306 at mutant journal:07d39ae (passed: 10 FAIL lines in flush_by_mode). Crash suite (host_delete crash*, store_found power/delete_tear) inside suite 261226-234645-1172eb |
| A3 | suite 261226-234645-1172eb at journal:57dcb85 (passed, 254/254); CI run 52064709627 at 57dcb85 (green, 9/9 jobs; at fa03f5b run 52062451949 failed only journal_sync_seam, fixed in 57dcb85) |

## Result

Cause: in macOS full mode each table commit made `order_files_and_directory({})` after its renames and then `sync_directory()`, two back-to-back `F_FULLFSYNC`s of the directory; the second cost 0.01 ms or a whole device flush (~20 ms) depending on what the device held. A delete has two commits: 0/1/2 paid = ~106/~128/~148 ms (trace 3739a8). Fix (journal:fa03f5b, `Host::commit` and `host_detail::replace_file`): the post-rename ordering point only where `IO::syncs_need_device_flush()` (macOS plain); elsewhere the directory sync persists the renames before return. Effect (exclusive 9a705b): full-mode delete mean 116.4 -> 107.6 ms, p90 125-155 -> 109-114, inside 1c7dab5's A/A band; plain unchanged. Every table commit (close, create, park, commit_closes) and the layout in full mode and on Linux make one directory sync/flush less. Docs: docs/mechanisms/host-delete.md (Ordering, Cost), record-order.md, sync-mode.md, CHANGELOG.md. Tests: host_delete flush_by_mode, sync_seam host_table/commit_closes. Left open (lead): a full-mode ordering point as `F_BARRIERFSYNC` in completion would leave one flush per commit (~3 per delete), a completion contract change.

## Rulings I made

- The confirmation and exp1 ran without `--for` (the tool held `--for` while State was working); A1's tagged evidence is the A/B that removes the step.
- Fix in journal, not completion: dropping the redundant point relies only on the existing `syncs_need_device_flush()` contract (false: no sync leaves writes in the drive cache). A wrapper that does not answer says true and keeps the point. Not done, for the lead: making full mode's ordering point an `F_BARRIERFSYNC` in completion would leave one flush per commit (about 3 per delete), a completion contract change.
- The test is folded into `flush_by_mode`: a new CTest case needs CMakeLists.txt, outside the file set.
- Crash behavior: plain mode makes the same calls (crash_plain counts unchanged); full and Linux sweeps cover every cut and stay whole-or-gone; cut indices shift by one op per commit there.

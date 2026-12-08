# journal-delete-power-atomic review: correctness

Commit: journal:909f158fd169d35a2d2ed520caec8a872ffb28e1
Verdict: CHANGES
Date: 2026-12-07

Reviewed `git log main..909f158` (1c7dab5, 226ccee, c02e032, 416c509, 909f158) through the
correctness lens, outside crash behavior, which the durability review (APPROVE, same commit)
covers. Read whole: `delete_group` (host.h:349-376), `update` and `commit` (host.h:520-603),
`mark_lost` (host.h:789-807), `close_group`, `commit_closes`, `hold`, `settle`, `load`; the IO
contract and PosixIO for `flush_device` and `order_files_and_directory` (completion:9ca83cc
io.h:273-306, posix.h:255-300); faultfs's model of both; the test diff and the docs diff.

## Evidence I relied on

- `campaign status`: A1-A4 met at journal:416c509 (909f158 adds docs only); suite a5fdc7.
- The durability review's reading of c779fc, c94271, 7fc15c, 34fb26 (crash sweeps, both modes).
- Fails-without, read here: 261207-044236-b4be76 at journal:370af35 is the head with exactly the
  first flush removed; it fails on test checks (114, "mate closed late" failing at cuts 1-6, 9-11,
  17, 19), not on a build. 261207-044240-f9d424 at journal:9f9dab6 is the head with
  `Order::ordered` reverted to the reviewed `before`/`around`; it fails 5 checks,
  `crash_split_plain released` cut 14. Each kills what it claims.

## What I checked myself

Scripts in `.scratch/detent/review-journal-delete-power-atomic-correctness/` of the home
checkout: `run.sh CASE...` builds `probe.cc` inside `host_delete_test.cc`'s translation unit at
the job's journal checkout. Cases: `flush_fail`, `order_fail`, `late_strict`.

Risk 1, the error paths. Job 261207-092353-4ec837 at journal:909f158:

- The first flush fails (faultfs `flush_device` EIO), closed group: `delete_group` throws EIO;
  the entry is unchanged by value (incarnation, state, mark, high, base, manifest, `in_doubt`
  false); the directory listing and the artifacts are unchanged; a retry deletes; the reopen
  reads `deleted`, the slot mate keeps its checkpoint, and the id starts empty. No lock is held
  across the flush (`holds_mutex_` only inside `holding()`), and nothing else is left half done:
  `load` leaves the closed entry resident, as `update`'s own failure does, harmless.
- The same with a released group whose close is staged (`Close::deferred`): the staged close is
  gone after a delete that wrote nothing, the group is not in doubt, and `commit_closes` closes
  0, so the group stays open (status stored) where the caller had closed it. 3 failing checks:
  finding C1.
- The first ordering point fails (before the rename): the delete throws, the entry is closed and
  in doubt with a `.pending` left; the reopen finds it whole and a delete after it succeeds. This
  is main's behavior for a failed `sync_files` (in doubt although nothing was renamed:
  conservative), unchanged.

Risk 2, `Host::Order`. `Order::ordered` is passed at host.h:369 and :375 (`delete_group`) and
:806 (`mark_lost`, only when it finishes a `deleted` entry; a mixed set of lost and deleted
entries is ordered as a whole, which only adds ordering). Every other `update`/`commit` caller
takes the default `none`, whose calls are main's (`sync_files`, `sync_directory`). On every
backend an ordered commit is at least what `none` was: Linux and FreeBSD map it to
`sync_files_and_directory` (one more directory fsync), macOS full to `fsync` plus `F_FULLFSYNC`,
macOS plain to a barrier where `none` gave a cache-only fsync. No new shared state: `Order` is a
parameter; `orphans_`, `nodes_` and `shards_` stay per slot, owned by one loop; the flush and
ordering points are IO calls, thread-safe per the IO contract, and device-wide, so a concurrent
loop's writes only gain ordering. No lock is held across any of them, and no lock order changed.

Risk 3, `delete_group`'s contract. Every refusal (missing id, deleted id, held, staged or in
flight, in doubt, failed driver) precedes the flush; `refused` and `failed_turn` assert
`disk.mutations()` unchanged, and faultfs counts the flush as a mutation, so the flush cannot
slip ahead of a refusal unnoticed. An append, hold, close or create of the same id runs on the
same loop and is refused or serialized by the `holding`/`staged` checks; the IO is synchronous,
so nothing interleaves during the flush. The host has no shutdown path a delete can race:
`delete_group` runs on the loop, and the host outliving its loops' callers is the caller's
contract, unchanged here.

Risk 4, the tests. `crash_in`, `crash_finish_in` and `crash_split_plain` check by value: the
recovered checkpoint and batches, the artifact set, the deleted entry, the slot mates' records,
and that a gone id starts empty. `store_found_test`'s torn check now fails in every variant
instead of being admitted in plain mode. One looseness (C3): `verify` admits `stored` for the
late kinds at every cut. Job 261207-092336-0acca4 at journal:370af35 (no first flush) reads the
close lost on 70 of 190 outcomes per late kind, at every cut; job 4ec837 at the head reads it on
0 of 200. The admission is needed only at cut 0, which `crash_in` skips.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| C1 | yes | defect | `delete_group` withdraws a staged close (host.h:360) before its first flush (host.h:367). When the flush throws, nothing was written and the group is not in doubt, yet the close the caller staged is gone: `commit_closes` closes 0, the group stays open, and a `closed` hard state passed to `Store::close` is lost. At main every failure after the erase set `in_doubt`, which `commit_closes` skips anyway, so this is new with the flush. (Durability N5, confirmed by a run.) | 4ec837 `flush_fail`: "deferred" cases, 3 failing checks; host.h:360, 367 | Move `closes_[loop(group)].erase(group)` after `io_->flush_device()`, before the first `update`. Test: in `host_delete_test` (`refused` or `failed_commit`), a released group with a deferred close, `flush_device` faulted once: the delete throws EIO, `staged_close` stays true, `commit_closes` returns 1 and the group reads closed; a `--fails-without` job at 909f158. If the lead rules the withdrawal intended, document it in host-delete.md step 1 and pin it with the same test inverted. |
| C2 | no | nit | sync-mode.md's new row says the delete orders "before the renames and, when artifacts follow, after them": that is the reviewed `before`/`around` shape. Every ordered commit now orders after the renames too, and the row omits the delete's flush. | `git show 909f158:docs/mechanisms/sync-mode.md`, the delete row; host.h:575, 584 | "before and after the renames, after one device flush" |
| C3 | no | gap | `verify` admits `stored` for the late-close kinds at every cut, but `crash_in` starts them at cut 1, where the flush has settled the close. A close lost after the delete began passes the test, which is the outcome strata's two-disk sweep needs ruled out. | 0acca4 (no flush: 70 of 190 per late kind read the close lost), 4ec837 (head: 0 of 200) | Admit `stored` only in `crash_finish_in` (whose cuts start at 0), or only at cut 0 |
| C4 | no | gap | The flush's failure path has no test; `failed_commit` faults only the post-rename ordering point. C1's test covers it. | host_delete_test.cc:600-640 | With C1 |
| C5 | no | nit | As durability N6: the `delete_group` comment (host.h:349-351) credits only the ordered commits; the first flush holds the order after an unflushed close. | host.h:349 | Name the flush |

## Not run

- The suite, sanitizers (TSan included), CI and the A3 benches: relied on through `campaign
  status`, not rerun.
- Crash and power-cut behavior: the durability review's.
- The ordered commit on real Linux and FreeBSD backends: read from completion:9ca83cc, not run.
- A failure of step 4's ordered commit (after the artifacts' removal): unchanged from main except
  for the order; not probed.
- This reviewer ran as a subagent, not a session of its own, so no session title applies.

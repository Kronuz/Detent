# journal-store-found review: durability (and correctness)

Commit: journal:cbb84755dd845a725d93ec0a8bf088cffa9687ed
Verdict: CHANGES
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

This file covers both lenses the quest names (durability and correctness);
`journal-store-found-correctness.md` points here.

## Evidence I relied on

- A1 261201-204049-4146b5 (`store_found_test whole`, exit 0): sequence, base, identity, both
  artifacts' bytes, no batch, the publication as the group's first log record, a batch after it at
  `sequence + 1`; same host and two reopens.
- A2 261201-204056-f09e4b (`cut`, exit 0): fresh 24 mutations, deleted 24, abandoned 26, each cut
  ended 18 ways: 1,386 outcomes, 1,306 absent, 80 whole, 0 failures (7,997 checks). Matches the
  docs' cut table. Fails-without 261201-204107-31cb41 at the mutant journal:29779bb (exit 1, 878
  failures; see N5 for the reason it fails).
- A3 261201-204102-ef8707 (`refused` and `abandoned`, exit 0): each refusal checks the error's type
  and text, the table entry and artifacts left as they were, nothing staged, the Store unfenced.
- A5 suite 261201-204117-846749 (Release ctest, exit 0); CI run 46811668084 on the branch at
  cbb8475: success (ASan, TSan, Linux matrix).

## What I checked myself

Scripts in `.scratch/detent/review-journal-store-found-durability/` (home checkout): `run.sh CASE
[-DPROBE_NO_FOUND]` compiles `probe.cc` (header-only, against the job checkout's `include/` and its
FetchContent deps in `build/_deps`) and runs one case; exit 1 when a checked property fails.

- 261201-205650-a55014 at cbb8475 (`failed_publication`), exit 1: the publication turn's barrier
  sync fails after its effect (faultfs `fault{sync, 1, EIO, after}`: the record is on the disk, EIO
  reported, the loop fails). Retry 0 (no retry), plain reopen and durable-only crash: whole. Retry
  1 (`found` again) and retry 2 (`found` again plus one artifact): `found` is accepted on the
  failed loop, removes 2 of 2 of the failed publication's artifacts, and the reopen reads `stored`
  and `recover` throws "faultfs open: No such file or directory". F1.
- 261201-205652-d7751b at cbb8475 and 261201-205655-a3c8dc at main ad42bb7
  (`create_failed_status`): `Store::create` whose first turn fails at its barrier, then released,
  before settle: `none` at cbb8475, `stored` at main; held, both `stored`; settled, both `none`. N4.
- 261201-205657-20758b at cbb8475 (`orphan`): a founding with one artifact cut before its
  publication. Three reopens: `none`, the open entry still in the table (incarnation 1, serials
  0-64), 1 orphaned artifact each time (N3). Then one flipped byte in a neighbor's later
  acknowledged turn (in a block's first sector, and in a payload sector): recovery `damaged`, the
  founding `lost`, its artifact removed, `found` refused for good (N2).
- 261201-205659-e9d4fd at main ad42bb7 (`silent`, out of scope), exit 1: N6.
- Code read: `Journal::found`/`create_shared`/`enqueue_turn` (every record staging site:
  journal.h:363, 402, 475, 607, 641; only `enqueue_turn` stages while founding, and
  `start_append` and `close` refuse first), `Host::status`, `released`, `settle`, `hold`,
  `create_group`, `delete_group`, `commit`, `open`, and the turn log's verdict for open entries
  (turn_log.h:738-741).

Answers to the lead's questions:

1. Absent or whole under power cuts: yes (f09e4b). The hold is memory only. The table entry
   becomes durable at the first artifact's serial block (`next_artifact` -> `update` -> `commit`,
   cuts 0-5) or at a neighbor's `before_turn`, always before any artifact name exists; a reopen
   reads that open entry with no record as `none`. A cut between the artifact syncs and the record
   (cuts 6-22) reopens absent with orphans. No table rename follows the record: the entry was
   committed earlier, so the record's barrier (cut 23) is the single commit point. Under an I/O
   error instead of a cut, F1 breaks it.
2. A founded-but-unpublished group: the open entry stays in the table (resident, in `known.open`
   each open) with its serial block, and the orphaned artifacts stay on disk across reopens until
   the id's next `create` or `found` (or `delete_group`). Not released; bounded by the consumer
   retrying the id (N3). Under a damaged log it reopens `lost`, not absent (N2).
3. Refusals: an existing (stored, closed) id throws `logic_error` and changes nothing; a held one
   `EWOULDBLOCK`; append, close and a publication at another sequence refuse without staging or
   fencing (ef8707, by value). A lost id refuses through `create_group`'s status check (code read).
4. cbb8475 keeps every internal path of `Store::create` and `recover` as before: both call `hold()`
   first, which settles, so `released()` is false wherever they read `status`. The one visible
   change is `Host::status` between a create's release and the next settle when its first turn
   failed (N4).
5. Tests check values (identity, sequences, artifact bytes, error text, entries, artifact names).
   The mutant fails in the right state, `stored` before the publication from cut 7, but through an
   exception rather than the value check (N5).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | A founding whose publication turn fails after the record reached the disk (barrier EIO after effect) reads `none` once released, and `found` of the id on the failed loop is accepted: `create_group` removes the failed publication's artifacts, and the reopen finds the group `stored` with a checkpoint whose artifacts are gone (recover throws ENOENT): neither absent nor whole. consensus-create-from-capture's refusal is "status not none", so its retry takes this path. `create_group` has no failed-loop guard, though `delete_group` has one for the same reason ("a failed turn's records may be durable past sequence()"). For `create` the same window holds only an empty first record; for `found` the first record is the capture. | 261201-205650-a55014 (retry 1 and 2, plain and durable-only reopen; retry 0 whole); host.h:278-279 vs host.h:349 | `create_group` throws `system_error(EIO)` when the group's loop failed (`driver_of(group).failed()`), as `delete_group` does, before removing anything; docs rule 4 names it. Test: a `store_found_test` case that fails the publication's barrier after its effect, then `found` again throws EIO and leaves both artifacts, and the reopen recovers whole; fails without the guard (this probe at cbb8475). |
| N2 | no | gap | An unpublished founding whose entry is durable reopens `lost` (id refused for good, artifact removed) when the log has damage anywhere, not `none` as docs rule 3 says: the turn log loses every open entry it holds nothing of (turn_log.h:738-741). Same rule a created group meets when its first turn is lost, but a founding sits in that state for the whole capture write and after any cut until re-founded. Options: document it in rule 3 (and the CHANGELOG line), or keep the text and accept it. | 261201-205657-20758b (both damage placements) | Owner's call; a doc line is enough. |
| N3 | no | nit | An abandoned founding's open entry and orphaned artifacts persist across reopens until the id is founded, created or deleted again; nothing sweeps them. As documented ("the id's next create or found removes them"); bounded by the consumer's retry. | 261201-205657-20758b reopens 0-2 | None needed; optionally say `delete_group` also removes them. |
| N4 | no | nit | cbb8475 is visible to `Store::create` callers in one state: a created group whose first turn failed, after its Store is released and before the loop's next settle, reads `none` (main: `stored`). Internal callers are unchanged (they settle first). The CHANGELOG Changed line could name it. | 261201-205652-d7751b vs 261201-205655-a3c8dc | Optional CHANGELOG wording. |
| N5 | no | nit | The mutant `found-stages-first` fails because its v1 record at sequence 41 reopens as "checkpoint record covers an unaligned sequence" (438 stored outcomes per layout throw), not through `whole()`'s value check; it still fails exactly in the stored-before-publication window (stored from cut 7 of 32). | 261201-204107-31cb41 log | None needed. |
| N6 | no | defect (pre-existing, out of scope) | At main, with no `found`: three acknowledged neighbor turns in one block, three reopens, then one byte flipped in that block's first sector: recovery reports no damage and the neighbor reads `none`, so its acknowledged records are silently gone. Not root-caused; not this quest's change. | 261201-205659-e9d4fd at ad42bb7 (`run.sh silent -DPROBE_NO_FOUND`) | Lead: route to a turn-log quest with this probe as its fails-without. |

## Not run

- Plain flush mode (`set_flush_mode(plain)`, macOS plain fsync) for the found path's cuts: the cut
  loop runs the default full mode only.
- Hosts with more than one loop, and `found` from a thread other than the group's loop.
- The consumer side (consensus `create_from_capture`), and a found at sequence 0 or near
  `UINT64_MAX`.
- Sanitizers locally: CI's (green at cbb8475).
- This reviewer runs as a subagent, not a session of its own, so the session title rule does not
  apply.

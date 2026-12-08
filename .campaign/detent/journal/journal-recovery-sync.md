# journal-recovery-sync: journal

State: waiting on jobs 261208-103238-51b14f 261208-103242-00bdcf 261208-103246-62bdd7
Quest: .campaign/detent/quests/journal-recovery-sync.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Correctness review round 1 (CHANGES, F1 and F2) folded in at journal:125047b (the reviewer
reviewed 2446cb0):
- F1 (mutants.py exits 0 on a kill, so its fails-without jobs recorded failed): 261208-085030-5d2ead
  (L7, 76 FAIL lines) and 261208-085034-63676c (O3, 16 FAIL lines) passed at 2446cb0 with the
  mutant built in `--build`. 125047b changes the test, so both run again at 125047b with
  `--build "python3 test/mutants.py --build NAME -DCMAKE_BUILD_TYPE=Release"` (new build-only mode).
- F2 (served_close cannot fail on the table commit): `host_serve` serves a closed group by its
  status, not by opening it (the reviewer's STATUS patch); new mutant `served-names-unsealed`
  (T13, L7 and the preallocation's sync_directory removed together; one alone survives). Local:
  served_close 0 failures in both modes at the code; at the mutant failing kill 11, 6 FAIL lines
  per mode. Class: every served case whose serve could hide a namespace change by writing its
  own; only a closed group's open commits on a serve (an open group's open writes no table
  record), so served_close is the one case, and served_found keeps failing through L7.
- N1: the doc says O3 syncs before `recover` returns. N2, N3, N4: no change (lead's or
  record-order's).

## Next

1. Fold in the jobs at 125047b; then `campaign accept journal-recovery-sync correctness --confirm
   F1=261208-103238-51b14f F2=261208-103246-62bdd7` with the suite, if the lead asks.

## Blocked on

Nothing.

## Rulings I made

- The plain-mode sweep flushes the device after the restart serves, as a consumer that needs a
  power-loss promise does: plain mode promises no acknowledged record over a power cut without it
  (sync-mode.md), so recovered records get the same promise as acknowledged ones, no more.
- A group the restart cannot recover (a found killed before its publication) counts as unserved
  and is not checked.
- No CHANGELOG entry: no behavior changes.
- The mutant runs use mutants.py with `-DCMAKE_BUILD_TYPE=Release` (the sweep in Debug may pass
  its 180 s bound).
- mutants.py gets a `--build NAME` mode (build only, restore the source) for fails-without jobs,
  and a mutant may list several edits; both modes now restore the source after the build. The
  first round's script outside the checkout (`.scratch/detent/journal-recovery-sync/build-mutant.sh`
  in the home) is retired once F2's test change forced a new commit.
- 16 older mutants.py entries no longer match main's sources (wake-ignores-claim, open-skips-mark,
  group-blind-names, ...): pre-existing, outside this quest's criteria, left as they are.
- served_close's serve reads a closed group's status instead of opening it.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | suite 261208-102516-8f600d (passed at 125047b; served_* entries, both modes); fails-without 261208-103238-51b14f (L7, served_append full), 261208-103242-00bdcf (O3, served_owned full), 261208-103246-62bdd7 (T13+L7+PREALLOC, served_close full); fails-without at 125047b, pending |
| A2 | strata 261208-102534-c9b145 (passed; 411c5956, journal 125047b; the four sweeps 0 FAIL, 0 BLOCKED) |
| A3 | `docs/mechanisms/recovery-sync.md` (journal:125047b): what a kill leaves unsynced, the existing syncs that make it durable, "The minimum" (no sync added; a clean reopen makes the same calls) |
| A4 | suite 261208-102516-8f600d (passed at 125047b) |

Review findings (correctness round 1):

| Finding | Fix | Job |
|---|---|---|
| C1 (F1) | fails-without built by `mutants.py --build`, the plain test as the command | 261208-103238-51b14f (L7), 261208-103242-00bdcf (O3); at 2446cb0 already 261208-085030-5d2ead (76 FAIL), 261208-085034-63676c (16 FAIL) |
| C2 (F2) | `host_serve` serves a closed group's status; mutant `served-names-unsealed` | 261208-103246-62bdd7 (fails-without), suite 261208-102516-8f600d |

Examined: 261208-102503-8f37e5, 261208-102507-86f0d8, 261208-102512-9cf0bf (exit 127, 0 FAIL:
my submit loop passed the whole label as the build name, a zsh word-split slip; resubmitted as
51b14f, 00bdcf, 62bdd7), 261208-085030-5d2ead and 261208-085034-63676c (passed at 2446cb0, superseded by the
test change), 261208-083246-3b15c5 and 261208-083221-4e6295 (passed at 2446cb0; rerun at 125047b), 261208-083223-d4c0fa and 261208-083228-7e4f82 (mutants.py at L7 and O3,
"failed": mutants.py exits 0 on a kill, so the fails-without read it as a pass; the L7 log shows
76 FAIL lines; superseded by 5d2ead and 63676c), 261208-082834-a66363 (suite at d842da3, passed; superseded by the merge),
261208-082835-6708ed and 261208-082839-811061 (mutants at d842da3, cancelled: superseded).
Lead's message (merge 804b671 before evidence): done, journal:2446cb0; jobs at d842da3 cancelled
and resubmitted at the merge.
Lead's message (option (a), re-scoped criteria): done; the queued jobs all still prove a
criterion (suite retagged A1,A4 by `campaign verify --for A1,A4`, reused), none cancelled.

## Result

No journal code changes. d842da3 adds the served_* cases to test/record_order_test.cc
(CTest `journal_record_order_served_<case>_<mode>`: checkpoint, append, close, found, owned),
two mutants in test/mutants.py, and docs/mechanisms/recovery-sync.md (linked from
record-order.md, order 3). Local mutant runs: L7 removed fails checkpoint/append/found; O3 (owned
recover's sync_directory) removed fails served_owned (kills 8, 32); T13 (the open's first ordering
point) removed, or the new segment's preallocation sync_directory removed: every served case
passes, the names reach the medium through another sync of the same open.

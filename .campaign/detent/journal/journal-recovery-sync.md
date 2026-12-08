# journal-recovery-sync: journal

State: blocked on lead: the hazard is already fixed on main by journal-record-order's L7 (A1's fails-without base, A3, A4); waiting on jobs 261208-083221-4e6295 261208-083223-d4c0fa 261208-083228-7e4f82 261208-083246-3b15c5
Quest: .campaign/detent/quests/journal-recovery-sync.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Waiting on the round's jobs at journal:2446cb0 (d842da3 plus main's 804b671, merged as the lead
asked): suite 261208-083221-4e6295 (A1, A5), fails-without at mutants 261208-083223-d4c0fa
(served-turn-unordered) and 261208-083228-7e4f82 (served-manifest-unsealed), strata A2
261208-083246-3b15c5. Blocked on the lead's ruling below.

## Next

1. On the lead's ruling: (a) fold the jobs into Evidence, A4 as the lead rules; (b) close.

## Blocked on

Lead. Finding: journal main (10168c3) already passes the quest's outcome; journal-record-order's
L7 fix (journal:08893ef, the TurnLog constructor's ordering point over the killed process's last
segment) is what fixed strata's failure. Evidence (local runs, `quiet light`, strata 411c5956
built against the worktree in .scratch/journal-recovery-sync/strata):
- strata `crash full kill later` and `crash plain kill later` at journal 10168c3: 0 FAIL, 0 BLOCKED,
  8 cases ok each.
- The same with L7 removed: full 16 FAIL, plain 14 FAIL + 6 BLOCKED: exactly job
  261208-073236-710122's counts at a2f10bf.
- The new served_* sweep (below) passes at 10168c3 in both modes and fails with L7 removed
  (served_checkpoint kill 31, served_append 17/19/21, served_found 33; both modes).
So A1's "fails at journal-record-order's landed commit" cannot hold: nothing fails there.
Options:
(a) Re-scope to the regression guard (recommended): land d842da3's served_* sweep and
    docs/mechanisms/recovery-sync.md (what a kill leaves unsynced, which existing syncs make it
    durable before a group serves). A1's fails-without runs at the L7 and O3 mutants instead of
    10168c3 (jobs queued); A2 is the strata job at this journal; A3: no sync is added, so a clean
    reopen makes the same calls (the doc's "The minimum"); the segment mutant fails A1; there is no
    single "table sync" to mutate (below); A4 dropped or a doc row "no change", since no code
    changes cost. Strata pins journal >= 10168c3 and moves `later` back into its sweep.
(b) Close the quest as done by journal-record-order; only the strata job as proof. Loses the
    journal-level guard: record-order's killed_* cases cut during the open and accept either
    state, so they never check that what a restart served survives.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | pending: suite 261208-083221-4e6295 (served_* entries); fails-without 261208-083223-d4c0fa, 261208-083228-7e4f82 |
| A2 | pending: strata 261208-083246-3b15c5 (411c5956, --ref journal@2446cb0) |
| A3 | pending the ruling: mutant 261208-083223-d4c0fa; `docs/mechanisms/recovery-sync.md` "The minimum" |
| A4 | pending the ruling: no code change |
| A5 | pending: suite 261208-083221-4e6295 |

Examined: 261208-082834-a66363 (suite at d842da3, passed; superseded by the merge),
261208-082835-6708ed and 261208-082839-811061 (mutants at d842da3, cancelled: superseded).
Lead's message (merge 804b671 before evidence): done, journal:2446cb0; jobs at d842da3 cancelled
and resubmitted at the merge.

## Result

No journal code changes. d842da3 adds the served_* cases to test/record_order_test.cc
(CTest `journal_record_order_served_<case>_<mode>`: checkpoint, append, close, found, owned),
two mutants in test/mutants.py, and docs/mechanisms/recovery-sync.md (linked from
record-order.md, order 3). Local mutant runs: L7 removed fails checkpoint/append/found; O3 (owned
recover's sync_directory) removed fails served_owned (kills 8, 32); T13 (the open's first ordering
point) removed, or the new segment's preallocation sync_directory removed: every served case
passes, the names reach the medium through another sync of the same open.

## Rulings I made

- The plain-mode sweep flushes the device after the restart serves, as a consumer that needs a
  power-loss promise does: plain mode promises no acknowledged record over a power cut without it
  (sync-mode.md), so recovered records get the same promise as acknowledged ones, no more.
- A group the restart cannot recover (a found killed before its publication) counts as unserved
  and is not checked.
- No CHANGELOG entry: no behavior changes.
- The mutant runs use mutants.py with `-DCMAKE_BUILD_TYPE=Release` (the sweep in Debug may pass
  its 180 s bound).

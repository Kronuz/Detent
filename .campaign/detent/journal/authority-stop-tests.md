# authority-stop-tests: journal

State: waiting on jobs 261214-201730-b5f375 261214-202815-b4c9b0 261214-202819-578b39 261214-202822-d88e34 261214-202825-21962a
Quest: .campaign/detent/quests/authority-stop-tests.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 at Detent:5e0a6ce3 (code), jobs in the quest's own slot:
A1 restart_wake x3 261214-202815-b4c9b0; A2 daemon_stop x3 261214-202819-578b39; A1 fails-without at
main's restart_wake.cc 261214-202822-d88e34; A2 fails-without at main's daemon_stop.sh
261214-202825-21962a; A3 suite 261214-201730-b5f375. The first four (261214-20172x) had their options
fused into the command (zsh does not split `$S`) and were cancelled. Probe 261214-193611-217539 starved in the queue
for 40 min and was cancelled.

## Cause (both preconditions, not authority behavior)

- The owned journal's append is one barrier (journal:d2f0907, docs/mechanisms/append.md at
  journal:496f8be): batch writes and one `SyncData`, no manifest create/rename/directory sync. An
  owned journal has no close write (`Journal::close` is shared-only).
- restart_wake: main's round 0 line (job 261214-190514-cb24c6) shows the stop's syncs are only the
  persist's first (101 ms after blocks), 0 delayed after it: the guard counted the persist's manifest
  and directory syncs, which no longer exist. The stop still waits for the write's one barrier.
- daemon_stop: `chmod 500` on the data dir stopped failing because recovery and the election's append
  write only inside the existing data file (no rename, no new file). A directory that cannot gain
  entries is not a fault for the authority until it needs a new file: not a product bug.

## Next

1. Read the round's jobs; if A2 passes, confirm restart.err's reason is the worker fence (EFBIG).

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
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- restart_wake: round 0's persist sync (the one that takes block stage 1) is held in the sync hook
  until `begin_shutdown` returned (`stop_begun`), then counted and delayed 250 ms: the write's whole
  barrier runs within the stop. The guard (`sync_lagged == stop_lagged`) is unchanged.
- daemon_stop: the fault is RLIMIT_FSIZE at the journal data file's size with SIGXFSZ ignored (set by
  the python exec wrapper the script already uses), replacing `chmod 500`. Recovery rewrites only
  within the file; the election's append grows it and fails with EFBIG, so the worker fences in the
  leader wait. docs/mechanisms/server-composition.md row T8 says "a read-only directory": outside
  this quest's file set, for the lead.

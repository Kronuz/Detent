# consensus-snapshot-first-flight: journal

State: ready for review at 61185113d55d (main merged; CMakeLists.txt conflict resolved by keeping both test entries; evidence rerun at the merge)
Quest: .campaign/detent/quests/consensus-snapshot-first-flight.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 code is committed (consensus:4cd5f91): the channel fix, `test/snapshot_first_flight_test.cc`,
`docs/mechanisms/snapshot-channel.md`, the CHANGELOG line. Stopped before jobs: the test has no
ctest entry until CMakeLists.txt registers it (Blocked on).

## Cause (A1)

`SnapshotChannel::receive` stamps a transfer's activity with the channel's own clock `now_`,
the last `run_one` tick (snapshot_channel.h, Begin: `Receiving{..., 0, now_}`; Chunk:
`receiving_->active = now_`). A learner has no snapshot source, so the Driver creates its
`Install` (and channel, `now_ = 0`) at the first transfer frame (driver.h `installing`), feeds
the Begin through `receive` (active = 0), then calls `run_one(tick(g))` in the same
`install_step`. That tick is the loop clock in ms (a host's monotonic clock: far past 60 s), so
`now_ - active >= timeout_` holds at once: `session_closed` cancels the transfer before its
Accepted leaves (the close resets the channel's control output). No Result goes back, so the
leader's flight waits out `snapshot_timeout` (60 s default; Xapiand's 3 s workaround only
shortens that wait); by then the channel has ticked, so the second flight's Begin stamps a
fresh clock and installs. The class: any receive-time stamp on a clock that lags the host's:
a fresh channel (0) and a resting group's channel (as old as the rest); Begin and Chunk stamps.
Core (SnapshotFlight, snapshot_retry_clock, install_) is not at fault: it only times the flight.

Fix: a received Begin or Chunk marks the transfer `heard`; `run_one` stamps `active = now_` at
its tick before the timeout check.

Probe (local, test built against main's snapshot_channel.h, the rest at 4cd5f91; log
`~/.scratch/detent/consensus-snapshot-first-flight/probe-main.log`):

    first: 1 flight(s), Begin 1, Accepted 0, Result 0, installed 0 after 30000 ms
    76 first-flight checks, 7 failures

With the fix: `first: 1 flight(s), Begin 1, Accepted 1, Result 0, installed 1 after 50 ms`, 81
checks, 0 failures (Result is counted at activation; it is checked after the next commit). `gone`
and `corrupt`: 2 flights, the first released TimedOut after 60000 ms, the second installs; 85
checks, 0 failures each. Each case runs in under 0.1 s.

## Next

1. Jobs (round 1) at consensus:179e777, then CI; then the correctness review.

## Blocked on

Nothing. CMakeLists.txt joined the file set; the ctest block is at consensus:179e777.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261202-011929-5c6b69 (`first` at the merge, passes); fails-without 261202-011911-969d0d (main's snapshot_channel.h: "Accepted 0, installed 0"); cause in the Cause section |
| A2 | 261202-011929-5c6b69 (`first` at the merge); fails-without 261202-011911-969d0d |
| A3 | gone and corrupt: 261201-220904-df5221 |
| A4 | docs/mechanisms/snapshot-channel.md (session lifetime), CHANGELOG.md line, both at consensus:4cd5f91 |
| A5 | suite 261201-220909-75f1ca; TSan of the snapshot and install tests 261201-220920-4352b4; CI on the pushed branch |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- The fix is in the channel, not the Driver: every host feeds `receive` on a clock older than the
  frame (the Driver's fresh channel, a resting group's, Peers' Bulk lane), so the stamp moves to
  `run_one`'s tick. One flag, no new state machine: no lifecycle-table round.
- The class (stamps on a stale clock) has two transitions, Begin and Chunk; both now go through
  `heard`. `first` pins the Begin at the extreme (clock 0); the idle-group variant cannot be
  staged through the Driver (any message steps the group, and its step ticks the channel before
  the Begin), so it shares the Begin's test.
- The test copies driver_install_test's harness, trimmed (driver_install_test.cc is outside the
  file set); a shared harness header is a follow-up for whoever owns both.
- Core (SnapshotFlight, snapshot_retry_clock, install_) is unchanged: it only times the flight.

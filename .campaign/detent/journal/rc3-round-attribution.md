# rc3-round-attribution: journal

State: ready to land
Quest: .campaign/detent/quests/rc3-round-attribution.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Survey at Detent:9c586591 (no runtime code, no jobs): what per-round timing the runtime exposes.
  1. /health: cumulative histograms only (count, sum, buckets: `io_job_settlement_ns`,
     `append_emit_to_response_ns`, `owner_turn_ns`, ...), and the snapshot is republished every
     250 ms (service_runtime.cc:1785), longer than a 167-174 ms round: polling cannot place a round's
     events, and each poll is a TLS handshake on the leader.
  2. Logs: none. main.cc has only test hooks (HOLD_AT, STOP_AT) and fatal messages.
  3. Host tracing: `fs_usage`, `dtrace`, `tcpdump` need root; `sudo -n` asks a password. `sample`
     has no timestamps.
  4. Client: per-transaction admission and receipt times (MixedWriters) only; no server split.
  Conclusion: A1's timestamps are missing; Blocked on names the sites and cost.
- Round 1 code: trace in service_runtime.cc (9 kinds, table below); harness `--trace present|absent`
  (reads `state-N.round-trace`, checks kinds, tiles each leader commit round: `attribute`), F2
  (verify restarts on an APFS clone `<state>.verify`, removed after). Synthetic 3-voter round
  checked the tiling's values locally (no build). Next: smokes, trace and default builds.
- Smokes at 727e318d (light, 2000 records): 270102-035717-e137cf (trace build, `--trace present`),
  270102-035718-dfc5c5 (default build, `--trace absent`). Both passed. Trace smoke: every kind on every voter (leader
  receipts 20, proposals 5, turns 9,896), 5 rounds, residual 0%; its first round spanned the quiet
  before the seed (the anchor commit at the before snapshot), so rounds now start at the first
  commit inside the interval, and each segment also reports owner-turn, own-storage and
  leader-storage busy time (the smoke's `leader_send`, proposed to AppendRequest, was 45 ms mean:
  whether the leader's journal fills it is what those splits show).
- Round at ef978269 (all `--for A1`): trace tests 270102-040857-bc5071 (trace build, light) and
  270102-040900-c09286 (default build, no file); strict 500k seeds r1-r3 270102-040915-b04b1f,
  270102-040920-2594db, 270102-040926-a083e4 (after the trace test), strict behavioral verifies
  270102-040918-0c2fb2, 270102-040924-19faab, 270102-040929-cc629b (each after its seed). State
  dirs `.scratch/rc3-round-attribution/trace-500000-rN` in the home.
- Round at ef978269 ended, all exit 0 (logs read whole). Seeds r1-r3 178.490, 179.296, 180.340 s;
  1,049, 1,048, 1,053 rounds, mean 170.0-171.1 ms, p50 150.9-152.4 ms, unplaced 0.0%; verifies
  read all 500,000 after restart (10.4-10.7 s). Trace test: every kind on every voter; default
  build: `trace absent: None`. Written up in docs/perf/ingestion-calibration.md "Round attribution".

## Next

1. Nothing for the contributor: the lead writes A3's PLAN.md row from the proposal below and lands.

## A3 proposal (for the lead's PLAN.md row)

Largest part: the leader's serial storage on the commit path, 78.1-80.9 ms of each 170.0-171.1 ms
round (45.9-47.3%, r1-r3), all of its settlement (none runs off the path) and overlapping a
follower's journal by only 1.0-1.4 ms per round. 65.7-69.3 ms of it lie between the proposal and
the commit: 28.5-29.8 ms before the AppendRequest leaves (`leader_send`, 90-92% leader storage) and
37.3-39.5 ms after the follower's ack (`to_commit`, 81%). The leader's own first Write after the
proposal is never the quorum's second branch; the commit waits on its later jobs.

Fix quest (proposed): "the leader's journal leaves the replication path". Step 1 (measure): tag
each leader storage job with what it serves (entry append, its sync, commit or applied record,
listing) so the trace names the jobs `leader_send` and `to_commit` wait on. Step 2 (fix) by that
result: send the AppendRequest at the proposal beside the leader's journal (bound: the follower
branch, 28.5-30.9 ms per round, 17-18%), and/or one Write job per round instead of about 4.5
(bound: 3.5 x 15.5 = 54 ms, 32%). Attributed cost: 65.7-69.3 ms per round (38.5-40.5%).
Second part, for a later quest: commit to reply, 42.0-47.5 ms (24.6-27.9%), holding 19.7-22.3 ms
per round in which the leader neither turns nor stores (unnamed by this trace).

## Blocked on

Nothing. msg (lead ruling, quest Decisions at Detent:8602a9b5): done as ruled. The trace is compiled
only under `-DDETENT_ROUND_TRACE` in CMAKE_CXX_FLAGS of the harness's trace build dir; no option,
variable or main.cc change; one file at stop; F2 folded in. The quest's `service_runtime.hh` does
not exist; every change is in service_runtime.cc.

## Round trace lifecycle (the design, before code)

One per voter process, compiled only under DETENT_ROUND_TRACE; a default build compiles none of it.
Kinds 7-9 were added while building: the pre-send path (receipt, HTTP admission, the owner's
5 ms batch hold at the queue, encoding) is otherwise one untimed gap. Each event is 32 bytes: steady_clock ns `t`, `kind`, `detail`, `a`, `b`. All three voters read the
host's one steady clock, so their events order without mapping.

| Event (kind) | Site in service_runtime.cc | t | detail, a, b |
|---|---|---|---|
| 1 JobAdmitted | `dispatch`, `storage_flight.emplace` | the Flight's admission | first primitive kind; 0; 0 |
| 2 JobEnded | `dispatch`, settlement observe | the driver's end (set in its completion callback) | 0; settled ns (owner sees it); fenced |
| 3 Send | owner loop, `take_network_actions()` | the turn's send | 0 AppendRequest / 1 AppendResponse; peer; last index (previous + entries) or matched |
| 4 Commit | owner loop, after `node.service` | when `committed()` rises | 0; committed; applied |
| 5 Receipt | completion loop, a Command's `complete` | the reply is ready | 0; completion index; request id |
| 6 Turn | owner loop head to `owner_turn.observe` | turn start | 0; duration ns; CPU ns |
| 7 Admitted | proposal accepted, per task | the task's HTTP admission (deadline - timeout) | 0; proposal id; 0 |
| 8 Proposed | `propose_prepared` Accepted | the proposal | 0; proposal id; tasks |
| 9 Taken | a Command popped from `queue_` | the owner takes it | 0; its admission ns; 0 |

States: Recording (from the runtime's start) and Written (at stop, after drain, beside the final
publish_health). Events only append; nothing is read while recording. Stop writes
`<directory>.round-trace` (a sibling of the journal directory, as `.history` is: the journal's
inventory never meets it) as a header (magic `DETENTRT`, version 1, record size, count) and the
records; no sync (a trace, not state). A crash leaves no file; the harness then fails the run.
Capacity: 2^20 records reserved (32 MiB); growth past it allocates, never drops.

Round (harness): the interval between two leader Commit events. Its critical path: previous commit
-> receipts -> the first leader AppendRequest Send covering the new index (client, HTTP and
proposal) -> two branches, the leader's journal (its jobs admitted after that send, up to the one
whose settlement precedes the commit) and each follower's (its jobs between the request and its
AppendResponse Send with matched >= the index), the quorum's later-completing one; ack send ->
commit (transit and leader turn). Within each segment the time is split into job busy, owner turn
busy and idle; idle on the path is the residual.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 270102-040857-bc5071, 270102-040900-c09286, 270102-040915-b04b1f, 270102-040918-0c2fb2, 270102-040920-2594db, 270102-040924-19faab, 270102-040926-a083e4, 270102-040929-cc629b |
| A2 | `docs/perf/ingestion-calibration.md` "Round attribution": every round of r1-r3 tiled into named parts, unplaced 0.0%, with the job ids above |
| A3 | the "A3 proposal" section of this journal; the lead writes the PLAN.md row |

Other jobs examined: smokes 270102-035717-e137cf (trace build) and 270102-035718-dfc5c5 (default
build), both passed at 727e318d, superseded by the round at ef978269.

## Result

What changed: a compiled-in round trace in `src/detent_authority/service_runtime.cc` (only under
`-DDETENT_ROUND_TRACE`; a default build compiles none of it), the harness's `--trace present|absent`
check and per-round attribution in `tests/detent_system/run_ingestion_calibration.py`, and F2 (the
verify restarts on an APFS clone of the kept state). Results: docs/perf/ingestion-calibration.md
"Round attribution". D286's 52-54% residual is placed: each 170-171 ms round is serial, the
leader's journal 29 ms, the follower branch 28.5-30.9 ms, the leader's journal again 37-40 ms,
then commit to reply 42-48 ms and the next proposal's client, hold and encoding 15.5-18.2 ms. The
leader's storage is 46-47% of the round and entirely on its path. Open: the 20-22 ms unnamed wait
between commit and reply, and which leader jobs the send and the commit wait on (A3 proposal).

## Rulings I made

- A2's residual is the harness's `unplaced` (rounds the path cannot tile): 0.0%. The stricter idle
  on the path (neither owner turns nor storage in the segment's process) is reported beside it,
  20.3-33.3%, with its location (commit to reply), not hidden inside the placed parts.
- No kind split of leader jobs within segments: the traces are not kept (only summary.json), and
  the trace records first primitives only; the fix quest's first step measures it.

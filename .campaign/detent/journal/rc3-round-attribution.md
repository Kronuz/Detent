# rc3-round-attribution: journal

State: waiting on jobs 270102-040857-bc5071, 270102-040900-c09286, 270102-040915-b04b1f, 270102-040918-0c2fb2, 270102-040920-2594db, 270102-040924-19faab, 270102-040926-a083e4, 270102-040929-cc629b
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

## Next

1. On the lead's ruling: write the lifecycle table of the round trace (events x sites) in
   docs/perf/ingestion-calibration.md, commit, State "blocked on lead: design check"; then the
   runtime trace, a light smoke (2000 records, every event kind non-zero on every voter), the
   harness's round attribution, three strict 500k seeds at one commit with verifies `--after`.
2. Fold in F2 (rc3-ingestion-calibration): the verify copies the kept state per attempt.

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
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

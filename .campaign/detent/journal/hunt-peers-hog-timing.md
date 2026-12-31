# hunt-peers-hog-timing: journal

State: ready for review
Quest: .campaign/detent/quests/hunt-peers-hog-timing.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Reproduced: late-append under 24 CPU burners failed ~1 run in 10 (committed FAILED). Giving each commit 20 s instead of 2 s still failed in ~1 of 10-20 runs: voters 2 and 3 candidates, voter 1 a follower a term behind, terms climbing, no leader. Cause: compact's 100-200 ms elections (fixed per-voter delays 100/140/180) split when a stalled host takes the one test thread for a few hundred ms. So a timeout was never the fix (D152 agrees).
- Fix (consensus 3bc54a7, pushed to quest/detent/hunt-peers-hog-timing): scenario runs under `patient` {heartbeat 20, rpc_timeout 40, election 400-800}: keeps what the hog needs (every flight late) and drops the churn. Each commit is bounded by appends sent (late_append_budget 100; Cluster::commit takes a `spent` predicate), a count of work; the 20 s wall limit only ends a hang. New CHECK(late > 0): the hog made flights late.
- Measured at the fix, 24 burners: 40/40 pass, slowest commit 544 ms, at most 19 appends per commit (quiet 8-13). Old code under the same burners: 3 of 20 failed.
- Mutant: consensus branch mutant/hunt-peers-hog-timing/drop-late-success (ca7577e): core_replication.h credit_answer returns true for a response matching no flight, so a late success is dropped (the pre-3178a27 behavior).

## Next

1. Lead: review and land; CI on every leg (A3) is the lead's.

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
| A1 | 261230-172830-9db434 passes at 3bc54a7; fails-without 261230-172837-c5ec88 at ca7577e (drops late success): `CHECK failed: committed`, 102 appends sent against the 100 budget, 100 superseded (exit 134) |
| A2 | 261230-172913-e1786e: 20/20 `commits ok` under 24 CPU burners (pipefail on), at most 13 appends for one commit |
| A3 | 261230-172928-2333ff: consensus check suite at 3bc54a7 exit 0; CI legs are the lead's |

## Result

late-append (consensus test/transport/peers_test.cc, 3bc54a7) no longer fails under load: it ran under `patient` timing (compact's heartbeat and 40 ms rpc_timeout, loaded's 400-800 ms elections) and bounds each commit by appends sent (100; 8-19 observed), not wall time. Old test under 24 burners: ~1 in 10 failed, 3 of 20 even with 20 s; the cause was election livelock. New: 40/40 and 20/20 pass. Open: other compact-timing scenarios share Cluster::pump's fixed per-voter election delays and could livelock the same way under heavy stalls; none observed.

## Rulings I made

- The check's premise moves from compact to `patient` timing (elections 400-800 ms): what it proves (late append successes advance commits when every round trip exceeds rpc_timeout) is unchanged, heartbeat and rpc_timeout are compact's; election timing was never part of it. Bound is appends sent, not time (D152).
- The unbounded-by-wall election livelock under load is a harness property (fixed per-voter election delays in Cluster::pump, one thread); not touched for other scenarios, which use compact and pass under load in practice. Reported to the lead in Result.

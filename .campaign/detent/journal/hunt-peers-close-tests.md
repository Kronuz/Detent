# hunt-peers-close-tests: journal

State: waiting on jobs 261227-085841-cd1e9c 261227-085854-a77de4 261227-084817-ce79df 261227-084820-767b7f 261227-084828-3ef8be 261227-084829-b3ca5b
Quest: .campaign/detent/quests/hunt-peers-close-tests.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Round 1 code at consensus:35089dd (0be8f39 drops a committed .pyc; A1 and the suite rerun at it, the A2 mutants stand on 35089dd's peers.h): peers_test.cc scenarios close-stop (Peers<ArmedHost>, a Bulk lane admitted by hand, the host's channel armed to throw, stop(): thrown==1 before it returns, no wake, the awaiting fetch released connection_aborted) and close-fenced (Cluster; voter 1's Worker fenced; its lane ends as a drop, accepted unchanged, no reason); ctest entries consensus_transport_peers_close_stop/_close_fenced; test/transport/peers_mutants.py (close-stop: stop() calls connection->close(); close-fenced: Fenced leaves the lane open).
- FINDING (F7's premise is half wrong): admit's Fenced close cannot reach close()'s catch. `input` is set only on Control lanes (peers.h:778-783), `trusted` only on Bulk lanes (peers.h:749), and the catch is behind `if (connection->trusted ...)`. So close-fenced tests admit's close by its effects, not the catch. Recorded under Rulings.

## Next

1. Wait for the round's jobs; fold in failures; push the branch and record the CI run id.

## Blocked on

Nothing. (Lead may want to correct hunt.md row 50 / F7: admit's Fenced close does not reach the catch.)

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

- close-fenced asserts the lane's close by values (dropped >= 1 on the fenced voter, accepted unchanged since the fence, rejected/version_refused 0, no reason) because the catch is unreachable there (Finding). Its mutant leaves the lane open after Fenced; a mutant using `connection->close()` instead of close() would be equivalent on a Control lane (no session, nothing to notify) and is not written.
- close-stop's mutant is stop() calling connection->close(): the catch is then reached later, from the run's tail, so the test's synchronous checks (thrown == 1 at stop's return) kill it; removing the catch outright would kill the F1 tests too and is not this quest's mutant.

## Jobs (round 1, at consensus:35089dd)

A1 261227-084814-7a2d45 (plain). A2 261227-084817-ce79df (close-stop at mutant 80e9e45d), 261227-084820-767b7f (close-fenced at mutant 036b9b62). Isolation probes (plain, no criterion): 261227-084828-3ef8be (close-stop at the fenced mutant), 261227-084829-b3ca5b (close-fenced at the stop mutant). A3 suite 261227-084832-21adde.

Rerun at 0be8f39 (the .pyc removal): A1 261227-085841-cd1e9c, A3 suite 261227-085854-a77de4 (261227-084814-7a2d45 and 261227-084832-21adde were at 35089dd; the latter cancelled).

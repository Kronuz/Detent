# hunt-peers-close-tests: journal

State: ready for review
Quest: .campaign/detent/quests/hunt-peers-close-tests.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Round 1 failed: close-fenced's check (the fenced voter's own `dropped`) was wrong: admit()'s close ends the lane without an exception in that voter's run, so it counts no drop there (jobs 261227-084820-767b7f, 085841-cd1e9c died at an earlier precondition; probes 092241-d965e6, 092426-e5b84d showed `dropped` flat). The test now counts the drop at the other voters (the lane's far end), baselines every counter after the voters settle, and prints counters when the lane never ends.
- Round 2 code at consensus:5a0d266: close-stop (Peers<ArmedHost>, a Bulk lane admitted by hand, channel armed to throw, stop(): thrown == 1 before it returns, no wake, the awaiting fetch released connection_aborted) and close-fenced (Cluster, voter 1's Worker fenced; peers 2 and 3 see the lane end; accepted unchanged; no reason); ctest entries consensus_transport_peers_close-stop/close-fenced; test/transport/peers_mutants.py (close-stop: stop() calls connection->close(); close-fenced: Fenced leaves the lane open). Probes 261227-092843-fca969 (8 of 8 pass at the head) and 092844-fffeff (8 of 8 fail at the close-fenced mutant, at `ended`).
- FINDING (F7's premise is half wrong): admit's Fenced close cannot reach close()'s catch. `input` is set only on Control lanes (peers.h:778-783), `trusted` only on Bulk lanes (peers.h:749), and the catch is behind `if (connection->trusted ...)`. close-fenced tests admit's close by its effects.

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
| A1 | 261227-093221-434f50, 261227-100304-9ca77a |
| A2 | 261227-100304-9ca77a (plain pass); fails without: 261227-093224-43b39f (close-stop at mutant 0b6090f7: FAIL peers_test.cc:1689 `host->thrown == 1`), 261227-093227-cd13eb (close-fenced at mutant 96608c3c: FAIL peers_test.cc:1725 `ended`); round 1's 261227-084817-ce79df, 261227-084820-767b7f also listed by the tool (the latter died at a flaky precondition); isolation 261227-093228-e00fd2, 261227-093229-e2a3c1; stability 261227-092843-fca969 (8/8 pass), 261227-092844-fffeff (8/8 fail) |
| A3 | 261227-093232-aadd40 |

## Result

consensus:5a0d266, test-only. peers_test.cc: close-stop (stop() reaches close()'s catch itself: one throw before it returns, no wake, the pending fetch released connection_aborted) and close-fenced (admit()'s Fenced close ends the lane: the other voters count the drop, nothing more is accepted, no refusal); CMakeLists.txt: two ctest entries; test/transport/peers_mutants.py: close-stop, close-fenced. F7 correction: admit's close cannot reach the catch (input is Control-only, trusted Bulk-only). Round 1 jobs (35089dd, 0be8f39) and 261227-084817-ce79df, 084820-767b7f are superseded (084820 died at a flaky precondition).

## Rulings I made

- close-fenced asserts the lane's close by values (dropped >= 1 on the fenced voter, accepted unchanged since the fence, rejected/version_refused 0, no reason) because the catch is unreachable there (Finding). Its mutant leaves the lane open after Fenced; a mutant using `connection->close()` instead of close() would be equivalent on a Control lane (no session, nothing to notify) and is not written.
- close-stop's mutant is stop() calling connection->close(): the catch is then reached later, from the run's tail, so the test's synchronous checks (thrown == 1 at stop's return) kill it; removing the catch outright would kill the F1 tests too and is not this quest's mutant.

## Jobs (round 2, at consensus:5a0d266)

A1 261227-093221-434f50. A2 261227-093224-43b39f (close-stop at mutant 0b6090f7), 261227-093227-cd13eb (close-fenced at mutant 96608c3c). A3 suite 261227-093232-aadd40. Isolation probes (no criterion): 261227-093228-e00fd2 (close-stop at the fenced mutant), 261227-093229-e2a3c1 (close-fenced at the stop mutant). Stability probes: 261227-092843-fca969 (8 of 8 pass at the head), 261227-092844-fffeff (8 of 8 fail at the fenced mutant). Round 1 jobs (35089dd, 0be8f39) are superseded: its close-fenced observed the wrong counter.

CI at 5a0d266 (pushed): run 52130806517, queued 16 min when written. A2 close-stop is met (261227-093224-43b39f failed at thrown == 1 at the mutant; check the log's FAIL line against the criterion). Still queued or running when this run ended: 261227-093227-cd13eb, 093228-e00fd2, 093229-e2a3c1, suite 093232-aadd40 (the machine is loaded: the suite takes ~20 min once it starts). Next: `campaign wait` these, paste `campaign brief`'s Evidence table, write the Result, rerun nothing unless one fails.

CI run 52130806517 at 5a0d266 was still queued when last read; the lead checks it before landing. main has moved 6 files (host-connection.md, links.h...): a --merge-main is the lead's.

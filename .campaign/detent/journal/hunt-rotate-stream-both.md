# hunt-rotate-stream-both: journal

State: waiting on jobs 261227-093625-ef15cd 261227-093629-aa1421 261227-093633-f17440
Quest: .campaign/detent/quests/hunt-rotate-stream-both.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2026-12-27: target confirmed on main: all three CI failures show the same signature, "Bulk links host 1 4, host 2 3" with a failed or dead link (job logs 161160487387 asan, 161141769062 tsan, 161109320313 tsan; the run ids in the prompt are runs). Hypothesis H1 (from links.h): host 2's dial L2 is accepted by host 1, while host 2's adopt of host 1's later dial L1 sees L2 still `offered` (its reply unread) and wins the tie-break (1 < 2), clearing `offered`; host 2's offer then refuses host 1's accepting reply (`now.offered != link`, links.h offer) and aborts L2, which host 1 had started and counted: host 1 one link more, and a failed link. Experiment 1: DIAG commit with a link lifecycle trace (consensus quest branch, diag.yml: stream-both 30x alone and 30x loaded, ASan and TSan).

- Experiment 1 (diag run 52126936593 at consensus:b493559): ASan 0 of 30 alone, 0 of 30 loaded; TSan 0 of 30 alone, 2 of 30 loaded (runs 21, 30), each "Bulk links host 1 4, host 2 3", failed 1 at host 1, 0 dead/stuck. H1 confirmed by run 21's trace (job 161184556835): host 1 rotates, dials L1; host 2 rotates, dials L2 (hello out 136.7 ms); host 2 adopts L1 at 136.96 with `offered=1`, wins (1 < 2), clears `offered` (links.h:395 at main); L1 moves at once at host 2 (began_rot0 < rot1) and closes gracefully at both ends; host 1 adopts L2 only at 185.8 (`held=0 offered=0`): accepts and starts it (links=3); host 2's offer reads that accept at 186.15 with `offered_is_link=0`: refuses, aborts L2 (links.h offer, `now.offered != link`); host 1's L2 ends failed (end=2). Host 1's after-call dials L3: links 4 vs 3.
- Fix (consensus:78fa145, links.h adopt): clear `offered` only when the accepted link counts (`since_.at(connection).rotation == rotations_`); a link that moves at once leaves the dial's hello out, and the peer's answer decides it. Test consensus:8cdbbb5: links_test crossed_rotation (deterministic: node 1's boot check holds its accept of node 2's dial until node 1's own link settled), rows moved (fix: node 2's dial links at both ends, failed 0) and counts (control: node 1 refuses node 2's dial). Docs: host-connection.md rule 3 and Checks row, rpc-lane.md Failure rows "The peer rotates at the same moment".

- Probe 261227-091845-8fa11d at consensus:78fa145: crossed_rotation 0 of 10 failed (moved row: both dials linked, established 2 and 2, failed 0; counts row: node 2's lost, refused 1 and 1), links_test 15 cases pass. Diag run 52129066609 at the fix: stream-both ASan 0 of 40 alone, 0 of 40 loaded; TSan 0 of 40 alone, 0 of 40 loaded; Bulk links 3 and 3 (main: TSan loaded 2 of 30, 4 and 3).
- Round 1 code done: DIAG removed (consensus:9bbe442); diff from main = links.h (6 lines), links_test.cc crossed_rotation, host-connection.md, rpc-lane.md.

## Next

1. Jobs: A2 261227-093625-ef15cd (crossed_rotation 10x + links_test at consensus:9bbe442), A1/A2 fails-without 261227-093629-aa1421 (same at consensus:8cdbbb5, test without the fix), A3 suite 261227-093633-f17440; branch CI after the push. Then paste brief's Evidence and write the Result.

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

<Decisions inside the quest's scope, so the reviewer can check them.>

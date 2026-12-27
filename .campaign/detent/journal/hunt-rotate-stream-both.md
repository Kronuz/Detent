# hunt-rotate-stream-both: journal

State: ready to land: every criterion met at consensus:9bbe442 (correctness APPROVE, CI 52131311033 green on every leg)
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
| A1 | 261227-093633-f17440 (suite at consensus:9bbe442, tagged A1); cause in Result (links.h:395, :242 at main; CI diag 52126936593 counts); reproduced at the mutant consensus:0c33260 (9bbe442 with main's links.h) by 261227-105734-d7455c, 10 of 10; fails without: 261227-105737-ccc750 |
| A2 | 261227-105739-415214 (crossed_rotation 0 of 10 failed, links_test passes at consensus:9bbe442), 261227-093625-ef15cd; fails without: 261227-105737-ccc750 (at the mutant consensus:0c33260) |
| A3 | 261227-093633-f17440 (suite at consensus:9bbe442, 248 of 248, exit 0) |

Probe, not evidence: 261227-091845-8fa11d (consensus:78fa145, 0 of 10). CI diag runs (not jobs): 52126936593 at main + trace (TSan loaded 2 of 30 fail), 52129066609 at the fix (0 of 160). Branch CI at consensus:9bbe442: run 52131311033 (pending at this write).

Lead jobs (F4 of the correctness review): mutant consensus:0c33260 = 9bbe442 with links.h at c3d8383 (refs/mutants/stream-both-no-fix). 261227-105734-d7455c (a1.sh at the mutant: crossed_rotation reproduces stream-both's failure 10 of 10), 261227-105737-ccc750 (xr.sh at the mutant, fails-without: fails), 261227-105739-415214 (xr.sh at 9bbe442: crossed_rotation 0 of 10 failed, links_test passes). Reviewer probes 261227-105223-f89325 and 261227-105224-6106f9 fail 5 of 5 at 9bbe442 and at main: the review's F1 and F2, pre-existing sites of the same class, left for a follow-up quest.

## Result

Cause (A1): a defect in the tie-break, not the test reading early. At a rotation at both ends, host 1's replacement dial L1 links at host 2 and moves there at once (its accept began before host 2's rotating reload), while host 2's own replacement dial L2 has its hello out. Host 2's adopt cleared L2's `offered` as lost (include/consensus/transport/links.h:395 at main, `slots_[...].offered = nullptr`), yet host 1, whose L1 had settled and closed by the time it read L2's hello (49 ms later under load), accepted and started L2; host 2's offer then refused that accept (`now.offered != link`, links.h:242 at main) and aborted L2. Counts: host 1 failed 1, dead 0, stuck 0; Bulk links host 1 4 (L0, L1, L2, the after-call's L3), host 2 3 (CI diag 52126936593, TSan beside CPU burners, 2 of 30 runs; ASan 0 of 60, TSan alone 0 of 30). Fix (consensus:78fa145, links.h adopt, 6 lines): clear `offered` only when the accepted link counts (`since_.at(connection).rotation == rotations_`); a link that moves at once leaves the dial's hello out and the peer's answer decides it. At the fix: diag 52129066609, stream-both 0 of 160 (ASan and TSan, alone and loaded), Bulk links 3 and 3. Test: links_test crossed_rotation (consensus:8cdbbb5), deterministic via node 1's boot check holding its accept: moved row fails 10 of 10 without the fix (node 2's dial lost, established 2 and 1, node 1's link failed 1), passes 10 of 10 with it (established 2 and 2, failed 0); the counts row (control) refuses node 2's dial at both. Docs: docs/mechanisms/host-connection.md rule 3 and Checks row, docs/mechanisms/rpc-lane.md Failure rows. connection.h and host_transport.h unchanged; links.h changed (the tie-break), so the lead may raise the risk.

Open (class sweep; invariant: both ends of a hello exchange reach the same answer, no end aborts a link the other started): sites in offer() where the dialer drops an accepted reply: the boot-check refusal (by design, host-connection.md), `reserve` failing (stopping, peer removed: by design), and `offered` cleared by adopt: fixed for a moved link. Residual, unfixed: the lower node's own dial moving at once at the lower node (its connect began before the lower node's rotation) while it counts at the higher one; the higher node then drops its crossing dial correctly, but the lower node, its link no longer counting, may accept that dial. Not reachable in stream-both (host 1 always holds L0 at its rotation); closing it needs the peer to know whether the link counted at the other end, a hello change (the owner's). Recommendation: leave it, or a quest to decide the wire question.

## Rulings I made

- Fixed at the higher node's tie-break (keep its dial out when the crossing link moves at once) rather than having the lower node refuse crossed dials: the latter also passes stream-both but turns a link both ends would take into a refusal and a 200 ms redial for the higher node's waiting calls.
- The deterministic test lives in links_test (links.h's own suite), outside rotate_test; it uses the existing BootCheck hold to order the hellos, no new hook in the library.
- CI as the Linux machine: a diag workflow (stream-both 30-40x alone and beside CPU burners, ASan and TSan, ~6 runner-minutes per leg) with ci.yml skipping the branch meanwhile; both removed in consensus:9bbe442, the final diff has no DIAG.

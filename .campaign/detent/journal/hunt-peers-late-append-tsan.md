# hunt-peers-late-append-tsan: journal

State: working (round 1: CI diag at consensus:aea87af to catch the stuck acceptor)
Quest: .campaign/detent/quests/hunt-peers-late-append-tsan.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Target confirmed: the abort is NOT in the late-append scenario. Both CI logs print `late-append: ok` and the failing scenario is `refused-dials` (the block ending peers_test.cc:1630 at 47e22e0, :1618 earlier): after `acceptor.close(); peers->stop()` the hand-served acceptor's `serve` coroutine (sets `serving=false` in ~Done) is still running 3 s later. linux-tsan only: failed in 4 CI runs (52027238643, 52080585622, 52103348039, 52125087215), never in another leg.
- Local (Mac TSan): refused-dials x30 idle 0 failed (261227-111213-32789e), 16 parallel x6 0 of 96 failed (261227-111435-ef0438). Not reproduced on the Mac.
- Reading: stop() closes every connecting_ socket and every connection (peers.h:150-161), so no client socket should outlive it; serve's pending op should then fail at once. The cause is not found by reading; DIAG consensus:aea87af prints serve's phase and Peers' occupancy at the stuck wait; diag workflow loops refused-dials alone / beside burners / whole binary on ubuntu-24.04 TSan.

## Next

1. <step>

## Blocked on

<What, and who decides. "Nothing" when nothing.>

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

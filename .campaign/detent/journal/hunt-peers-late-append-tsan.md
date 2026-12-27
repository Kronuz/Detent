# hunt-peers-late-append-tsan: journal

State: waiting on jobs 261227-121320-0feeea 261227-121322-3104d1 261227-121325-d70cf3
Quest: .campaign/detent/quests/hunt-peers-late-append-tsan.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Target: the abort is NOT in the late-append scenario. Both CI logs print `late-append: ok`; the failing scenario is `refused-dials` (the block ending peers_test.cc:1630 at 47e22e0, :1618 earlier). After `acceptor.close(); peers->stop()` its hand-served acceptor's `serve` coroutine (`serving=false` in ~Done) is still running 3 s later. linux-tsan only: failed in 4 CI runs (52027238643, 52080585622, 52103348039, 52125087215), never in another leg.
- Mac TSan did not reproduce it: refused-dials x30 idle 0 failed (261227-111213-32789e), 16 parallel x6 0 of 96 (261227-111435-ef0438).
- CI diag (consensus:aea87af..99b0bfc, reverted in consensus:215443a; workflow ran refused-dials under TSan on ubuntu-24.04, 4 parallel copies per round): alone 0 of 240; beside 4 CPU burners 19 of 240 (run 52143802714), 10 of 160, 8 of 100 (a runner whose loop took 3.9 s per round or more); later runners with lighter contention 0 of 100/720/360. Whole binary x28: 2 failed. Every failure: `serve` stuck in one call (phase `write` 37 times, `read` 2 times of 39 stuck runs) for the full 3 s, started within 1 ms of stop(); peers drained, 0 connections, the stuck socket open, so_error 0, outq 0, inq 0, no ESTAB socket on the port. Events (run 52146448563): conn 15 accepted at -6 ms, handshake -6 ms, read +0 ms, write +0 ms (the handshake and the read ended at stop(), when its client closed), then silence.
- Cause: peers_test.cc:1594-1596 at 47e22e0. `serve` ignores each call's error (`redirect_error`) and goes on with the next call on the same TLS stream. A client that leaves mid-turn (peers->stop() closes a dial in flight) fails the handshake or the read with EOF; the next call (async_read or async_write on that stream) waits for input from a socket whose EOF asio already consumed (asio epoll_reactor: a read that returns 0 bytes sets try_speculative_ false, and edge-triggered epoll never signals again), so it never completes and `serving` never clears. Peers is not at fault: its own sessions run each call under `timed` and throw on error, and stop() closes every socket. Not TSan's slowdown: no wait is too short.
- Deterministic reproducer (Linux): after peers->stop(), a client that connects to the acceptor and closes before its handshake. consensus:3c0a817 (this test step at main's serve): refused-dials on ubuntu-24.04 TSan 5 of 5 abort at the final `!serving` wait (CI diag run 52149683088, the exact CI signature, peers_test.cc:1640). Mac kqueue completes the read with EOF, so the Mac cannot show the hang: the test also asserts serve makes no call after the failed handshake (consensus:cb35e03), which fails on any platform at the mutant.
- Fix (consensus:8825206, in 08164d4): serve `continue`s at the first failed handshake or read. peers_test.cc only (+19 -1 against main): no check or bound changed (D152), no peers.h, so no lane or slot lifetime touched. At 8825206 on ubuntu-24.04 TSan refused-dials 5 of 5 pass (CI diag run 52149974308).
- Class sweep: invariant "no call is made on an asio SSL stream after one failed on it". Sites: the only hand-served TLS acceptors in the tests: peers_test.cc `Raw` users. `send()` (:1467) uses use_awaitable (throws on error); `serve` was the only redirect_error chain that continued. Production: Session::timed throws and closes on every failure and Peers::stop() closes every socket, so no peers.h site continues on a failed stream.
- Mutant refs/mutants/serve-no-stop = consensus:88acdc2 (08164d4 with the two `if (error) continue;` removed).

## Next

1. Read the jobs in Evidence; fill Evidence from `campaign brief`; record the CI run of the pushed branch; write the Result.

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

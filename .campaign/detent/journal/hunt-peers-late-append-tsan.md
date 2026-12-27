# hunt-peers-late-append-tsan: journal

State: ready for review at consensus:08164d4 (A1-A3 jobs done; branch CI run 52150546654: every leg green but macos-x86_64: connection test abort, unrelated)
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

1. Lead: land the test-only fix (CI run 52150546654: only macos-x86_64's consensus_transport_connection failed, unrelated file).

## Blocked on

<What, and who decides. "Nothing" when nothing.>

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261227-121320-0feeea; fails without: 261227-123523-89ad02. Cause in Result (peers_test.cc `serve`, :1584-1596 at 47e22e0: calls on a stream after its client left). Reproduction: on Linux TSan (CI diag, no campaign job can run Linux) refused-dials with the test step at main's serve aborts 5 of 5 at the `!serving` wait (run 52149683088, consensus:0e5875e) and 8 to 19 per 100-240 beside CPU burners (runs 52143802714, 52146448563, 52147315649); on the Mac the same code fails the call check: 261227-123523-89ad02 (mutant consensus:88acdc2, exit 134, `FAIL peers_test.cc:1644`) |
| A2 | 261227-121322-3104d1 (fix, refused-dials x20: 0 failed); fails without: 261227-123523-89ad02 (the fix reverted at consensus:88acdc2). Linux: run 52149974308 (fix: 5 of 5 pass) vs 52149683088 (5 of 5 abort) |
| A3 | 261227-121320-0feeea (suite at 08164d4) |

Other jobs: 261227-111213-32789e (refused-dials x30 idle, Mac TSan: 0 failed), 261227-111435-ef0438 (16 parallel x6: 0 of 96), 261227-111743-5adf92, 261227-113331-026f71, 261227-114437-8ef5cb (DIAG builds), 261227-120405-06620d (the test step at main's serve on the Mac: passes, exit 1 from its grep; kqueue completes the read), 261227-120901-ffbd2c (the call check, 3 runs pass), 261227-121325-d70cf3 (first mutant job, superseded: ended `true`, exit 0). Branch CI at 08164d4: run 52150546654: linux-tsan green (consensus_transport_peers passed in 27.5 s, 233 of 233 tests); every leg green except macos-x86_64: consensus_transport_connection aborted (Test #146, 8.1 s, a file outside this quest's; consensus_transport_peers passed there). Not caused by this change (peers_test.cc only); the lead checks it against main.

## Result

Cause: a test defect, not a Peers defect. The abort is in refused-dials (the lead's row names late-append; the logs print `late-append: ok` first), at the final `!serving` wait. Its hand-served acceptor (`serve`, peers_test.cc:1584-1596 at 47e22e0) ignored each call's error and went on with the next call on the same TLS stream. A dial closed by peers->stop() mid-turn leaves the stream at EOF; the next async_read or async_write on it never completes on Linux epoll (asio's epoll reactor stops trying a read speculatively after one that returned 0 bytes, and the edge never fires again), so `serving` never clears and the 3 s wait fails. 39 of 39 stuck CI runs were in a read or write call that began within 1 ms of stop(). TSan and load only widen the window where stop() lands mid-turn (alone 0 of 240; beside CPU burners 8 to 19 per 100-240 on slower runners). No wait or check is too short, so none is loosened (D152).

Fix (consensus:8825206, merged in 08164d4; peers_test.cc +19 -1, no peers.h, so no lane or slot lifetime touched): `serve` `continue`s at the first failed handshake or read. Test (same file): after peers->stop() a client connects and closes before its handshake; the test waits until serve took it, closes the acceptor, requires `!serving` and that serve's last call on that client is the handshake (`calls.back()`), so the mutant fails on kqueue too, where the read does not hang. Numbers: Linux TSan (ubuntu-24.04 clang 18) refused-dials with the test step at main's serve 5 of 5 abort at the `!serving` wait (CI diag run 52149683088, consensus:0e5875e), at the fix 5 of 5 pass (run 52149974308, consensus:8825206); Mac TSan at the fix x20 0 failed (3104d1); at the mutant refused-dials fails at the `calls.back()` check (89ad02, exit 134). The Mac cannot show the hang itself: A1's Linux reproduction is the CI diag run, not a campaign job.

Open: the CI of the pushed branch (run 52150546654) is the full-suite confirmation on linux-tsan. Docs: none (a test-only change).

## Rulings I made

- Moved the stray-client step after peers->stop() and before closing the acceptor (it needs serve alive to take the client; stop() leaves no dial to race it).
- Used CI (ubuntu-24.04 TSan, workflow diag.yml on this branch, ci.yml skipped meanwhile) as the Linux machine for the reproduction: runs 52143802714, 52145960144, 52146448563, 52147315649, 52147586997, 52148388563 (loops under CPU burners; failures 19/240, 10/160, 8/100, then 0 on lighter runners), 52149683088 (stray at main's serve: 5 of 5 fail), 52149974308 (at the fix: 5 of 5 pass). Workflow and skip reverted in consensus:215443a.
- The first mutant job 261227-121325-d70cf3 ended `true` so its exit was 0 and the tool read it as a pass: superseded by 261227-123523-89ad02 (plain command, exit 134).

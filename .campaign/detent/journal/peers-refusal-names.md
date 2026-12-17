# peers-refusal-names: journal

State: ready for review (round 2 at consensus 45d84b6: F1-F4, F6 folded in)
Quest: .campaign/detent/quests/peers-refusal-names.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Peers: `refuse()` counts and reports "<site>: <why>" via new `PeerOptions::refused`; `PeerStats::version_refused` counts HelloRefused/Unsupported; the three `rejected` sites use it (accept limit, run's catch, launch's completion).
- Test: peers_test scenario `refused-hellos` (listener: DTHL0002 120 and 121 bytes, garbage, failing host channel -> listener + task refusals, handshake limit; dialer: same replies).
- Docs: hello.md "Refusals" gains Peers' reporting table (A5).
- Round 2 (correctness review F1-F6, consensus 45d84b6): close() catches a throwing channel (released, counted once, wakes the host; a dialer lane redials); run's catch counts an admitted lane's end in `dropped`, no reason; HelloRefused catch removed; refused-hellos split into refused-hellos (listener) and refused-dials (dialer); listener deadline 1h; hello.md states the counting.

## Next

1. When the jobs end: read each log whole (fails-without "done" means FAIL line seen); fix and resubmit if any mutant survives or the suite fails; then CI.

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
| A1 | 261217-024220-53ca34 (fails-without at base 8f4d5e0: head's test over base's peers.h plus the two declarations); passing run of refused-hellos: 261217-023844-7f8b3b (281 ms, at cd86c1a, before the CHECK prefix commit) |
| A2 | 261217-024212-66e284, 261217-024215-148bf6, 261217-024217-9c99ce (a site counting without a reason is killed), 261217-024220-53ca34; the test has a case per site: listener hello, dialer reply, garbage, handshake limit, session task |
| A3 | 261217-024205-cdbff9 (drops the name), 261217-024208-caaff5 (version counted as rejected), 261217-024212-66e284, 261217-024215-148bf6, 261217-024217-9c99ce |
| A4 | 261217-024223-5a00a1 (suite); CI on the pushed branch |
| A5 | docs/mechanisms/hello.md, "Refusals": consensus c852075 |

## Result

Pending the jobs. Changed: include/consensus/transport/peers.h (refuse(), PeerOptions::refused, PeerStats::version_refused), test/transport/peers_test.cc (refused-hellos), docs/mechanisms/hello.md. Open: a Bulk session whose close() throws leaves its connection in connections_ (not changed here; the test reaches it through a host whose channel() throws).

## Rulings I made

- Reason surface: a `PeerOptions::refused` callback (Peers has no log hook), shape `<site>: <why>`, sites `peer listener`, `peer dial to N`, `peer task`; why is the decoder's message (names the received magic and DTHL0001).
- Version refusals count in `version_refused` only, not also in `rejected` ("apart from rejected").
- A later major's 121-byte hello is refused by its magic (Peers reads 120 bytes; wire unchanged).
- Lead (round 2): F1 fixed here (this quest's class: every refusal counted once, every dropped peer released); F3: a disconnect after admission is no refusal, it counts in `dropped`; F2 docs state the counting; F6 driven by a deadline the test owns (listener 1h; no case waits on it), no check loosened; F4 dead `HelloRefused` branch removed; F5 left as documented.
- F1 class (one line): every ended connection leaves connections_ exactly once, whatever the host's channel throws. Sites: run's tail at the listener and at the dialer (both through close()); stop() and the admission-expiry close (peers.h:153, 263) share close() and so the catch. Tests: refused-hellos Bulk case (rejected 2, no "peer task", connections 0; the limit text "1 connections"), refused-dials Bulk reply (>= 3 refusals: the lane redials).
- A close() whose channel throws reports `lost` (wakes the host): its state is unknown, so the host looks.
- The "peer task" site (launch's completion) is now reached only by a failure outside run (allocation): run no longer throws. No test reaches it; the round-1 mutant task-without-reason (148bf6) cannot be killed at 45d84b6 and is cancelled, not rerun. Open for the lead: keep it as the guard (recommended) or drop it.

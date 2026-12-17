# peers-refusal-names: journal

State: working (round 1: code and test committed at consensus 40833e6, docs next; job 261217-021443-9041b7 builds and runs refused-hellos)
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

## Next

1. Run the scenario; then fails-without at base, mutants, suite, push.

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

- Reason surface: a `PeerOptions::refused` callback (Peers has no log hook), shape `<site>: <why>`, sites `peer listener`, `peer dial to N`, `peer task`; why is the decoder's message (names the received magic and DTHL0001).
- Version refusals count in `version_refused` only, not also in `rejected` ("apart from rejected").
- A later major's 121-byte hello is refused by its magic (Peers reads 120 bytes; wire unchanged).

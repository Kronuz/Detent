# reactor-dual-stack: journal

State: waiting on jobs 261214-080202-246b71 261214-080204-556e2d 261214-080205-0dbb25
Quest: .campaign/detent/quests/reactor-dual-stack.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

<The current step, precisely enough for a fresh contributor to continue it.>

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
| A1 | test job 261214-080204-556e2d; fails-without 261214-080202-246b71 (v6_only line deleted by perl in the job) |
| A2 | suite 261214-080205-0dbb25 |
| A3 | CI green at head (after push) |
| A4 | [artifact] reactor ARCHITECTURE.md "Binding N reactors to one port" (wildcard v6 is dual-stack on every OS) |

## Result

reactor.h: detail::open_acceptor clears IPV6_V6ONLY on a v6-wildcard bind, both accept paths. reactor_udp.h always opens v4 and binds no v6 wildcard: unchanged. Test: test/dual_stack_test.cc (REACTOR_TEST_AFTER_OPEN hook forces v6only on after open). Local run passed 4/4.

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

The test cannot set the option before reactor opens the socket, so a compile-time hook REACTOR_TEST_AFTER_OPEN (undefined in production) runs right after open.

<Decisions inside the quest's scope, so the reviewer can check them.>

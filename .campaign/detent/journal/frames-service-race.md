# frames-service-race: journal

State: ready for review
Quest: .campaign/detent/quests/frames-service-race.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Probe: the seal pin (X-Detent-Seal == the oracle table's index) plus mismatch diagnostics, without
the fix, under load. Hypothesis: D136's idle seal (ServiceOptions::seal_after, 1 s default,
service_runtime.cc ~1862) lands while the test walks its cursors, so ring_start moves from s to
head after the oracle was built from the layout at s.

## Next

1. Fix: seal_after = 1 min in the test (the bound service.cc allows), the pin keeps any later seal
   named; reproduction 50 of 50 under load at the head, fails-without at the base.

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
| A1 | pending |
| A2 | pending |
| A3 | pending |

Probe (no --for), pending: 261214-230041-ad8f91 at f8411f5f (the pin, no fix), 32 `yes` burners
beside 5 workers x 10 runs: expect "answered at seal X, the oracle's is Y" with X > Y.

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

# hunt-https-broken-pipe: journal

State: ready for review (nothing found; no code change)
Quest: .campaign/detent/quests/hunt-https-broken-pipe.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- CI log of run 4968069646 is not retrievable (gh: 404 for Kronuz/Detent), so the throwing write is unidentified.
- Target exists at main: throwing asio::write at tests/detent_authority/test_transport_https.cc:82,85,94,237,257 (uncaught in main -> abort); 237 and 257 race a server that closes (request_timeout 40ms; 503 reject).
- Exp1 plain: job 261222-004539-210663, 100 repeats, all pass (0.29-0.32 s each).
- Exp2 load (6 busy loops + 8 workers x 40 = 320 runs, --cpus 4): job 261222-005250-d71e25, 0 failures.
- Exp3 stall 100 ms (> request_timeout 40 ms) before the :237 prefix write: job 261222-005544-7d51bb, 20/20 pass; one write into a closed peer succeeds on this host. Probe reverted.

## Next

1. Lead: decide whether to harden :237/:94/:257 with the error_code overload (reads still assert the close) without a reproduction, or close as unreproduced pending the CI log.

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

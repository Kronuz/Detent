# relay-service-layouts-base-flake: journal

State: working
Quest: .campaign/detent/quests/relay-service-layouts-base-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Build: .scratch/build in this worktree (detent-authority, detent-relay, test_relay_probe; certs via `ctest -R authority_tls_certificates`). Scratch drivers in .scratch/ (drive.py, loop.sh run main() up to the layouts check).
- Fix (committed 8070672b, wip): Run.cut() in tests/detent_relay/test_relay_service.py writes 3-write rounds + 1.3 s until the authority's files hold a base (max 40 rounds), called after churn(27,1); knob RELAY_SERVICE_WRITE_PACE (s before each churn write). The check at :971 is unchanged (D152). Full test passes with it (ctest 84 s).
- Finding: pace 1.2 s (one write per seal) without cut() still makes a base, so that pace does not reproduce; sweeping paces 0/0.4/0.8 x6 at nocut (tests/detent_relay/test_relay_service_nocut.py, untracked scratch copy = test minus run.cut()) to find a forcing run.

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

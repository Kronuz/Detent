# relay-service-layouts-base-flake: journal

State: ready to land (A1 jobs passed and read whole by the lead; A2 is ci:ci at landing)
Quest: .campaign/detent/quests/relay-service-layouts-base-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Cause (from CI logs' kinds {section, block} and a forced reproduction): the layouts check needs a base, which only a cut makes; a cut needs enough seals (roll-ups every 4th seal, small roll-ups carried back as sections), and the seals' number follows the writes' pace (seal_after 1 s, D136). The authority behaves as designed; the test left the cut to the load. Test cause, fixed in the test.
- Fix 8a306141 (first cut, jobs 004758..004834): cut() judged the authority's files at once. Forced at 40-write seals it still failed ("reach only {block, base}", de92dd). Cause, from a local probe run (.scratch/dbg*): at attempt 0 a section existed (c at 11) while the churn's last writes were still pending (27 writes < 40 per seal, so they seal only at the idle seal, seal_after 1 s); cut() returned on that look, and the idle seal then rolled the section up (a seal rolls a namespace up when periodic, (ordinal+directory)%period==0, or its level-0 bytes reach block_limit; history_layout.cc apply()). Sections are reachable at 40 (a settled state held sec11), but only transiently, so a look before the writes settle is a race the default timing rarely loses.
- Fix 0f32296c (same file): cut() looks only at settled files (sealed_files(): probe until Run.unsealed is empty, a failed probe counts as unsettled), and writes 3 more per round until a base and a section show. Class: any judgment of the layouts before every write is sealed; its sites are cut() (the only look before :993; converged() waits on unsealed already). Local: forced 40 passes (base+section after 5 rounds), default passes (0 rounds).
- Knob RELAY_SERVICE_SEAL_TRANSACTIONS (default 3) sets the layout's seal_transactions, to force few seals.
- Build/scratch drivers: .scratch/build (ignored), .scratch/*.sh.

## Next

1. Land: merge main, CI green (`ci:ci`), `campaign land`.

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
| A1 | At 0f32296c: 10 strict batches of 5 plain runs (50 total): 261226-041914-a3ffef, 261226-041917-247895, 261226-041921-f29e30, 261226-041924-a79f47, 261226-041927-14b635, 261226-041931-5dd09e, 261226-041935-5e7f9b, 261226-041938-2b131e, 261226-041942-9e0288, 261226-041945-ef060c; forced timing (seal_transactions 40) passes 261226-041959-1b1de2; fails-without: cut() removed 261226-042002-fbe5dd, cut() looking before the writes settle 261226-042005-529e09. (Jobs at 62b86c0f, 0048xx, are superseded by the cut() change.) |
| A2 | `campaign verify --for A2` (suite), `ci:ci` at landing |

## Result

test_relay_service's layouts check no longer flakes on a missing base: `cut()` judges only settled files (`sealed_files()` probes until `Run.unsealed` is empty) and writes 3 more per round until a base and a section show. At 0f32296c, 50 strict plain runs in 10 batches passed (a3ffef .. ef060c), and the forced 40-write-seal run passed (1b1de2). Both fails-without failed on a test: without `run.cut()` (fbe5dd) and with `cut()` looking before the writes settle (529e09). Leaves nothing open. The lead filled this Result and the State from the finished jobs (the contributor had ended).

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

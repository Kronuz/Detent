# paged-find-absent-cost: journal

State: waiting on jobs 261201-065335-1792b5
Quest: .campaign/detent/quests/paged-find-absent-cost.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

A1: profile absent finds on random-16 without hardware counters (no Xcode, no root on this Intel
macOS host): `table_find_bench trace` single-steps lookups with the trap flag, and
`benchmarks/table_find_profile.py` counts instructions, branches, expected mispredictions and lines
per find. `benchmarks/table_find_ab.sh` builds (base=main, head), profiles and runs the A/B.

## Next

1. Profile job (light): `table_find_ab.sh build` then `profile`.
2. Smallest change that removes the extra cost, or the floor recorded.
3. A2 exclusive A/B with A/A across D166 shapes; A3 verify.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When ready for review: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

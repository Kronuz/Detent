# rc5-docs: journal

State: waiting on jobs 261221-130251-6be51a
Quest: .campaign/detent/quests/rc5-docs.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Wrote A1-A3 docs at Detent:8c119ae9; submitting the A4 docs build job; pushed for CI.

## Next

1. Read the A4 job and CI; fix any broken link.

## Blocked on

Nothing blocking. Discrepancies for the lead:
- D47 #26 says voter DNS names; the code and `operations/authority.md:35` take an IP `host`. security.md states the static, SPKI-pinned set and an IP host; the DNS wording is not claimed.
- `DEPENDENCY_UPGRADES.md` (rc5-freeze's file) still mentions the group feature level, which D228 drops; the upgrading page does not.
- By-value freezing of flags, variables and keys is left to rc5-operator-values.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | `docs/PRODUCTION_CONTRACT.md`: Topology, Staleness, Capacity profile, Writes and retries, Restore and audit, upgrade order (Detent:8c119ae9) |
| A2 | `docs/USAGE.md` (install: brew and RPM) and `site/src/content/docs/reference/limits.md`: "## Measured", each number with its job or commit |
| A3 | `site/src/content/docs/operations/upgrading.md` quotes the Order and Two steps paragraphs and the authority refusal text |
| A4 | docs build job, CI on the pushed branch job 261221-130251-6be51a at Detent:ed5657a4; CI on the pushed branch |

## Result

<When the round's jobs pass (pending): what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

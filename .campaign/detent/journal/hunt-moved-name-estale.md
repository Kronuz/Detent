# hunt-moved-name-estale: journal

State: waiting on jobs 270101-031812-13b002 270101-031819-85494c (suite 270101-031822-0c6ee7 passed)
Quest: .campaign/detent/quests/hunt-moved-name-estale.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2027-01-01: completion:e6e2d9c (code worktree /Users/kronuz/code/Kronuz/completion-wt/detent/hunt-moved-name-estale, pushed to quest/detent/hunt-moved-name-estale). posix.h give-up throws ESTALE (line moved not at all: 518 in the same position; no tools/mutants.py anchor touched, `--check` all 36 anchors). test/open_replaced_test.cc: `bound` checks ESTALE by value; new `absent` (OPEN_REPLACED_ONLY=absent) checks ENOENT for an absent name and for a name unlinked at its first open, rw and ro. test/reclaim_descriptor_test.cc: `refused_into_destination` (both `_into` forms x absent/descriptor refusal): false, destination closed (native_handle < 0), no fd left, then open_existing_into and a valid reclaim_into reuse it. docs/mechanisms/open-existing.md: ESTALE/ENOENT paragraph, new "A reclaim candidate" section (name check, then descriptor check, failed descriptor closed and empty), evidence. CHANGELOG 2027-01-01 Changed. Iteration (quiet light, .scratch/build-iter): bound, absent, refusals, reclaim_descriptor all ok.
- Mutant m1 (local branch mutant/hunt-moved-name-estale/m1, completion:42cbeba): the give-up throws ENOENT again.

## Next

1. Jobs 270101-031812-13b002 (head, A1,A2) and 270101-031819-85494c (m1 fails-without, A1) were still queued ~30 min after submit (machine busy); a fresh contributor reads them, then fills the Evidence table from `campaign brief` and marks ready for review. Read the round's jobs (State names them); fill Evidence from `campaign brief`; then mark ready for review. CI run for A4 at the pushed head.

## Blocked on

Nothing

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

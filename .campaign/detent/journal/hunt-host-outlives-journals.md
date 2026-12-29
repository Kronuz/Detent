# hunt-host-outlives-journals: journal

State: ready for review
Quest: .campaign/detent/quests/hunt-host-outlives-journals.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Added `~Host() { assert(holds_.empty() && ...) }` (include/journal/host.h), `host_test host_outlives` (forked child, stderr read), mutant `host-skips-outlive-check`, group-lifetime.md rule 2 line, CHANGELOG entry. Local Debug run passes (`.scratch/dbg`). Submitting A1/A4 jobs.

## Next

1. Lead: review and land.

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
| A1 | 261227-004719-4c3815 (host_outlives passes in Debug at 435e516); 261227-003422-54b359 (host_outlives at mutant host-skips-outlive-check, fails-without; the test has the fix at 435e516) |
| A2 | 261227-003433-16ee9b (Release build, host_outlives: NDEBUG, no check); suite 261227-003425-1d7852 |
| A3 | docs/mechanisms/group-lifetime.md rule 2, include/journal/host.h Host comment, CHANGELOG 2026-12-27 |
| A4 | 261227-003425-1d7852 (campaign verify suite) |

## Result

`~Host` asserts no group is held (Debug only; NDEBUG compiles it out). Test `host_test host_outlives` (forked child, reads stderr) fails at mutant `host-skips-outlive-check` (261227-003422-54b359: FAIL line, 1 failure), Release build prints the NDEBUG note and passes (261227-003433-16ee9b), suite 255/255 (261227-003425-1d7852). Rule stated in docs/mechanisms/group-lifetime.md rule 2, host.h comment, CHANGELOG. Pushed; CI run 52070918734; no signature, on-disk or Release code change.

## Rulings I made

The test forks and leaks the Node in the child so the base shows silence (exit 0), not a UAF. The check is an assert (message in the expression), not a custom abort.

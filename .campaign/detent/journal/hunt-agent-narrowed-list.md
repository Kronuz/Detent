# hunt-agent-narrowed-list: journal

State: waiting on jobs 270101-022846-34f3d1 270101-022852-27fca6 270101-022916-0f86f6
Quest: .campaign/detent/quests/hunt-agent-narrowed-list.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Fix at coordinator.cc: follows(name) (config-based) guards note_published, request_repair, reconcile base, compact; idle response applies the drop when stores_unfollowed(). Test block "F32" added at the end of test_namespace_coordinator.cc (own Server, root/narrow).

## Next

1. Submit A1/A2 jobs (build dir build-n1/build-n2), then fails-without at a mutant commit.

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
| A1 | pass job 270101-022846-34f3d1 at 121477f8; fails-without 270101-022916-0f86f6 at mutant c89f2d70 (branch mutant/narrowed-list-a1, local) |
| A2 | job 270101-022852-27fca6 at 121477f8 (new test block + existing coordinator tests) |
| A3 | CI at the head after push |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- The drop at apply() only ran on a non-idle response; a narrowed agent on a quiet source never dropped. Added the idle-path apply when a stored name is unfollowed (same drop code, one mechanism).
- Class: "followed holds exactly the followed names". Sites inserting an unfollowed stored name: note_published, request_repair (store->failed()), reconcile (pending base), compact (followed[name].repair). Each guarded by follows().

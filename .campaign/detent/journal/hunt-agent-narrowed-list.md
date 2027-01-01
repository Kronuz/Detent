# hunt-agent-narrowed-list: journal

State: waiting on jobs 270101-031131-57c64c (suite) 270101-032100-0d82ca (A2 rerun), CI
Quest: .campaign/detent/quests/hunt-agent-narrowed-list.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Fix at coordinator.cc: follows(name) (config-based) guards note_published, request_repair, reconcile base, compact; idle response applies the drop when stores_unfollowed(). Test block "F32" added at the end of test_namespace_coordinator.cc (own Server, root/narrow).

## Next

1. Wait for CI (A3) at the head; then done. 27fca6 needs a lead waive or a code commit (see Evidence).

## Blocked on

Nothing.

## Fix round 1 (correctness review CHANGES at aaa5f066)

Code 016daef4. F1: F32 now keeps m and drops b (b sorts first). F2: `unfollowed()` lists selected and failed stored names not in `followed`; apply's drop and the idle path use it. The F32 test ends with a restart where b's `.live` is removed (b fails verification) and b is unlisted: a reader can no longer open it.
- Pass at 016daef4: 270101-030949-50bf25 (all four mutants failed with "timed out waiting for b dropped" / "failed b dropped"; F2 hunt candidate folded in, no hunt row needed). A2 rerun 270101-032100-0d82ca. Suite: 270101-031131-57c64c.
- Fails-without (mutants are branches mutant/nl2-*, each head minus one line): note_published guard 270101-031125-041a72 (71d15826); compact guard (F1) 270101-031142-f30a74 (6bb193a8); failed drop (F2) 270101-031148-6c101f (e0a7bf91); request_repair guard 270101-031154-f21ca8 (5c767582, F3/F2: repair guard now load-bearing).
- F3 reconcile guard stays untested (nit); F4 left.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 270101-030949-50bf25; fails without: 270101-031125-041a72, 270101-031142-f30a74 (F1), 270101-031148-6c101f (F2), 270101-031154-f21ca8 |
| A2 | 270101-032100-0d82ca (rerun of 270101-024204-53b34a at the fix round head; 7 of 7 before: test_namespace_coordinator with the new block, pages_coordinator, reconnect_cancel, coordinator_teardown, worker_lifetime, managed_readiness, tls) |

Job 270101-022852-27fca6 failed at ninja ("unknown target test_worker": my wrong target name, not a test failure); 270101-024204-53b34a replaces it.
| A3 | CI at the head after push |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- The drop at apply() only ran on a non-idle response; a narrowed agent on a quiet source never dropped. Added the idle-path apply when a stored name is unfollowed (same drop code, one mechanism).
- Class: "followed holds exactly the followed names". Sites inserting an unfollowed stored name: note_published, request_repair (store->failed()), reconcile (pending base), compact (followed[name].repair). Each guarded by follows().

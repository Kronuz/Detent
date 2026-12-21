# relay-write-retry: journal

State: waiting on CI run 50854442606 (push of the head); jobs 261221-110817-f2b87c, 261217-104819-a30231, 261217-104823-28f888 passed
Quest: .campaign/detent/quests/relay-write-retry.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- msg-1 answered: option A done. churn values come from the run's sequence through `churn_operations` (test_relay_write_retry_ops.py, so the fix and its test are separate files for the fails-without), the one path; case `churn_changes_every_write()` (tests/detent_relay/test_relay_write_retry.py, run first in test_relay_service's main, so ctest test_relay_service covers it; it also runs alone) drives the read-lease overlap (salts 200+w up to 139, 301..339, 0 x12) and fails on any write that changes nothing.
- Ruling: no CMakeLists change (outside the quest's file set), hence the case runs first in test_relay_service main (ctest test_relay_service covers it) and alone as test_relay_write_retry.py.
- Commits: 39187ab0 = test + helper with the old value `step*7+salt` (fails: "FAIL: salt 0 at sequence 180 ... no_change"; it is also the A3 mutant); the next commit is the fix.
- A2 sweep, every churn caller (all go through Run.churn, value from self.sequence, salt only picks keys; no check loosened):
  test_relay_service.py:832,848,876,951,966,1023,1049; test_relay_hung.py:92,102,130,221; test_relay_read_lease.py:184,267,420,433,509; read_lease_measure.py:277,310. Other salt-derived writers: none (grep "salt" in tests/ shows only these; read_lease_measure's line-273 comment on `no_change` is now guaranteed by construction). No golden depends on churn's values (grep `* 7` / "default" in tests/detent_relay).

## Next

1. Jobs below; push for A5 CI when the suite job passes.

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
| A1 | 261217-104819-a30231 (passes at fix 6a86dd15); fails-without 261221-110817-f2b87c at mutant e4773ca5 (fix reverted, branch mutant-tmp, not pushed): "FAIL ... no_change" |
| A2 | 261221-121849-f1c28d (every churn caller goes through churn_operations; the model replays the read-lease salts); caller sweep with file:line in Doing |
| A3 | 261221-121949-54677c passes at the fix; fails-without 261221-121848-c3a5b4 at mutant e4773ca5 (restores step*7+salt): FAIL no_change |
| A4 | 261217-104823-28f888 |
| A5 | CI at the pushed head (run named below) |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

- Cancelled (superseded or built before the mutant-commit form): 261217-103331-77204d 261217-104338-b07c65 261217-104810-d1890c 261217-105155-a6e8df 261217-103337-959ed6 261217-104401-55f53a.

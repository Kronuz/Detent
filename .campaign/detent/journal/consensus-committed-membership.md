# consensus-committed-membership: journal

State: waiting on jobs 261207-115202-f78ed4 261207-115206-1d2924 261207-115209-e93da2 261207-115213-0e52cb 261207-115217-32e3de 261207-115220-e92c35 261207-115224-ffe64c 261207-115229-33baa3 261207-115234-32367d 261207-115241-07c592
Quest: .campaign/detent/quests/consensus-committed-membership.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 at consensus:fd1fd92: `Worker::committed_membership()` and
`GroupState::committed_membership` (driver.h) answer `Core::committed_membership()` (the
membership at the durable commit index, already kept by the Core) beside the latest. Tests:
driver_test `committed_membership` (joiner fed by hand: append, commit, two truncations, recover),
`committed_membership_lone` (held IO: lazy NoOp, then the change), worker_test
`--committed-membership` (install with m2 in the descriptor, m3 past it, reopen). simulation_test
`check_committed_memberships` (every step on membership seeds). Mutants
`committed-membership-latest` (worker.h), `core-committed-membership-latest` (core.h; the
simulation is not built with CONSENSUS_DRIVER_MUTANT, so its job copies the mutant core.h into
the job's checkout). Docs: DRIVER.md "Membership in GroupState", CHANGELOG 2026-12-07 Added.
Probe 261207-114105-dd1956 builds and runs them (no --for).

## Next

1. Read the round's jobs whole when they finish; check CI on the pushed branch (TSan,
   platforms) for A4; paste `campaign brief`'s Evidence table; fill Result.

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
| A1 | 261207-115202-f78ed4 (driver_test committed_membership), 261207-115206-1d2924 (committed_membership_lone), 261207-115209-e93da2 (worker_test --committed-membership), at fd1fd92; fails-without at mutant committed-membership-latest: 261207-115213-0e52cb, 261207-115217-32e3de, 261207-115220-e92c35 |
| A2 | 261207-115224-ffe64c (simulation_test 2000 seeds x 10000 steps); fails-without at mutant core-committed-membership-latest: 261207-115229-33baa3 |
| A3 | 261207-115234-32367d (grep); [artifact] docs/DRIVER.md "Membership in GroupState" (both values, event table); CHANGELOG.md 2026-12-07 Added |
| A4 | suite 261207-115241-07c592; CI on quest/detent/consensus-committed-membership (pushed at fd1fd92) |

Messages: none received.

Examined: probes 261207-114105-dd1956 (failed: committed_membership_lone completed one primitive of
the NoOp's turn, fixed in fd1fd92; the other cases and simulation 40 seeds passed),
261207-114916-cd3d26 (lone case passes).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- R1 Names: `GroupState::committed_membership` beside `membership` (one field after it, before
  `resting`, so a positional initializer with `resting` fails to compile instead of shifting);
  `Worker::committed_membership()` beside `membership()`, optional like it. The Core already
  kept `committed_membership()` (membership_at(durable commit)); no Core change beyond its comment.
- R2 The committed membership uses the durable commit index (`Core::committed()`), the one
  `GroupState::committed` shows, so it never shows a commit a restart would not keep.
- R3 A2's invariant lives in the Core simulation (simulation_test), which has partitions,
  membership changes, truncations, installs and restarts; the Driver simulation has fixed
  membership. CMakeLists.txt and tools/mutants.sh are outside the file set, so the core mutant is
  in driver_mutants.py (its pattern checked by consensus_mutants_apply_driver) and its job copies
  the mutant core.h into its own checkout, in a separate slot.
- R4 The install case is a Worker test (worker_test --committed-membership, in the default run
  too): driver_install_test's cases are listed in CMakeLists.txt and it is not a mutant target.

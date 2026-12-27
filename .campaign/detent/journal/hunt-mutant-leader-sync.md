# hunt-mutant-leader-sync: journal

State: ready to land at consensus:29b6c48 (lead, the contributor ended at 173k): every job read
Quest: .campaign/detent/quests/hunt-mutant-leader-sync.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Code at consensus:29b6c48 (pushed, branch quest/detent/hunt-mutant-leader-sync): the sweep found 10 stale
  mutants (8 in the lead's list + admission_mutants.py redial-at-deadline, remove-keeps-links); all repaired
  at the line that now holds the fault, none removed. test/mutants_apply_test.py (ctest consensus_mutants_apply)
  applies every mutant of mutant_commit.py, admission/peers/seeds/tls/peers_wake/follower_read/read_lease,
  rpc_mutants.py, faultfs_mutants.py (main() now guarded) and dns_mutants.sh (new --check DIR) to the checkout,
  and fails on any mutant file it does not list; driver_mutants.py and tools/mutants.sh keep their own
  consensus_mutants_apply_driver/_core tests (both pass: 45 and 17 apply).
- Mutant commits (parent consensus:29b6c48) in refs/mutants/hunt-mutant-leader-sync/<name>; shas and the
  test each is run with are in the table below. All jobs share one slot, so they run one at a time behind the
  suite (261227-145415-64e6f8, ~40 min).

## Next

1. `campaign wait` the jobs in State; read each log whole: a fails-without must fail on an assertion in
   the named test (a build error is not a kill). If one survives, strengthen or re-aim the mutant (class: the
   mutated line is reached by another test), resubmit once.
2. stuck-ignores-drain (job e4bd20) is done: coarse_writer's `assert((stalled || held) && attempt < 3)` at
   connection_test.cc:1135 fires (dialer failed; the case needs a whole run): a kill.
3. Paste `campaign brief`'s Evidence table into Evidence; fill the A3 row; write the Result.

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
| A1 | 261227-153339-fb9bc9 (ctest -R ^consensus_mutants_apply at head: 3/3 passed, every mutant file applies); fails without: 261227-153342-ec3088 (apply-broken 22d5b9a: fails naming stuck-ignores-drain and stuck-never-fails); repairs below |
| A2 | fails without: 261227-145318-e4bd20, 261227-145334-381819, 261227-145338-d2fd56, 261227-145342-d5a648, 261227-145346-ca6b05, 261227-145351-59788b, 261227-145355-d1a6f8, 261227-145359-6df356, 261227-145403-b4d704, 261227-145407-0a2d54 (each exit 8, the named test aborts or fails at its mutant) |
| A3 | `test/mutants_apply_test.py`, `CMakeLists.txt` (ctest consensus_mutants_apply); 261227-153339-fb9bc9 passes at head; 261227-153342-ec3088 at refs/mutants/hunt-mutant-leader-sync/apply-broken (22d5b9a) fails naming stuck-ignores-drain and stuck-never-fails |
| A4 | suite 261227-145415-64e6f8 |

Repaired mutants (all in test/transport/mutant_commit.py unless noted; none removed, the code each
mutates still exists), mutant sha, job, test run:

| mutant | now at | sha | job | test |
|---|---|---|---|---|
| stuck-ignores-drain | connection.h `if (!drained(before)) {` (want_written) -> `if (true) {` | 886c201 | 261227-145318-e4bd20 (done, killed) | consensus_transport_connection |
| stuck-never-fails | same line -> `if (false) {` | e01f417 | 261227-145334-381819 | consensus_transport_connection |
| refuse-newest | links.h admit(): full pool returns abort() before choosing a victim | 7121468 | 261227-145338-d2fd56 | consensus_transport_links |
| no-hand-off | links.h:327 `owner(peer, remote->lane)` -> nullptr | 0ae446d | 261227-145342-d5a648 | admission_nodes_remove_{ca,pins} |
| remove-keeps-links (admission_mutants.py) | links.h unroute(): the loop's abort -> `(void)link;` | de41544 | 261227-145346-ca6b05 | admission_nodes_remove_* |
| redial-at-deadline (admission_mutants.py) | host_transport_send.h pump(): `if (false && which == Bulk && waiting ...)` | 1f2f208 | 261227-145351-59788b | admission_nodes_redial |
| rpc-no-drain | host_transport_rpc.h start_drain(): `lane->drain(); rpc_ready` -> `link.connection->close();` | 66570b4 | 261227-145355-d1a6f8 | rpc_host idle-race |
| data-unbounded | host_transport_receive.h, both sites (group loop, wait_frame) | fbe510a | 261227-145359-6df356 | groups receive-bound |
| control-unbounded | same file, both sites | a9b5da8 | 261227-145403-b4d704 | groups receive-bound |
| leads-ignores-leader-sync | groups_test_fetch.cc:469 drops `led >= 1'000` only (`kernel >= 1'000` kept) | 6d4a88b | 261227-145407-0a2d54 | groups fetch-alongside-leader-sync |

Each job: `--build "cmake -S . -B build -G Ninja && cmake --build build --target T"`, then
`ctest --test-dir build -R <test> --output-on-failure`, at the mutant sha, `--for A2 --fails-without`.

## Result

10 of 98 transport mutants (8 in mutant_commit.py, 2 in admission_mutants.py) no longer applied at main; all 10 repaired at the line that now holds each fault, none removed, each killed by its test (A2). The other mutant files apply (45 and 17). New ctest consensus_mutants_apply (test/mutants_apply_test.py) applies every mutant file to the checkout with no build and fails naming any that does not apply or any mutant file it does not list. Other jobs: 261227-145423-458539 and -145430-87a117 failed on setup (exit 125: the slot build dir stamped at a mutant), superseded by fb9bc9 and ec3088.

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

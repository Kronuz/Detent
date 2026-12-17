# rc5-freeze review: architecture

Commit: Detent:7c230385
Verdict: Extend 1 round under a rule; delete, revert and split nothing. No class in the harness's code is open; 5 of the 12 blocking rows since D229 were code the previous fix round wrote and nobody ran. So a round's gates come only after a whole passing run, at the same code, of every case its diff touches (round 11's form: probe 7c577c, then the gates), and fix rounds carry blocking findings only.
Date: 2026-12-17

The lead's reading holds in part. The gate failures were distinct defects in tests/release/compat,
and several gates went in unprobed. But they were not independent. Since D229, every failed gate was
code the previous fix round wrote and nobody ran: five rows, in rounds 9 and 10. Round 10's two were
already present at round 9, hidden because a failed case prints one line that shows neither side.
R2-R4 are a different kind: leniency that every gate passes and that only a byte mutation finds.
Each is now closed in one place, with a suite test built from the reviewer's mutations. At this
commit no invariant of the harness is open. New mechanism would itself be code that has never run,
and it would ship in the tag, since cross_version.sh runs PREV's scripts. Round 11 already has the
form that ends the loop. Probe 261217-064823-7c577c ran the whole D9 at cb87f425: 458 lines, 405
PASS, no FAIL, SKIP or traceback. 7c230385 differs from cb87f425 only in the journal. The gates were
submitted after the probe.

Read: the quest file (A1-A7 and its rulings), reviews/rc5-freeze-design.md (462fc142, F1-F11),
reviews/rc5-freeze-correctness.md (823ee4d7, R1-R4, N1-N4), the journal and its history at
Detent:d8191bd5, PLAN D224-D231, `git log main..HEAD` (76 commits), and every rc5-freeze job's spec.
Also read: the logs of the failed gates (7eb168, 426073, 896fd0, cf90f0, d784f1, and the cancelled
51c7a3), probe 7c577c whole, cross_version.sh, peers.sh, prev_mutant.sh, check_fixtures.sh,
fixtures_mutated.sh and transcript.py's files check. I ran no probe of my own: each claim rests on a
job log or a file:line. A status snapshot is at
.scratch/detent/review-rc5-freeze-architecture/status.json.

## 1. The blocking rows

A row is a failed gate's cause or a review's blocking finding. The classes:

- V: a verdict taken from something other than its check running (D229's class).
- S: an expected side that the subject wrote, or that no check ever reads.
- W: an equality wider than the frozen bytes.

| Round (head) | Introduced by the previous fix | Same class, new site | New | Proof gap | Already on main |
|---|---|---|---|---|---|
| 0, design review (462fc142) | 0 | 0 | 0 | 9: F1-F9, criteria that could not prove their rows | 0 |
| 1 (45db88d3; CI 6b843aa7) | 0 | 0 | 4: ctest "Not Run" counted as a kill (f96d45 60c589 522d02, V); a mutant that did not build (12423d); test_reader_abi's C link under ASan; the peers certificates on macOS CI | 1: agent_store_field survived because its check compared agent.tar with its own recording (40c461, S) | 0 |
| 2 (b00b971c) | 1: mutant.sh's ctest listing missed FIXTURES_REQUIRED tests (301b3a b365f0 ce49d0 89fcc2) | 0 | 0 | 0 | 0 |
| 2b (8fd6e41b) | 1: ctest's json-v1 omits an unbuilt test's command (de8b61 c7c11e b045c0 edbf92) | 0 | 0 | 0 | 0 |
| 3 (80c30cb1; CI 49948183399) | 0 | 1: a self-test that never ran counted as a kill (459fdb, exit 127, V) | 2: the dumper did not compile (4ceecb); peers.sh's second look raced (linux-clang) | 0 | 0 |
| 4 (78d85df7) | 0 | 1: a pipe into `grep -q` under pipefail, round 1's mechanism, in ctest_mutant.sh (e911cd, V) | 0 | 0 | 0 |
| 5 (e84c2f8e) | 0 | 0 | 0 | 0 | 0 |
| D229, extend 2 | | | | | |
| 6 (6849a9fe) | 0 | 0 | 0 | 0 | 0 |
| 7 (f7780b8c) | 0 | 1: prev_mutant.sh credited a daemon-start line as the named comparison (fb0e48, V) | 1: cross_version.sh ran its cases on an empty PREV (7eb168) | 1: the gate's command single-quoted `$JOB_REF_PREV`, so the variable reached the script unexpanded; the command had never run (7eb168) | 0 |
| 8 (823ee4d7), correctness review | 0 | 0 | 2: R2, a comparator wider than the bytes (W); R4, a record guard by path text (W) | 2: R1, the bindings' tests not run; R3, the history files never read (S) | 0 |
| 9 (2346f601) | 3: R3's fix compared served files with the directories HEAD rewrote (426073, 896fd0; S). R1's fix read `Python3_EXECUTABLE`, but FindPython3 caches `_Python3_EXECUTABLE` (cf90f0). N3's per-voter /read, which followers answer with source_not_leader (426073, 896fd0, cf90f0) | 0 | 0 | 0 | 0 |
| 10 (d894df99) | 2, both written in round 9, each hidden behind a round-9 row: `python -I` drops PYTHONPATH (d784f1); BSD `seq -s,` ends the list with a comma, so /read's body was not JSON (d784f1; test_release_peers in 51c7a3, at 40 s) | 0 | 0 | 0 | 0 |
| 11 (7c230385) | pending: 70bc52, 001306, f10e70 and f3fa66 are queued; probe 7c577c at the same code passed every case | | | | |

Totals:

| Rounds | Introduced by the previous fix | Same class, new site | New | Proof gap | Already on main | All |
|---|---|---|---|---|---|---|
| 6-11, since D229 | 5 | 1 | 3 | 3 | 0 | 12 |
| 0-5 | 2 | 2 | 6 | 10 | 0 | 20 |

Every row is `this branch`. Since round 8, every failed gate was round 9's code:

1. R3's fix (blocking): one row.
2. R1's fix (blocking): two rows. One of them, `-I`, is in the consumer program, which also carries
   N4, a non-blocking note.
3. N3, a note the review marked "Optionally": two rows.

All five would have shown before a gate. Three were in the suite's own release ctests
(test_release_peers, 40 s; test_release_fixtures_mutated, 100 s). Two were in one local D9 run of
about 450 s, the time 7c577c took.

## 2. The invariant the current shape cannot hold

Every line a gate runs has already run once at that code.

The harness's own invariants hold at 7c230385, each in one place:

- V: in the runners' verdicts. ctest_mutant.sh has its own test, test_ctest_mutant. mutant.sh and
  prev_mutant.sh are shown only by kills read whole (3e1f0f); neither has a test of its own.
- W: in compare_fixtures.py's `identical` and `loads`, tested by test_release_comparators (c1, c2,
  c5, c6 and a duplicate field).
- S: in A2's PREV-sourced data, and in transcript.py's files check. That check loops over every file
  every layout lists (transcript.py:519-520) and compares each with the committed archives. Its test
  is test_release_fixtures_mutated (fixtures_mutated.sh:41-42).

What the shape cannot hold is the line above:

1. D9-only code runs only in a queued job.
   - tests/CMakeLists.txt:60-136 registers fourteen release tests, and no workflow runs
     tests/release/compat.
   - cross_version.sh (its consumer, bindings and round-trip cases), fixture_roundtrip.sh,
     prev_mutant.sh and mutant.sh run only as whole campaign jobs.
   - cross_version.sh runs every case in turn (cross_version.sh:20-32), with no way to pick one,
     for about 450 s.
   - The job waits behind other campaigns' queues. Round 11's gates, submitted at 06:58, were behind
     about 40 jobs at 07:09, and the treadmill counts 27 job-hours waited in 24 h.
2. A failed case prints one line that shows neither side. peers.sh's settle discards agreed's output
   (peers.sh:138) and says only "(not within 30 s)" (peers.sh:139). Rounds 9 and 10 failed on that
   same line for different causes. The round-10 cause was written without a run (journal, Doing:
   "round 10's causes were wrong, never probed").
3. So each fix moved the break one layer down:
   - Round 9's R1 fix failed at the interpreter lookup ("line 127: : command not found", cf90f0)
     before Python ran. Round 10's fix of that lookup reached the `-I` behind it.
   - Round 9's N3 fix carried two defects behind one line. Round 10 found the second.

## 3. The design that ends it

**Deletion first.** Nothing is deleted or reverted. Every case passes at the probe, and every piece
answers A2's text or a blocking finding, with one exception: the Python and Rust consumer programs
(tests/release/install/consumer.py and rust-consumer/). A2 names only consumer.c and the bindings'
tests. The programs carry R1's "values compared" and N4's check of which library loaded. They caused
one of the five rows (`-I`) and they pass now. Deleting them costs a code round, and it drops the
binding paths that N4's fails-without (f3fa66) shows can fail. Keep them.

**The skill's three questions:**

1. Is the class this quest's? Yes: tests/release/** is in its file set, and no row is on main.
2. Does an existing mechanism already hold the invariant? Yes: the treadmill's own instruction,
   "iterate in its worktree under `quiet light` and submit one round per State ready for review".
3. What does reverting the introducing fix cost? Reverting round 9's fixes reopens R1 and R3, which
   block. Reverting N3 and N4 costs a code round for code that passes.

**The lead's three candidates:**

1. One tested library for the comparisons and the process steps. The comparisons already are one
   library (compare_fixtures.py, with test_release_comparators). Rewriting the ~2,000 lines of driver
   shell now is new code that has never run, which is the loop's own cause. It would also ship in
   the tag, because cross_version.sh runs PREV's scripts (cross_version.sh:15). Not before the tag.
2. A self-test of every script on CI's platforms. The fourteen release tests already run on CI's
   seven jobs, and the suite caught three of the five rows (426073 at round 9, 51c7a3 at round 10).
   The rest is D9, which needs one more build, with Python and Rust, per run. Running it on every
   platform at every push costs more than one run per round. Not now; release-platforms.yml at the
   candidate is the place for it.
3. Probe before gate. Yes. It is the existing rule, and round 11 shows its form.

**The rule, for the rest of the quest:**

1. Submit a round's `--for` gates only after every case its diff touches has run whole and passed at
   the same code, in the worktree under `quiet light` or as a probe job. The State `ready for
   review` commit names that run. When a step fails, fix it and run it again locally; the gate is
   never the next try.
2. A fix round carries the blocking findings and the fix each one names, nothing else. Non-blocking
   notes go to hunt rows or to a follow-up.
3. When round 11 fails in a D9-only case, split A2 instead of extending again (section 4).

**Optional, the owner's call:** settle could print the last disagreement when its deadline passes:
each voter's committed index, revision and knob count, and the leader's /read answer. 1.1's D9 runs
release 1's peers.sh (cross_version.sh:15), so whichever version of this line release 1 has is the
one 1.1's D9 runs. The change is one line, but it is new code, so rule 1 applies.

**The tests that prove it:** round 11's gates at the probe's code: 70bc52 (D9), 001306 (the suite),
f10e70 (the plain run, with test_reader_soname) and f3fa66 (N4's consumer fails-without). Standing
beside them are da652d (the storage fails-without: done, exit 1), 0244cc (A6, reader_unversioned.patch)
and 428742.

## 4. What lands now and what splits

**Lands:** the whole quest, at Detent:7c230385's code, once round 11 passes.

1. A1-A4 and A6 rest on 001306, 70bc52 and f10e70. A5 and A7 are met.
2. Round 11 is missing one evidence job. A1's fails-without 261217-040947-25a181 (record_guard.sh
   run with 823ee4d7's make_fixtures.sh) is void, because the merge of main changed files of the
   quest's set: docs/DEPENDENCY_UPGRADES.md, src/detent_authority/main.cc,
   src/detent_reader/CMakeLists.txt and tests/detent_reader/CMakeLists.txt (`campaign status`).
   Resubmit its command at 7c230385 with `--ref BASE=Detent@823ee4d7 --for A1 --fails-without`.
   Fails-without jobs at the head the item opened at still run.
3. The correctness lens. The diff since 823ee4d7 is 24 files and +623 lines. It adds mechanism the
   review never saw: the binding consumers, D230's refused-hello log in main.cc, SOVERSION and
   reader_soname.cmake. So it goes back to the reviewer instead of `--confirm` alone.
   The journal's table also swaps two jobs (journal lines 59, 83, 90 and 91; the jobs' spec.json):
   - A6's fails-without is 0244cc (reader_unversioned.patch), not 29a869.
   - N4's was 29a869 (reader_override_value.patch), which was cancelled and replaced by f3fa66; it
     is not 0244cc.

   Check the table before any `--confirm`.
4. The design lens: F1-F9 are confirmed by the restated criteria and round 11's jobs, through
   `accept design --confirm`. An extend asks for no design re-review; a ruling would.

**Splits:** nothing now.

1. A2 cannot move past the tag. cross_version.sh takes PREV's scripts (cross_version.sh:15), and it
   SKIPs, without failing, any case whose script PREV lacks (cross_version.sh:33-37). An A2 landed
   after the tag would therefore run nothing at 1.1.
2. A split quest before the tag would be critical risk, so it would need its own design and
   correctness reviews: more than the one round left.
3. A2 passes at the probe.

If round 11 fails in a D9-only case (consumer, bindings, round trip, or a fails-without):

- Split A2 into a quest that lands before the tag, with an owner's row deferring R1 to it:
  `--split rc5-cross-version --criteria A2`.
- A1 and A3-A7 land at the current code.
- A failure in a suite test gets one fix round under rule 1.

## 5. Process causes

| Cause | Evidence | Change that stops it |
|---|---|---|
| Unprobed gates | 7eb168's command had never run. Round 9's journal lists local runs of the comparators and the record guard only (history:181-182), not of test_release_peers, test_release_fixtures_mutated or D9, all three of which failed. Round 10 wrote its causes without a run, and they were incomplete | Rule 1, with the run named in the State commit; the lead reads that run before the gates |
| Failure lines that show neither side | settle (peers.sh:138-139): rounds 9 and 10 failed on the same line for different causes | A cause is written only after the failing case has run locally; optionally, settle prints the disagreement |
| Non-blocking notes fixed in fix rounds | N3 ("Optionally compare each voter's /read answers") became two of the five rows in rounds 9-10; N1, N2 and N4 went into the same round | Rule 2 |
| Contributors over budget | Rounds 2, 3, 4 and 7 began with a fresh contributor (history:22, 60, 75, 117). Round 2's sweep named the verdict class but not its mechanism, a pipe into `grep -q` under pipefail (history:24). Its second site surfaced in round 4 (e911cd), after another handoff | A sweep names the exact construct, greps the whole harness for it and lists the sites in the journal (round 4's sweep, history:100-102, is the form). A fresh contributor starts from that list and from rule 1's local run |
| A decision that called a class closed on a spurious job | D229 (18:51) cited 459fdb as the proof that V was closed. The journal had called 459fdb spurious at 78d85df7 (18:30); the real proof was b2ef08, in round 5. prev_mutant.sh had no test of its verdict, and V recurred there at round 7 (fb0e48) | A decision that calls a class closed cites, for each site, a job read whole after the journal's newest entry |
| Reviews before evidence | Not a cause. The correctness review ran at 823ee4d7 after its four gates passed (f56f8f, 3e1f0f, 144424, 8a0b96); the design review comes before code by design | None |
| Queue wait on every first run | Each gate round waits hours: 27 job-hours in 24 h, and round 11's gates queued behind about 40 jobs | Rule 1 moves each first run off the queue. Superseded gates are cancelled at once, as 51c7a3, dfb537 and 29a869 were |

## Notes

- At 07:09 round 11's gates were queued, not running.
- This file is not committed: the reviewer rules forbid commits. The lead commits it with
  `git commit -m M -- .campaign/detent/reviews/rc5-freeze-architecture.md`.
- I ran as a subagent of the lead, not in a session titled `detent · reviewer rc5-freeze
  architecture`.

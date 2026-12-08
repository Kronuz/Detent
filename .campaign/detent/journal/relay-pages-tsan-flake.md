# relay-pages-tsan-flake: journal

State: waiting on jobs 261207-230527-41661d 261207-230534-e0d34e 261207-230534-7a424b 261207-230534-840d8c 261207-230538-49887d
Quest: .campaign/detent/quests/relay-pages-tsan-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Fix round 1 (review .campaign/detent/reviews/relay-pages-tsan-flake-correctness.md, F1-F6), second
pass after the host reboot (~21:55): a fresh contributor rebuilt from this journal and the jobs.

Cause (A1), re-derived from the CI artifacts (runs 46670171796, 46702316579; events.jsonl under
.scratch/detent/review-relay-pages-tsan-flake-correctness/). Both failures end with relay counters builds 2,
incremental 1, relocations 0, deltas 0, delta_records 1, and the agent built 2,397,540 bytes from records in
both. The relay answered records with base 25 still in the window: the only build after the cold one is
incremental and not relocated, so it reaches the base's segment and the window keeps 25 (D7.3 trims only
segments the head does not reach). The records came from delta()'s rule "below the head, wait only for a
build at the head": a poll at an intermediate head h started the build at h, the head moved to 39 before it
landed, and the revisit answered records; the build at h landed after (the one incremental). The relay sees
intermediate heads because it syncs every 10 ms from a follower voter ((leader+1)%3, managed.py) that lags
under TSan; the direct agent's own two-step boot in run 46670171796 (2,987,796 then 3,266,533 bytes, with
seeding finished) shows a voter answering below the head. So it is the relay's rule, not the window, and not
first-read-1ms's run_relay_pages.py change (a parser swap). F1/F2's unit model rewrote all 3000 keys per
write, which strands the older build's segment and evicts the base; the system run writes each key once.
The reviewer's reading of the 176,780-byte second build as a second records step is not needed for the
cause: both readings require a build in flight at a head older than the answer's.

Fix (Detent:353bceaa, unchanged): wait = may_win && building && (building == head || window head == base).
A delta from the window's head waits for the first build past its base even when the head moved past it;
any other delta waits only for a build at the head, as on main. Bound: two builds.

Why the probe 4390e9, the suite 7f977f and CI on 298b2c84 failed: the test, not the fix. All fail the
same line deterministically, on every platform (`FAIL the delta from the base goes as pages once both
builds land`; CI run 47961753015: linux-tsan, asan-ubsan, arm64-gcc, x86_64-gcc/clang, macos-arm64,
macos-x86_64). Probe 261207-224425-0bc416 (the race with stats, 4 shapes, each also as one build with no
race): never a relocation, the base stays in the window, and D6 picks records by size even from a single
build: values `100000 + key` make the records answer win (24000 keys: records 658,451 raw). Probe
261207-225715-11c358: at salt 2000 (the deltas test's clustered step) every shape, split or single, ends in
a Pages frame (keys 0-36000: transfer 925,831 vs records 930,506); at salt 100000 records again.
Test fix (Detent:75c0c8c3): the race rewrites keys 0-36000 to 2000 + key, split at 18000 into h1 and h2.
The bound phase moved to its own relay and base (3000-key writes, salt 100000, which 0bc416 showed keep
incremental 2, relocations 0 with both polls waiting): on the race's relay, after the 36000-key rewrite,
the poll from h2 did not wait for the build at h4 (probe 261207-230012-e78958, line 526; not probed
further, the likely reading is a relocation at h3 evicting h2).
HeldRelay holds the shared setup. Probe 261207-230304-0c5361: test_relay_pages ok at 75c0c8c3.
Mutant Detent:b9502990 = 75c0c8c3 with main's namespace_relay.cc (ref
refs/campaign-mutants/relay-pages-tsan-flake in the home keeps it).

## Next

1. Read the round's jobs at 75c0c8c3: A2 fails-without at mutant b9502990; A2 TSan system x30 (parts 1-3);
   suite (A1, A3). Then CI on the pushed branch.
2. Residual: a head move during the second build still answers records (the bound). If a TSan run shows it,
   the remaining step is the test's setup (wait for every voter at 39 before SIGCONT), not a longer wait.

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
| A1 | [artifact] cause above, from the CI artifacts of runs 46670171796 and 46702316579 (both: builds 2, incremental 1, relocations 0, delta_records 1) and the unit reproduction at mutant b9502990 (261207-230527-41661d, tagged A2); suite 261207-230538-49887d |
| A2 | 261207-230527-41661d (fails-without at mutant b9502990); 261207-230534-e0d34e, 261207-230534-7a424b, 261207-230534-840d8c (TSan system x30 at 4462840f) |
| A3 | 261207-230538-49887d (suite); CI on the pushed branch at 4462840f |

Round 1, second pass: 261207-170307-4390e9 and suite 261207-172013-7f977f failed at 353bceaa's test
(the salt, see Doing; 7f977f's only failure is test_relay_pages); 261207-172005-359466 (fails-without at
b277e80f) is superseded by the mutant at 75c0c8c3. TSan part 3 261207-172011-f5a229 at 54f33240 (the fix's
code): 10 of 10, every run builds 2, incremental 1, deltas 1 (the race did not hit). Parts 1 and 2 at
54f33240 (db6caf, 19f97e) were interrupted by the reboot; db6caf had left a TSan detent-authority wedged in
the kernel for 3.5 h before it. This session saw no hung process (part 3's runs each took ~1:40 and
exited). CI run 47961753015 at 298b2c84: test_relay_pages failed everywhere (the salt);
test_system_relay_pages passed on linux-tsan; test_authority_restart_wake failed on macos-x86_64 (F6, its
own quest authority-restart-wake-timeout).
Superseded: 261207-161029-dc8942 (old test), 261207-160415-aa32d0 and 261207-161055-395ba5 (suite red with the
old test, F1), cancelled 603cf0, 178d28, d2c311 (TSan at the unbounded rule). 395ba5 also timed out
test_authority_restart_wake (F6, its own quest).

## Review findings

- F1 fixed (b277e80f, 75c0c8c3): the test writes each key once, as the system run does, with values whose
  delta D6 sends as pages (75c0c8c3; 4390e9 failed at b277e80f's salt 100000, see Doing); 0c5361 ok.
- F2 fixed (75c0c8c3, 353bceaa): the unit test in the system's shape ends in a pages delta at the fix
  (0c5361) and prints FAIL at the mutant b9502990 (fails-without below); the base stays in the window
  (incremental 1, relocations 0 checked).
- F3 fixed (353bceaa): the wait is bounded at two builds; the test's last phase shows records at once when the
  head moves during the second build. The previous unbounded rule is gone.
- F4: A1's row cites the CI artifacts.
- F5 fixed: the test checks `to == h2`.
- F6: not this diff.

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- The bound is in builds, not head moves: a delta from the window's head waits for the build in flight (the
  first past its base), then for the one at the head; a build that never lands holds it as it holds copy()
  and main's at-head wait today (the runner lands, fails, or is cancelled at stop).
- Stateless rule (window head == base) over a per-namespace flag: no new state, so no lifecycle table.
- The file set names src/detent_relay/namespace_relay.hh; the header is include/detent_relay/namespace_relay.hh.
  Not needed.

# relay-pages-tsan-flake: journal

State: waiting on jobs 261207-170307-4390e9 261207-172005-359466 261207-172007-db6caf 261207-172009-19f97e 261207-172011-f5a229 261207-172013-7f977f
Quest: .campaign/detent/quests/relay-pages-tsan-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Fix round 1 (review .campaign/detent/reviews/relay-pages-tsan-flake-correctness.md, F1-F6).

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

Fix (Detent:353bceaa): wait = may_win && building && (building == head || window head == base). A delta
from the window's head waits for the first build past its base even when the head moved past it; any other
delta waits only for a build at the head, as on main. Bound: two builds (the first past the base, then the
one at the head); a head move during the second answers records at once. The previous unbounded rule
(34fe1f45, building.has_value()) is replaced.
Test: tests/detent_relay/test_relay_pages.cc delta_waits_for_older_build, rewritten in the system's shape
(45000 keys, clustered rewrite of keys 9000-33000 each once in two heads h1, h2; head moves to h2 during the
build at h1): checks no frame and no delta_records while the build at h1 is in flight (prints `FAIL a delta
waits for the first build past its base when the head moved during it` at the parent), incremental 1 and
relocations 0 after it lands, then a Pages frame after == base, to == h2 (F5). Then the bound: from h2 the
delta waits for h3's build and past it for h4's, and goes as records when the head moves to h5 during h4's.
Reproducing commit Detent:b277e80f (test, main's rule).

## Next

1. Read the jobs: probe 4390e9 (unit test at the fix); A2 fails-without 359466 at b277e80f; A2 TSan system
   x30 db6caf, 19f97e, f5a229 at the fix; suite 7f977f (A3). Then CI on the pushed branch.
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
| A1 | [artifact] cause above, from the CI artifacts of runs 46670171796 and 46702316579 (both: builds 2, incremental 1, relocations 0, delta_records 1) and the unit reproduction 359466 at b277e80f (F4) |
| A2 | 261207-172005-359466 (fails-without at b277e80f); 261207-172007-db6caf, 261207-172009-19f97e, 261207-172011-f5a229 (TSan x30 at the fix) |
| A3 | 261207-172013-7f977f (suite); CI on the pushed branch |

Superseded: 261207-161029-dc8942 (old test), 261207-160415-aa32d0 and 261207-161055-395ba5 (suite red with the
old test, F1), cancelled 603cf0, 178d28, d2c311 (TSan at the unbounded rule). 395ba5 also timed out
test_authority_restart_wake (F6, its own quest).

## Review findings

- F1 fixed (b277e80f): the test writes each key once, as the system run does; probe 4390e9 at the fix.
- F2 fixed (b277e80f, 353bceaa): the unit test in the system's shape ends in a pages delta at the fix and
  prints FAIL at the parent (359466); the base stays in the window (incremental 1, relocations 0 checked).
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

# relay-service-test-flake-2: journal

State: waiting on jobs 261202-023922-cc5408 261202-023926-b2c311 261202-023930-b7fda3 261202-024031-62c3fd 261202-023939-8e1c75 261202-023944-c0f453
Quest: .campaign/detent/quests/relay-service-test-flake-2.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 (test only, Detent:8b932c53, tests/detent_relay/test_relay_service.py).

Cause of e8a152 worker 1 run 2 (`the layouts reach only {'base', 'block'}`, :897 at b833c64f, the quest's
":818"): the check read a layout that still owed its last seal. Its 40-line tail (the per-run log and the
slot are gone) lists every file: a base 8, blocks 9-10, 11-12, 13-13; b 5, 6..9; c base 6, blocks 7-8, 9-10,
11-12; d 1, 2..4. The writes give a 13, b 9, c 13, d 4 (churn(12, 0) + churn(27, 1)), so c's last write
(write 39, churn 1 step 26) was applied and not sealed. Seals count 3 transactions; a write that stalls past
seal_after (1 s) with 1 or 2 pending gets the leader's idle seal (D136), which shifts the count, so the run's
last 1 or 2 writes wait on the next idle seal, 1 s after them. The election at 01:57:15-16 (term 2, every voter
`ready False` at the dump: all three back from a starvation) was that stall. converged() returned on the
first round where every endpoint agreed (relays mirror the ring, D7, so they agree on heads before the seal)
and claimed "the writes are done, so the leader's is final": false while a write is unsealed.
Simulation (scratch, .scratch/sim/sim.cc: test_history_layout.cc's Run with the test's exact writes and
policy, idle seals injected): an idle seal after any write w = 2 (mod 3) reproduces e8a152's file list
exactly before the final idle seal; that seal adds c's section 13-13. Over no idle seal, each single one
(39) and each pair (741): every schedule whose last write is pending lacks a section before the final idle
seal (481 of 741 pairs), and every schedule has all three kinds once sealed (0 of 741 lack one). So the
kinds check is exact (D152) once the layout is final, whatever the schedule.
The election void and settled() (predecessor) gate relay C's start only (the :784 sync check); this stall
came during churn(27, 1), after C was ready, so they could not cover it.
Fix (test race): converged() also waits until the authority's files reach every namespace's head
(`unsealed()`: the highest position its files name, against the probe's heads). The A2 settle loop after
the lagging write (5 x 1.5 s re-converge) was the same wait by hand; it goes.
Probe (fails without the fix): RELAY_SERVICE_CONVERGED_PROBE=1 runs converged() alone on e8a152's answer
(all endpoints alike, c's files at 12, head 13), then that answer plus c's section 13-13; it must return the
second. Local: passes at the fix; at mutant tests/detent_relay/test_relay_service_mutant_unsealed_fails.patch
(converged without the unsealed wait) fails "converged on e8a152's unsealed answer: {'block', 'base'}".
End-to-end knob RELAY_SERVICE_IDLE_SEAL_AFTER=17 (a 1.5 s pause after write 17 with two pending, the
failing schedule): the fixed test passes (local, kinds base, block, section). It is no fails-without: a
probe round takes 3 to 6 s locally and the idle seal lands 1 s after the last write, so the mutant passes
2 of 2 there; holding the seal back a whole round would need the leader gone, which stops the authority
answering.

## Next

1. When the jobs pass: Result; CI on the pushed branch (A3). Correctness review.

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
| A1 | Cause from e8a152's log and the layout simulation (Doing). Probe at the fix 261202-023930-b7fda3; fails-without at the unsealed mutant 261202-024031-62c3fd. The failing schedule end to end at the fix (knob 17): 261202-023939-8e1c75 |
| A2 | 261202-023922-cc5408, 261202-023926-b2c311 (two 5 parallel loops x 5 = 50 runs, --build, 28 min) |
| A3 | suite 261202-023944-c0f453; CI on the pushed branch |

Other jobs: 261202-023935-55ac64 exited 127 (its log had no `.scratch` in a slot without a build: no
result), replaced by 261202-024031-62c3fd.

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- The cause is the test's (a wait that took agreement for finality); the product seals as D136 says. No
  product change.
- The fails-without is a probe of converged() on e8a152's recorded answer, not an end-to-end run: no plain
  run holds the idle seal back for a probe round with a serving leader (see Doing).
- The A2 settle loop is removed: converged() now waits for the same seal, one way to wait.
- The mutant patch sits beside the test (file set `tests/detent_relay/*mutant*.patch`).

# frames-next-slot-flake: journal

State: waiting on jobs 261221-180904-c9092e 261221-181745-247e66 261221-181749-c2b015
Quest: .campaign/detent/quests/frames-next-slot-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Read the cause: service_runtime.cc:679-685 `unleased` refuses a gated Next 503 not_ready; the frames loop refuses a
  parked/new Next at once when `lease_held_until() <= lease_clock.ceil()` (:1416-1419), and `held_back` (:687) does at the
  idle answer. So S2's wait_ms 0 ask is refused when the member's read lease has lapsed (slow build starves renewal): the
  authority is correct; the test's `retry` (:140) only handles source_not_leader (Open) and never covers the measured step.
  /health reports `lease_ms`, `lease_refusals`, `lease_waits`.
- Probes (jobs 261221-164100-b5affa, -164624-1b7dbe, -164836-3f771a, -172112-c22b77, plain macOS RelWithDebInfo):
  stopping the authority (SIGSTOP/SIGCONT, before the ask, after it parked, in cycles) never refused S2: on resume the
  worker renews the 1 s lease before the loop evaluates (`lease_ms` 977 after). A lease lapses only when the authority's
  own turns starve, i.e. load. /health `lease_ms` is the readiness signal (about 977 when renewed).
- Probe job 261221-175121-1bf76b (TSan build via clang -fsanitize=thread, macOS; 16 `yes` busy loops, then cancelled): the
  base test (a) idle passed 4/4, (b) under 16 loops failed 2/2 in setup with `503 outcome_unknown` from `write` (the macOS
  sighting, CI 50854442606). Refusal sites for the not_ready sighting: service_runtime.cc:691 (`held_back` Ended when an
  answer is composed), :703 (trailing), :1419 (a new Next at admission); a parked S2 behind S1's stream is NOT refused by
  lease (it is `continue`d at :1380 while `framing`), so S2's refusal is the lease lapsed at its admission/compose.
- Fix d8a146bb (test only): `connect` then `wait_lease` (/health lease_ms >= 500) then `request`, the measured step as
  `measure`, repeated whole (5 attempts) when the gate refuses (503 not_ready) S1, S2 or S2's final answer; only an answer
  to S2 while S1 streams fails. `retry` also retries not_ready and outcome_unknown (the documented same-request retry,
  docs/AUTHORITY_ARCHITECTURE.md:101).

## Next

1. A1: base test under load fails (fails-without, TSan, /Users/kronuz/.scratch/frames-loop2.sh); A2: fixed test 50x under the same load; A3 verify.

## Blocked on

Nothing. Ruling asked of the lead (D152): the measured step repeats a whole attempt when the gate refuses (never accepts the 503); strict reading would allow only the readiness wait.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

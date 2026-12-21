# frames-next-slot-flake: test_authority_frames_next_slot: S2's next refused not_ready under slow builds

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status frames-next-slot-flake`.

## Outcome

`test_authority_frames_next_slot` fails only when the property it states fails (S2's next with
wait_ms 0 answers while S1 streams), never on the authority's own readiness gate under slow builds.
Three sightings: main b393d6d7 (CI 50058436603, linux-tsan), relay-write-retry 61a4b033 (CI
50854442606, macos-x86_64 plain, `503 outcome_unknown`), main dc1d8c45 (CI 50911709982, linux-tsan,
`503 not_ready` after 0.876 s). The cause is found first, from `src/detent_authority/service_runtime.cc`
(the gated refusal at :679) and the test's own setup, and named with `file:line`.

## Acceptance criteria

- A1 The cause, reproduced: a job that makes the failure happen on demand at the base (a slowed lease, a forced gate, or a loop under `quiet light` load), named in the journal with its `file:line`: a `--fails-without` job of the fixed test at the base or at a mutant that restores the cause.
- A2 The fixed test passes repeatedly under the slow condition that reproduced it: a job running it at least 50 times there.
- A3 The suite passes at the landed code: the suite check.
- A4 [ci] CI is green at the landed commit, linux-tsan included.

## Contracts

None.

## Decisions

1. D152: the test's check is never loosened. If the refusal is the authority's correct answer to a
   lapsed lease or an unready gate, the test waits for readiness before the measured step (as
   `retry` already does for `source_not_leader` in setup); it never accepts a 503 in the measured
   step. If the refusal is wrong (the gate refuses a ready authority), the fix is in the authority:
   write it under "Blocked on" with the `file:line`, since `service_runtime.cc` is held by
   rc5-operator-values until it lands.

## May land early

None.

## Tasks

None.

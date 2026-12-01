# relay-pages-tsan-flake: test_system_relay_pages passes under TSan every run

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status relay-pages-tsan-flake`.

## Outcome

linux-tsan CI failed test_system_relay_pages twice on 2026-12-01 with "the relay did not send the delta as pages":
on main at Detent:2a3c82fc (first-read-1ms's landing, run 46670171796, job attempt 1) and on server-composition-adoption at
a8f4f896 (run 46702316579); both reruns passed. The four main TSan runs before first-read-1ms's landing passed, and
first-read-1ms changed tests/detent_system/run_relay_pages.py. After this quest the cause is named (test timing under TSan or a
relay defect) and the test passes under TSan every run.

## Acceptance criteria

- A1 The cause, from a run that reproduces it (TSan build, the relay pages run repeated), and whether
  first-read-1ms's change to run_relay_pages.py introduced it.
- A2 The relay pages run passes 30 of 30 under TSan at the fix and fails at least once at the reproducing commit
  (`--fails-without`); no check loosened (D152).
- A3 The suite and CI pass at the landed commit.

## Contracts

None.

## Decisions

Lead: a follow-up of a flake seen on main; starts after server-composition-adoption frees run_relay_pages.py.

## May land early

None.

## Tasks

None: one contributor.


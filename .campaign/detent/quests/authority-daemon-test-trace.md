# authority-daemon-test-trace: Daemon test scripts report where they failed

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status authority-daemon-test-trace`.

## Outcome

test_authority_daemon failed silently on CI after 0.16 s (flake sweep, msg-777; 0 of 100 locally). The four `test_daemon*.sh` scripts source `tests/support/on_failure.sh`, whose ERR trap prints the failing line, the command and the tail of every log under `$root`, so the next CI failure says where it stopped. Taken over from the sweep's branch `fix/authority-daemon-test` (Detent:99f25d62).

## Acceptance criteria

- A1 The four daemon tests pass x20 under ctest -j4.
- A2 A script made to fail under the trap prints its line, command and log tails (an injected `false` after the daemon starts).
- A3 The suite, the pins check and CI pass.

## Contracts

None.

## Decisions

Lead, 2026-12-06: owner's plan (msg-829 a) lands the sweep's branch through a low-risk quest; the lead does it, no contributor.

## May land early

Nothing.

## Tasks

The lead merges the branch and submits the jobs; checks green and the lead's diff read.

# bound-port-log-race: bound_port waits for a daemon's log to exist

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status bound-port-log-race`.

## Outcome

`bound_port LOG PID` keeps polling while the daemon's log does not exist yet: the log is created by
the backgrounded shell's redirection, which can run after the first poll, and `sed` on a missing file
exits 1, which `pipefail` and `set -e` turned into a test failure ("test_daemon.sh: line 7 exited 1:
port=$(sed ...)", freebsd-storage-policy suite 261215-081707-a171a1, test_authority_daemon, under
load; the log listing shows the polled log absent). Every test sourcing bound_port.sh is covered.

## Acceptance criteria

- A1 bound_port returns the port when the log appears after its first poll, and fails as before
  when the daemon exits without one: a job running a script that sources bound_port.sh under
  `set -euo pipefail` with an ERR trap, against a log created 0.5 s late (passes) and a process
  that exits without logging (bound_port returns 1); the same script fails at main (fails-without).
- A2 The suite.

## Contracts

None: test support only.

## Decisions

- Lead (2026-12-15): split out of freebsd-storage-policy's suite failure; freebsd-storage-policy
  lands after it.

## May land early

None.

## Tasks

None: the lead's own edit.

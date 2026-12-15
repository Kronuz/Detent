# bound-port-test-daemon-lives: test_bound_port's fake daemons stay up after logging

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status bound-port-test-daemon-lives`.

## Outcome

`test_bound_port.sh`'s fake daemons keep running after they log their port, as real daemons do. A
fake that exits right after logging raced bound_port: a poll just before the line, then `kill -0`
after the exit, returned 1 with the port in the log (freebsd-storage-policy CI run 49652828880,
linux-x86_64-gcc and linux-asan-ubsan: "line 17 exited 1: return 1", direct.log holding the line).
The test from bound-port-log-race (Detent:18e055a7) is on main, so main's CI carries the flake.

## Acceptance criteria

- A1 The test passes 200 of 200 runs beside CPU load: a job.
- A2 The suite, and CI's Linux legs green at the head.

## Contracts

None: test only.

## Decisions

- Lead (2026-12-15): the lead's own fix to its own test; bound_port.sh is unchanged (a daemon that
  dies is reported as dead, as before).

## May land early

None.

## Tasks

None: the lead's own edit.

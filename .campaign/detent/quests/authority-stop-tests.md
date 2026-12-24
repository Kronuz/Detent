# authority-stop-tests: Authority stop tests exercise their faults again under the one-barrier journal

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status authority-stop-tests`.

## Outcome

`test_authority_restart_wake` and `test_authority_daemon_stop` pass again on every CI leg, each
exercising the fault it exists to check. Both fail on main at 888b28be (CI 49429048841, 6 of 6
legs; local job 261214-190514-cb24c6) because their own preconditions no longer hold after the
journal pins (journal:bef285c one barrier per append, journal:496f8be compat), not because the
authority misbehaves:

1. restart_wake: "default round 0's stop wrote nothing: the test did not exercise the stop's write"
   (`test_restart_wake.cc:495`): the hooked stop no longer syncs after the persist's first.
2. daemon_stop: "a runtime failure did not reach the parent (status 0)" (`test_daemon_stop.sh:128`):
   `chmod 500` on the data directory no longer makes the restart fail, so the daemon starts.

D152 holds: no check is loosened or removed. Each test gets a setup that produces its fault under
the current journal (a stop that has a write to make; a data fault the restart cannot avoid).

## Acceptance criteria

- A1 restart_wake passes with its round-0 "stop wrote" guard intact, and the guard still fires
  when the stop's write is absent: a passing run, and a fails-without (the old setup or a mutant
  that drops the stop's write) failing on that guard's message.
- A2 daemon_stop passes with the runtime-failure check intact, and that check still fires when the
  fault is not injected: a passing run, and a fails-without failing on "a runtime failure did not
  reach the parent".
- A3 The full suite passes at the head once authority-spki-pins is merged (the suite check), and CI
  is green.

## Contracts

None: tests only.

## Decisions

Lead, 2026-12-14: tests only; if the cause is authority behavior (a stop that should write but
does not, a restart that should fail on an unwritable directory but starts), stop and write it
under "Blocked on" with the evidence: that is a product fix, not this quest.

## May land early

None.

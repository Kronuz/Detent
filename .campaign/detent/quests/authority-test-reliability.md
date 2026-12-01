# authority-test-reliability: authority tests: restart_wake fails 27 of 40 on main; daemon_ready's cleanup races the daemon's exit

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status authority-test-reliability`.

## Outcome

Two authority tests fail without a defect in the code under test. test_restart_wake failed 27 of 40 runs at main and 25 of 40 at persistent-map's head (job 261130-082925-9f712c, Fisher p=0.81), in light jobs on this host. test_daemon_ready.sh passes every assertion and then fails in cleanup: `rm -rf` reports "Directory not empty" because the script stops the daemon without waiting for it to exit (linux-arm64 CI, run 45628872757). Each test is made deterministic, and the check it makes is never loosened (D152).

## Acceptance criteria

- A1 restart_wake: its cause named from a failing run (a race in the test, or a real defect in the authority), and a fix with a repeat job that fails without it (a `--fails-without` job at main) and passes 100 of 100 at the fix under light load.
- A2 daemon_ready: the script waits for the daemon's exit (its pid, bounded) before removing the directory; a repeat job passes 100 of 100.
- A4 history_ranges: at main it times out on "a history file several times the reply bound" (job ...103503-4a2a16, 13 times before quiet's cap); its cause named and fixed without loosening the bound, with a fails-without job and 100 of 100 at the fix. Rate jobs queued by relay-mirror: main ...c07908, head ...bdab90.
- A3 The suite passes and `ci:ci` is green at the landed commit.

## Contracts

<What this quest provides or consumes (APIs, formats, protocols), stated precisely enough that a
quest depending on it can start before it lands.>

## Decisions

<Decisions made, and by whom; open questions, naming the owner or the lead.>

## May land early

<Internal code behind tests, unless the quest is a format, wire or public API. "None" when
everything waits for the review; `land --upto` refuses then.>

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

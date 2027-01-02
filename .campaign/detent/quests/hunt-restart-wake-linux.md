# hunt-restart-wake-linux: restart_wake's start check holds on Linux under TSan

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-restart-wake-linux`.

## Outcome

test_authority_restart_wake stops failing on CI linux-tsan with "<mode> round N published X ms of
storage over 0 ms of syncs in its start" (hunt.md row 110: 72 ms at aa89c8eb, 177 ms at b7fedaa0,
81 ms at main Detent:ceb30374 after hunt-restart-wake-timing landed). Either the service publishes
a start whose storage time has its syncs and drive accounted, or the test's bound names the case it
cannot see, with the cause shown on Linux, not argued.

## Acceptance criteria

- A1 [artifact] The journal opens with a table (V5, third round in this mechanism): every check in
  test_restart_wake.cc, the service_runtime.cc counters it reads, each CI failure seen (row 110,
  row 109, restart-wake-timing's journal), and which window each misses; the fix names the class.
- A2 [manual] The failure reproduced on Linux before the fix: a CI diagnostic run on the quest branch (a
  repeat of the test under linux-tsan, e.g. `--repeat until-fail:N`, added to the branch's
  workflow only and removed before review) shows the FAIL line; then the same run passes N times
  at the fix: `ci:` runs named in the journal.
- A3 The macOS suite passes and the test's other checks keep their bounds (D152): jobs.
- A4 [ci] CI is green at the head, the diagnostic removed.

## Contracts

No API, wire or format change.

## Decisions

Lead, 2027-01-01: the lead reads the diff (normal risk, D135). The diagnostic workflow edit never lands.

Lead, 2027-01-01: A2 is [manual]: its runs are CI diagnostics at commits the quest reverts (they never run at the head), so the lead reads them by hand; the new coverage check and its mutant are the lasting proof.

## May land early

None.

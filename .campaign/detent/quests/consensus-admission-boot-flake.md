# consensus-admission-boot-flake: admission nodes boot: a 1-in-N failure on linux-arm64-gcc CI

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status consensus-admission-boot-flake`.

## Outcome

consensus_transport_admission_nodes_boot fails about once in a few runs on CI: linux-arm64-gcc job 139374765854 (run 45662192244, consensus:deb12f7b, 1.64 s, no output since CI ctest lacks --output-on-failure). The cause is named and fixed, or the test's bound is shown wrong with numbers.

## Acceptance criteria

- A1 [manual] The cause, from the failing run's output (a repeat probe at main: job ...083136-aee306, 300 runs) or from CI with the test's output.
- A2 The fix, with a test or repeat job that fails without it (a `--fails-without` job), and 300 of 300 passing at the fix.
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

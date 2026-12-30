# hunt-release-mutant-scoring: Release mutants: only a value or record failure is a kill, and a rotted mutant fails loudly

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-release-mutant-scoring`.

## Outcome

A release mutant counts as killed only when a value or record line fails; a harness failure or an unmet precondition is no verdict; and every landed mutant patch applies at main, checked by a test that fails when one rots (hunt.md rows: lib.sh harness kills, precondition value lines, four rotted release mutants, 7 of 90 rotted compat patches).

## Acceptance criteria

- A1 A FAIL from the harness itself (tests/release/services/lib.sh:27-31, tests/release/compat/prev_mutant.sh:58) and a precondition failure (cli_flags.sh:69, services/operator.sh:178, compat/config_strict.sh:37) score as no verdict, not a kill, through the one verdict path rc5-operator-values' verdict.sh uses: a job tagged `--for A1` with a case per site, and a fails-without job.
- A2 Every `tests/**/*mutant*.patch` and `tests/**/mutants/*.patch` applies at the landed code: each rotted patch is rebased so it still breaks what it names, or deleted with the reason in the journal (its test then has another mutant, or the row says why not).
- A3 A ctest test checks that every mutant patch applies (`git apply --check`), so a later change that rots one fails the suite: a job tagged `--for A3` and a fails-without job at a commit that rots one.
- A4 The suite check passes at the landed code.

## Contracts

<What this quest provides or consumes (APIs, formats, protocols), stated precisely enough that a
quest depending on it can start before it lands.>

## Decisions

Lead, 2026-12-30: one hunt for the class "a mutant result that is not a kill counts as one, or silently stops applying"; launched while operator-input-doors and rc4 wait on the owner.

## May land early

<Internal code behind tests, unless the quest is a format, wire or public API. "None" when
everything waits for the review; `land --upto` refuses then.>

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

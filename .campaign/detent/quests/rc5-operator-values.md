# rc5-operator-values: Freeze release 1: fixtures, transcript, ABI asserts, the relay rule, refusal text, upgrade and rollback (split from rc5-freeze)

Risk: critical. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status rc5-operator-values`.

## Outcome

<The behavior that exists when this quest lands, in one paragraph.>

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A4 (D235: split to rc5-operator-values) Operator surfaces by value: HEAD loads PREV's configuration corpus with the same effective
  value for every PREV key, defaults included; PREV's loader refuses a key only HEAD has, naming it;
  the corpus covers every key the loaders' key tables accept; PREV's CLI flags and each binary's
  environment variables are subsets of HEAD's (`DETENT_AUTHORITY_STOP_AT` and
  `DETENT_AUTHORITY_STOP_SIGNAL` excluded by name as test hooks); the configuration file locations
  and precedence (flags over environment over file); `detent get`'s output and exit codes; a
  `--status` golden.
- A8 One killed mutant per operator family (--fails-without), each killed through an effective-value
  check: a renamed configuration key, a dropped or ignored flag, a dropped or ignored environment
  variable (D235: split to rc5-operator-values).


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

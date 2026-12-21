# rc5-operator-values: Release 1's operator inputs by effective value: every flag, variable and key (split from rc5-freeze)

Risk: critical. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status rc5-operator-values`.

## Outcome

Every operator input release 1 accepts (each CLI flag of detent, detent-agent, detent-authority and detent-relay, each environment variable they read, each configuration key) is frozen by its effective value: HEAD, given PREV's input, produces the same parsed configuration PREV did, so an input that is renamed, dropped or silently ignored fails a test by value. tests/release/compat/config_dump.cc takes flags and environment beside the configuration file; a table built from the parsers (not `--help`) holds one non-default row per input, and each row changes the dump at PREV. This replaces the reverted by-value flag check (Detent rc5-freeze:25445570, re-review B1) and closes the config-effective gap probe 261221-112239-e86933 found (flag_dropped and an ignored application_limits.keys survived).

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

Consumes rc5-freeze's release-1 fixtures and goldens (tests/release/fixtures/release-1/) and its D9 harness; adds goldens beside them under the same `--record` guard.

## Decisions

- Lead (2026-12-21, D235): split from rc5-freeze by the architecture review at Detent:41e0a20c; starts when rc5-freeze lands (file sets overlap) and lands before the v1.0.0 tag.
- Table first: the journal's first artifact is the input table (binary, input, parser site file:line, non-default value, the dump line it changes at PREV); code follows it.
- Owner to confirm (D235): "by value" is D210's "never removes" read as "never stops honoring".

## May land early

None.

## Tasks

One contributor: implementation, opus, high (critical risk).

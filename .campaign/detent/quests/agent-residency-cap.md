# agent-residency-cap: An agent option caps wired bytes and mappings, defaulting under vm.max_map_count headroom

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status agent-residency-cap`.

## Outcome

The agent bounds R2's residency (D208 Q7, D7): an option caps wired bytes and mappings, with a
default under `vm.max_map_count`'s headroom (on Linux one mapping per file, 6,003 at S1000, against
65,530) and a bounded default on macOS, where RLIMIT_MEMLOCK is unlimited and the agent would
otherwise wire the whole store. Status shows the cap, what is wired and what the cap refused.

## Acceptance criteria

- A1 Tests by value: with a cap below the store, the agent wires at most the cap's bytes and mappings, counts the rest as capped (not refused), and reads them normally; failing without the cap (--fails-without).
- A2 The default cap on Linux leaves `vm.max_map_count` headroom (stated as a number in the doc) and on macOS bounds wired bytes: a test by value of the default.
- A3 [artifact] `docs/mechanisms/store-residency.md` states the option, its default and why.
- A4 The suite and CI pass.

## Contracts

`--version` prints one line, `<binary> <MAJOR.MINOR.PATCH> (<commit>)`, and exits 0 (rc5-install);
rc5-services and rc5-freeze assert it. Route prefixes live in one constant per script.

## Decisions

- Lead (2026-12-13): split from rc5-release-candidate's design D1 (Detent:91ab11c0), with the
  owner's answers D201-D211.

## May land early

None.

## Tasks

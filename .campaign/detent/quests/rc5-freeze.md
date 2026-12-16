# rc5-freeze: Freeze release 1: fixtures, transcript, ABI asserts, the relay rule, refusal text, upgrade and rollback

Risk: critical. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status rc5-freeze`.

## Outcome

Compatible upgrade and rollback (D5, D9): the fixtures and transcript of release 1's formats and
surfaces, the reader ABI asserts, the relay layout rule, the authority's refusal text, the
configuration and CLI rules (strict configuration, rollback restores the previous configuration, the
previous release's CLI flags a subset of HEAD's, D210) and D9's cross-version job. Every before-tag
quest lands first: this quest records the bytes they settle (D1's before-tag table; Detent's journal
and consensus pin bump included). Design: D1 row 4, D3, D5 and D9 of docs/design/release-
candidate.md (rc5-release-candidate branch, Detent:91ab11c0).

## Acceptance criteria

- A1 Quest 4's ctests (fixtures, ABI, relay rule, authority refusal) pass through `campaign verify rc5-freeze`; R2's agent-store refusal tests are cited, not rebuilt.
- A2 D9's cross-version job passes at the head.
- A3 A mutant that changes a frozen byte (the `DTDIST01` frame's field order, or `detent_open_options`'s field offsets) is killed (--fails-without).
- A4 The configuration and CLI rules of D5 are tests by value: unknown keys refused, rollback restores the previous configuration, the previous release's flags a subset of HEAD's.
- A5 [manual] D227: before the tag, a dry run proves HOMEBREW_TAP_TOKEN can push to Kronuz/homebrew-tap
  (bottles.yml's tap step with `git push --dry-run`, by workflow_dispatch); the journal row names the run.

## Contracts

`--version` prints one line, `<binary> <MAJOR.MINOR.PATCH> (<commit>)`, and exits 0 (rc5-install);
rc5-services and rc5-freeze assert it. Route prefixes live in one constant per script.

## Decisions

- Lead (2026-12-13): split from rc5-release-candidate's design D1 (Detent:91ab11c0), with the
  owner's answers D201-D211.

## May land early

None.

## Tasks

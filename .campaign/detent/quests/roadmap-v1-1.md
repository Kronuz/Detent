# roadmap-v1-1: The public roadmap page states today's state and the v1.1 and v1.2 scope

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status roadmap-v1-1`.

## Outcome

`site/src/content/docs/roadmap.md` says what Detent does today (v1.0.0 shipped, `detent set`
exists), what v1.1 and v1.2 contain (PLAN.md D284 and its Milestones rows), and what is not
scheduled (the public roadmap items the owner has not scheduled), in present tense and checked
against the code, CHANGELOG.md and the release notes. Its stale rows (the Stage table, the release
plan v1.0.0 already shipped, `detent set` as future work) are gone or rewritten.

## Acceptance criteria

- A1 [artifact] `site/src/content/docs/roadmap.md`: "v1.1" with the D284 list and "v1.2".
- A2 The site builds (the site's own build command) and its link check passes, at the head.
- A3 [manual] The lead reads the page against D284, CHANGELOG.md and the code.

## Contracts

Docs only: site/ and nothing else.

## Decisions

Lead, 2027-01-01: low risk, documentation; follows the docs-cleanup shape (present tense, no
history). Items not scheduled stay listed as not scheduled; no dates promised.

## May land early

None.

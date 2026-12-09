# release-compat-sketch: Release 1 compatibility sketch for the unspecified later stages (D210)

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status release-compat-sketch`.

## Outcome

For each later stage D209's audit could not classify, the answer to one question: do release 1's
producers, agents and relays keep working unchanged against it, and if not, what release 1 must
reserve or ship now so the stage lands as a minor (D209, D210). Not a design of the stages.

## Acceptance criteria

- A1 [artifact] `docs/design/post-release-compat.md` has one section each for namespace-s9-s10,
  rc4-restoration, and SCALE_TARGETS.md's voter replacement, ingestion tier and policy identity, and
  relay tiers: the release-1 surfaces each would touch (file:line), its class (None, Minor with the two
  steps named, or a before-tag piece), and the piece.
- A2 [decision] The lead records the before-tag pieces as quests or criteria: a Decisions row.

## Contracts

<What this quest provides or consumes (APIs, formats, protocols), stated precisely enough that a
quest depending on it can start before it lands.>

## Decisions

- Lead: design assignment, one contributor; no review (the pieces it names are reviewed where they land).

## May land early

<Internal code behind tests, unless the quest is a format, wire or public API. "None" when
everything waits for the review; `land --upto` refuses then.>

## Tasks

<The steps that build the feature, one agent each: `T1 <what> (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

# hunt-workflow-paths: Every workflow's paths cover the files its jobs read

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-workflow-paths`.

## Outcome

Every GitHub workflow with a `paths` filter starts on a change to any file its jobs read: release-install.yml includes packaging/**, and the other workflows are swept the same way.

## Acceptance criteria

- A1 [artifact] The journal lists each workflow with a `paths` filter, the files its jobs read, and the paths added: `.campaign/detent/journal/hunt-workflow-paths.md`: "packaging/**"
- A2 A check (a script under .github/ or a test) that fails when a workflow's job reads a file outside its `paths`, with a `--fails-without` job at release-install.yml's old filter; if no sound check is cheap, A2 says so in the journal and the sweep stands alone.
- A3 [ci] CI is green at the landed commit.

## Contracts

None.

## Decisions

Lead: exploration batch from hunt.md, 2026-12-26.

## May land early

None.

## Tasks

None; one exploration contributor. (files; assignment, tier, effort;
after T0)`. Each merges into the quest branch on its own tests.>

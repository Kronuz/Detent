# state-door: The state-directory door: one way to S, R1 refuses root, R2 checks the descriptor

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status state-door`.

## Outcome

The one way to the state directory S (C3a): a read locates S without throwing, opens it O_NOFOLLOW|O_DIRECTORY and requires on the descriptor the effective user as owner and no group or other write, else reads it as absent; one provisioning call creates-or-opens S (0700 in user mode, the package's under --system) with the same check on its descriptor, which it hands to its caller; R1 refuses root where a start would found, with release 1's exit and one remedy line.

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A1 The C3a checks in the design's table, each a test: as root in rpm.yml's rockylinux 8 container, and as a second login user (another user's S at 0777, the caller's at 0770, S a link, S a file), each refused naming S with nothing created, the first failing without R2's fstat; B10's cases; plus N36: the --system branch's refusal of a package S that fails R2: jobs tagged `--for A1`, each new test with a `--fails-without` job at the mutant that drops its check.
- A2 The suite passes: the suite check.
- - A3 Every operator input or exit this quest adds has its row in rc5-operator-values' by-value table and the candidate goldens, and the door census (D242) rerun at the landed code differs from main's only by those rows: the release golden job and the census job, tagged `--for A3`.
- A4 [ci] CI is green at the landed commit, rpm.yml's container job included.

## Contracts

Provides detent:state-door (the read and the provisioning call, with `ProvisionedDirectory::descriptor()`).

## Decisions

Design: docs/design/quickstart-zero-config.md (landed at Detent:62d011b4), Changes table and its checks; rulings D238-D243. The architecture review .campaign/detent/reviews/quickstart-zero-config-architecture.md (Detent:cd66f8f0) explains R1 and R2.

## May land early

Tests and internal code behind them; nothing user-visible before the review.

## Tasks

None planned; one contributor.

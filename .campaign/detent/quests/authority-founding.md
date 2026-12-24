# authority-founding: Authority founding by directory state through the door: one rename onto S/founded

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status authority-founding`.

## Outcome

A detent-authority start that finds no configuration and an absent or empty S/founded founds an authority of one (C3b): it stages S/.founding through the door's descriptor and publishes it by one rename, never writing C; the lookup's S/founded candidate; the expiry warning; consensus pinned to consensus-founding.

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A1 The C3b checks in the design's table, each a test (fresh HOME, concurrent starts, a kill at each write then restart, leftovers, C untouched byte for byte, refusals naming the entry, the read order N17, --status never founds, modes by stat, rename onto empty and ENOTEMPTY on Linux and macOS, system founding as an unprivileged account in the RPM container, the planted-S window): jobs tagged `--for A1`, with `--fails-without` jobs for the rename, the descriptor check and the refusal rows.
- A2 The suite passes: the suite check.
- A3 Every operator input or exit this quest adds has its row in rc5-operator-values' by-value table and the candidate goldens, and the door census (D242) rerun at the landed code differs from main's only by those rows: the release golden job and the census job, tagged `--for A3`.
- A4 [ci] CI is green at the landed commit, rpm.yml's founding job included.

## Contracts

Consumes consensus:founding and detent:state-door.

## Decisions

Design: docs/design/quickstart-zero-config.md (landed at Detent:62d011b4), Changes table and its checks; rulings D238-D243. The architecture review .campaign/detent/reviews/quickstart-zero-config-architecture.md (Detent:cd66f8f0) explains R1 and R2.

Lead, 2026-12-22 (converge): ruling: Class: a test snapshot that walks a directory a running authority writes (its S, or C/state, which is S on macOS) races the authority's history seals. Mechanism that ends it: test_founding's snapshot() takes top-level names to prune and never walks them; every snapshot beside a live authority prunes the authority's own entries (authority, authority.history, founded, .founding) or C/state. Sites, all audited by review r4: :253/258 S/founded (no writer), :419/422 C (prunes state), :442/448 and :549/554 refusals (no authority runs), :504/507 S (prunes the authority's entries). Product code is unchanged since the approved d172754d; rounds 3 and 4 found only rpm.yml's static link and these two test sites.; the count resets after a design-lens APPROVE reviewed after it.

## May land early

Tests and internal code behind them; nothing user-visible before the review.

## Tasks

None planned; one contributor.

Lead, 2026-12-22: consensus-founding correctness r1 N1 (Detent:3a0dd919, job 261222-024224-b987a6): Apple's native verifier refuses the ten-year founded leaf (D7) as server and client ("exceeds maximum temporal validity period"); a one-year leaf passes. Detent's own verifiers are OpenSSL. Before C3b codes D7's default, the lead rules the leaf lifetime; the contributor lists every verifier a founded leaf meets on macOS in its journal first.

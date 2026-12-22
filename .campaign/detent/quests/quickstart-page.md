# quickstart-page: The hands-free Quick-start page and its references

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status quickstart-page`.

## Outcome

The site's Quick-start is the hands-free first run in two or three commands (D238), with its references, root QUICKSTART.md pointing at the site, README, SERVICES.md and PRODUCTION_CONTRACT.md updated (C6).

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A1 The page's e2e blocks pass, and the page says in one line that founding does not run as root, with the remedy; N34: it names the remedy for a linked state directory (XDG_STATE_HOME at the target): the docs e2e job, tagged `--for A1`.
- A2 The docs check passes: the docs check.
- A3 [ci] CI is green at the landed commit, Docs included.

## Contracts

Lands last (D239: all before the tag).

## Decisions

Design: docs/design/quickstart-zero-config.md (landed at Detent:62d011b4), Changes table and its checks; rulings D238-D243. The architecture review .campaign/detent/reviews/quickstart-zero-config-architecture.md (Detent:cd66f8f0) explains R1 and R2.

## May land early

Tests and internal code behind them; nothing user-visible before the review.

## Tasks

None planned; one contributor.

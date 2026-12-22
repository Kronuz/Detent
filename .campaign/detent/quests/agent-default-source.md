# agent-default-source: The agent's default source: S/founded/managed.json, the --system default, D4's store through the door, the state census

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status agent-default-source`.

## Outcome

The agent and `detent get` find a source with nothing named (C5): D3's default S/founded/managed.json through the door; under --system the generation directory defaults to the system agent's 0755 store (B9); D4's default user store created or opened relative to the door's provisioning descriptor, never as root; the state census with no exceptions.

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A1 The C5 checks in the design's table, each a test, including the planted-S check at D4's creation and the census `tests/detent_agent/test_state_census.py` failing with main.cc:67-68 as release 1 has it: jobs tagged `--for A1`, with `--fails-without` jobs for the census and the planted-S check.
- A2 Lead ruling on review N35 (keeps D209 additive): the identity check applies when D4 creates the store; an existing S/agent that release 1 serves stays served under a linked or group-writable S. A test pins both: a job tagged `--for A2`.
- A3 The suite passes and the release 1 'no source' golden is unchanged: the suite check.
- - A4 Every operator input or exit this quest adds has its row in rc5-operator-values' by-value table and the candidate goldens, and the door census (D242) rerun at the landed code differs from main's only by those rows: the release golden job and the census job, tagged `--for A4`.
- A5 [ci] CI is green at the landed commit.

## Contracts

Consumes detent:state-door. Runs after state-door; rpm.yml is shared with authority-founding, so they land in order.

## Decisions

Design: docs/design/quickstart-zero-config.md (landed at Detent:62d011b4), Changes table and its checks; rulings D238-D243. The architecture review .campaign/detent/reviews/quickstart-zero-config-architecture.md (Detent:cd66f8f0) explains R1 and R2.

## May land early

Tests and internal code behind them; nothing user-visible before the review.

## Tasks

None planned; one contributor.

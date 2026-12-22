# hunt-hello-refusal: consensus hello: a later major's short hello and disjoint ranges refuse by name

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-hello-refusal`.

## Outcome

First confirmed at consensus main (later commits such as consensus:40833e6 and consensus:45d84b6 changed refusal counting; the rows may already be closed). Where still true: a shorter hello from a later major is refused by name at once instead of waiting out the handshake deadline, and a dialer facing disjoint wire ranges counts a `version_refused` and names the refusal instead of seeing only a closed connection. The wire bytes of every hello release 1 sends stay identical.

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id), `[manual]` (checked by hand) or `[ci]`
(CI green at the landed commit) when no job can show it.

- A1 Each row confirmed or ruled out at consensus main with a job (a test that shows the behavior at main), recorded in the journal; a row already fixed is closed with the commit that fixed it.
- A2 For each row still true, a test that fails without the fix (`--fails-without`), checking the refusal's name and counter by value, tagged `--for A2`.
- A3 The suite passes: the suite check.
- A4 [ci] CI is green at the landed commit.

## Contracts

None.

## Decisions

D152: a test's check is never loosened. Any change to bytes on the wire goes back to the lead before code (a protocol change).

## May land early

Tests and internal code.

## Tasks

None.

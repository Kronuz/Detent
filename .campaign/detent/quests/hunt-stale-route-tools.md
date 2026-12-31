# hunt-stale-route-tools: Tools name only routes a daemon serves

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-stale-route-tools`.

## Outcome

The tools under tools/w5 name only routes a Detent daemon serves today, or a tool that can only drive removed routes is removed. Today `http_replay.py` replays `/snapshot` requests against an authority that serves no `/snapshot` (hunt row 46, api-unprefixed review C4), and `w5_http_parser.cc`'s corpus names `/snapshot` and `/knobs`.

## Acceptance criteria

- A1 No file under tools/ names `/snapshot` or `/knobs` as a route: a job runs `! grep -rnE '/(snapshot|knobs)([^A-Za-z_.-]|$)' tools` at the head and passes.
- A2 If `http_replay.py` stays, a job builds detent-authority, runs it through `http_replay.py --daemon` and checks by value that each request meant to reach a route got that route's status (not 404); if it goes, A2 is a `` `path`: "quoted text" `` artifact row quoting the commit-free reason in tools/w5's README or the file that listed it, or a job showing nothing under tools/, tests/ or docs/ names it.
- A3 The suite passes at the head.

## Contracts

None.

## Decisions

Lead, 2026-12-31: hunt row 46. Low risk: developer tooling, no product code, no user-visible behavior. A parser corpus needs no served route, but one obvious name per route: use served routes. If a fix needs a path outside tools/w5/**, stop and write it under Blocked on.

## May land early

None.

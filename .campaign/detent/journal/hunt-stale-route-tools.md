# hunt-stale-route-tools: journal

State: done (lead), waiting on CI at aa89c8eb
Quest: .campaign/detent/quests/hunt-stale-route-tools.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- A1: w5_http_parser.cc corpus paths now /health (GETs) and /transactions (PUT/PATCH/POST); case names and methods kept.
- A2: http_replay.py kept and rewritten: three voters over the TLS fixture (tools/w5/run_replay.sh builds it), replays served routes, checks each routed request's status (401 no-auth, 403 reader on publishing routes, 400 bad JSON / GET, 404 for /nope and /v1/open, 200 for the open-transactions-read-result-close session). Expectations derived from src/detent_authority/service.cc; the probe job shows the real statuses, fix any expectation the code proves wrong.

- Lead, 2026-12-31: suite 261231-150506-4dc764 failed test_unprefixed_api on http_replay.py's `/v1/open` 404 probe; aa89c8eb drops it (`/nope` covers an unserved route). Mutant rebuilt on aa89c8eb as 8630f9d4 (same one-line /read removal as 813e1ab3).

## Next

1. Read the probe's expectations.txt; fix mismatches; commit; submit A2 job (build detent-authority, run_replay.sh, exit 0) and A1 grep job and the suite (`campaign verify hunt-stale-route-tools --for A3`).

## Blocked on

Nothing. (docs/perf/pin-wave.md and m1-w5-evidence.md still say http_replay needs the classic profile; docs are outside my file set: lead may want a docs touch.)

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261231-154909-adef7d |
| A2 | 261231-154914-0dfe16; fails without: 261231-150501-8e7ce7, 261231-154919-524bc4 |
| A3 | 261231-154924-396fbc |

Examined: 261231-150506-4dc764 (suite at dec0ed95) failed test_unprefixed_api on the `/v1/open` probe, fixed at aa89c8eb; 261231-145351-1495de (untagged A2 probe at 83e50355) passed. 261231-154919-524bc4 fails exactly the five `/read` cases (404 for 401/400/200); 261231-154914-0dfe16 reads "43 checked, 0 mismatched".

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- Probe job 261231-145351-1495de (no criterion): every expectation matched at 83e50355 (exit 0).
- fails-without mutant: commit 813e1ab3 (local branch mutant/stale-route-tools-drop-read, not pushed) removes /read from the authority's routes[]; replay then gets 404 where /read must answer 401.
- Corpus case names and methods in w5_http_parser.cc kept; only paths changed (its output differs from older trees by those path bytes).

<Decisions inside the quest's scope, so the reviewer can check them.>

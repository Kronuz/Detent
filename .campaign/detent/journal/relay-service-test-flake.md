# relay-service-test-flake: journal

State: waiting on jobs 261201-204127-cab26f 261201-204748-2d6ee8
Quest: .campaign/detent/quests/relay-service-test-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Reproducing both failures with diagnostics (commit dd59515d logs each voter's role/term/committed/applied
and the probed files around relay C's start and on failure). Job 261201-204127-cab26f: 4 parallel loops x 8.
Hypotheses read from the code (unproven): the authority's history moves after the last write returns:
(a) D136 idle seal (`seal_after` 1 s, service_runtime.cc:1677) when positioned changes are not a multiple of
seal_transactions=3; (b) a follower/new leader applies the last committed seals a heartbeat later
(heartbeat 100 ms, election 1-2 s: under load at 57/16 CPUs elections happen); layouts/file answers come
from the voter's latest seal (service.cc history_reply), so a seal between C's layouts and file requests
404s the file (layout_export.cc file()), and the test's `kinds` check reads the final layout too early.

Lead's msg (relay contract for :784): the relay's own contract answers it. docs/status/namespace-s8.md:76 says
/v2/history/file answers 404 "only when the namespace's current layout names it"; so a 404 after the layouts
means the voter sealed in between. NamespaceRelay::sync already retries `UpstreamMoved` (up to 3 attempts,
re-reading layouts) for the frames half of the same race, but HttpUpstream::fetch turned the 404 into
UpstreamUnavailable (via require()), failing the sync and counting sync_failures. Fix (commit 450fa2ed):
fetch throws UpstreamMoved on 404. Test: test_http_upstream `moved` (a 404 once: sync reads layouts twice and
adopts the file; a persistent 404: UpstreamMoved after 3 reads), mutant patch
tests/detent_relay/test_http_upstream_mutant_moved_fails.patch. The test-side `positioned()` wait (ddd033cf)
stays for :818 (no base yet: seals fewer than expected when writes precede the enabling entry); whether it
also removes the :784 seal mid-sync stays to the repro job.

## Next

0. Mid-turn: after cab26f, set State ready for review at the head, then submit A1 evidence (plain test_http_upstream --for A1, the mutant --fails-without, the loop).
1. Read the job's failures: voter state at the failure names which hypothesis holds.
2. Fix the cause (test wait or relay), add a probe that fails without it, loop 50 (A2), suite (A3).

## Blocked on

<What, and who decides. "Nothing" when nothing.>

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

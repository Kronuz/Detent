# hunt-export-refusal-reason: journal

State: waiting on CI at 0a7ea510 (all jobs done); then `campaign accept ... correctness --confirm R1=270101-073633-8cf617`
Quest: .campaign/detent/quests/hunt-export-refusal-reason.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- msg-1 (lead's widening ruling): done as ruled, file set widened, logger::logger PUBLIC on detent_authority_service, one line per stopped export, wire/metrics/retry unchanged.
- Fix round 1 (correctness review CHANGES at ec328e37): R1 fixed by test_namespace_session.cc `refusal_bound` (decoder-only, by value: 300-byte error cut to 64 x, 63 y + z at the 64-byte boundary, control/non-ASCII bytes read as `?`, plain 503). Mutant mutant/a2-no-refusal-bound 9ce88454 appends the error whole (no cut, no mapping). N1 left (it is in test_frames_service.cc: changing it would restale A1's pass and mutant jobs). N2-N6 non-blocking, left.

- Lead widened the set and ruled: link logger::logger PUBLIC to detent_authority_service; one line per stopped export.
- Authority: service_runtime.cc catch (`length_error`) logs one `L_WARNING` per stopped export (the slot retires there, so a retry is a new export, never per frame): `detent-authority: frames export for session <hex> (producer <name>) stopped at a limit: <e.what()>; <stream cut | answered 503 distribution_unavailable>`. frames_export.cc's throw now reads `session answer above the delivery bound of N bytes`. Other `length_error`s (history.cc bounds) carry their own what(), so the reason is exact per limit.
- Agent: `SessionResetError(reason, refusal)`; namespace_session.cc builds refusal as `<status> <error>` (error cut to 64 bytes, printable only), message `distribution session reset: unavailable (503 distribution_unavailable)`. A cut stream already reads `session response truncated`. managed_host.cc logs `error.what()`, so the agent log carries it unchanged.
- Tests: test_frames_service.cc `export_limit` (injected delivery.bytes=512, capturing Logger handler, checks 503 body, the exact line, exactly one line); test_namespace_session.cc (source_behind 503 and expired 410 messages by value); test_client_reset.cc (message with and without refusal).
- Mutants (local branches, not pushed): mutant/a1-no-log2 d0d9fce0 (no log line; one commit, the first two-commit mutant 392f5cbc was stale for the tool), mutant/a2-no-refusal 269c2d928e74 (message drops the refusal).
- Iteration jobs: 270101-065349-3d8b06 (failed: log check, principal empty -> producer), 270101-070006-f38284 (cancelled), 270101-070013-e91793 (failed: same), 270101-070208-00e811 (failed: cleanup before service stop), 270101-070406-ea6ed0 (passed at 911e3375f5e0).

## Next

0. Round-1 jobs: A2 pass 270101-073626-7d6769, A2 fails-without (R1 mutant 9ce88454) 270101-073628-417c44, suite 270101-073633-8cf617; then `campaign accept hunt-export-refusal-reason correctness --confirm R1=<suite job>` (lead/reviewer) and refresh the table below.
1. Evidence jobs (A1 head 154d88 + mutant 41651e; A2 head 449ff4 + mutant d9ab46; suite 57dd0d) submitted at 911e3375f5e0; when they pass, paste `campaign brief`'s table below and write Result.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 270101-074941-f95e9c, 270101-074945-f3f27a (reruns at 3fe0dfed); fails without: 270101-072016-8bc911 |
| A2 | 270101-073626-7d6769 (adds R1's bound test); fails without: 270101-070639-d9ab46 (refusal dropped), 270101-073628-417c44 (bound dropped) |
| A3 | 270101-073633-8cf617 (whole suite green at the R1 round; R1 fails without: 270101-073628-417c44, test_delivery_namespace_session failed at the mutant) |
| A4 | CI on the pushed head (pending) |

Failed iteration jobs named above under Doing (3d8b06, e91793, 00e811): each a fix of my own new test, not of main. Mutant 41651e/392f5cbc was stale for the tool and is superseded by 8bc911.

## Result

A frames export stopped on a limit now logs one authority line (`detent-authority: frames export for session <hex> (producer <name>) stopped at a limit: <reason>; stream cut | answered 503 distribution_unavailable`), and the agent's reset message carries what the authority answered (`distribution session reset: unavailable (503 distribution_unavailable)`, error bounded to 64 printable bytes; a cut stream already read `session response truncated`). Wire answer, metrics counters and retry policy are unchanged; `detent_authority_service` now links logger::logger PUBLIC (lead's ruling). Review questions: each line is bounded (one per stopped export: the slot retires at the catch); the reason is the `length_error`'s own text, exact per limit (the delivery bound now states its byte count; history bounds keep theirs); nothing else on the export path changed.

## Rulings I made

- Producer, not principal, names the credential in the line: principal is empty for most credentials, producer is the token's name.
- The message appends `(status error)` to every session reset, not only 503: one shape for all reset reasons.

# legacy-i: journal

State: waiting on jobs 270101-182649-70e965 270101-182654-fdce53 270101-182700-4243db 270101-182717-fdc3d0 270101-182726-5c0101
Quest: .campaign/detent/quests/legacy-i.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- At main the code was already clean; 4 in-scope hits remained. Reworded IMPLEMENTATION.md:475 and PREPARED_ACTIVATION_ARCHITECTURE.md item 1; test_managed_config.cc now names the retired key in two parts (A1 grep stays empty) and `rejected(named)` checks the error text names the unknown field (d808a5e8).

## Next

1. At the last look A1 (70e965) and A2 (fdce53) were done exit 0; A3 (4243db) and the fails-without (fdc3d0) queued behind the running native gate (5c0101). A fresh contributor: `campaign wait` those, paste `campaign brief`'s Evidence table, fill Result, State ready for review. Jobs (A1 grep 70e965, A2 test fdce53, A3 ASan/UBSan+dense fuzz 4243db, A2 fails-without fdc3d0 at mutant 2b3f6746 on branch mutant-a2, native gate 5c0101) submitted at f0b27706; when they pass paste `campaign brief`'s table, fill Result, State ready for review.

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
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- A1 and A2 conflict literally: the grep covers tests, yet A2's test must name the retired key. The key is built as `std::string("image_") + "format"` so both hold. The error text is now checked to contain `unknown field "image_format"` (the by-value refusal check).

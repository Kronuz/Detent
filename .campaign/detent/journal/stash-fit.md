# stash-fit: journal

State: waiting on jobs 261207-073224-bb56da 261207-073226-4e95e7 261207-073234-166b83 261207-073236-22b4e7 261207-073239-7850bc 261207-073241-d74466 261207-073243-95c4ce 261207-073302-0f1fb5
Quest: .campaign/detent/quests/stash-fit.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 submitted at e104d401 (harness) / f041ea4e: pins wheel=075a40a, stash=5288b9b (--ref).
- smoke (light, A2) 261207-073224-bb56da; sanitizer test (light, A2) 261207-073226-4e95e7
- S1 exclusive 261207-073234-166b83 (24 h uniform, N 1k/10k/100k, 40 rounds)
- S2 exclusive 261207-073236-22b4e7 (tail, cluster, 100k, 40 rounds)
- S3 exclusive 261207-073239-7850bc (P 1, 4) and 261207-073241-d74466 (P 14, 64), 10 rounds
- memory (light) 261207-073243-95c4ce; campaign verify smoke 261207-073302-0f1fb5
Local smoke (light, not evidence) already shows stash behind h and w on every arm at 2,000 keys.

## Next

1. When the jobs finish: read every summary whole; fill "Results", "Verdict" (A3) and
   "Recommendation" (A4) in docs/design/stash-fit.md.
2. A4 facts gathered: Xapiand master dropped the scheduler library (Xapiand:9068ca7ee); http-log and
   prism fetch no stash; stash has 0 stars, 0 forks, no open issue, last CI 2026-11-22 (central
   nightly dispatch); scheduler depends on stash; Detent harness pins stash b7d8876.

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
| A1 | `docs/design/stash-fit.md` "A1: the candidates" at 4cfe33db (before any row) |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- Libraries at current mains: stash:5288b9b (stash.h = stash:b7d8876's), wheel:075a40a (has the
  bitmap-word expire of wheel:36e9c20, not in any earlier stash row).
- The harness builds with c++ directly from stash_fit.sh (CMakeLists.txt is outside the file set).
- Stash's fire-and-forget arm carries no armed flag (items are its values), the cheapest stash a
  fire-and-forget user writes; bp (peep-driven consumer) added as the realistic timer consumer.
- Shapes not shortlisted (C6 reorder, C7 non-intrusive, C8 handful, C9 past 24 h): reasons in the doc.

# stash-fit: journal

State: ready for review
Quest: .campaign/detent/quests/stash-fit.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

A1 committed: candidate list, shortlist S1-S3, arms and decision rule in docs/design/stash-fit.md.
Writing the harness docs/design/async-drivers-bench/stash_fit.{cc,sh} and its summary.

## Next

1. Harness: arms b, b2, bp, w, wb, h, m; modes fill (S1, S2), live (S3), mem, test; smoke as light job.
2. Exclusive rows: S1 (24 h uniform, N 1k/10k/100k), S2 (tail, cluster at 100k), S3 (overlap, P 1/4/14/64);
   memory as light; pins stash=5288b9b, wheel=075a40a.
3. Verdict (A3) and recommendation (A4) in docs/design/stash-fit.md.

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

- Libraries at current mains: stash:5288b9b (stash.h = stash:b7d8876's), wheel:075a40a (has the
  bitmap-word expire of wheel:36e9c20, not in any earlier stash row).
- The harness builds with c++ directly from stash_fit.sh (CMakeLists.txt is outside the file set).
- Stash's fire-and-forget arm carries no armed flag (items are its values), the cheapest stash a
  fire-and-forget user writes; bp (peep-driven consumer) added as the realistic timer consumer.
- Shapes not shortlisted (C6 reorder, C7 non-intrusive, C8 handful, C9 past 24 h): reasons in the doc.

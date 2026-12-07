# stash-fit: journal

State: waiting on jobs 261207-093438-9fa497 261207-093438-980b94 261207-093438-c43215 261207-093438-bf6dae
Quest: .campaign/detent/quests/stash-fit.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1's jobs were submitted malformed (--ref inside the command: exit 127) and are superseded.
Round 2 at code 7eff6162 (stash_fit.sh falls back to the pinned wheel 075a40a / stash 5288b9b
exported from ~/code/Kronuz when no --ref is given, so the quest's smoke check can run), all with
--ref wheel=...@075a40a --ref stash=...@5288b9b as separate options:
- smoke (light, A2) 261207-083837-d91172: PASSED (exit 0)
- sanitizer test (light, A2) 261207-083901-721d00; memory (light, A2) 261207-083904-9054a3
- gate check smoke (campaign verify) 261207-083853-a00d87
- exclusive, after smoke and test: S1 261207-083931-1a1b8a; S2 261207-083934-6aee51;
  S3 P 1,4 261207-083937-9fc545; S3 P 14,64 261207-083941-02fe51 (40/40/10/10 rounds, 10 min each)
Cancelled at once (malformed again by an unsplit shell variable): 261207-083847-1dce33, 261207-083850-a29e5e.
Round 2 outcome (logs read whole): smoke d91172, gate a00d87, sanitizers 721d00 (ASan+UBSan and
TSan, every arm ok) and memory 9054a3 passed. The four exclusive rows (1a1b8a 6aee51 9fc545
02fe51) exit 125 "slot moved": the build slot was restamped by the light jobs between claim and run,
so the command never ran (a measurement-infrastructure failure, not a code one). Rerun at 2f623128
(journal-only commits after 22dc39d3) with `campaign job rerun`: smoke 261207-093437-60924f (the
slot build), S1 261207-093438-9fa497, S2 261207-093438-980b94, S3 P 1,4 261207-093438-c43215,
S3 P 14,64 261207-093438-bf6dae.
Smoke 60924f passed (10:05). S1 9fa497 claimed at about 09:58 and still waits for its exclusive
hold at 11:10 (72 minutes): direct `quiet light` holds from Xapiand, clean-close and faultlab sessions
keep starting while it waits; the campaign queue's own light jobs now starve behind it.
Memory results are in docs/design/stash-fit.md "Results" (job 9054a3): S1 and S2 tail fail the 1.5x
memory bar outright (16x to 29x, 3.2x); only S2 cluster passes (1.24x).
Memory (9054a3), entry + peak heap bytes per key, b against the best alternative: uniform 24 h
1,000 keys 716 vs m 24.5 (29x), 10,000 595 vs 34 (17x), 100,000 477 vs 29 (16x); tail 92 vs 29
(3.2x); cluster 36.05 vs m 28.97 (1.24x, the only shape within 1.5x).
Local smoke (not evidence) shows stash behind h and w on every arm at 2,000 keys.

## Next

1. When the jobs finish: read every summary whole; add the cost rows to "Results" (memory is in),
   then "Verdict" (A3) and "Recommendation" (A4) in docs/design/stash-fit.md; push; State ready for land.
2. A4 facts gathered (rechecked 2026-12-07: no Kronuz main fetches stash or scheduler except
   scheduler itself and Detent's evidence harness at stash b7d8876; Xapiand origin/HEAD f715c04ab
   names neither; http-log pins logger 455cad0, after logger:b121f2e; both repositories 0 stars,
   0 forks, 9 CI runs each since 11-07, last 11-22; scheduler issue #1 open): Xapiand master dropped the scheduler library (Xapiand:9068ca7ee); http-log and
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
| A2 | <jobs above, once they pass> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- Round 1 jobs bb56da 4e95e7 95c4ce 0f1fb5 (exit 127/1, malformed submit or no refs) and cancelled 166b83 22b4e7 7850bc d74466 are superseded by round 2; none ran.

- Libraries at current mains: stash:5288b9b (stash.h = stash:b7d8876's), wheel:075a40a (has the
  bitmap-word expire of wheel:36e9c20, not in any earlier stash row).
- The harness builds with c++ directly from stash_fit.sh (CMakeLists.txt is outside the file set).
- Stash's fire-and-forget arm carries no armed flag (items are its values), the cheapest stash a
  fire-and-forget user writes; bp (peep-driven consumer) added as the realistic timer consumer.
- Shapes not shortlisted (C6 reorder, C7 non-intrusive, C8 handful, C9 past 24 h): reasons in the doc.

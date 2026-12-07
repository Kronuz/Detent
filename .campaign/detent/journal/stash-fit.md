# stash-fit: journal

State: ready for land
Quest: .campaign/detent/quests/stash-fit.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Done. Round 2's exclusive rows ran at 2f623128 after a 90-minute wait for exclusive (all exit 0,
every run valid, speed limit 100 in every round; logs and summaries read whole):
S1 261207-093438-9fa497 (2,160 runs), S2 261207-093438-980b94 (1,440), S3 P 1,4
261207-093438-c43215 (100), S3 P 14,64 261207-093438-bf6dae (100). Results, Verdict (A3) and
Recommendation (A4) are in docs/design/stash-fit.md.

## Next

1. Lead: land; the archive itself is the owner's call (D187(4)).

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
| A2 | 261207-093437-60924f (smoke), 261207-083853-a00d87 (gate smoke), 261207-083901-721d00 (ASan+UBSan, TSan), 261207-083904-9054a3 (memory), 261207-093438-9fa497 (S1), 261207-093438-980b94 (S2), 261207-093438-c43215 (S3 P 1,4), 261207-093438-bf6dae (S3 P 14,64) |
| A3 | `docs/design/stash-fit.md` "Verdict (A3)", from the A2 jobs |
| A4 | `docs/design/stash-fit.md` "Recommendation (A4)" |

Other jobs examined: 261207-083837-d91172 (smoke, passed, superseded by 60924f's slot rebuild);
261207-083931-1a1b8a, -083934-6aee51, -083937-9fc545, -083941-02fe51 (exit 125, slot moved, never
ran; rerun as the four above); round 1's bb56da 4e95e7 95c4ce 0f1fb5 and cancelled 166b83 22b4e7
7850bc d74466 1dce33 a29e5e (malformed submits, none ran).

## Result

docs/design/stash-fit.md: stash wins none of 19 rows. Against the best alternative per row
(median cost ratio; band 1.7% to 22%):
- S1 sparse 24 h: 16x to 37x more costly, 16.5x to 29x the bytes.
- S2 tail: 6.4x to 10.4x more costly, 3.2x the bytes.
- S2 cluster: 3.2x to 6.1x more costly, 1.24x the bytes.
- S3 overlap at P 1 to 64: 3.1x to 3.5x more costly.
The one earlier win (24 h x 1,000, r 2.30 and 1.73) is now 0.223 and 0.181 against wheel:075a40a's
bitmap-word expire. The only trade is beating mutex + priority_queue under contention, which the
lock-free inbox + heap does 1.5x to 37x cheaper. Recommendation: archive stash with scheduler; the
earlier verdict's preconditions now hold.

## Rulings I made

- Round 1 jobs bb56da 4e95e7 95c4ce 0f1fb5 (exit 127/1, malformed submit or no refs) and cancelled 166b83 22b4e7 7850bc d74466 are superseded by round 2; none ran.

- Libraries at current mains: stash:5288b9b (stash.h = stash:b7d8876's), wheel:075a40a (has the
  bitmap-word expire of wheel:36e9c20, not in any earlier stash row).
- The harness builds with c++ directly from stash_fit.sh (CMakeLists.txt is outside the file set).
- Stash's fire-and-forget arm carries no armed flag (items are its values), the cheapest stash a
  fire-and-forget user writes; bp (peep-driven consumer) added as the realistic timer consumer.
- Shapes not shortlisted (C6 reorder, C7 non-intrusive, C8 handful, C9 past 24 h): reasons in the doc.
- Exit 125 "slot moved" rows were reruns, not fresh jobs: the command never ran.
- The S3 lateness tails (stash 11.6 to 12.8 ms upper interval) are reported, not ruled on: the rule
  decides on cost and memory.

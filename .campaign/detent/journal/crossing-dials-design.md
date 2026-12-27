# crossing-dials-design: journal

State: ready to land: A1 committed, A2 checked by the lead, A3 is D271
Quest: .campaign/detent/quests/crossing-dials-design.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- 2026-12-27 (done): note committed, consensus:4116748; probe 261227-120215-3074f0 at consensus:ce49055: F1, F2 and row 13 each 5 of 5 fail, "failed 1 and 0" at node 1.
- 2026-12-27: read the review (F1, F2, probes), hunt-rotate-stream-both's journal, links.h (offer :217-264, adopt :342-421, wins :541-547, D3 :593-607), crossed_rotation, host-connection.md. Executable model of two crossing dials, rules main/landed/A/B/C/E/E2: consensus worktree .scratch/crossing-dials-design/model.py; job 261227-120043-e66ca6: E and E2 0 violations in every pass, A/C 65 of 41163 rotation orders (a wait that times out), B 1500, landed 4776, main 6173. New site found: row 13 (L's replacement dial crosses H's dial L already accepted). Probe of F1, F2 and row 13 at consensus:ce49055: job 261227-120215-3074f0 (.scratch/crossing-dials-design/probe.sh).

## Next

1. Lead: design review of consensus:4116748 docs/design/crossing-dials.md; A2 (table covers F1 row 6, F2 row 7, the landed case row 5, each with its probe or test); A3 PLAN.md Decisions row (D1 changes no wire byte, so the lead's).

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
| A1 | `docs/design/crossing-dials.md` at consensus:4116748: "| Order |" table, 14 rows |
| A2 | [manual] Lead (2026-12-27) read docs/design/crossing-dials.md at consensus:4116748: row 5 is hunt-rotate-stream-both's case (crossed_rotation), row 6 is F1 (probe review_after_adopt), row 7 is F2 (probe review_lower_moved), row 13 is a new site (probe review_replaced_crossing); each row names its probe or test. The probe jobs are listed below the table. |
| A3 | D271 |

Probe jobs (each fails at main by design: it shows an order's defect): 261227-105223-f89325, 261227-105224-6106f9 (the review's F1, F2), 261227-120215-3074f0 (rows 6, 7, 13, 5 of 5 each); crossed_rotation 261227-105739-415214 (fix) and 261227-105737-ccc750 (mutant); model 261227-120043-e66ca6 (exits 1 by design: it also runs the rejected rules).

Doc check: 261227-120751-05558d passed at consensus:4116748. Probes, not evidence: model 261227-120043-e66ca6 (consensus worktree .scratch/crossing-dials-design/model.py; exits 1 by design while it also prints rules main..C; E and E2 0 violations); earlier model runs 261227-115729-8e70f1 and 261227-115938-d2f9ae (superseded drafts, same verdicts for main..C). Probe 261227-120215-3074f0 (probe.sh, probes.cc; fails by design: it shows the defect at ce49055).

## Result

Recommend D1 (docs/design/crossing-dials.md, consensus:4116748): the higher node answers a lower node's crossing dial only once its own dial has its answer (unless the link moves at once), and adopt never clears `offered`.
No wire change: no hello byte or flag; about +10/-7 lines in links.h; one hello transit more, only in a crossing.
Model 261227-120043-e66ca6: 0 violating orders under D1 (A/C leave 65 of 41163 rotation orders, B 1500, now 4776); new pre-existing site row 13, probe 261227-120215-3074f0 5 of 5.

## Rulings I made

- Wrote an executable model instead of a prose argument (design.md); kept it in the consensus worktree's .scratch (my file set is the note only) and proposed committing it as docs/design/crossing-dials-model.py in the build quest (Q2).
- Added a third probe (row 13, `review_replaced_crossing`) beside the reviewer's two, same harness; it found a site outside F1/F2.
- Recommended E2 over E: E is also correct in every order but turns row 5 (the landed case) into a refusal; E2 keeps it for two more lines.
- Session title: I ran as a subagent, not as my own session.

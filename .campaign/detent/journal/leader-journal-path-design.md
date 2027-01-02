# leader-journal-path-design: journal

State: ready for review
Quest: .campaign/detent/quests/leader-journal-path-design.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Read at Detent:9ff19ccf: quest, D286-D287, docs/perf/ingestion-calibration.md, rc3-round-attribution
  journal; consensus at the pin 7c511340 (archive in the home's .scratch/leader-journal-path-design/,
  consensus main 3ffcd17 splits core.h into core_*.h) and journal 9e507b4b.
- Finding: D287's "~4.5 Write jobs a round" is 4.5 Write *primitives*; the r1-r3 summary.json
  counters (leader 4.52-4.53 Writes/round vs followers 3.48-3.53, same bytes, +10 ms sync wait)
  say two leader appends (barriers) a round: the entry (before the send) and the commit record
  (after the ack, core.h:2057). D287's 54 ms bound overstates; D2's bound is 37.3-39.5 ms.
- Round 1: docs/design/leader-journal-path.md (D1 early send + durable self-match, D2 delivery at
  the known commit with the commit record lagging, D3 split) and the model
  tests/detent_authority/model_leader_journal_path.py (D0 103 states, D1+D2 249 states, 7 crash
  sets each; M1-M3 caught). Mutant commit for A2's fails-without: PROPOSED counts pending entries.

## Next

1. Nothing for the contributor until the durability review: the lead launches it and writes A3's
   PLAN.md row from "A3 proposal".
2. Fold in review findings by id.

## Blocked on

Q1 (owner, via the lead) is needed before S3 only, not this design's landing: D2 removes
consensus's stated contract "commit-index advances are persisted before application delivery".
Options: (a) remove it as designed; (b) D1 only now. Recommendation (a). Q2 (lead): tell Xapiand's
lead before S2 (the quest's contract rule).

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | [artifact] `docs/design/leader-journal-path.md` |
| A2 | 270102-051653-5cc11a; fails without: 270102-051703-4f5238 (mutant 7ee60e9d, `refs/mutants/leader-journal-path-design/m1`, pushed) |
| A3 | <names no decision in PLAN.md's Decisions table>: the lead's row from "A3 proposal" |

## A3 proposal (for the lead's PLAN.md row)

The design (docs/design/leader-journal-path.md) splits into: S1 `leader-job-tags` (Detent, low:
tag each leader storage job in the round trace, confirm two barriers a round; measures the
65.7-69.3 ms), S2 `consensus-early-append` (consensus, high, D1: AppendRequest at the proposal,
self-match at the durable log end; 28.5-30.9 ms a round), S3 `consensus-lagging-commit`
(consensus, high, D2 and its nine-site sweep, needs Q1; 37.3-39.5 ms), S4 `leader-path-adoption`
(Detent, medium: pin bump and three strict 500k seeds; needs S2, S3). Combined bound 65.8-70.4 ms
of 170-171 ms (38-40 receipts/s at most). D287's 54 ms bound for "one write job a round" counted
Write primitives: the leader runs two barriers a round, not 4.5. S2 and S3 change consensus's host
contract: Xapiand consumes it.

## Result

What changed: docs/design/leader-journal-path.md and tests/detent_authority/model_leader_journal_path.py
(no runtime code). The model at bc9d605a (270102-051653-5cc11a, log read whole): D0 103 states and
D1+D2 249 states pass every crash case (721, 1,743); M1 caught in 160 cases, M2 in 106, M3 in 24. At
the mutant (270102-051703-4f5238) the proposed order loses receipt 1 in 160 cases: FAIL lines, exit 1.
Open: the gain is a bound (65.8-70.4 ms a round), measured only by S4; Q1 before S3.

## Rulings I made

- The model is a Python probe, not a C++ test: the question is the ordering of sends, barriers and
  acks, which Core's test harness would need D1 to exist to express; the consensus quests add the
  C++ tests (simulation_test, Worker) against the real code.
- The model has one leader term and two rounds: election safety across terms stays with
  consensus's simulation_test. Crash of a voter loses its pending batch; a live voter's completes.
- D1 lets acks count while the leader's batch persists (quorum from followers alone): the model
  covers it; holding them (today's core.h:1465) is also safe but overlaps less.
- Citations are at Detent's pins (consensus 7c511340, journal 9e507b4b) with consensus main's
  location beside each, since the code quests build on main.

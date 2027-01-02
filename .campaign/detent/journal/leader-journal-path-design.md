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

- Fix round 1 (durability review CHANGES at 07eb25ed, F1-F3 blocking). The model gains terms,
  close and reopen, leader crash with batch lost or kept, resume on a matching record or election
  of any voter the logs allow, I4 (one value per index and term), M4, M5. Its first run found a
  second reopen hole, D2's: a resumed leader delivers a commit it has not persisted, crashes, and
  resumes at the record's lower commit (I3). One rule closes both (the design's D1).

## Next

1. Nothing for the contributor: the lead re-reviews (durability, at 505cf19a or later) and writes
   A3's PLAN.md row from "A3 proposal".
2. CI at 49372612 failed with no code run: ci / macos-arm64 "not acquired by Runner of type hosted"
   (run 53296140437; also 38e9c681, and main's last two CI runs fail): infrastructure, the lead's.

## Findings (durability review, 07eb25ed)

- F1 (blocking) fixed: D1's rule "a resumed leader runs today's order until its first batch
  lands" (sends through durable_last(), persists a commit before delivering it) keeps "a leader's
  term holds every entry it sent and every commit it delivered, or it never leads that term
  again". Class: the reopen premise (quiescence.md:185-186); sites: the resumed leader's send
  (M4, I4) and its commit delivery (M5, I3, found by the new model); an elected leader has no
  record of its term (records exist only from a close, after which the Core is gone). The
  probe's measure is the model's I4 count: 0 at D1+D2, caught at M4 and at the F1 mutant. The
  review's probe itself no longer runs against the model (State changed shape: terms, three
  acks slots); it took every closable state as a record without a reopen, which the contract
  forbids (Driver: record, then close).
- F2 (blocking) fixed: D2's sweep lists all 50 `durable_` lines of core.h at 7c511340 (47 reads,
  the declaration, durable_last() and its caller) with a verdict each, plus Worker, Driver,
  storage.h and Detent consumers; names the commit an AppendRequest and a flight carry (known);
  moves "carry hard_ when it differs" into persist() (the reviewer's note on :827/:918); the Tick
  flush's deadline (a heartbeat after the commit rises, next_deadline reports it). Class: every
  consumer that answers a client or admits work reads the known commit; sites: the rows marked
  known, each a value-checking test in S3.
- F3 (blocking) fixed: D1's self-match table: :2048, :2037 data_matched(), :338 progress(local)
  take durable_last() (:1397, the one mechanism, derived, falls with truncation and install);
  :1229 transfer and :724 at rest keep last_index() with reasons. Class: the leader's own match is
  its durable log end at every site; S2 gets a witness-bound and a lead-truncate-lead-again case.
- F4 (non-blocking) left for S3: the mutant "the checkpoint's capture persists durable_" with a
  recover-after-checkpoint test (named in S3's row); the sweep rows :1035, :1050, :1059 say hard_.
  The model's M3 is retargeted to :398's guard reading the known commit.
- F5 (non-blocking) folded: Checks lists what the model does not cover and the code test owning
  each.
- F6 (non-blocking) folded: D2's bound 33.0-35.2 ms (listings ~4.3 ms move, not removed), both
  at most 61.4-65.0 ms, round at least 105-110 ms, 33-36 receipts/s; the Tick flush delay.
- F7 (non-blocking) folded into Q1: two contracts (ARCHITECTURE.md:23, DRIVER.md:200-202), options
  (a) with a strata recovery check, (b), (c); recommendation (a).
- Notes: "a success of its own term" wording fixed; the pins archive stays in the home's
  .scratch/leader-journal-path-design/ (the reviewer's citations use it).

## Blocked on

Q1 (owner, via the lead) is needed before S3 only, not this design's landing: D2 changes two
stated consensus contracts (ARCHITECTURE.md:23 "commit-index advances are persisted before
application delivery", docs/DRIVER.md:200-202 "the commit index is the durable one"). Options:
(a) change both, after a strata recovery check with its durable head above the recovered commit;
(b) D1 only now; (c) D2 with committed_membership() kept durable. Recommendation (a). Q2 (lead):
tell Xapiand's lead before S2 (the quest's contract rule).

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
| A2 | 270102-061735-2e9565, 270102-060516-47450f (passed at 377e96584af4; ignores docs-only docs/design/leader-journal-path.md); fails without: 270102-061628-82f76f (M1 mutant c5f4e37e, `refs/mutants/leader-journal-path-design/r2-m1`: 1,993,219 I1 cases), 270102-061633-b65cae (F1 mutant 2b033932, `r2-m4`, round 1's D1 without the resumed leader's rule: 3,208 I4 conflict states, plus I1, I2, I3) |
| A3 | <names no decision in PLAN.md's Decisions table>: the lead's row from "A3 proposal" |

## A3 proposal (for the lead's PLAN.md row)

The design (docs/design/leader-journal-path.md) splits into: S1 `leader-job-tags` (Detent, low:
tag each leader storage job in the round trace, confirm two barriers a round; measures the
65.7-69.3 ms), S2 `consensus-early-append` (consensus, high, D1: AppendRequest at the proposal,
self-match at durable_last() at every site, a resumed leader's first batch at today's order;
28.5-30.9 ms a round), S3 `consensus-lagging-commit` (consensus, high, D2 and its 50-line sweep,
needs Q1; 33.0-35.2 ms), S4 `leader-path-adoption`
(Detent, medium: pin bump and three strict 500k seeds; needs S2, S3). Combined bound at most
61.4-65.0 ms of 170-171 ms (33-36 receipts/s at most). D287's 54 ms bound for "one write job a round" counted
Write primitives: the leader runs two barriers a round, not 4.5. S2 and S3 change consensus's host
contract: Xapiand consumes it.

## Result

What changed: docs/design/leader-journal-path.md and tests/detent_authority/model_leader_journal_path.py
(no runtime code). Round 2 (review fix): D1 adds the resumed leader's rule (today's order until its
first batch lands) and the self-match table on durable_last(); D2's sweep covers all 50 durable_
lines of core.h at the pin plus Worker, Driver and Detent consumers; bounds: D2 33.0-35.2 ms, both
at most 61.4-65.0 ms a round. The model now has terms and leader restarts (close and reopen, crash
with the batch lost or kept, resume or election): at 377e9658 (270102-061735-2e9565) D0 203,001
states and D1+D2 399,287 pass every crash case with 0 values in conflict (I4); M1-M5 caught. The
review's F1 case (I4) is 0 at D1+D2 and 3,208 states at round 1's D1 (270102-061633-b65cae).
Open: the gain is a bound, measured only by S4; Q1 before S3.

## Rulings I made

- The model is a Python probe, not a C++ test: the question is the ordering of sends, barriers and
  acks, which Core's test harness would need D1 to exist to express; the consensus quests add the
  C++ tests (simulation_test, Worker) against the real code.
- The model covers terms through two run-continuing leader restarts (close and reopen, or crash
  with the batch lost or kept), two client values in all: enough for a record, a lost early send
  and a second proposal, or an election and a new term's NoOp. Follower crashes stay terminal
  checks (every crash set at every state); membership, witnesses, leases and checkpoints stay
  with the code quests' tests (the design's Checks names each owner).
- F1's fix covers both reopen holes with one rule on the resumed leader, not two mechanisms; the
  rejected alternatives (refuse a leader reopen, a new term at reopen) are in D1. It changes no
  user-visible behavior: a reopen still resumes, and its first round runs today's order.
- F2's "the model gains the leased follower read": left to S3's Core tests with its mutant (an
  anchor recording the durable commit), as M2 is, since the lease is Core's clock and grants.
- D1 lets acks count while the leader's batch persists (quorum from followers alone): the model
  covers it; holding them (today's core.h:1465) is also safe but overlaps less.
- Citations are at Detent's pins (consensus 7c511340, journal 9e507b4b) with consensus main's
  location beside each, since the code quests build on main.

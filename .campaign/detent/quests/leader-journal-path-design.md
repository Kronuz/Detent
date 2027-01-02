# leader-journal-path-design: The leader's journal leaves the replication path

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status leader-journal-path-design`.

## Outcome

D287: a 500k-seed commit round spends 78-81 ms (46-47%) in the leader's serial storage, on the
commit path, overlapping the followers' journals by about 1 ms (attributed cost 65.7-69.3 ms a
round). A design, with an executable model where ordering is argued, that takes the leader's
journal off the replication path without weakening durability: what may overlap (sending the
AppendRequest at proposal time, one write job a round instead of ~4.5), what must still order
(the leader's own ack, commit, receipts), which repository each change lives in (Detent, or the
consensus library Detent and Xapiand share), and the expected gain with its bound.

## Acceptance criteria

- A1 [artifact] `docs/design/leader-journal-path.md`: the current round's order by file:line, the
  proposed order, the durability argument per step (what a crash at each point loses, and why no
  acknowledged write is lost), the split across repositories with each repository's contract
  change, and the measured-cost bound per change from docs/perf/ingestion-calibration.md.
- A2 An executable model (a test or a probe) of the proposed ordering: crash points at every step,
  each case's recovered state checked by value; it fails at a mutant that acknowledges before the
  leader's own write is durable: jobs.
- A3 [decision] A PLAN.md row with the quests the design splits into, each with its attributed
  cost (the lead writes it from the journal's proposal).

## Contracts

A change to the consensus library is a contract change for Xapiand (`--consumes consensus`):
name it in A1; the lead tells Xapiand's lead before any code quest starts.

## Decisions

Lead, 2027-01-02: follows D287. Design first, one design review before any code quest.

## May land early

None.

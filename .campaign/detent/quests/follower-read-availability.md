# follower-read-availability: Follower ReadIndex reads complete under slow storage and steady writes

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status follower-read-availability`.

## Outcome

A follower's ReadIndex read completes while the cluster takes steady writes on slow storage
(100-600 ms persists, with and without checkpoints) instead of ending NotLeader or Busy at the
leader's read limit. Found by consensus-append-answer-overlap's round-5 durability review (N11,
`.campaign/detent/reviews/consensus-append-answer-overlap-durability.md`): 4 of 7 reads ready at
300-600 ms, 6 of 52 at 100-200 ms, 0 of 233 and 0 of 179 with checkpoints. A read is confirmed
only by probe acknowledgments (core.h:2066) that ride held answers (`credit_answer` leaves them
undone, core.h:1748), and `ready_reads` returns while busy (core.h:2057).

## Acceptance criteria

- A1 The cause is tabled per path (probe ack, held answer, busy return, read limit) with a test
  per row; the journal names the mechanism and why it is the only one.
- A2 Under the review's harness (A1's arms of consensus-append-answer-overlap at 100-200 ms and
  300-600 ms, with and without checkpoints) at least 95% of follower reads are ready within the
  read's deadline (election_max, 2000 ms), each arm 3 runs at 3 distinct seeds: jobs, with a
  fails-without at main. The jobs also report the share ready within l_L.
- A3 The suite and the crash model pass; leases and grants hold (no read answered past its
  lease).

## Contracts

Consumes consensus-append-answer-overlap's per-sender held slot and `Core::lease_tick`
(docs/mechanisms/read-lease.md "The lease step").

## Decisions

- Lead (2026-12-26, journal Blocked on 1): option A. consensus_test.cc:1638 asserted that a
  snapshot peer's keepalives carry no read probe, which held main's design, not a safety property.
  With the fix, every keepalive carries the newest probe, one mechanism with no snapshot special
  case. The assertion becomes value checks: each keepalive carries that same newest probe; one
  same-term voter answer makes all 10 pending reads ReadReady; and an answer from a peer that is
  not a voter (a learner, or a stale term) makes none ready. The file set adds
  test/consensus_test.cc. The correctness review probes this site.
- Lead (2026-12-15): split from consensus-append-answer-overlap (N11, outside its class per its
  converge decision); N1 with voter-read-freshness, which serves follower reads.
- Lead (2026-12-26, msg-1558): "lease bound" in A2 is the read's deadline, election_max: within
  l_L the rest of the delay is the follower applying a commit that must persist first, which no
  read-path change removes. The harness, test/append_overlap_test.cc, joins the file set; the
  doc is follower-read.md. A follower refusing reads Busy while it persists is a follow-up
  (hunt.md), not this quest: it changes the Worker admission hosts see.

## May land early

None.

## Tasks

None.

# voter-read-freshness: Voters serve history only after a leader-confirmed read

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status voter-read-freshness`.

## Outcome

A voter answers version 2 session Open and Next (agents, D144) and the history and layouts routes (W5 layouts, files) only while it holds a read lease (D189, consensus-read-lease) covering its applied state. Under D191 those answers are bounded-stale: each holds every write acknowledged more than about 988 ms of real time before it, a leader's answers are linearizable, and a session never moves backwards. A voter cut off from its leader stops answering within its lease (at most about 957 ms) with today's refusals, so a relay or reader never adopts from it past that bound. Version 1 sessions, strong reads and result lookups keep the leader's ReadIndex. This closes D11 of namespace-s8-wiring, which the readiness gate there narrows only to the election timeout (D101).

## Acceptance criteria

Three to five, at outcome level: `- A1 <criterion>: <the test that shows it>`. An untagged one
needs a job tagged `--for A1` passing at the landed code, often the suite; tag one `[artifact]`
(a committed `path`), `[decision]` (a PLAN.md Decisions id) or `[manual]` (checked by hand) when no
job can show it.

- A1 [decision] The read-confirmation design (where the round runs, its cost per request and per relay sync, batching, behavior with no leader, interaction with the D1 seal and the D9 source skip) is reviewed before code: a `design` review and its Decisions row
- A2 A voter cut off from its leader (stopped leader, partition, resumed-after-stop voter with queued frames) refuses history, layouts and version 2 sessions once its lease ends and never answers state older than D191's bound: a test measures the cut-off voter's last answer against its last grant and the bound; relay D's A5 cases in `test_relay_service` (start alone, at the relay's seal) pass 20 of 20 under CPU load; mutants lease-unchecked and parked-next-unleased are each killed
- A3 The cost is measured against an A/A band, strict jobs (D135): relay sync latency, voter and leader CPU per history request, agent v2 Open and Next latency at a follower, lease refusals and lease time left at each answer, before and after. The design goes back if, at 333 Opens/s, a follower's Open p99 is more than 5 ms above main's, leader CPU is more than 10% above main's, or any Open or Next waits on a network round (D189 removes it)
- A5 Agents opened at a voter a partition then isolates find the majority within the documented discovery bound: managed-failover-isolated-leader's forced probe converges 8 of 8 with each time logged, and test_system_managed_partition and failover pass x50 plain and under TSan (jobs); docs/USAGE.md:242 and the website's two pages are true
- A4 [artifact] `docs/status/namespace-s8.md` and the authority HTTP reference describe when a voter answers history

## Contracts

Consumes consensus's read path (or adds a ReadIndex primitive to it, then a quest in Kronuz/consensus first). Keeps the W5/W6 wire format; a not-yet-confirmed voter answers 503 `not_ready`, which relays already skip (namespace-s8-wiring D9/D11).

## Decisions

D101 (owner, 2026-11-16): split from namespace-s8-wiring. Also D12 (namespace-s8-wiring review, non-blocking): a stall that starts mid owner pass escapes the top-of-pass absence check for that pass; stamp `leader_contact = owner_started` (service.cc:2038, :2045) or cover it with the leader-confirmed read. Nits D13-D15 of that review (frame backlog slower than election_max, the website reference omits the absence rule, enabling the moved test starts relay D twice). Open, for the design review: whether W5 `next` (reader-facing) is gated the same way (namespace-s8-wiring ruling 1 left it ungated).

Lead, 2026-12-16 (converge): ruling: Class: a lease check treats a member whose apply trails its own live lease (a write committed, not yet applied) as if the lease had ended, and refuses. Design (D221): one wait state, lease_gate() -> Leased | Trailing | Ended; a Trailing task records the applied index it needs and waits for the application, refusing only when the lease ends; every site of the class uses it (parked Next at its lease end, idle/seal answer, a Next's frames, Open, layouts and files), each with a value test and a killed mutant (Detent:bf08f24f). The owner's sleep condition counts frames held by Peers or the consensus Worker (D220, Worker::held(), consensus fbb69f5). Remaining rounds are evidence at the merged head, not new instances.; the count resets after a design-lens APPROVE reviewed after it.

## May land early

None.

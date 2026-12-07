> Status: BUILT (2026-12-06). The design review approved round 2 (`.campaign/detent/reviews/voter-read-freshness-design.md`); "Built" below records where the code differs in detail.

# Voter read freshness

A voter answers history and sessions only from state its leader confirmed current for that request.

- Author: [Germán Méndez Bravo](mailto:german.mb@gmail.com). Created 2026-11-21.
- Base: `Detent:b56e58e4` (main), `consensus:e35356a`.
- Inputs: managed-failover-isolated-leader's cause, deterministic test, forced probe and "Discovery bound" section (`Detent:b16a3ec9`); its client rotation (`Detent:3f8c031e`) is not used.

## Abstract

Any voter answers a version 2 (W5) session Open and Next and the W8 history routes (`/v2/history/layouts`, `/v2/history/file`) from its own applied state, with no quorum read (`service.cc` `frames_request`, the owner's `frames_sessions->open` and `answer`). A voter cut off from the majority keeps answering: an agent opened there gets idle answers forever, failing failover gate 2 (`docs/MANAGED_FAILOVER_ARCHITECTURE.md`), and a relay starting there, or holding that voter's seal, adopts a frozen mirror (namespace-s8-wiring D11). D101's readiness gate (`serving()`: a leader, or a follower that heard its leader within `election_max`) narrows this to about 2 s; it cannot close it.

The fix is a ReadIndex round, as in the Raft dissertation (section 6.4): before answering, a voter asks its leader for the commit index; the leader confirms its leadership with a quorum, names the index, and the voter answers once it has applied it. Consensus has the leader half today (`Read`, confirmed by quorum probes, no leases); the campaign quest consensus-follower-read adds the follower half to `Kronuz/consensus`, and this quest waits for it, then routes v2 Open, Next and layouts through the read path the version 1 sessions already use. A voter that cannot confirm refuses with an error each client already rotates or skips on. The expected cost is one round, about two network round trips, per owner pass, shared by its requests.

## Why not the obvious things

1. **Tighten the readiness gate.** A follower-side timer is a lease without a lease's clock bound: with five voters, a deposed leader and one follower in a minority exchange heartbeats until CheckQuorum steps the leader down, so the contact looks fresh while the majority has moved on.
2. **Rotate at the client** (`Detent:3f8c031e`). It bounds an agent at one refresh interval (30 s default) but leaves relays and every other W5 reader exposed, and it makes "A fresh Open revalidates authority quorum" (`docs/USAGE.md:242`) a statement about a different endpoint. D144 ruled for the voter.
3. **Serve v2 at the leader only**, as version 1 does. It gives up read scaling across voters, which W5 exists for.

## The mechanism

```text
HTTP lane -> owner pass: batch B = {v2 Open, v2 Next, layouts admitted before this pass}
           -> node.read(id)                     one read per batch
 follower:   ReadIndexRequest{term, start, token} ----> leader: PendingRead (existing probe round)
             <---- ReadIndexResponse{term, start, token, index | refusal}
 voter:      applied >= index within election_max of the send, then answer every task in B
```

**Consensus (quest consensus-follower-read, before this one).** `Read` is accepted at a follower:

| Follower state | Result |
| --- | --- |
| No leader known, candidate, fenced, witness | `Reject NotLeader` at once |
| Leader known | Forward `ReadIndexRequest{term, start, token}`; `ReadReady{request, index}` once the matching response arrives and `applied >= index` |
| The leader refuses | The response's reason, at once: `NotReady` (no entry of its term committed yet, after every election), `Busy` (`limits.reads`), `NotLeader` (step-down, or the peer no longer leads) |
| Leader changes, term moves, or `applied >= index` not reached within `election_max` of the send | `Reject NotLeader` |

The leader treats a forwarded request as one more `PendingRead` under its existing rules (an entry of its own term committed; confirmation by a probe sent after admission; `Reject` on step-down) and answers every outcome, a refusal included, with a `ReadIndexResponse` instead of `ReadReady`; it refuses a request below its term. `limits.reads` bounds forwarded reads as it bounds local ones. Two messages join `Message` and the peer codec (`transport/codec.h`).

**Identity.** A forwarded read is `{start, token}`: `start` is a random 64-bit nonce drawn at each Core start, `token` the Core's counter, which restarts at 0. The follower accepts a response only from the peer it asked, at the request's term, with its own current `start` and a pending token, while its (term, leader) is unchanged; anything else is dropped. A follower that restarts in the same term while the leader still holds its earlier read therefore never matches that read's answer, whose index and probe may predate the new request. Within one start, a response queued during a stop matches only the read that asked it, whose confirmation followed its admission, so it stays linearizable.

**One deadline.** The follower's `election_max` runs from the send to `applied >= index`, not to the response alone, so a follower that learns the index but not the entries (a cut between them, a slow catch-up) refuses within the bound too. The cost: a follower more than `election_max` behind in apply under write load refuses, and the client moves to a current member, which is the better source.

**Rest.** A follower holding a forwarded read never rests and puts its deadline in `Worker::next_deadline()`; a resting leader wakes on a `ReadIndexRequest` (today only an admitted read keeps it awake, core.h:570). The quiescence quests in flight (consensus-peers-wake, consensus-quiesce-election-stall, multi-voter-idle-wake) must keep both.

**Authority.** One read per owner pass covers every v2 Open, v2 Next and layouts task admitted before it (the `Tasks` group a read already completes). A task admitted while a round is in flight never completes from that round, since that round's confirmation may precede the task: it joins the next one. So at most one round is in flight per voter for this class, and latency is at most two rounds. A Next is confirmed once, at arrival: it then answers from applied state at or past the index, and a parked Next that ends idle (`204`) is linearizable at its arrival. Its staleness while parked is bounded by `wait_ms` because the next Next confirms again, and by `election_max` at a cut-off voter: a confirmed Next, parked or new, refuses `503 not_ready` once the voter knows no live leader (`serving()`), as before this design. Close and `/v2/history/file` need no round (the lead's ruling): Close answers no state, a file answers only names in the voter's current layout, and the relay checks every byte against the layout's digest, so a cut-off voter answers the right bytes or a refusal, never stale state. Reader-facing W5 Next is gated as agents' is (the lead's ruling): it is one route, and the voter cannot tell the two apart. The `serving()` gate stays as `/v1/health` `ready` and for a confirmed Next.

**Gather.** Rounds that leave as soon as one task waits carry 1.12 tasks each at 333 Opens/s, so each Open pays a whole round: about 440 us of leader CPU at a follower's request, and +22 to +27% leader CPU when the leader serves the Opens (M1, the journal). The owner therefore holds a round until the oldest waiting task has waited `gather`, or until `waiting` holds `gather_tasks` (a trigger, not a cap: a flight's `waiting` is bounded only by admission, as before), whichever is first. `fresh.since` is when `waiting` last became non-empty; while no round flies, every owner sleep, idle or not, ends by `since + gather`.

| State \ event | Task joins (`await_round`) | Pass end | Round completes | Task settles or expires | Fenced, stopping |
| --- | --- | --- | --- | --- | --- |
| Idle (`waiting`, `request` empty) | `since = now`; Gathering | nothing | (none in flight) | (none waiting) | nothing |
| Gathering (`waiting`, no `request`, `now < since + gather`, fewer than `gather_tasks`) | joins `waiting`; `since` kept; Due once `gather_tasks` wait | sleep to `since + gather`; not transient | (none in flight) | leaves `waiting`; empty: Idle | every task refused, as today |
| Due (`waiting`, no `request`, `now >= since + gather` or `gather_tasks` waiting) | joins `waiting` | `node.read`: Accepted, Flying; refused (`Busy`, `Pressure`), stays Due and transient (as today) | (none in flight) | as above | as above |
| Flying (`request` set) | joins `waiting` (the next round); `since = now` if `waiting` was empty | nothing; not transient | `batch` answered or refused; `waiting` empty: Idle, else Gathering or Due by `since` | leaves `waiting`, or is skipped at completion (`batch`) | `batch` and `waiting` refused, as today |

A lookup (`quorum_ready`) answers only a task whose round, submitted after it joined, completed, as before; the gather changes when a round leaves, never which tasks it confirms. Bound: a task waits at most `gather`, plus the round in flight when it joined, plus its own round: `gather` + 2 rounds, within `election_max` + `gather` at a cut-off voter. `gather` is per role, read at submission: the leader's rounds cost only itself and its latency is not gated, so it gathers longer; a follower's Open p99 is gated at main + 5 ms, of which the round already spends 3.3 to 4.4 ms. With arrivals at rate r, a round carries about 1 + r x `gather` tasks; keeping the leader's own Opens within +10% CPU at 333/s needs about 2.6, so `gather` of about 5 ms at the leader if the whole cost is per round. Placeholders until the cost model's fit: leader 5 ms, follower 1 ms, `gather_tasks` 64. A principal that sends r Opens per second holds r x (`gather` + a round) of them at once against `per_principal_controls` (8), which bounds `gather` from above.

**Cost model.** Leader CPU = main + rounds x `c_round` + tasks x `c_task`; the gather moves only the first term. Main's A/A band, four strict runs (261207-052303-329328, 261207-052332-77dd1a, 261207-055231-242388, 261207-055233-3413a0): serving 333 Opens/s for 20 s, the leader spends 4.98 to 5.36 s (mean 5.15 s, a 7.4% spread; +10% is 5.67 s), 774 us per Open, and the cluster 799 us per Open. Without the gather (261207-052319-f7fded, 261207-052348-fc3831) the leader spends 6.52 and 6.59 s (+27%) on about 5,880 rounds for 6,660 Opens. A 50 ms leader gather (261207-055242-596334, 261207-055244-4ca27c) is no fit point: 56% of its Opens answered 503, since 333/s x 50 ms holds about 17 Opens at once from the measure's one principal, past `per_principal_controls`, so it measured another load. `c_round` and `c_task` come from leader gathers of 5 and 10 ms, which hold 3 to 5 at once (jobs in the journal).

When a follower serves the Opens, A3's leader-CPU gate reads as cluster CPU per Open against main's leader-served 799 us (D187(2); +10% is 879 us). Each round costs the leader about 500 us and the other follower about 200 us whatever it carries (481 to 521 and 196 to 206 us per round, at follower gathers 0 and 1 ms), and the serving follower about 230 us per Open over main's 718 us, unchanged when its rounds fall 17%. The cluster spends 1,602 to 1,631 us per Open at a follower gather of 0 and 1,517 to 1,529 us at 1 ms (+90 to +104%). Main's follower path spends 751 us per Open, which leaves the rounds 128 us per Open: at 700 us per round that needs 5.5 tasks per round, a follower gather of about 13 ms, while the follower's Open p99 at 1 ms is already 4.3 to 4.5 ms above main's 11.46 ms (gate: +5 ms). No follower gather meets both gates; the serving follower's per-Open cost alone (751 + 230 = 981 us) is past 879 us at any gather.

**Refusals.** A voter that cannot confirm answers:

| Route | Answer | Client behaviour |
| --- | --- | --- |
| v2 Open, Next | `503 source_not_leader` (`read_failure`, as version 1 at a follower) | The agent rotates at once (`unavailable_reset`). A relay's Next throws `UpstreamUnavailable`: that sync fails and backs off, and the next one's layouts refusal skips the voter |
| `/v2/history/layouts` | `503 not_ready` (the contract) | `HttpUpstream` throws `UpstreamBehind`; the sync skips to the next source within the same sync (D9) |
| A leader's `NotReady` | sessions `503 outcome_unknown` (`read_failure`) | Rotates (`Unavailable`) |
| A leader's `Busy` | sessions `503 admission_full` (`read_failure`) | Keeps the route and backs off |
| The round's `election_max` passed | sessions `503 source_not_leader` (consensus refuses `NotLeader`) | Rotates at once |
| The request's own deadline passed | `503 outcome_unknown` | Rotates (`Unavailable`) |

Version 1 sessions and member reads (`/v2/read`) keep answering only at the leader: the service checks the role before `node.read`, so the follower half of `Read` changes nothing for them.

## Interaction with D1 and D9

D1 (namespace-s8-wiring) makes a layouts answer a function of its seal, and a relay refuses any answer older than its mirror. A confirmed voter answers at its latest seal at `applied >= index`, and every seal a relay holds was answered before this request, so committed at or before the index: a confirmed answer is never older than the mirror. D1's refusal stays for relays reading relays, which do not confirm. D9's skip becomes the normal path past a cut-off voter. D11's two cases close: at start, the cut-off voter refuses; at the relay's seal, its Next refuses instead of answering `Ahead` with no frames.

## Cost

| Request | Rounds | Expected added latency |
| --- | --- | --- |
| v2 Open | 1, shared per pass | 2 RTT + up to 2 owner passes (leader and voter) |
| v2 Next | 1 at arrival, shared per pass | same; nothing while parked |
| Relay sync (layouts, Next, files) | 2, often sharing one pass | 2 rounds; files 0 |
| At the leader | its probe round only | 1 RTT |

Agents Open once per refresh (30 s default) and park Next up to `subscription_wait` (30 s): at 10,000 agents that is about 333 Opens/s (MANAGED_FAILOVER_ARCHITECTURE item 7), most at followers. These are expectations from the message flow, not measurements. On one host RTT is near zero, so A3 measures the parts that do not scale with it, before and after, in strict jobs against an A/A band:

| Measure | Where | Under |
| --- | --- | --- |
| v2 Open latency, p50 and p99 | a follower and the leader | 333 Opens/s of agent load |
| v2 Next arrival-to-answer latency, p50 and p99 | a follower and the leader | the same load, with writes |
| Relay sync latency; voter CPU per history request | a follower | one relay at its interval |
| Leader CPU | the leader | the same agent load |
| Rounds per pass, tasks per round | each voter | counters in `/v1/health` |

Latency at a real RTT is then rounds × RTT plus the measured pass cost. The design goes back to review if any of these holds:

1. A follower's v2 Open p99 is more than 5 ms above main's at the same load.
2. Leader CPU is more than 10% above main's at the same load.
3. Rounds per pass exceed 1 at that load, which means batching does not hold.

## Discovery bound

The "Discovery bound" section (`Detent:b16a3ec9`) changes: an idle cut-off member no longer costs 1.2 × `quorum_refresh` + 1 s. A cut-off member costs one refusal, at most `election_max` (2 s default) after the request, plus, for a Next parked when the cut happened, until the member misses its leader (`election_max` after the cut) and refuses it `not_ready`. A5 checks this with the forced probe (8 of 8 converge, each time logged) and the partition and failover system tests x50, plain and under TSan.

## Limits

1. **A minority leader stalls reads for up to `election_max`** before CheckQuorum steps it down and they are refused. Silent to the client until then, except as latency.
2. **A relay serving agents does not confirm.** Its answers are as fresh as its last successful sync; a relay whose upstream keeps refusing keeps serving its last mirror. Out of scope; USAGE already says relay Open does not establish quorum.
3. **Health and the request gate diverge**: `/v1/health` may report `ready` while a round would fail. Nothing gates on health.
4. **A relay whose Next is refused after a confirmed layouts answer** (a cut between the two) loses one sync and its backoff before it skips the voter.

## Alternatives considered

**Lease reads at the follower.** Rejected: consensus has no leases by design (`consensus:README.md`), and limit 1 of the readiness gate applies.

**A read watermark on AppendRequest** (the leader names the newest quorum-confirmed probe). Rejected: a probe may be confirmed by acknowledgements older than the request, so its commit index can precede a write completed before the request.

## Built

`src/detent_authority/service_runtime.cc`, on the owner: `fresh` holds the tasks waiting for a round (`waiting`) and the round in flight (`batch`, its read `request`). An Open, a Next or a layouts request joins `waiting` once (`await_round`, `quorum_pending`); at the end of each pass, with no round in flight, one `node.read` takes every waiting task into `batch`. The round's completion marks each task `quorum_ready` or refuses it: layouts always `503 not_ready`, sessions through `read_failure`. Confirmed layouts go back to the head of the request queue and answer there, one per pass as before. The owner sleeps only once it has taken every frame and completion Node made (`Node::output_pending`): a round submitted at the end of a pass leaves in the next one, and a completion made inside the read (no leader known, a single voter) answers there. A task waiting behind a round in flight is no work for the owner's sleep: the round's answer is a peer frame, which wakes it, and its deadline is the Core's. A confirmed Next refuses `503 not_ready`, parked or new, once the voter knows no live leader (`serving()`). Version 1 sessions, reads and results refuse `source_not_leader` at a follower before `node.read`. `Node::start` gives consensus a random start nonce, without which a follower refuses every `Read`. `/v1/health` reports `fresh_rounds`, `fresh_round_tasks` and `fresh_refusals`.

Tests: `test_relay_service` A5 (relay D adopts nothing from a voter cut off at its start and syncs nothing at its seal) and `late_round` (V5: with the leader stopped, a layouts request that arrives while a follower's round waits gets a round of its own). `test_relay_read_round`: idle layouts and Opens answer within 20 ms (p50) at a follower, the leader and a single voter; a request behind a round costs the owner no polling; a voter cut off before it misses its leader refuses Open, Next and layouts. `test_relay_cut-off`: a Next parked at a cut-off follower refuses `not_ready`. Mutants in `tests/detent_relay/mutants`, run by `service_mutant.sh PATCH [TEST]`: `confirmation-skipped` (A2) and `late-joins-round` (V5) by `test_relay_service`; `round-output-untaken`, `behind-polled` and `session-gate-skipped` by `test_relay_read_round`; `parked-next-unrefused` by `test_relay_cut-off`. The cost is measured by `tests/detent_relay/read_round_measure.py`.

## Status

Built on consensus-follower-read (`consensus:00207afb` pins it).

The lead ruled the first round's questions:

1. Files skip the round.
2. Reader-facing W5 Next is gated.
3. Both refusal names stay: `source_not_leader` on sessions, which the agent rotates on (an unknown `503` keeps its route), and `not_ready` on layouts, which the relay skips whatever the name.
4. D12 and D13 close for answers: none depends on `leader_contact`, `returned` or `trusting()`; only a matched response confers authority. They remain for `/v1/health` `ready`.

Tests this design owes:

1. Consensus: a follower restarts in the same term while the leader holds its forwarded read without quorum, forwards again with the same token, and the leader answers the old read; the new read must not complete from it (mutant: drop the `start` check). Each leader refusal reaches the follower at once; a response from another peer or term is ignored; a forwarded read at a rested group completes or refuses within `election_max`.
2. Authority: hold a round's response, admit a task, release it; the task waits for the next round (mutant: late tasks join the in-flight batch).

Notes from review, not changed here:

1. V6: `returned`, `trusting()` and the `leader_contact` stamps feed only `/v1/health` `ready`, where an idle voter's sleep past `election_min` would flap it. Options for the owner: keep it (Limit 3), reduce `ready` to `ready() && leader_known`, or cache the last round's result.
2. V8: the role check before `node.read` for version 1 and `/v2/read` is check-then-act; a node deposed in between forwards the read, which is still linearizable.
3. V9: the quest's Contracts name `503 not_ready` for every route; sessions answer `source_not_leader` (ruling 3). Limit 4 would go if the relay mapped a session `503` to `UpstreamBehind`; optional.

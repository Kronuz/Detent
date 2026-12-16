> Status: LEASE BUILT (2026-12-08). D189 (owner) replaced the read round with a read lease; the design reviews (CHANGES at `Detent:444fc1a0` and `Detent:23ea40b8`) are folded in and the design accepted (D192); D191 (owner) settled L5: follower answers are bounded-stale. Consensus's part landed as consensus-read-lease (`consensus:3b0552b`, `docs/mechanisms/read-lease.md` there); Detent's is "Answer gate" in `service_runtime.cc`, tested by `tests/detent_relay/test_relay_read_lease.py`. The Abstract, "The mechanism", "Gather", "Cost model", "Interaction with D1 and D9", "Cost", "Discovery bound", "Limits", "Built" and "Status" describe the round (approved at round 2, D185; built; its cost fit at `Detent:f48075c7`), which "Lease" removed.

# Voter read freshness

A voter answers history and sessions only from state a current read lease covers.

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

## Lease

D189 (owner, 2026-12-07): reads are confirmed by a read lease that the leader's appends extend, not by a round per read. A member, leader or follower, answers a v2 Open, a v2 Next and `/v2/history/layouts` from local state only while its lease holds, and every lease ends before any other leader can be elected.

### Guarantee

A lease covers one applied index `A` and lasts until a time `U`. While it holds:

1. No leader of a later term has been elected, so every acknowledged write was acknowledged by the lease's leader or by a leader before it.
2. The state at `A` holds every write acknowledged before the lease's anchor, an instant at most (E - d) / (1 + rho) = 988 ms of real time before the lease ends ("Safety").

At the leader the two make answers linearizable, which is what the vote guard (Guarantee 1) buys a client: the leader acknowledges a write only after applying it (completions come out of the apply path, `node.cc`), every write of an earlier term is committed below its term's first entry, which `C_q` covers ("Leader"), and no later leader has acknowledged any.

At a follower answers are bounded-stale: an answer holds every write acknowledged more than about 1 s (988 ms of real time) before it, and possibly later ones, so a write acknowledged 50 ms before an Open at a follower can be missing from it. A member's answers never go backwards (its applied index only grows); across members they can, by up to that bound. In steady state the anchor trails by a heartbeat (100 ms) plus a round trip. A member cut off from its leader stops answering at most `l_F` (976 ms of its clock, at most 986 ms of real time) after its last anchor, before any other leader can be elected, and answers again only once a current leader grants it a new lease. Whether bounded-stale follower answers are acceptable is the owner's call (design review L5): the quest's Outcome and A2, and `docs/USAGE.md:203`, still promise linearizable voter answers.

Version 1 sessions, strong reads (`/v2/read`) and result lookups keep the leader's ReadIndex (`node.read`, unchanged) and stay linearizable. A client that mixes them with v2 Opens at followers gets no ordering across the two.

### Where it lives

Consensus grants, tracks and computes the lease; the service asks for it and checks it when it answers. The safety argument rests on four things consensus owns: the leader's appends and their answers, the vote guard, elections and transfers, and the Core's clock. Splitting the lease across the two would split that argument. The service holds no lease state.

What consensus provides (proposed quest consensus-read-lease, in the journal), each only with `lease_drift` set:

1. `Timing::lease_drift`, the drift bound in parts per million; 0, the default, grants no lease and changes nothing below. Detent sets 10,000 (1%). It is invalid with `quiesce`: a leader at rest sends nothing.
2. A grant on every `AppendRequest`: `lease{echo, remaining, index}` ("Follower").
3. `Core::lease_until(Index applied)`: the Core time (the host's Tick unit, ms) until which state at `applied` may be served, 0 for none. The Worker and Detent's `Node` pass it through.
4. One clock rule: the Core steps every input at `max(now, its time)`. A frame's time is `Receive::at`, the host's clock read after the frame was decoded; a Tick's is `tick.now`, so a Tick earlier than `now` still drives heartbeats, CheckQuorum and elections (today `handle(Tick)` drops it). Today Detent steps a frame at `peers->admit()` with the previous pass's Tick, so after an owner stall a follower stamps its leader contact earlier than the frame's arrival and its guard ends early by up to the stall.
5. The vote guard: a voter refuses pre-votes and untransferred votes while it leads and for `election_min` after the newest of a current leader's frame it stepped, its own `Start` (a reopen included) and its last instant as leader. Nothing clears it: `Gone` and `LeaderGone` drop the leader, empty the follower's lease and start the election timer, as today, but leave the guard to run out. Today `leader_lost` zeroes the contact and `heard_from_leader()` needs a known leader, so a restarted voter, a voter that heard `Gone` (sent on every fence, `Driver::report_fence`) or `LeaderGone`, and a leader that just stepped down vote at once.
6. Rpc identity: an append's rpc is `(start, token)`, the leader's start nonce beside its token counter, wherever the lease names it (the leader's records, the answers it counts, the follower's ring, the echo). A reopen resumes its closed term with the token counter restarted, so a token alone would match a late answer to the previous incarnation's append and credit it with a later `s`.
7. Transfers: from a transfer's start the leader's lease is Void and it grants nothing; a `TimeoutNow`, a witness's hand-off included, leaves only once the leader's clock passes `s_g + E - d`, where `s_g` is the newest `s_q` it granted a lease with (at once if it granted none). That is about 20 ms after the last granted `U_L` on its clock, and the real instant from which a quorum's guards could let it vote anyway ("Safety" 5). A TimeoutNow is resent each heartbeat and may arrive late, and the transferred vote bypasses the guard, so no lease of the term may start once one has left: a transfer that aborts before any TimeoutNow left ends Void, and one that aborts after makes the leader step down, ending Void with its term.

Item 7's step-down costs an election after an aborted transfer, which is rare (the target did not catch up or win within `election_max`). The alternative, naming the aborted transfer on later appends so members ignore its late TimeoutNow and transferred votes, adds a field to two messages and a rule at every voter for that rare case.

### Clocks

Each lease is measured on one member's clock only; no member compares its clock with another's. The bound needs each clock's rate within `rho` of real time and no clock that stops while real time passes. `rho` = 1%: a crystal (about 100 ppm) slewed by NTP (at most 500 ppm on Linux) stays within 600 ppm, so 1% is about 16 times the worst case and costs 20 ms of the lease.

Detent reads one clock, `lease_clock()`, for the Tick, `Receive::at` and the check: a monotonic clock that also counts system suspend. Linux `CLOCK_BOOTTIME`; macOS `CLOCK_MONOTONIC_RAW`, which counts sleep and is "unaffected by frequency or time adjustments" (`clock_gettime(3)`; the page does not say `CLOCK_MONOTONIC` never steps), its crystal rate far inside 1%; FreeBSD's equivalent confirmed against its manual in the implementation round. `steady_clock` on Linux is `CLOCK_MONOTONIC`, which stops during suspend: a leader suspended for 2 s would wake believing its lease held. A monotonic clock never jumps with the wall clock, so a wall-clock change is no event at all. Truncation to ms and the check's rounding cost at most 2 ms (`d`): Ticks round down, the check rounds up.

### Leader

The leader records, for each append it sends while `reads_at_commit()` holds (an entry of its term is committed, or it is lazy with its commit at its last index), the rpc, the Core time of the step that sent it (`s`) and its commit index then (`C`). Appends sent before that count for nothing: their `C` can trail an entry an earlier leader committed and acknowledged. A voter's answer in the leader's term to a recorded append proves that voter stepped a frame of this term after `s`, so it refuses pre-votes and untransferred votes until its clock has advanced `election_min` past a reading taken after `s` (items 4 and 5). The leader itself refuses both while it leads and for `election_min` after.

Let `s_q` be the q-th newest of the leader's own `now`, counted only while it is a voter of the membership in force (as `advance_commit` and CheckQuorum count it, D4), and, for each other voter of that membership, the newest recorded `s` it has answered, where q is that membership's quorum; `C_q` is the commit index recorded with `s_q`. The lease is `U_L = s_q + l_L` over state at `A >= C_q`, and `C_q` is at least the term's first index (or the lazy leader's whole log). A lone voter's `s_q` is its own `now`, and like any leader it holds no lease until `reads_at_commit()` holds: at once when its NoOp is deferred (its commit equals its last index), else once its NoOp commits, one local fsync after its election. A lone voter can be elected with its commit below its last index (consensus's `crash_commit_below_last`), and an entry in between may be one an earlier leader acknowledged.

A membership change recomputes `s_q` over the new membership, which may lower it. Leases granted under the previous membership stay safe: two adjacent memberships' quorums intersect, and the change commits only once a quorum of the new one answers an append sent after it, which moves `s_q` past every anchor taken before the change.

### Follower

The follower records, for each `AppendResponse` it sends its leader, the rpc and the Core time of that step (`a`), in a ring per (term, leader) that holds every answer sent within one round trip: at least `Flow::pipeline` + 2 (a heartbeat goes only to a peer with no flight in the air, `core.h:1609`), 16 by default, and `lease_drift` with a larger pipeline is invalid. The leader's grant names the newest rpc that follower has answered in this term (`echo`), the leader's remaining lease at the step that sends the append (`remaining = U_L - now`, 0 when it holds none) and `C_q` (`index`). The follower takes a grant only from its current leader in its term, with `echo` in its ring and `remaining > 0`, and adds the entry `(index, U_F = a + remaining - d)`.

The anchor is the follower's own send, not the grant's arrival: the leader received that answer before the step that granted, so `a` precedes the grant in real time however late the grant arrives. A grant queued behind a stop or a stall therefore extends nothing past what was true when the follower last spoke. `lease_until(A)` is the largest `U_F` among live entries with `index <= A`. An entry is dropped when its `U_F` passes or when another dominates it (an index at or below its own and a `U_F` at or above its own): a dominated entry never answers a lookup, and every other one may. Under writes a grant rides every append and both the grants' indices and their `U_F` grow, so no entry dominates an older one: the live entries form a staircase, about `l_F` times the append rate of them (10 when idle, one grant per heartbeat). They are kept sorted by index, and a lookup is a binary search. A follower whose apply trails the newest grant answers from an older entry whose index it has applied, so it does not wait for the newest grant's entries on the data lane (the round's M1).

### Safety

`E` = `election_min` = 1,000 ms, `election_max` = 2,000 ms, heartbeat 100 ms (Detent's fixed-voter profile, `service_options.cc`), `rho` = 1%, `d` = 2 ms.

1. A voter that stepped a frame sent at `s` grants no vote before real time `s + (E - d) / (1 + rho)`: its guard runs `E` on its clock from a reading at or after the frame's arrival (item 4), nothing clears it (item 5), and its clock runs at most `1 + rho` fast.
2. A quorum of the membership in force answered appends sent at or after `s_q`, and any quorum that elects a leader of a later term meets it (an adjacent membership's included). So no such leader exists before `s_q + (E - d) / (1 + rho)` in real time, except by a transfer, during which no lease of the term holds (item 7).
3. The leader's clock runs at least `1 - rho` slow, so `l_L = (E - d)(1 - rho) / (1 + rho)` = 998 x 0.9802 = **978.2 ms** of its clock ends no later than (2).
4. A follower's lease ends at most `remaining - d` of its clock after `a`, which precedes the granting step in real time. The granting step is at most `(now - s_q) / (1 - rho)` after `s_q` and the follower's clock runs at least `1 - rho` slow, so the lease ends before `s_q + l_L / (1 - rho)`, the bound in (2). Its longest lease is `l_F = l_L - d` = **976.2 ms** of its clock.
5. A transfer's `TimeoutNow` leaves once the leader's clock passes `s_g + E - d`, at least `(E - d) / (1 + rho)` of real time after `s_g`, which is (2)'s bound for the newest anchor the leader granted with. Every lease it granted ends before (4)'s bound for its own `s_q <= s_g`, which is no later. So the transferred election, which no guard holds back, follows every lease of the term. Waiting only for the last granted `U_L` (`l_L` on the leader's clock) is not enough without the follower's `k`: the leader's clock may reach it after `l_L / (1 + rho)` while a follower's lease may run to `l_L / (1 - rho)`, 18 ms more (model row R3). Restoring `k` at the follower (`U_F = a + remaining x k - d`) is also safe, but shortens every follower lease by 19 ms to save 20 ms on a rare transfer; the leader-side wait keeps one rule at one rare event and uses (2)'s bound, the one the guard already rests on.

The inequality, lease + drift bound < election timeout: `l_L + (E - d)(1 - (1 - rho) / (1 + rho)) + d = E`, that is 978.2 + 19.8 (1% drift on the voter's and the leader's clocks) + 2 (rounding) = 1,000 ms. Message delay is not in it: a late append or answer only moves an anchor earlier. Staleness is bounded in real time at both roles: an answer misses at most the writes acknowledged after its anchor, at most (E - d) / (1 + rho) = 988 ms before the lease ends. Steady state at a follower on one host: `s_q` trails the grant by at most a heartbeat and a round trip, so each grant leaves about 870 ms of lease ahead and the next one comes 100 ms later; a lease lapses only after about 0.87 s without a grant.

`voter-read-freshness-model/lease_model.py` holds the timing model and one row per review finding (L1-L4, L6, R1-R3): each runs the reviewed rule, which must violate, and the rule stated here, which must hold, against an oracle independent of both, and exits 1 otherwise (`--as-reviewed` runs the reviewed rule in the fixed one's place and exits 0 only when the row catches it). They check the rules on small scenarios, not Raft: the consensus simulation (owed below) is the test.

### Lifecycle

Leader (consensus):

| State \ event | `reads_at_commit()` becomes true | Voter answers a recorded append sent at `s` | Append sent | Time reaches `U_L` | Membership in force changes | Leaves leadership (step-down, removal, fence, stop) | Transfer starts | Transfer aborts | Lookup `lease_until(A)` |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Unconfirmed (leading, `reads_at_commit()` false) | Lapsed; a lone voter Held | (none recorded) | not recorded; grants `remaining` 0 | (none) | stays | Off | Void | (none) | 0 |
| Lapsed (`U_L <= now`) | (done) | voter's newest `s` kept; `s_q`, `U_L` recomputed; Held if `U_L > now` | records `(rpc, s, C)`; grants 0 | (none) | `s_q` recomputed over it | Off | Void | (none) | 0 |
| Held (`U_L > now`) | (done) | `U_L` recomputed; never decreases within one membership | records; grants `U_L - now`, index `C_q` | Lapsed | recomputed, may lower `U_L`; granted leases stay safe | Off; granted follower leases run out on their own `U_F` | Void; `TimeoutNow` waits until the clock passes `s_g + E - d` (item 7) | (none) | `U_L` if `A >= C_q`, else 0 |
| Void (transfer in progress) | records from here on | kept, no lease | records `(rpc, s, C)` only while `reads_at_commit()` holds; grants 0 | (none) | recomputed, no lease | Off | (in it) | no TimeoutNow left: Unconfirmed while `reads_at_commit()` is false, else Lapsed, recomputed; one left: steps down, Off | 0 |
| Off (not leading) | follower table | | | | | | | | 0 |

Entering leadership (an election win, or a reopen as leader) enters Unconfirmed; a reopen whose `reads_at_commit()` already holds enters Lapsed (a lone voter Held).

Follower (consensus):

| State \ event | Grant from current leader and term, `echo` in ring, `remaining > 0` | Any other grant (unknown `echo`, other leader or term, `remaining` 0) | Answer sent to leader (rpc, `a`) | Time reaches an entry's `U_F` | Term, leader or role change; `Gone`; `LeaderGone`; fence; stop; `Start` | Lookup `lease_until(A)` |
| --- | --- | --- | --- | --- | --- | --- |
| Empty | entry added if `U_F > now`: Held | nothing | ring add | (none) | ring cleared | 0 |
| Held (entries live) | entry added unless another dominates it; entries it dominates dropped | nothing | ring add | entry dropped; none left: Empty | Empty, ring cleared | largest `U_F` with `index <= A`, else 0 |

Vote guard (consensus), at every member, learners included (a promoted learner's earlier answers count in `s_q`; consensus stamps the contact at every member today, `core.h:1378`); `contact` is the newest instant item 5 names. Winning an election or reopening as leader enters Leading from either other state:

| State \ event | Current leader's frame stepped (at `max(now, at)`) | `Start`, reopen | Leaves leadership | `Gone`, `LeaderGone` | Time reaches `contact + election_min` | Pre-vote, untransferred vote | Transferred vote |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Leading | (not a follower) | (none) | Guarded, `contact = now` | (not a follower) | (none) | refused | as today; no lease of the term holds (item 7) |
| Guarded (`now < contact + election_min`) | `contact = now` | `contact = now` | (none) | leader dropped, lease Empty, `contact` kept | Open | refused | as today; as above |
| Open | Guarded, `contact = now` | Guarded, `contact = now` | (none) | leader dropped, lease Empty | (none) | as today | as today |

Every transition that could let a member counted in an `s_q` vote early (the class of review L4), each covered: `Start` without a reopen (the start guard), `Gone`, `LeaderGone`, leaving leadership (CheckQuorum, a higher term, D4's self-removal, an aborted transfer's step-down, a fence, whose Core votes nothing anyway), a reopen (the guard from `Start`, rpc identity in item 6), a frame stepped at a stale Tick (item 4) and a transferred vote (item 7). A quiesce wake only stamps `contact`, and quiesce is barred.

Answer gate (service, on the owner):

| Request \ event | Arrives or is answered (Open, a Next's frames, layouts, a file) | Parked Next answers (idle or seal `204`) | Application moves past `trailing` | Lease ends while parked or waiting | Owner sleeps |
| --- | --- | --- | --- | --- | --- |
| Leased: `lease_until(applied) > lease_now()`, read after the answer is composed | answers | answers | (not waiting) | (not reached) | while a Next is parked, the sleep ends by the member's lease end, `lease_until(max)`, one value per member |
| Trailing: `lease_until(applied)` is 0 but `lease_until(max) > lease_now()` (a write committed, not yet applied; a lone voter after every write) | waits: `trailing = (applied, lease_until(max))`, the lease end read as the wait begins; `lease_waits` counts it; a Next's frames are dropped | waits, as at arrival | composed again and gated again (a Next looks at the new applied index) | refuses as not leased at the end it read, which a later grant does not extend | a waiting task's sleep ends at the application, its request deadline or the end it read |
| Not leased: `lease_until(max) <= lease_now()` | an Open `503 source_not_leader`; a Next, layouts and a file `503 not_ready` | `503 not_ready` | (not waiting) | every parked or waiting task refuses at that deadline | as above |

One wait state serves every site of the class (a lease check meeting an apply that trails its lease, D221): the Open, a Next's frames, a parked Next's idle or seal answer, layouts and files. Frames tasks wait in the owner's session list; layouts and files in `history_trailing`, answered again on the owner when the application moves. A wait ends at the lease end read when it began, so a member whose apply stays below every live grant (a slow disk, catch-up after a stop) refuses within `l_F` of the request rather than at its deadline (`test_relay_follower_trailing`, mutant `trailing-lease-live`).

The check reads the clock after the answer is composed from state at `applied`, so a stall between the two counts against the lease; a stall after the check only delays bytes whose state was current when checked. The refusals are today's, so no client changes: an agent rotates on `source_not_leader` and on `not_ready` (an unavailable member, `client.cc`), a relay skips on `not_ready` (D9), and every Next keeps main's `not_ready` (ruling 11). A file is gated too: the Outcome names it, and the check costs one clock read. A task never waits for a lease: a member without one refuses at once and the client moves on. A member whose apply trails its lease still holds it, so a task there waits for the application, at most to the lease's end read when the wait began: every write at a lone voter opens that window, and refusing in it would turn a lone voter's Opens under writes into `503` with no member to rotate to (D221). A leader in Unconfirmed, for the 100-200 ms after each election until its lease starts, refuses sessions `source_not_leader` too, so agents rotate off a new leader in that window, where the round's leader `NotReady` answered `outcome_unknown`; one refusal name per route is kept.

### Cases

| Case | Leader | Follower | Ends by |
| --- | --- | --- | --- |
| Start, restart | no lease until `reads_at_commit()` holds and a quorum answers an append sent after it (a lone voter once `reads_at_commit()` holds: at once with its NoOp deferred, else one local fsync); every voter's start guard | Empty; first grant one heartbeat and a round trip after it follows | about 100-200 ms after a leader is known |
| Extension | each quorum answer moves `s_q` | each grant adds an entry | every heartbeat (100 ms) |
| Partition, leader in the minority | no quorum answers: lapses `l_L` after `s_q`; CheckQuorum steps it down at `election_max` | grants stop: lapses `l_F` after its last answer | 978 / 976 ms after the last anchor, before the majority can elect (>= `E` after it) |
| Leader stops or is cut from one follower | (stopped) | lapses `l_F` after its last answer | 976 ms |
| Step-down, leader change | Off at once; refuses votes for `election_min` | Empty at the first frame of a new term or leader; else lapses on its own | at once, or `l_F` |
| Fence, `Gone`, `LeaderGone` | fenced: Off | Empty on `Gone` or `LeaderGone`, guard kept; else lapses on its own | at once, or `l_F` |
| Membership change | `s_q` over the new membership | grants continue | each change |
| Transfer (Detent uses none) | Void at its start; an abort after a TimeoutNow left steps it down | runs out | `TimeoutNow` once the clock passes `s_g + E - d` |
| Pause, GC-like stall, SIGSTOP | the clock advances through it: the check after it refuses; queued answers carry pre-stall `s`, so `U_L` stays past | the same; queued grants echo pre-stall answers, so `U_F` stays past until it answers anew | the first grant anchored after the stall |
| System suspend | `lease_clock()` counts it, as a stall | as a stall | as a stall |
| Wall-clock jump | none: monotonic clocks | none | |

### D1, D9 and discovery

D1's refusal of an answer older than the mirror now matters for voters too: a leased voter may trail a seal the relay took from another member. D9's skip is the path past a member without a lease. A cut-off member stops answering within `l_F` (976 ms of its clock, at most 986 ms of real time) of its last answer to its leader, better than D101's 2 s, and refuses with the errors clients rotate or skip on (D144); this replaces the round's "Discovery bound" below.

### What is removed

The round and its gather: `fresh` (`waiting`, `batch`, `request`, `since`), `await_round`, `quorum_pending`, `quorum_ready`, `leader_gather`, `follower_gather`, `gather_tasks` and the gather's sleep deadline in `service_runtime.cc`; the v2 path through `node.read` (version 1 sessions keep `node.read` and `read_failure`); `/v1/health` `fresh_rounds`, `fresh_round_tasks` and `fresh_refusals`, replaced by `lease_ms` (the lease left at the member's applied index) and `lease_refusals`. Tests and mutants of the round go with it: `late_round` and `late-joins-round` (V5), `behind-polled` (N1), the gathered phase and `gather-skipped`/`gather-deadline-dropped`. `serving()` stays only as `/v1/health` `ready`. Kept: `Node::output_pending` (F1; it covers every Node call after the flush, not only rounds; without it the owner polls 1 ms for the leader's ReadIndex output, idle `/v2/read` p50 2.29 ms against 1.08 ms at a lone voter and 2.70 against 2.26 ms at a group's leader, probe 261216-003703-ec9dd6; no test bound kills a 1 ms poll, so it has no mutant), `Node::start`'s nonce, the v1 role checks, and D1's refusal.

Consensus-follower-read's forwarded `Read` loses its only Detent caller; whether consensus keeps it is the lead's call.

### Cost

Per append, one grant of three integers; per answer it sends, one ring write at the follower; per request, one lookup over about 10 entries and one clock read. No message, round, probe or owner wake per read; the parked-Next deadline is one value per member, moved by every grant, and fires only at a member that lost its lease. A3's gates stay relative (D187(2)); expected within main's band, to be measured by `tests/detent_relay/read_lease_measure.py` in strict jobs against the four-run band. Rounds per pass are 0 by construction.

### Tests this design owes

1. Consensus (consensus-read-lease): the simulation under clock rates drawn within ±1% (among them the leader's +1% and a follower's -1%, with a zero-delay TimeoutNow and vote), with an oracle that fails any lease held at a real time after a leader of a later term was elected, and any answer at `A` missing a write acknowledged before its anchor, over stalls, restarts, partitions, membership changes (the leader removing itself included), transfers (aborted ones included), `Gone` and `LeaderGone` reaching part of a quorum, and reopens; `consensus_simulation` and liveness unchanged with `lease_drift` 0. Mutants, each killed by its own check: anchor at the grant's arrival; start guard dropped; a frame stepped at a stale Tick; `TimeoutNow` at the last granted `U_L` instead of `s_g + E - d` (R3); a lone voter leased from its election (R1); Void recording appends sent before `reads_at_commit()` (R2); appends sent before `reads_at_commit()` counted; the leader counted outside the membership in force; an aborted transfer that ends Void and keeps leading; `Gone` clears the guard; answers matched by token alone across a reopen; the follower drops an entry another does not dominate. One test per lifecycle transition, among them: a grant from another leader, term or unknown echo ignored; entries dropped on a term, leader or role change; a new leader whose commit trails an entry the old one acknowledged grants nothing below it; a lone voter leased from its election with its NoOp deferred; a lone voter elected with its commit below its last index answers `lease_until` 0 until its NoOp commits; a new leader asked to transfer before its NoOp commits, its target cut off, the transfer aborted: no lease until an append sent after `reads_at_commit()` is answered; an abort before any TimeoutNow ends Void (to Unconfirmed or Lapsed) and reads resume within `l_L` plus a heartbeat, and one after steps down; with every pass's frames stamped after its Tick, the leader still heartbeats.
2. Detent: idle Open and layouts at a follower, the leader and a lone voter (before any write) answer at main's latency (no round); a follower whose apply is held one heartbeat behind under writes answers Open and layouts, each layouts answer's seal at least every seal the leader answered more than 988 ms before it (D191's bound, by value); a follower cut off from its leader refuses Open, Next and layouts within `l_F` plus one pass of its last grant and answers nothing after (mutant `lease-unchecked`); a follower stopped for 3 s with frames queued refuses after it resumes until a grant anchored after the resume; a parked Next at a cut-off follower refuses `not_ready` at its lease end (mutant `parked-next-unleased`); A2's `test_relay_service` A5 x20 and A5's forced probe and system tests.

### Limits

1. Bounded staleness at followers ("Guarantee"), the owner's call (L5). A2's "never answers with state the quorum has moved past" holds at a follower only from about 1 s after the cut; inside it a follower may miss writes acknowledged after its anchor.
2. A clock that stops while real time passes, beyond what `lease_clock()` counts (a VM paused by a hypervisor that does not advance its guest's clock), breaks every lease, as in any lease design (Raft dissertation, section 6.4.1).
3. Detent cannot enable `quiesce` while it serves leased reads; making both work (a read that wakes a resting leader) is a later design.
4. An aborted transfer whose TimeoutNow left costs an election (item 7).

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

**Lease reads at the follower.** Rejected for the round, then taken by D189 ("Lease"): the round's per-Open cost fails A3's relative gate at any gather. The readiness gate's flaw (a follower-side timer with no clock bound, refreshed by a minority leader) does not apply: a lease derives from the leader's quorum-confirmed lease through a round-trip anchor, under a stated drift bound.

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

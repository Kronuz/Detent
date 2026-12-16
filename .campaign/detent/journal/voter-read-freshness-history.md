# voter-read-freshness: journal history

Doing entries trimmed from the journal, oldest first.

### Lease at the pin (session 9)

msg-1022 (lead: probe failed, band died, branch skipped):

- Probe 261209-065047-792454: 68 of 69. test_relay_read_lease's new behind phase: request 64 (an Open, ~1.28 s after the writes start) at the follower answered `503 source_not_leader` (service_runtime.cc's lease gate on Open); idle phases passed (follower lease 749 ms left, leader 943). The follower's lease ends about 1 s after continuous writes begin: grants stop extending it. Cause not yet found by reading consensus core.h (take_grant, lease_until, leader_lease, grant look sound on paper); diagnostic probe 261209-074012-af3e30 builds with an instrumented consensus core.h (.scratch/vrf-lease/instrument.py: prints why a grant is dropped and the entries at a failed lookup), runs test_relay_read_lease twice. The test is not loosened (D152).

- Probe 261209-074012-af3e30 read whole: both runs fail the behind phase (request 67 layouts 503, request 140 Open `source_not_leader`). Every dropped grant under writes is `until <= now` with the leader's `remaining` 445-483 ms (idle ~750+): the leader's anchor s_q is ~500 ms old when it grants, and the follower steps the grant >= 460 ms after the answer it echoes. Main's own write latency in the band is p50 321 ms, p99 592 ms (e500e9), so an append's answer and the next grant's step each wait on persistence. Lease left ~ l - (answer delay) - (grant step delay), which goes to 0 under steady writes. Probe 2 261213-212658-2a6c57 prints follower answer gaps and leader round trips over 150 ms, to attribute the delay (consensus answer-after-persist vs Detent's owner stalls).

- Probe 2 261213-212658-2a6c57 read whole (fails the same way): while writes flow, each follower answers appends, heartbeats (0 entries) included, only every 160-644 ms (`answer-gap`), and the leader sees round trips of 156-489 ms (`rtt`); 12 setup writes took ~9 s. Every dropped grant follows a gap of 490-644 ms. So the delay is consensus stepping and answering appends only between persists, with a persist ~300 ms on this host (main's own writes p50 321 ms, p99 592 ms under strict, band e500e9). Lease left ~ l - answer delay - grant step delay: 0 once persists pass ~l/2. Not Detent's file set: Blocked on 1. Build dir .scratch/build-diag removed from the slot.

- Evidence reruns (A2 x20, mutants, A5, verify) are not submitted: the head fails test_relay_read_lease, so the mutants' fails-without would prove nothing, and the code changes with the fix.

- Band 261209-074003-e500e9 261209-074004-6422d5 261209-074005-6f80e7 261209-074005-7ba5fd passed, read whole (0 FAIL/Traceback): numbers to read once the branch runs.

- Band died on `ModuleNotFoundError: ports`: the frozen copy now sits at .scratch/vrf-lease/detent_relay/ with support/ports.py beside it; band resubmitted 261209-074003-e500e9 261209-074004-6422d5 261209-074005-6f80e7 261209-074005-7ba5fd (superseding 6dccf8 d78082 97abb7 f35ec0, which failed). Branch measures 8d9e71 6ba43b were skipped; they go again after the fix.

Read whole: 261208-022452-f4d48b (main fb44f6b1 at consensus 83cb64e) and 261208-023704-31c6eb (this branch at 83cb64e) both failed to build, the same cause only: consensus main's worker.h needs a newer journal (`journal::Close`, `Store::found`, `Frontier::closed` missing at Detent's journal pin); no test ran. The lead moved Detent main's pins (consensus 1c52e44, journal with it); main merged (Detent:3d545153), builds without the override.


- Detent:63a84cb9 + Detent:3a00c7ac: renames (Blocked 2, answer (a)): test_relay_read_lease.py, read_lease_measure.py; CTest name and design references follow; service_mutant.sh drops SERVICE_MUTANT_CMAKE_ARGS.

- Test by value (A2's bound): the behind phase asks layouts at the follower beside Opens and checks each answer's seal (DTMIRR01 header bytes 24-32) is at least every seal the leader answered more than 988 ms before it was sent; it logs the staleness seen.

- Jobs: probe 261209-065047-792454 (build at the pin, test_relay_read_lease, test_relay_service, test_relay_cut-off, test_authority_*). A3: instrument frozen at .scratch/vrf-lease (read_lease_measure.py + test_relay_service.py copies, one instrument for both sides); main band at c9ec738b (code = merged main) 261209-065141-6dccf8 261209-065144-d78082 261209-065146-97abb7 261209-065149-f35ec0; branch at Detent:3a00c7ac after the probe 261209-065156-8d9e71 261209-065158-6ba43b.


### Lease implementation (session 8, D191, D192; consensus-read-lease landed at consensus:3b0552b)

Main merged (Detent:88733e37). Code against consensus main (consensus:83cb64e) through a FetchContent override, since cmake/dependencies.json is http-client-adoption's (pins consensus:00207af):


- Detent:748f8df9: the round and gather removed; `LeaseClock` (CLOCK_BOOTTIME / CLOCK_MONOTONIC_RAW / CLOCK_MONOTONIC, ms since the runtime's start) drives Ticks, `PeerOptions::clock` (frames' `Receive::at`) and the check; the Tick before Start is now (start guard), replay ticks frozen there; `lease_drift` 10,000 set in the runtime; gate `leased()` = `Worker::lease_until(applied) > ceil(now)` after composing: Open (before `open()`, nothing composed) `source_not_leader`, a Next's export, idle 204 and parked visit `not_ready`, layouts and files `not_ready`; parked Nexts wake at the lease end; `/v1/health` `lease_ms`, `lease_refusals`, `lease_left_ns`. v1 role checks, `Node::start`'s nonce and `Node::output_pending` kept.

- test_relay_read_round.py rewritten for the lease (name kept: the new names are outside the file set, Blocked 2): idle (follower, leader, single voter; p50 <= 20 ms), behind (50 Opens/s at the follower under writes, all 200), stopped (follower 3 s stopped, leader stopped at its resume: refuses on queued grants; answers once the leader resumes), cut off (no layouts sent after cut + 0.977 s answers 200; the parked Next 503 `not_ready` by cut + 1.227 s; Open `source_not_leader`, Next and layouts `not_ready`), single voter Open before any write within 10 s. test_relay_service: late_round and rounds() removed, A5's `refuses` checks both history routes again, D's timeout back to 1000 ms.

- Detent:acddbd17: mutants lease-unchecked, parked-next-unleased; the round's 8 mutants deleted; service_mutant.sh takes SERVICE_MUTANT_CMAKE_ARGS (the override); read_round_measure reports `lease_refusals` and `lease_left_mean_ms`.

- Detent:538a3b47: USAGE:203 and both site copies, the authority reference, namespace-s8, the failover discovery bound and the design status/answer gate per D191.

Jobs: 261208-022452-f4d48b, Detent main (fb44f6b1) suite with consensus at 83cb64e: what breaks between 00207af and consensus main, for the lead's pin decision. 261208-023704-31c6eb, probe: this branch built with consensus 83cb64e, test_relay_read_round and test_relay_service (no criterion; the round's evidence waits for the pin).


### Lease design fix round 2 (session 7, review CHANGES at Detent:23ea40b8)

Design at Detent:ca82c984 (fix) and Detent:1e77b4cc (model's `--as-reviewed` exit). Model now in the repository: docs/design/voter-read-freshness-model/lease_model.py, rows timing, L1-L4, L6, R1-R3 (`lease_model.py ROW`; exit 1 on any fixed-rule violation or an old rule that does not violate). Light jobs at Detent:1e77b4cc, 400,000 trials (event-sampled rows 4,000; L2 and L4-Gone exhaustive). Smoke at 20,000 locally: PASS, numbers below.

| Finding | Fix (design "Lease") | Row: old / fixed (20k smoke) | Job | Reviewed rule caught (`--as-reviewed`) |
|---|---|---|---|---|
| R1 | a lone voter is leased once `reads_at_commit()` holds: at once with its NoOp deferred, else once the NoOp commits (Leader; Cases) | lone voter elected with commit below last, acknowledged i in (commit, last]: 3,841 / 0; deferred lone voter refusals 0 | 261207-111628-4162c6 | 261207-111704-edd554 |
| R2 | Void records only while `reads_at_commit()` holds; an abort with no TimeoutNow left goes to Unconfirmed while it is false, else Lapsed (leader table, Void row) | transfer before the NoOp commits, target cut off, abort: 88 / 0; leased instants after the abort 85,794 / 88,610 (the fixed rule leases) | 261207-111633-4545d1 | 261207-111708-0a2b77 |
| R3 | TimeoutNow once the leader's clock passes `s_g + E - d`, `s_g` the newest `s_q` granted (item 7, Safety 5, table, Cases); k stays dropped | wait-UL 94 (min margin -16.7 ms), wait-lF 2 (-18.0) / wait-E-d 0 (min 3.8 ms); k+wait-UL 0 (3.7 ms, alternative); last grant's s_q instead of the newest 1,438 (-270 ms, reported) | 261207-111637-203f11 | 261207-111713-01ea54 |
| L1 | (round 1) multi-voter row only; the lone row moved to R1 | 2,038 / 0 | 261207-111642-f30cf6 | |
| L2 | (round 1) | 14 / 0 | 261207-111645-06929c | |
| L3 | (round 1) fixed row now computes the leases held at the target's win and the leader's lease after the abort (no `return 0`) | old liveness 13,717; naive 248; no-wait 1,363 / 0 | 261207-111649-5105f6 | |
| L4 | (round 1) reopen row now credits the late answer through the rule's key, (token) or (start, token) | Gone 76 / 0; reopen 9,823 / 0 | 261207-111653-adb9c0 | |
| L6 | (round 1) | 76,249 / 0 | 261207-111657-bcf79f | |
| timing | U_F = a + remaining - d | four mutants caught; design 0, min margin 2.241 ms, staleness 986.9 ms | 261207-111701-777a4f | |

R3's choice: (a), the leader's wait. Both are safe in the model (wait-E-d 3.8 ms, k+wait-UL 3.7 ms min margin). (a) is one rule at one rare event that uses Safety 2's bound, the same instant the guard already rests on; (b) rescales every grant at every follower and shortens every follower lease by 19 ms to save 20 ms on a transfer Detent never makes.

Fails-without at Detent:23ea40b8: not expressible there, since the model was not in the repository at that commit (it was home scratch), so a run there fails on a missing file and proves nothing. `--fails-without` also needs a `--for` criterion, and A1 is a [decision]. So each R row's reviewed rule runs at the fixed commit instead: in each row's "old" case, and in the `--as-reviewed` jobs above, which swap it into the fixed rule's place and pass only when the row catches it (ruling 13's pattern: the mutant at the fixed commit).

N-a: the rows that decided by construction are gone: the lone-voter row is R1 (held computed from `reads_at_commit()`), L3 fixed and L4 reopen fixed compute their oracle. Every row still checks rules on small scenarios, not Raft; the consensus simulation carries them. Nits folded in: N-b (staircase, sorted entries, binary search), N-c (ring >= `Flow::pipeline` + 2, larger pipeline invalid with `lease_drift`), N-d (guard at every member, learners included), N-e (entering leadership; Leading entered on a win or reopen), N-f (`l_F` and its 986 ms real figure).


### Lease design fix round 1 (session 6, review CHANGES at Detent:444fc1a0)

Review: home .campaign/detent/reviews/voter-read-freshness-design-lease.md. Design text at Detent:23ea40b8 ("Lease"). Model: home .scratch/detent/voter-read-freshness/lease_model.py, the reviewer's timing model (job 261207-094339-6e912c) plus one rule model per blocking finding; each row runs the reviewed rule ("old", must violate) and the fixed rule (must hold); exit 0 when every row does. Light jobs, 400,000 trials (event-sampled rows 4,000; L2 and L4-Gone exhaustive). Smoke run at 20,000 locally: PASS, every row as below.

| Finding | Fix (design "Lease") | Model row: old / fixed (20k smoke) | Job |
|---|---|---|---|
| L1 | the leader records (rpc, s, C) only for appends sent while `reads_at_commit()` holds; a lone voter counts its own now from its election, NoOp deferred or not | stale-commit anchor 2,192 / 0; lone lazy voter refusals 30,360 / 0 | 261207-100436-7602ce |
| L2 | the leader's own now counts only while it votes in the membership in force (as advance_commit); a membership change recomputes s_q (N6) | exhaustive n <= 6, adjacent memberships, grants under the old one kept: 14 / 0 | 261207-100438-1e6392 |
| L3 | Void from the transfer's start; an abort before any TimeoutNow left ends Void; an abort after one left steps the leader down, ending Void with its term; TimeoutNow still waits for granted U_F | Void absorbing (liveness) 13,615; naive exit (safety) 6,528; no wait for grants 1,360; fixed 0 | 261207-100440-b9aef6 |
| L4 | vote guard (item 5): refuses while leading and election_min after the newest leader frame, Start/reopen, or last instant as leader; Gone/LeaderGone drop leader and lease, keep the guard; rpc = (start, token) (item 6) | Gone/LeaderGone exhaustive n 3-5: 76 / 0; reopen token-alone 9,820 / 0 | 261207-100442-ad74e3 |
| L6 | drop an entry only when another dominates it (index <= and U_F >=) | lookups differing from a keep-all reference: 76,249 / 0 | 261207-100444-f28e2e |
| timing (N2) | follower U_F = a + remaining - d (no k); l_F 976.2 ms | design 0 violations, min margin 2.24 ms, max real staleness 986.9 ms; k-kept reported; four mutants caught | 261207-100434-1fe3f2 |

L4's class (every transition that lets a member counted in an s_q vote early), each in the design's guard table: Start without reopen, Gone, LeaderGone, leaving leadership (CheckQuorum, higher term, D4, the L3 step-down, fence), reopen (guard and rpc identity), a frame at a stale Tick (item 4), a transferred vote (item 7). Leaving leadership is beyond the review's list: `follower(0)` sets leader_ 0, so today a stepped-down leader votes at once; the rule covers it with no case of its own.

Non-blocking, each folded in: N1 option (a), Guarantee 1 stated as buying linearizable leader answers (writes complete out of the apply path, node.cc); N2 k dropped, mutant removed from the owed list and the model; N3 the Core steps every input at max(now, its time), Tick included; N4 real-time bound 988 ms at both roles; N5 Guarantee in acknowledged writes; N6 membership-change column, recompute (no max kept: see ruling 24); N7 macOS CLOCK_MONOTONIC_RAW; N8 one parked-Next deadline per member; N9 status line lists every round section, new "D1, D9 and discovery", `read_failure` stays for v1; N10 stated (Unconfirmed leader refuses `source_not_leader` for 100-200 ms after an election).

L5 not decided (the owner's): the design states follower answers as bounded-stale and says the quest's Outcome, A2 and USAGE:203 still promise linearizable ones. USAGE, the criteria and the Decisions row are the lead's.


### Lease design (session 5, D189)

D189 (owner) replaces the round per read with a read lease. Design delta: docs/design/voter-read-freshness.md "Lease" (Guarantee, Where it lives, Clocks, Leader, Follower, Safety, Lifecycle, Cases, What is removed, Cost, Tests owed, Limits). Status line and "Alternatives considered" updated; the round's sections stay as the record.


- Where: consensus grants, tracks and computes the lease (it owns appends, the vote guard, elections/transfers and the Core clock); the service calls `lease_until(applied)` after composing each answer and compares with a fresh `lease_clock()` reading. Leader lease from the quorum's newest answered append send time `s_q`; follower lease anchored at the follower's own answer send `a`, echoed by the leader's grant, so queued grants after a stop extend nothing.

- Safety, E = election_min 1,000 ms, rho 1%, d 2 ms: l_L = (E - d)(1 - rho)/(1 + rho) = 978.2 ms, l_F = l_L x k - d = 956.9 ms; 978.2 + 19.8 (drift) + 2 (rounding) = 1,000.

- Consensus holes the lease needs closed, found reading consensus:00207afb core.h/worker.h and Detent's owner loop: (a) a frame is stepped at `peers->admit()` with the previous pass's Tick (worker.h submit_retained steps at once), so after an owner stall leader_contact_ predates the frame and the guard ends early; (b) a restarted voter has no guard (`heard_from_leader` needs leader_ != 0) and grants a vote at once; (c) a transferred vote bypasses the guard; (d) `LeaderGone` clears the guard (quiesce only; Detent runs quiesce off, no LeaderGone, no transfers). All four go to the proposed consensus quest below.

- Semantics for the owner: follower (and leader) answers are bounded-stale by < l, not linearizable; v1 sessions, /v2/read and results keep the leader's ReadIndex. A2's "never ... moved past" holds from l after the cut. Recorded in design "Guarantee" and "Limits".

- Clock: Linux steady_clock (CLOCK_MONOTONIC) stops in suspend; the design names CLOCK_BOOTTIME on Linux and CLOCK_MONOTONIC on macOS (clock_gettime(3): increments while asleep).

- The round's gather jobs aa0223 and fc4023 were cancelled as superseded (the lead); 3a9bcb and 2841bf finished and stand as the round's record, not read further (the round is removed).


### Fix round 1 and 2 (the round, superseded by D189)

Fix round 1 for the correctness review (CHANGES at Detent:00ab3789, .campaign/detent/reviews/voter-read-freshness-correctness.md). Main merged (Detent:92d6c33e). Code Detent:5f6673f4 (fixes, test_relay_read_round), Detent:9977d062 (mutants, F2, docs), Detent:c486377e (reference page).

Findings:

- F1 (an idle request waited ~94 ms for its round): the owner now yields while Node holds frames or completions it has not taken (`Node::output_pending`), so a round submitted at the end of a pass leaves in the next pass, and a completion made inside the read (single voter, no leader known) answers there. Class: every Node call after the pass's network flush (the round's `read`, `propose_prepared`, administrative proposals, the v1 session `read`); one sleep condition covers all. Tests: test_relay_read_round idle phases (follower, leader, single voter; p50 <= 20 ms; locally 1.2-3.0 ms, 50 ms under the mutant). Mutant round-output-untaken.

- F2 (the measure never opened generation 1): `run.write("/v2/open", ...)` before churn. A3 rerun: main x2, branch x2, strict.

- F3 (the session gate had no fails-without): mutant session-gate-skipped, killed by test_relay_read_round's cut-off phase (an Open at a voter cut off before it misses its leader answers 200 at once under the mutant, 503 source_not_leader with the gate).

- N1 (1 ms polling behind a round in flight): `waiting` is transient only while no round flies. Test: test_relay_read_round "behind" (owner passes in 0.5 s <= 50; locally 3-6, 408 under the mutant). Mutant behind-polled.

Other failures at Detent:94fdadb8:

- test_authority_frames_service "invariant at 389" (native and every CI leg): F1. A single voter with seal_after 1 s: each round waited for an unrelated wake, so the test's loop of nexts outlived the idle seal and the answers moved. Passes locally at Detent:5f6673f4. Main run: job below.

- test_relay_cut-off "204 after 29 s" (native and every CI leg): this quest's. It dropped main's `serving()` refusal for a parked Next, so a next parked at a cut-off follower held to its wait_ms. Restored for confirmed Nexts (ruling 11). Mutant parked-next-unrefused. Main run: job below.

- A2 soak 827172, 8 of 20 failed: each was soak.py's 240 s timeout (exit 124), not an assertion; every relay sync paid F1 twice. Rerun at the fix; main soak below for comparison.

- CI Docs: check_docs reports the exceptions `source-only error admission_full` and `source_not_leader` stale, because the branch's reference page documents both. The lead deleted both lines at Detent:580e2896 and added the file to the set.

Fix round 1 jobs, read whole (session 3, head Detent:580e2896, the lead's docs_exceptions commit):

- Passed: native 261207-010710-b0ca96, pins 711f84; A2 x20 261207-010944-5129ca (0 of 20 failed); test_relay_read_round x12 261207-011002-625f51; forced probe 261207-011016-0d5429 (8 of 8, agents converged in 3.3-4.9 s, out/converged.log); partition x50 261207-011018-e9e2af, TSan 25+25 261207-011021-c1f02e 261207-011023-a92559.
- Mutants killed, each by its own assertion: confirmation-skipped 7f0eed ("every attempt was void"), late-joins-round b6d357, round-output-untaken a9ff71 (follower layouts p50 96.6 ms), behind-polled 006d19 (407 passes), session-gate-skipped 5033c3 (cut-off Open 200), parked-next-unrefused b69a2d (204 after 29 s).
- A5 failover x50 261207-011026-61a31e, TSan 25+25 261207-011028-826e89 261207-011031-6960e8: 0 failed each.
- M1 (blocking, A3). The strict measures (main 261207-011006-adaf81 261207-011011-f8adf4, branch 261207-011008-92b789 261207-011013-9e21d2) exit 0 but show the gate exceeded:
  - Leader CPU (gate: at most 10% above main). 333 Opens/s at the leader: main 4.42/4.87 s, branch 5.60/5.96 s (+22 to +27%). 333 Opens/s at a follower: the leader spends 2.90/2.93 s, main 0.07/0.12 s; the other follower 1.22 s vs 0.07 s; the target 6.2 s vs 4.1/4.6 s. Rounds carry 1.12 tasks each at 333/s (5,920 rounds for 6,660 Opens), so each Open pays a whole round: about 440 us of leader CPU.
  - Follower Open p99 15.0/14.9 ms vs main 10.6/11.6 ms (+3.3 to +4.4 ms, inside the 5 ms gate). Rounds per pass 0.12-0.19 (gate 1).
  - Follower Next under writes collapses: p50 121/124 s from the schedule, 834/844 rounds for 3,332 Nexts. Local probe (.scratch/detent/vrf-r2/next_probe.py, load 16-25): at 20 Nexts/s from 4 threads, quiet p50 8-10 ms, with a write every 50 ms p50 5.7-11 s from the schedule, about 2 Nexts per round and one round per ~330 ms; writes alone took p50 345 ms there. A Next's round lasts about one write: while the Core persists, the Worker refuses the Read, a probe waits for the data flights in flight (core.h admit_read, `peer.flights.empty()`), and the follower then applies. 16 threads with one Next each then serve ~50 Nexts/s against a schedule of 333, and the queue grows without bound. Not yet A/B'd against main's write latency: the jobs below report it.
  - The measure was also wrong: the Next phase's 16 threads opened 4 sessions each at once, past `per_principal_controls` (8), and died on `503 admission_full` (main 2-4 threads, branch 8), so each side measured a different load; and the writer's values repeated, so a later phase's writer died on `no_change`. Fixed at Detent:d0076797 (setup retries a full admission, values are new, service time and write latency reported).

### Fix round 2 (G1, design-delta review CHANGES at Detent:5a350d49, home .campaign/detent/reviews/voter-read-freshness-design-gather.md)

- Built the gather as the reviewed table describes (Detent:8cab1510): `fresh.since`, Due by role (`leader_gather`, `follower_gather`, `gather_tasks` 64, service_runtime.cc constants), the sleep deadline bounds every owner sleep (N3). Placeholder values leader 5 ms, follower 1 ms until the fit.
- Test: test_relay_read_round idle samples each take at least the role's gather (kills gather-skipped at the leader) and p50 <= 20 ms (kills gather-deadline-dropped: the idle task waits for the 250 ms health tick); "gathered" phase: 200 Opens/s open-loop at the leader carry >= 1.5 tasks per round (2.0 expected at 5 ms, ~1.1 ungathered).
- G1 cost fit, strict, measure at Detent:d0076797's script: main band 261207-052303-329328 261207-052332-77dd1a 261207-055231-242388 261207-055233-3413a0 (543cc8eb, x4); branch gather 0 261207-052319-f7fded 261207-052348-fc3831 (Detent:d0076797, the code without the gather: kept as the gather-0 points); leader gather 50 ms 261207-055242-596334 261207-055244-4ca27c (Detent:8cab1510 + .scratch/vrf/leader-gather-50ms.patch, built by .scratch/vrf/measure-variant-build.sh). Fit from the leader-served open phase: delta(g) = branch leader CPU - main mean = rounds(g) x c_round + tasks x c_task.
- The host's 04:50-05:36 runaway: the four queued A/B jobs never began then; all kept (they fit the plan).
- Local (quiet light, loaded host): test_relay_read_round passes at Detent:8cab1510; idle leader p50 7.5 ms (min 6.9, >= 5 ms gather), follower p50 4.7-5.3 ms, gathered 1.68 tasks per round at 200/s (threshold 1.5: revisit once the value is chosen).
- The slot serializes the quest's jobs: the fix-round-1 root-cause probes 261207-011039-5d96c6 and 261207-011041-47a113 (no criterion; their causes are settled, F1 and ruling 11) run ahead of the strict fit. Cancelling them was refused to me by the permission system: lead, cancel them if you want the fit sooner.
- G1 fit read whole (session 4; fit `.scratch/detent/vrf-gather/fit.py`, output `fit-g0-g50.out`). Every job exit 0.
  - Main band, leader-served leader CPU per 20 s: 4.98, 5.25, 5.36, 5.02 s (mean 5.152, spread 7.4%, +10% = 5.668 s); 774 us per Open at the leader, 799 us across the cluster. Follower-served: cluster 619-850 us per Open (mean 751), serving follower 718, Open p99 10.75-11.83 ms (mean 11.46, gate 16.46).
  - Gather 0 (Detent:d0076797): leader 6.52/6.59 s (+26.5/+27.9%), 5,891/5,871 rounds, 1.13 tasks per round; each follower 1.45-1.48 s acking the probes (main 0.08).
  - Leader gather 50 ms: INVALID as a fit point. Leader-served Opens 2,936/2,939 200 and 3,724/3,721 503, leader 7.34/7.30 s, p99 344/331 ms. 333/s x ~55 ms holds ~17 Opens at once from the measure's one principal against `per_principal_controls` 8 (subscription_admission.hh:9); the body is not recorded, the arithmetic is the inference. The fit over g0 and g50 gives c_round -3,500 us, c_task 3,301 us: nonsense, discarded. So no c_round/c_task yet.
  - Follower-served (these runs' follower gather: 0 at d0076797, 1 ms at 8cab1510), per member: leader 481/494 us per round at 0, 521/505 at 1 ms; other follower 196/206, 205/201 us per round; serving follower 962/949 and 956/943 us per Open (main 718): +230 per Open, flat while rounds fell 17% (6,104 to 5,052), so per task. Cluster 1,631/1,602 (gather 0), 1,529/1,517 (1 ms): +90 to +104% of main's leader-served 799. Open p99 9.96/14.53 (0), 15.92/15.76 (1 ms: +4.3/+4.5 over main's mean).
  - D187(2) arithmetic: the gate is 879 us per Open (1.1 x 799; 851 if read as main's leader-only 774). Main's follower path is 751, leaving the rounds 128 us per Open; at ~700 us per round (leader + other follower, the serving follower's own round share not counted) that needs >= 5.5 tasks per round, a follower gather of ~13 ms at 333/s, against a p99 already +4.4 ms at 1 ms. And the serving follower's per-task excess alone gives 751 + 230 = 981 us (891 against main's highest serving-follower run, 812), past 879 at any gather. So no follower gather meets D187(2) and the p99 gate together: stopped, Blocked on 1.
  - Leader-served fit, queued (strict, 10 min each, head Detent:3f6f96dd): leader gather 5 ms (the head's value) 261207-083859-3a9bcb 261207-083902-2841bf; 10 ms (`.scratch/detent/vrf-gather/leader-gather-10ms.patch`) 261207-083904-aa0223 261207-083907-fc4023. Both hold <= 5 Opens at once. Read with `fit.py --main <band> --point "0(0)=f7fded,fc3831" "5(1)=3a9bcb,2841bf" "10(1)=aa0223,fc4023"`.
  - Design "Gather" now carries the cost model, the band, the invalid 50 ms point and the D187(2) arithmetic.
- After the fit (once the owner rules on Blocked 1): set leader_gather (and GATHER_MS, GATHERED in the test), write the cost model with c_round and c_task into "Gather", State ready for review, push, then A3 after x2 strict at the head, mutants gather-skipped and gather-deadline-dropped (fails-without, test_relay_read_round), A2/A5 reruns and verify.


### Proposed consensus quest (for the lead to create)

consensus-read-lease (Kronuz/consensus, high risk; created by the lead, msg-4; this is the fixed design for it). Outcome: with `Timing::lease_drift` set, a member holds a read lease that ends before any leader of a later term can be elected, under clock rates within the drift bound, over state that holds every write acknowledged before its anchor: the leader's from the newest appends a quorum of the membership in force answered, among those sent while `reads_at_commit()` held; a follower's from the leader's grant anchored at the follower's own answer; `Core::lease_until(applied)` answers it. With `lease_drift` 0 nothing changes. Design: Detent docs/design/voter-read-freshness.md "Lease" at Detent:1e77b4cc (Where it lives 1-7, Leader, Follower, Safety 1-5, the leader, follower and vote-guard tables); model docs/design/voter-read-freshness-model/lease_model.py.

Changes, each only with `lease_drift` set:
1. Grant on every AppendRequest `lease{echo, remaining, index}`; rpc identity `(start, token)` in the leader's records, the answers it counts, the follower's ring and the echo (reopen restarts the token counter).
2. Leader: records `(rpc, s, C)` only for appends sent while `reads_at_commit()` holds, in every state, Void included (L1, R2); s_q is the q-th newest of its own now, counted only while it votes in the membership in force (as advance_commit, L2), and each other voter's newest answered recorded s; recomputed on a membership change (N6); a lone voter's s_q is its own now, leased only once `reads_at_commit()` holds: at once with its NoOp deferred (commit equals last), else once the NoOp commits (R1).
3. Follower: ring of at least `Flow::pipeline` + 2 answers (16 by default; `lease_drift` with a larger pipeline is invalid) per (term, leader); entry `(index, U_F = a + remaining - d)` (no k, N2); an entry is dropped when it expires or another dominates it (index <= and U_F >=, L6); entries kept sorted by index, lookup by binary search.
4. Clock: every input steps at `max(now, its time)`: frames at `Receive::at` (peers.h stamps it), Ticks at `max(now, tick.now)` instead of dropping one earlier than now (N3).
5. Vote guard: refuses pre-votes and untransferred votes while leading and for election_min after the newest of a current leader's frame stepped, Start (reopen included) and its last instant as leader; Gone and LeaderGone drop the leader and the follower's lease but not the guard (L4); heard_from_leader no longer needs a known leader.
6. Transfers: Void from the start, grants 0; a TimeoutNow (a witness hand-off included) leaves only once the leader's clock passes `s_g + E - d`, `s_g` the newest s_q it granted with, at once if none (R3); an abort before any TimeoutNow left returns to Unconfirmed while `reads_at_commit()` is false, else Lapsed (R2); an abort after one left steps the leader down (L3).
7. `quiesce` with `lease_drift` is invalid.

File set: include/consensus/types.h (Timing::lease_drift, AppendRequest::lease, AppendResponse rpc start, Receive::at), include/consensus/core.h (records, s_q, grant, ring, entries, lease_until, guard, Tick and frames at max(now, t), transfer Void and abort), include/consensus/worker.h and driver.h (pass-through), include/consensus/transport/codec.h (grant, start), include/consensus/transport/peers.h (Receive::at), test/read_lease_test.cc, test/simulation (clock rates and oracle), docs/mechanisms/read-lease.md.

Criteria: A1 [decision] the three lifecycle tables pass a design review. A2 the simulation with per-node clock rates within +-1% and an oracle failing any lease held at a real time after a later-term leader's election and any answer at A missing a write acknowledged before its anchor, over stalls, restarts, partitions, membership changes (the leader removing itself included), transfers (aborted ones included), Gone/LeaderGone reaching part of a quorum, and reopens, N seeds; consensus_simulation and liveness unchanged with lease_drift 0. The simulation draws the leader's clock +1% and a follower's -1% with zero-delay TimeoutNow and votes among its cases (R3). Mutants, each killed by its own check: anchor at grant arrival; start guard dropped; frame stepped at a stale Tick; TimeoutNow at the last granted U_L instead of s_g + E - d (R3); a lone voter leased from its election (R1); Void recording appends sent before reads_at_commit (R2); appends sent before reads_at_commit counted (L1); leader counted outside the membership in force (L2); aborted transfer ends Void and keeps leading (L3); Gone clears the guard (L4); answers matched by token alone across a reopen (L4); undominated entry dropped (L6). A3 one test per lifecycle transition: grant from another leader/term/unknown echo ignored; entries dropped on term/leader/role change; dominated dropped, undominated kept; new leader whose commit trails an acknowledged entry grants nothing below it; lone voter leased with NoOp deferred; lone voter elected with commit below last answers lease_until 0 until its NoOp commits (R1); a new leader asked to transfer before its NoOp commits, target cut off, abort: no lease until an append sent after reads_at_commit is answered (R2); abort before TimeoutNow resumes reads within l_L plus a heartbeat, abort after steps down; frames stamped after the pass's Tick still heartbeat. A4 cost: no message added, the grant's bytes per append stated.

Withdrawn: consensus-read-probe-beside-flights (proposed in session 3 for the round's follower reads under writes): the lease removes the probe from the read path.


## Evidence rows replaced in session 11 (round 6)

| A2 | pending at Detent:3df99f70: 261215-170509-8eade6, 261215-170715-104227; fails-without 261215-170717-7bf7cb, 261215-170719-6f1456. Before: at code Detent:9977d062 (reruns at the head pending M1): 261207-010944-5129ca (20 of 20); fails-without 261207-010947-7f0eed, 261207-010949-b6d357 |
| A3 | pending at Detent:3df99f70: band 261215-170723-a1e72b 261215-170735-624976, branch 261215-170725-a6bc75 261215-170737-5ae0e3; F1 fails-without 261215-170721-a787aa. Before: pending at the lease: main band 261209-074003-e500e9 261209-074004-6422d5 261209-074005-6f80e7 261209-074005-7ba5fd; branch after the behind fix. The round's record: not met. Main band 261207-052303-329328 261207-052332-77dd1a 261207-055231-242388 261207-055233-3413a0 (leader 5.152 s mean, +10% 5.668 s; leader-served cluster 799 us/Open). Gather 0: 261207-052319-f7fded 261207-052348-fc3831 (leader +27%; follower-served cluster 1,602-1,631 us/Open vs D187(2)'s 879). Follower gather 1 ms: 261207-055242-596334 261207-055244-4ca27c (follower-served 1,517-1,529; their 50 ms leader point invalid, 56% 503). Leader fit at 5 ms 261207-083859-3a9bcb 261207-083902-2841bf (finished, the round's record); 10 ms aa0223/fc4023 cancelled as superseded (D189). The lease re-measures A3 from scratch. Earlier M1: 261207-011006-adaf81 261207-011011-f8adf4 261207-011008-92b789 261207-011013-9e21d2 |
| A5 | pending at Detent:3df99f70: 261215-170509-4ce62e; 261215-170509-41bf3a, 261215-170509-58965d, 261215-170510-81a073; 261215-170510-4539de, 261215-170510-2fdeb9, 261215-170511-6ff2aa. Before: at code Detent:9977d062 (reruns at the head pending M1): 261207-011016-0d5429 (8 of 8, 3.3-4.9 s); 261207-011018-e9e2af, 261207-011021-c1f02e, 261207-011023-a92559; 261207-011026-61a31e, 261207-011028-826e89, 261207-011031-6960e8; fails-without 261207-010957-5033c3 |
### Consensus 047bffa and the correctness findings (session 10)


- msg-7 (D212 option 1): consensus-append-answer-overlap landed (consensus:d6c8a9f); main pins consensus 047bffa. Main merged (Detent:f03f62cf, no conflicts); cmake/dependencies.json pins consensus 047bffa38e6e.

- Probe 261209-065047-792454 was read whole in session 9 (68 of 69, the behind phase); its cause is the consensus fix above, so the probe reruns at the head, not a code change here.

- Correctness review (Detent:00ab3789, the round's code; CHANGES) under the lease:
  - F1 (blocking). Class, one line: an answer or frame an owner pass makes after its network flush is taken before the owner sleeps. Sites: (1) v2 Open, Next, layouts, files: now answered in the pass by the lease check, no Node call (test: test_relay_read_lease idle at follower, leader, single voter, p50 <= 20 ms); (2) `/v2/read` and `/v2/result`, the leader's ReadIndex (`node.read`, service_runtime.cc:2232): new idle `/v2/read` samples at the leader and single voter, Detent:a66897e6; (3) v1 session reads (`node.read`, service_runtime.cc:1647): the same sleep condition, no v1 session client in the Python harness, so no value test of its own (open, for the lead); (4) proposals after the flush (`propose_prepared`, administrative): a write waits on a persist, so no latency bound separates a missed wake; covered by the same condition. Fix: `Node::output_pending` in the sleep condition (kept from fix round 1). Fails-without: mutant output-untaken (drops it), test_relay_read_lease.
  - F2 (blocking). Class: a measure opens generation 1 before writing. Sites: read_lease_measure.py:310, test_relay_read_lease.py (group, single), test_relay_service main: each writes `/v2/open` before `churn`. Confirmed by the A3 measures passing (each exits nonzero on any setup failure).
  - F3, N1 (nits): the round is gone. The session gate is the lease check before `open()`, killed by lease-unchecked (cut-off Open 200); no task waits behind a round, so no 1 ms poll (parked Nexts wake at the lease end, parked-next-unleased).

- Design acceptance was voided because a criterion changed (brief); noted for the lead, nothing done here.

- Jobs at Detent:3df99f70 (code Detent:a66897e6): probe 261215-170557-2151af (build, test_relay_read_lease, service, cut-off, authority_*); verify native 261215-170559-9c032f, pins 261215-170600-96b530.
  - A2: test_relay_service x20 261215-170509-8eade6; test_relay_read_lease x12 261215-170715-104227; fails-without lease-unchecked 261215-170717-7bf7cb, parked-next-unleased 261215-170719-6f1456.
  - F1 (A3): fails-without output-untaken 261215-170721-a787aa (test_relay_read_lease).
  - A3 (strict, frozen instrument .scratch/vrf-lease/detent_relay): main band at 31f7b934 261215-170723-a1e72b 261215-170735-624976; branch 261215-170725-a6bc75 261215-170737-5ae0e3. The c9ec738b band (e500e9 6422d5 6f80e7 7ba5fd, consensus 1c52e44) stays a second reference.
  - A5: forced probe 261215-170509-4ce62e; partition x50 261215-170509-41bf3a, TSan 261215-170509-58965d 261215-170510-81a073; failover x50 261215-170510-4539de, TSan 261215-170510-2fdeb9 261215-170511-6ff2aa.
  - Misfired and cancelled: measures 5b11de b33732 f02eac cc3493 (a bad `--run` argument); 9b0dc9 0be16b c3d3a1 9bf83b ff22aa caefac 1031ec b94e00 (submitted without the quest, at the home HEAD).

- `campaign journal --trim` moves the top Doing entries: new entries go at the bottom of Doing.


### Round 6 failures (session 11, code Detent:a05b4529)

Read whole (logs in .scratch/vrf-r6):

- A3 a1e72b 624976 (main band) and a6bc75 5ae0e3 (branch): harness bug, neither main nor the branch. The frozen instrument (.scratch/vrf-lease, Dec 9) writes `certificate_sha256`, which main's Detent:1871e721 (SPKI pins) removed; every voter refuses its config, health None, "elected no leader". Refrozen from the head as .scratch/vrf-lease2 (spki); band and branch resubmitted with it.

- test_relay_seal_stamp (native 9c032f): code, introduced by the lease. A lone voter commits a write before applying it; `lease_until(applied)` is 0 there while `lease_until(max)` lives (debug print: applied 17, until 0, until_max 8184, now 7207), so the parked Next refused 503. Local repro 8 of 8 at Detent:37f896c2, 3 of 3 pass at the fix. Fix Detent:a05b4529: a parked Next refuses at `lease_until(max)`, the sleep ends there; mutant parked-next-trailing (old check), killed by test_relay_seal_stamp.
  - Class: a lease check refuses a member whose apply trails its own lease's index as if the lease had ended. Sites: (1) parked Next lease end: fixed, test above; (2) a parked Next's idle/seal answer while trailing (`leased()` at its deadline): refuses; (3) export, (4) Open, (5) layouts/files: a request in the one-pass window refuses. (2)-(5) follow the design's "refuses at once": Blocked on 2.

- test_authority_multi_voter_persist (native 9c032f, probe 2151af): introduced by the lease, by consensus design, not a Detent bug. With `lease_drift` set, consensus's Worker holds a frame it cannot step during a persist (worker.h `hold`, read-lease.md "The lease step"), so Peers never retains one and `peer_retained_io_turns` never moves. Local: 3 of 3 fail at the head; with `lease_drift` unset, 3 of 3 pass; it passed at main's code (suite 261215-183638-d532a0, src identical to 31f7b934). The owner still sleeps (Worker `runnable()` needs `!waits()`), but the test cannot see it: Blocked on 1.

- test_authority_frames_service (native 9c032f): "invariant at 389", the known flake of quest frames-service-race (active); cited, not fixed.

- Probe 2151af: 70 of 71, the one failure is multi_voter_persist above.

- Jobs at Detent:efe739cc (code Detent:a05b4529): verify native 261215-210112-1c4e77 (expected to fail multi_voter_persist, Blocked 1; frames_service may flake), pins 261215-210112-f482a6 (done).
  - A2: parked-next-trailing fails-without 261215-210152-7bbfeb (test_relay_seal_stamp); parked-next-unleased (patch moved to the new line) 261215-210154-660f24 (test_relay_cut-off); test_relay_read_lease x12 261215-210156-dd59c5; test_relay_seal_stamp x8 261215-210158-f55b80. Kept at 3df99f70 (mutated code unchanged): lease-unchecked 261215-170717-7bf7cb, output-untaken 261215-170721-a787aa.
  - A3 (strict, instrument .scratch/vrf-lease2): main band at 31f7b934 261215-210159-3b1dac 261215-210200-d8e101; branch 261215-210115-b03e3b 261215-210121-59220e.
  - A5 at the fix: forced probe 261215-210229-8e0557; partition x50 261215-210231-d4daff, TSan 261215-210233-acf404 261215-210236-1d3cf9; failover x50 261215-210238-b1bad4, TSan 261215-210240-2ac434 261215-210243-31273a.
  - Attribution (no criterion): multi_voter_persist x3 at main 31f7b934 261215-210209-a943e2.
  - Cancelled: superseded 261215-170715-104227 261215-170719-6f1456; misfired without the quest (zsh kept `$Q` one word) cca6d0 74c7ed b92cf5 bf518a c4cae0 bf8821 b902e0 37344d 750391.


### Round 7: D221 wait state, D220 held turns (session 12)


- Main merged (Detent:5cc6f7e7, no conflicts; consensus pin still 047bffa).

- D221 (Blocked 2, option a), Detent:bf08f24f. Class, one line: a lease check that meets a member whose apply trails its live lease refuses as if the lease had ended. One wait state for every site: `lease_gate()` answers Leased, Trailing or Ended; `held_back(task)` sets `Task::trailing = applied` on Trailing and refuses on Ended; `still_trailing(task)` keeps it waiting while applied stands, refuses at the lease end, and lets it compose again once applied moves. `/v1/health` `lease_waits` counts the waits. Sites, each with its value test (test_relay_read_lease `trailing`, a lone voter under writes, each site asked until `lease_waits` moved and 20 answers, every answer the leased one) and its mutant:
  1. Parked Next at its lease end (a05b4529): killed by test_relay_seal_stamp, mutant parked-next-trailing (refreshed).
  2. Parked Next's idle/seal answer: `trailing` phase "idle next" (204 each), mutant trailing-idle-refused.
  3. A Next's frames (export): "frames next" (200 each), mutant trailing-frames-refused.
  4. Open: "open" (200 each), mutant trailing-open-refused.
  5. Layouts and files (one gate, `history_answer`; waiting tasks in `history_trailing`, answered again when applied moves, refused at the lease end or `outcome_unknown` at their deadline or the stop): "layouts" (200, a DTMIRR01 table each) and "file" (404 for an absent name, never 503), mutant trailing-history-refused.
  Sleep: a waiting frames task wakes at the application, its deadline or the lease end (not its poll deadline); a waiting history task bounds the owner's sleep by its deadline and the lease end.
  Docs: design "Answer gate" table (a column for the application, Trailing row waits), its paragraph; authority reference; namespace-s8.

- D220 (Blocked 1, option a), Detent:b06ea6f7: `retained_io_turns` counts a turn where Peers retains an input or `Worker::held()`; test_authority_multi_voter_persist unchanged. Builds only against consensus fbb69f5 (fix/worker-held, local, not yet pinned): every job until the lead's pin bump carries `--ref CONSENSUS=/Users/kronuz/code/Kronuz/consensus@fbb69f5` and a FetchContent override (.scratch/vrf-held/build.sh, its own tree .scratch/build-held; service_mutant.sh takes SERVICE_MUTANT_CMAKE_ARGS and SERVICE_MUTANT_BUILD).

- Mutants Detent:e48ed642: four trailing-*-refused; lease-unchecked, parked-next-trailing, parked-next-unleased regenerated for the gate (the old patches no longer applied). output-untaken applies unchanged (its job a787aa stands).

- Probe 261215-211504-54477e (no criterion, at Detent:4c33ba70, code e48ed642) passed, read whole: trailing phases open (1 wait in 375 asks, 0.97 s, all 200), layouts (1/125, all 200), file (1/225, all 404), idle next (1/50, all 204), frames next (1/670, all 200), `lease_waits` 5; read_lease, cut-off, seal_stamp, service passed; multi_voter_persist 3 of 3 (D220).

- A2 fails-without at Detent:0472eaa8 (consensus ref fbb69f5): lease-unchecked 261215-223411-24f027 (read_lease), parked-next-trailing 261215-223416-25e8f6 (seal_stamp), parked-next-unleased 261215-223420-17fe3e (cut-off), trailing-open-refused 261215-223425-4241f2, trailing-frames-refused 261215-223429-74cef3, trailing-idle-refused 261215-223433-1b3fca, trailing-history-refused 261215-223437-3273c8 (read_lease each).
  All seven read whole, each killed by its own site's check: lease-unchecked (stopped: the resumed follower answered 200 on queued frames), parked-next-trailing (seal_stamp "authority parked": seal None), parked-next-unleased (cut-off: parked Next refused after 29 s), trailing-open-refused (open 503 source_not_leader after 344 asks), trailing-frames-refused (frames next 503 after 146), trailing-idle-refused (idle next 503 after 49), trailing-history-refused (layouts 503 after 98).

- Pin merged at round 8 (consensus fbb69f5, which has `Worker::held()`); main since changes only campaign files (pin unchanged). Code is pushed at Detent:8317019e (code b049007e); its CI run 49782803839 is queued. Journal commits after it are not pushed, so that run is not cancelled.

- No superseded job is still queued: the quest's only unfinished job is the lead's D224 gate 261216-043246-56b3f1.


### Round 8: main merged at consensus fbb69f5 (session 13)


- Main merged, Detent:a7d00422 (no conflicts; main changed cmake/dependencies.json to consensus fbb69f5, test_frames_service, reader tests, campaign files; no src/ or tests/detent_relay change). No override left: every job builds at the pin; .scratch/vrf-held and the slot's build-held, build-mutant-held, build-consensus-main trees deleted.

- A3 main band 3b1dac/d8e101 stands: main's measured code changed only by consensus 047bffa..fbb69f5, which adds `Worker::held()` (an inline accessor main never calls), a doc line and a test.

- Mutants: the seven A2 fails-without at Detent:0472eaa8 (consensus fbb69f5) ran the same code the merge has; not resubmitted unless the brief names them.

- Finding, read whole: F1 fails-without 261215-170721-a787aa did not kill output-untaken ("MUTANT SURVIVED", test_relay_read_lease passed); the journal's "stands" was wrong. Cause, read from service_runtime.cc:2426-2475: every Node call after the flush leaves a waiter (`pending`, `read_count`, `preparing`), which makes the pass `transient`, so the owner sleeps 1 ms, not to its next deadline; dropping `output_pending` costs at most that 1 ms, under the test's 20 ms p50 bound (head: leader `/v2/read` p50 1.76 ms, probe 54477e). Probe 261216-003703-ec9dd6 measures it: idle samples at the head and at the mutant, paired x2. Ruling 49.

- Jobs at Detent:b6b56596 (code a7d00422): A2 service x20 261216-003626-17df08, read_lease x12 261216-003630-206d4e, seal_stamp x8 261216-003633-124af3; A3 branch (strict, vrf-lease2) 261216-003636-75cfa0 261216-003640-89213a; A5 forced probe 261216-003643-ae5e2f, partition x50 261216-003646-441a24, TSan 261216-003649-0d472d 261216-003653-ec205a, failover x50 261216-003656-57093f, TSan 261216-003659-314a93 261216-003702-1a3695; verify native 261216-003706-b749f3, pins 261216-003707-f1ef78; probe F1 261216-003703-ec9dd6.

- Superseded, for the lead (not cancelled here): 261215-210112-f482a6 (pins at efe739cc), 261215-210115-b03e3b (A3 branch at efe739cc), 261215-170509-8eade6 and the A5 seven at 3df99f70 (ran other code). Obsolete mutants of the deleted round (patches gone, ruling 38): 261207-010952-a9ff71 261207-010954-006d19 261207-010957-5033c3 261207-011000-b69a2d.


### Round 9: G1 (msg-10), output-untaken (msg-9) (session 14)



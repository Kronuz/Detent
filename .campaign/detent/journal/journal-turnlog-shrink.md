# journal-turnlog-shrink: journal

State: waiting on jobs 261226-053122-3bfb1f 261226-053123-ced823 261226-052639-06c322 261226-052642-0f59eb 261226-052645-e2f894 261226-052648-c62208 261226-052651-288d64 261226-052654-0d4cbf 261226-052657-2199f1 261226-052659-a1637f 261226-052702-f469b7 261226-052704-ef2b04
Quest: .campaign/detent/quests/journal-turnlog-shrink.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Code at journal:244359b (branch quest/detent/journal-turnlog-shrink; mutant commit f3a958a = head with turn_log.h at main, for fails-without): TurnLog::trim scales the stage vector and the spare map nodes by live-group share once groups halve from the sized-for peak (groups_); forward copies released when forwarding is idle; Host::commit frees each slot's orphans_ vector. Doc docs/mechanisms/turn-log-pools.md.
- msg-1 answered: journal:46c8322 trims Staged::bytes in TurnLog::trim (same halving event and share rule as the other pools; steady turns never reach it). Test bound: after every group left, retained bytes <= 4096 (the log's own state; no pool, byte buffer included, is held). Before numbers (peak 64: 17,440 B; peak 4,096: 1,150,360 B; head-before-msg-1: 3,544 / 265,552) are from the earlier local run; the A/B job numbers replace them below.
- Local runs (Release, scratch build): base steady_turns_allocate_nothing 0 allocations (8 and 64 groups, 198/186 non-rotating turns), head 0; pools_shrink_as_groups_leave retained after all groups leave: base 17,440 B (peak 64, 29,264 held at peak) and 1,150,360 B (peak 4,096; 1,904,072 at peak); head 3,544 B and 265,552 B. The 4,096 residual was the turn byte buffer; now trimmed (46c8322).

- Suite 261226-041603-b92379 failed: 15 SIGFPE ("Numerical") = real bug in 46c8322: trim divided by zero when groups_==0 && groups==0 (forget before any turn); fixed at journal:92398ec (guard), test forget_before_any_turn. Fresh-build checks of head vs main for the park_count heap slope (27.37 B/group): 261226-002958-c9c8d4 (head), 261226-003000-a46ed3 (main); slope cause unproven.

- Suite 261226-041603-b92379 failed: 15 SIGFPE (Numerical) = real bug in 46c8322: trim divided by zero when groups_==0 && groups==0 (forget before any turn); guard at journal:92398ec, test forget_before_any_turn. park_count heap slope 27.37 B/group at 46c8322 is unproven: fresh-build checks at head and main are head 261226-003050-5fb2b1, main 261226-003000-a46ed3.

- A3 per-group -2.0% (strict eb6363 vs b4b60e): bench per_group() (bench/turn_bench.cc) writes plain files and io.sync_files; it never touches TurnLog, trim, Host::commit or forwarding, so no code of this quest runs on that row. Interleaved exclusive A/B (5 pairs, main vs head, 64 groups, 20 s) queued: 261226-034257-9335a3; report mean, spread, p50/p99 per side from its log. Fresh-build head heap check 5fb2b1 still queued.

- A3 interleaved exclusive A/B 9335a3 (5 pairs, 64 groups): shared main 46.96 vs head 46.43 turns/s/core (-1.1%, ranges 43.4-48.2 vs 43.6-48.1), within noise; per-group +1.2%; shared p99 inconclusive (main 32.3 ms avg, 27.1-38.3; head 34.6 ms, 23.5-38.2).
- Suite f4e444 at e59d063: park_count slope 27.37 B/group = 273,704 B / 10,000 = the turn byte buffer the 192 busy 128 KiB turns size AFTER the parking; at main the first sample held a peak-sized buffer (pools never shrank), at head the pools are freed as groups park, so first is small. Not per-group cost. Fix journal:269885d: `last` sampled right after the parking loop (check unchanged, 1 B/group). No code fix to fail without; the same check at main passes either way. journal_turn_log timeout (120 s): A/B at main vs head 261226-041545-93df01.

- Resumed at 0269b18 (park_count prints). Cancelled superseded 7456b9, ec24d1, b92379 (at 269885d). Mutants (plumbing commits on the code repo, not in the worktree): mutant/journal-turnlog-shrink/park-leak a44b73c (Host::park leaks 16 B per parked group, for park_count) and mutant/journal-turnlog-shrink/pools-at-main 5e36d97 (head with turn_log.h at main, replaces f3a958a for A1). Evidence runs wait for the "ready for review" State at the final head (tool holds --for otherwise).
- park_count test/journal_reopen_test.cc is outside the quest's file set; the lead ruled the sample move (D152 proof below), so the edit stays there.

- Round at journal:8a865ee (mutants rebuilt on it: park-leak ec54557, pools-at-main aaa337e): A4 park_count plain 632a2b + mutant 3ab3cd (must show "FAIL: a parked group costs the host no heap"); A1/A2 plain f22782; A1 mutant 4d59da (done: FAIL x2, held 29,264 / 1,904,072 B, after leaving 17,440 / 1,150,360 B at main's pools); A2 at main's pools 48a20a (base 0); suite f9c3f6 (journal_turn_log is now journal_turn_log_<case>, per-case times in its log). `campaign verify` printed a converge notice (6 rounds): the lead rules.

- Design review CHANGES at 8a865ee: F1 fixed at journal:eb3274b (invariant: a leave trims its share whether or not a turn is in flight; `trim` returns while `staged_` is set and keeps groups_, so completed() trims what the leaves owe; sites where groups_ changes: only trim(), called from forget :98, evict :115, completed :272; sequences_ grows at recovery, advance :136, restore :148, completed, which never lower the count). F1 tests: leaves_during_a_turn (forget and evict during a turn vs after). F4: evict_trims_pools. F5: doc item 3 states the byte buffer's bound. F3: read e211ba/e8c1ad (reviewer's, at 8a865ee) when they end. Mutants on eb3274b: park-leak 6402d1c, pools-at-main d48745c, trim-in-flight de1efee (head minus the F1 line). Cancelled my superseded jobs at 8a865ee (632a2b 3ab3cd f22782 48a20a e49631 fb1a1a); f9c3f6 suite at 8a865ee passed 248/248 (per-case times: spare_ring_steady 64 s, reclamation 43 s, steady_turns_allocate_nothing 29 s, round_trip 12 s; all under 120).

- Round at eb3274b, jobs: A4 park_count plain 06c322, mutant park-leak 0f59eb; A1/A2 plain (pools, steady, evict, in-flight) e2f894; A1 fails-without pools-at-main c62208; F4 confirmation (evict_trims_pools at pools-at-main) 288d64; F1 confirmation (leaves_during_a_turn at trim-in-flight) 0d4cbf; A2 base 2199f1; A3 retained bytes head a1637f, main f469b7; suite ef2b04. F3: reviewer's e211ba vs e8c1ad.

- The reviewer's probes e211ba and 407dbe (at 8a865ee) were cancelled by the tool when I submitted at eb3274b (superseded; I did not cancel them by hand). Resubmitted the same commands at eb3274b: probes 3bfb1f (inflight, oscillate, forwarding, driver; baseline e8c1ad stays queued at aaa337e) and park_count at 40,000 groups ced823. Branch pushed at eb3274b.

## Next

1. Jobs for A1/A2/A4 and the strict turn_bench A/B (A3 latency) submitted; then fold in review.

## Decisions

- lead, 2026-12-26: park_count samples after parking, as the busy turns are not parked groups; same bound (1 B per group); mutant park-leak (job below) fails at the new point. Proof: plain run and mutant run of `journal_journal_test park_count` at the head; the plain log's "host heap ... after parking / after the first 128 KiB busy turn / after the 192 busy turns" line attributes the 273,704 B to the turn buffer.
- journal_turn_log timeout (not this quest's code): strict 93df01 (exclusive, 2 interleaved runs each): main 35.68 / 35.60 s, head 35.76 / 35.80 s wall, user 0.23-0.29 s: equal, and 99% of the time is full flushes (CPU 0.25 s). Earlier suites at main took 43-117 s for the same test (261216-e69bc8 117 s, 261213-9d6c8e 108 s), so it sat at the 120 s timeout before this quest. Fix at journal:8a865ee: one ctest entry per case (turn_seal/turn_bound precedent) plus journal_turn_log_cases, which checks CMakeLists' list against the test's table. No case or check dropped.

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
| A1 | 261226-010530-aac64a (test at head e59d063), 261225-235631-ebff6f (fails-without at f3a958a; its log has the before bytes) |
| A2 | 261226-010530-aac64a steady_turns_allocate_nothing (0 allocations; base 0 from the local run) |
| A3 | retained bytes in Doing; turn_bench strict A/B b4b60e (main) vs 261226-010531-eb6363 (head) |
| A4 | suite 261226-041603-b92379; sanitizers and CI: CI |
| A5 | landed earlier at journal:a2f10bf |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- Pools shrink at halving of live groups (sequences_.size()), by share: no per-turn work beyond one compare; evict counts as leaving (an evicted group stages nothing).
- Staged::bytes is trimmed with the other pools (lead msg-1).
- Host nodes_[slot] (8 B/slot) holds the stored shards, a live need, so it stays; orphans_[slot] is freed after each commit (a later split allocates again). No direct test: the vector is private; Host suites cover the path.
- A2 steady test excludes turns that rotate a segment (their own sets and maps; A5 covers spares_).

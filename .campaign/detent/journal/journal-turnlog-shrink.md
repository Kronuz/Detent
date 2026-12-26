# journal-turnlog-shrink: journal

State: waiting on jobs 261226-160433-1ff137 261226-160440-4d9628 261226-160446-a1a122 261226-160451-fe589e 261226-160457-d3ef46 261226-161133-ce91cb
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

- Round at eb3274b read (lead): suite ef2b04 passed; A1/A2 plain e2f894 passed (after leaving: -616 / -688 B at peaks 64 / 4,096; evict_trims_pools 6,088 / 425,344 B within bounds 14,336 / 659,456; leaves_during_a_turn forget -96/-112, evict 425,784/425,768); fails-without c62208, 288d64, 0d4cbf failed with their FAIL lines; A4 park_count 06c322 passed, park-leak 0f59eb failed; A2 base 2199f1 at pools-at-main: 0 allocations (8 and 64 groups); A3 head a1637f passed.
- Lead's question, the evict gap in probe 3bfb1f (inflight, 4,096-group peak, 4,095 leave): forget 1,016 B, evict 688,976 B, during or after the turn alike. It is the evicted groups' own state, not a pool. Numbers: evict - forget = 688,976 - 1,016 = 687,960 B at head, and 1,413,264 - 725,304 = 687,960 B at main (e8c1ad): the same at both, so trim frees the same 724,288 B of pools on both paths. 687,960 / 4,095 = 168 B per evicted group = one evicted_ map node (72 B, measured locally: libc++ node for map<uint64_t, Evicted>) + 3 Live (32 B each, static_assert turn_log.h:304) for the 3 live records each probe group wrote. By design: evict keeps the live record positions so retention keeps and forwards them and live() restores the group (turn_log.h:104-116, Evicted :336, restore :145-150); forget frees it (:94-96), which Host::park does once the table holds the group (close_into_table, host.h:480-503). Doc: docs/mechanisms/turn-log-pools.md (paragraph "An evicted group's own state is not a pool"). No code change, no own probe: the cross-check of main and head decides it.
- Other 3bfb1f cases: forwarding forwarded on no turn (as at e8c1ad), so F3 stays untested there (hunt.md). oscillate: 1 steady (128 KiB payload) + 1 transient group: 8 allocations, 133,568 B per join turn (main 4, 256 B); 64+64: 323 allocations, 161,792 B (main 256, 16,384 B); steady turns between match main (2 vs 1, 65 vs 64: the probe's own payload strings). That is F5's documented cost, once per k <-> 2k cycle, never on a steady turn. driver: 1,539,080 B after a 4,096 peak (main 2,264,072): F2, hunt.md.
- Head journal:11e3111: doc-only (turn-log-pools.md, the evicted-state paragraph); jobs at eb3274b carry (prose-only). Branch pushed at 11e3111; f469b7 and ced823 still queued.

- Fix round 1 (correctness review CHANGES at 11e3111: F7, F3; N2 folded in). Code journal:16dfff0 + test journal:7b33ef7. F3 (lead ruling, option 1): `trim()` shrinks copies_ by the same share rule as every pool; forward_slice no longer releases it on idle turns. N2: `trim() noexcept`, each shrink in its own try/catch(bad_alloc) keeping the old buffer; groups_ takes the new count anyway (a retry at a stale groups_ would re-shrink every completed()). Tests: pools_keep_their_share (F7), forwarding_starts_reuse_copies (F3), trim_is_best_effort (N2; test operator new gained fault_at). Mutant refs on the code repo: mutant/journal-turnlog-shrink/zero-only 60bc64f (F7), idle-release 197e9ac (F3: head plus the idle release), trim-throws 463fdb3 (N2). Rebuild them on the final head before fails-without.
- F7 class, invariant: after a halving each pool holds at most twice its live share (TurnLog::trim's share over live groups). Sites: the leave paths that reach trim, forget (:98), evict (:115), completed after leaves in flight (:272); the pools spare_.notes, spare_.bytes, copies_, next_nodes_, index_nodes_ (one `shrink`/`Nodes::trim` each, in trim only). Tests: pools_keep_their_share checks retained bytes per leave path (forget, evict, forget during a turn) at 1024/64/1 survivors of 4,096.
- F3 class, invariant: a turn at a stable group count allocates nothing main does not (no pool is released outside a halving). Sites: forward_slice's idle release (removed; forwarding_starts_reuse_copies: <= 2 per start = main, 0 on other non-rotating turns), trim and Nodes::trim (only at a halving; steady_turns_allocate_nothing and the same test's 0 elsewhere), Host::commit's orphans_ swap (host.h:584, :616: not on the turn path; orphans exist only after a commit that writes new shards, and a commit allocates its own vectors, so it is outside the class; N4, no test).

- Round at journal:7b33ef7 (mutants rebuilt on it: zero-only 3971275, idle-release a8544b2, trim-throws 38f51c1). Jobs: A1/A2 plain (7 pool cases, 3 new) df9449; F7 fails-without pools_keep_their_share at zero-only 71586d; F3 fails-without forwarding_starts_reuse_copies at idle-release 499f33; N2 fails-without trim_is_best_effort at trim-throws 861048; A3 retained bytes d96a16; suite 41c97a. Iteration jobs 2c19d0 (superseded by my commit) and 398afa (cancelled, replaced by df9449) did not run.

- Round at 7b33ef7 read: F3 fixed, starts allocate exactly main's counts (df9449: 16/8, 84/42, 8/4, 62/31; idle-release 499f33: 56, 318, 24, 186, FAIL x4). F7 df9449 forget 4096->1024/64/1: 475,520 / 41,952 / 1,904 B (bounds 955,280 / 63,472 / 6,608); evict 795,008 / 461,280 / 427,784 B (bounds 1,446,800 / 708,592 / 661,808); during a turn 475,520 / 29,472 / 1,296 B; zero-only 71586d: 9 of 9 FAIL (1,338,824 / 1,162,536 / 1,150,944 B forget). N2 861048 at trim-throws: 6 FAIL (3 trim allocations each in forget and completed). A3 d96a16 passed (-616 / -688 B). Suite 41c97a failed 1/253: my own new check "other non-rotating turns allocate nothing" (66 at retain 1, 64 hot), the same 66 at idle-release, so not this branch's; the zero target was wrong (as the reviewer found for survivors). Dropped it at journal:98038f6 (a check I added this round, never part of A2's evidence; the bounded starts check stays). Attribution: probe at pools-at-main 33361a5 (head with turn_log.h at main) runs the case and prints main's count. Mutants rebuilt on 98038f6.

- Round at journal:98038f6 (mutants: zero-only 0e54826, idle-release 2976feb, trim-throws b163795, pools-at-main 33361a5). Jobs: A1/A2 plain 38447f; F7 fails-without 404f34; F3 fails-without 9e1b33; N2 fails-without acb9da; A3 b24407; probe at main's turn_log.h 3b5a0d (attribution of the 66); suite bb4f88.

- Round at 98038f6 read whole: plain 38447f passed (0 FAIL; numbers as at 7b33ef7: F3 starts 16/84/8/62 = main's 3b5a0d exactly; the 66 on other non-rotating turns at retain 1, 64 hot is at main too, 3b5a0d, so it is N3's class, main's: for the lead's hunt list with N3). F7 fails-without 404f34: 9 FAIL; F3 9e1b33: 4 FAIL (56/318/24/186); N2 acb9da: 6 FAIL; A3 b24407 passed (-616 / -688 B); suite bb4f88 passed 253/253. Branch pushed at 98038f6.
- Confirm line for the lead: `campaign accept journal-turnlog-shrink correctness --confirm F7=261226-145237-bb4f88 F3=261226-145237-bb4f88` (fails-without F7=404f34, F3=9e1b33).

- Fix round 2 (CI 52009024842 at journal:98038f6: forwarding_starts_reuse_copies failed on every Linux row, libstdc++: 3 per start, 99 elsewhere at retain 1, 64 hot). Cause: a start opens the oldest segment's reader (reader(): readers_ node + File + `segment_name` string). The name is 22 chars: libc++'s small-string buffer holds 22, libstdc++'s 15, so the string is the third allocation. Reproduced locally with g++-16/libstdc++ at 98038f6 (261226-154928-ecb6b0: 24/126/12/93, 99 elsewhere = Linux CI exactly). Class (invariant: a turn that rotates nothing opens no file); sites: reader() on a forwarding start, on a forwarding continuation into a new oldest segment (the 66/99 "elsewhere"), and live() reading an old segment. Fix journal:3b94359: begin_segment keeps the filled segment's writer in readers_ (try_emplace; a reader live() opened stays), so no site opens a segment the log wrote; reclaim releases it as before. Only segments found at recovery open lazily. Probes at 3b94359: libstdc++ 261226-154929-e1414e and libc++ 261226-154930-c1fab6: 0 allocations at starts and 0 elsewhere, all four cases; spare_ring_steady constant (6464 / 6488 B), steady_turns 0. Test journal:32dd4f3 bounds both at 0 (tighter than main's 2/3 per start and 66/99). Mutant mutant/journal-turnlog-shrink/open-reader 8c0419f (head without the retention line).
- Round at journal:32dd4f3 (pushed; CI run 52015484751). Jobs: A1/A2 plain 1ff137; A2 fails-without at open-reader 8c0419f 4d9628 (must FAIL: 2 per start on libc++); A2 on libstdc++ (g++-16) a1a122; A3 fe589e; suite d3ef46; A4 park_count rerun ce91cb. Brief shows the converge item (6 rounds) from before this round; the lead assigned this round, so it ran. Earlier fails-without (404f34, 9e1b33, acb9da) are at 98038f6's mutants; the tool rules whether they still hold.

## Next

1. Read jobs 1ff137 4d9628 a1a122 fe589e d3ef46 and CI 52015484751 (Linux, FreeBSD) whole; fill Evidence; the lead confirms F7/F3 (line above).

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
| A1 | 261226-145206-38447f; fails without: 261226-145211-404f34 (F7, zero-only), 261226-145226-acb9da (N2, trim-throws), 261226-052648-c62208, 261226-052651-288d64, 261226-052654-0d4cbf |
| A2 | 261226-145206-38447f; fails without: 261226-145217-9e1b33 (F3, idle release); base at main's pools 261226-052657-2199f1, 261226-145234-3b5a0d (forwarding at main's turn_log.h) |
| A3 | 261226-145231-b24407; base 261226-052702-f469b7; latency 261226-034257-9335a3 (exclusive A/B, recorded by the lead) |
| A4 | 261226-145237-bb4f88, 261226-052639-06c322; fails without: 261226-052642-0f59eb; sanitizers and CI: CI on the pushed branch |
| A5 | 261226-145237-bb4f88 (suite at journal:98038f6 runs turn_log case spare_ring_steady; first landed at journal:a2f10bf) |

Examined, not proof: round at 7b33ef7 (df9449 failed on my wrong zero check, 41c97a the same, 71586d 499f33 861048 d96a16; see Doing); reviewer's 0fba3f, fa1018, fefafc, f5bb8d, a7d37f (F7/F3 measurements); 261226-053122-3bfb1f (reviewer's probes at eb3274b, exit 1 on its driver case only: F2, main's), 261226-051710-e8c1ad (baseline at aaa337e), 261226-053123-ced823 (reviewer's park_count at 40,000 groups, queued). Earlier failures and cancellations are in Doing.

## Result

TurnLog's host-wide pools (stage vector, its byte buffer, spare map nodes) keep the share of live groups once groups halve from the count they were sized for, including leaves during a turn in flight (owed to completed()); the forward-copy vector is trimmed by the same share rule (it keeps its capacity between forwarding runs: a start allocates 16/84/8/62 over 8/42/4/31 starts, main's counts, against 56/318/24/186 with the idle release); a shrink is best-effort and trim noexcept (forget/evict/completed never throw after taking effect); with survivors, 4096 -> 1024/64/1 retains 475,520 / 41,952 / 1,904 B (never-peaked x2 + 4 KiB: 955,280 / 63,472 / 6,608; zero-only mutant 1,338,824 / 1,162,536 / 1,150,944 B); Host::commit frees each slot's orphans_ vector. Retained after a peak leaves (a1637f vs main's 4d59da): peak 64, 17,440 B -> -616 B; peak 4,096, 1,150,360 B -> -688 B (net below the base sample: nothing of the peak stays); held at the peak unchanged (29,264 / 1,904,072 B). Steady turns allocate nothing before and after (2199f1, e2f894). Latency within noise (9335a3: shared 46.96 vs 46.43 turns/s/core, -1.1%, ranges overlap). Evicted groups keep 72 B + 32 B per live record until parked, by design (doc above). Docs: docs/mechanisms/turn-log-pools.md. Open: F2 (TurnDriver vectors, ~1.5 MB after a 4,096 peak) in hunt.md; N3 (main: 2 allocations per forwarding start, and 66 on other non-rotating turns at retain 1, 64 hot) is the lead's hunt row.

Main's pools (261226-052702-f469b7, turn_log.h at main): 1,150,360 B still held after 4,096 groups left (peak 1,904,072 B), failing the bound the head meets. Park count at 40,000 groups (261226-053123-ced823, 261226-075607-3c33dd): 0 failures; after_busy - last 197,080 B at 40,000 groups vs 271,128 B at 20,000, so it does not grow with the parked count.

## Rulings I made

- forwarding_starts_reuse_copies bounds starts and the other non-rotating turns at 0 (fix round 2), not main's libc++ count: main is 2/3 per start (libc++/libstdc++).
- The filled segment's writer stays open as its reader until reclaim: one descriptor per data segment (retain_segments + 1 by default, 5) instead of the oldest's only; TurnLog is one per host.
- N2: each pool shrinks in its own try; groups_ takes the new count even after a failed shrink, so completed() never retries a shrink each turn. F6 and N4 left as nits (no change).
- orphans_ swap (Host::commit) is outside F3's class: not on the turn path.

- Pools shrink at halving of live groups (sequences_.size()), by share: no per-turn work beyond one compare; evict counts as leaving (an evicted group stages nothing).
- Staged::bytes is trimmed with the other pools (lead msg-1).
- Host nodes_[slot] (8 B/slot) holds the stored shards, a live need, so it stays; orphans_[slot] is freed after each commit (a later split allocates again). No direct test: the vector is private; Host suites cover the path.
- A2 steady test excludes turns that rotate a segment (their own sets and maps; A5 covers spares_).

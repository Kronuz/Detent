# journal-turnlog-shrink review: design

Commit: journal:8a865eebeda1d14d932ed350a221b5bbce5147c8
Verdict: CHANGES
Date: 2026-12-26

Reviewed: the lead's converge ruling (one share rule over live groups, zero groups defined, steady
turns allocate nothing, park_count sampled after parking) against `git log main..8a865ee` (9
commits: include/journal/turn_log.h, include/journal/host.h, test/turn_log_test.cc,
test/journal_reopen_test.cc, CMakeLists.txt, docs/mechanisms/turn-log-pools.md).

## Evidence I relied on

- Suite 261226-051018-f9c3f6 at 8a865ee: done, exit 0, 248 of 248 (pools_shrink_as_groups_leave
  1.44 s, forget_before_any_turn, steady_turns_allocate_nothing 29.35 s).
- 261226-050956-4d59da at aaa337e (head with turn_log.h at main): pools_shrink_as_groups_leave fails,
  17,440 B and 1,150,360 B retained after peaks of 64 and 4,096 leave: the A1 test fails without
  trim.
- A/B 261226-034257-9335a3 (exclusive, 5 interleaved pairs, 64 groups) for risk 3, read whole.
- Queued at review time, not relied on: 632a2b (park_count at head), 3ab3cd (park-leak mutant
  ec54557), f22782, 48a20a, e49631, fb1a1a.

## What I checked myself

Probe scripts in `.scratch/detent/review-journal-turnlog-shrink-design/` (`run.sh [case]` builds
`probe.cc` against `$JOB_SRC`; cases inflight, oscillate, forwarding, driver):

- 261226-051709-e211ba: the four cases at 8a865ee.
- 261226-051710-e8c1ad: the same at aaa337e (turn_log.h at main), the baseline for oscillate and
  forwarding.
- 261226-051711-407dbe: park_count at JOURNAL_PARKED_GROUPS=40000 (vs 20,000 in 632a2b): whether
  `after_busy - last` grows with the parked count, which is a per-group cost the new window misses.

Risk answers (file:line at 8a865ee):

1. One rule? `TurnLog::trim` (turn_log.h:324-333) applies one share rule to `spare_.notes`,
   `spare_.bytes`, `next_nodes_.spare` and `index_nodes_.spare`. Two more pools have rules of their
   own. `copies_` is released whenever forwarding is idle (turn_log.h:382-385). Host's
   `orphans_[slot]` is freed after every commit (host.h:584, 616); it is per-commit scratch, not a
   pool, so that is fine. The other TurnLog containers that grow with groups (`sequences_`,
   `index_`, `evicted_`, `bounded_`, `live_counts_`, `lost_`, `readers_`) are node-based std::map
   or std::set and free on erase. Host's `released_` is swapped out on every settle (host.h:256).
   Pools that only shrink on destruction: TurnDriver's `pending_`, `flight_`, `records_` and
   `order_` (turn_driver.h:760-762, 519, 322, 611). They are host-wide per loop and sized by the
   peak's records per turn (F2). The rule also misses the stage vector and byte buffer whenever
   the groups leave while a turn is in flight (F1).
2. Division by zero or underflow: none left. `share` divides by `groups_` only when
   `groups * 2 <= groups_` and not both zero (turn_log.h:326-327), so `groups_ >= 1` there. Nothing
   is subtracted. `held * groups` stays below 2^64 for any capacity under a segment and any group
   count under 2^40. `Nodes::trim` erases only past `keep < size` (turn_log.h:318).
3. Cost per turn: on the commit path `completed()` calls `trim()` (turn_log.h:272). On a steady
   turn that costs one `map::size()` and two compares, O(1). The O(groups) work (freeing up to half
   the spare nodes, moving the kept ones) runs only on a halving, and that happens in
   `forget`/`evict` (turn_log.h:98, 115), on the loop between turns, amortized over the departures
   that caused it. 9335a3's shared p99 difference sits in the barrier, not the code. The p99
   barriers were main 30.4/26.9/36.8 ms and head 36.9/36.0/38.0 ms in pairs 2-4, and p99 total
   tracks them within 0.1-0.3 ms. The write p99 (encode and write) is main 119-121 us and head
   121/137/145 us in the quiet pairs 1-3. That small tail is consistent with F3 (copies_
   reallocating as forwarding restarts) and is unproven until the forwarding probe reports.
4. park_count: the window `first`..`last` now spans only the parking (journal_reopen_test.cc:490).
   The mutant ec54557 adds 16 B per parked group inside `Host::park` (host.h:394), which is in that
   window, so it should fail the 1 B/group bound. Its job 3ab3cd was still queued at review time.
   407dbe checks whether a per-group cost shows up after the window.
5. Hysteresis: thresholds are geometric from the sized count, so a host oscillating around one
   threshold (k ↔ k+1) never trims twice. A host alternating exactly between k and 2k trims once
   per cycle, and at small counts every departure counts (2 → 1, 1 → 0). Each such trim halves
   `spare_.bytes`, which tracks the largest turn's payload rather than groups, so a busy group's
   buffer is reallocated on its next turn. This is per group cycle, never per steady turn. The
   oscillate case of e211ba vs e8c1ad measures the allocations per join turn.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | Groups that leave while a turn is in flight escape the trim for good. `stage` moves `spare_` into the staged turn (turn_log.h:186), so trims run by `forget`/`evict` during the flight (turn_log.h:98, 115; both allowed for any group not in that turn, turn_log.h:89) see an empty stage vector and byte buffer, yet set `groups_` to the low count (turn_log.h:332). `completed()` then puts the peak-sized buffers back into `spare_`, and its `trim()` sees no halving (`groups * 2 > groups_`, turn_log.h:327), so they stay at the peak until groups grow and halve again. Example: at a 4,096-group peak, one group's turn in flight while the other 4,095 leave keeps about 4,096 Notes (48 B each) plus the peak turn's bytes. That is the residual A1 bounds at 4,096 B. TurnDriver runs `forget`/`evict` for other groups while a turn flies (turn_driver.h:178-192, 167). | turn_log.h:186, 98, 115, 272, 327, 332; probe e211ba `inflight` (forget and evict, during vs after the turn; queued) | Trim the staged turn's buffers when they come back. Options: (a) `trim` lowers `groups_` only when no turn is staged, so `completed()` sees the halving; (b) `completed()` trims `spare_` to the share of the count the buffers were sized for. Fails-without test: the `inflight` case, groups forgotten and evicted while one group's turn is staged, retained bytes within the A1 bound. | TurnLog::trim's share over live groups | "" |
| F2 | no | gap | main | The ruling says every host-wide pool follows the share rule, but TurnDriver's turn vectors keep their peak. `records_.reserve(pending_.size())` (turn_driver.h:519), `pending_` after `erase`, `flight_` given back (turn_driver.h:322) and `order_` (turn_driver.h:611) are never trimmed. sizeof(TurnRecord) is 64 B and a Pending (turn_driver.h:712) is about twice that, so a 4,096-record peak retains roughly 1 MB per loop after the groups leave. That is the order of the 1,150,360 B this quest removed from TurnLog. The quest's Outcome names TurnLog's pools, so this is a hunt candidate, not this quest's. The lead should either narrow the ruling's "every host-wide pool" to the four it lists or extend the quest to turn_driver.h. | turn_driver.h:519, 322, 611, 760-762; probe e211ba `driver` (retained after peaks of 64 and 4,096; queued) | Same share rule driven by the log's live groups, or the hunt list. | host-wide pools follow live groups | "" |
| F3 | no | gap | this branch | `copies_` has its own rule: it is freed on every idle turn (turn_log.h:382-385), so the first forwarding turn after an idle stretch allocates the vector again. If that turn rotates no segment, it is a steady-turn allocation A2 forbids. steady_turns_allocate_nothing passes at 64 groups with retain 2. The probe widens it to 8, 64 and 256 groups at retain 1, 2 and 4, and compares with main. This becomes blocking if e211ba's `forwarding` case counts allocations that e8c1ad's does not. | turn_log.h:382-385; probes e211ba/e8c1ad `forwarding` (queued) | Bound `copies_` by the share rule like the other pools (or by its quarter-segment cap) instead of releasing it per idle turn. | steady turns allocate nothing | "" |
| F4 | no | gap | this branch | pools_shrink_as_groups_leave covers `forget` only. `evict`, the path Host::settle and park take (host.h:262), has no value test of the trim. | test/turn_log_test.cc pools_shrink_as_groups_leave | Run the same peak with `evict` (F1's test can cover both). | TurnLog::trim's share over live groups | "" |
| F5 | no | nit | this branch | docs/mechanisms/turn-log-pools.md item 3 says "a retained pool is at most twice its live share". That holds only for pools whose size follows groups. `spare_.bytes` follows the largest turn's payload, so with one busy group it is trimmed and regrown on each k ↔ 2k cycle (risk 5). | docs/mechanisms/turn-log-pools.md:15-16; probe e211ba `oscillate` | State the bound per pool, or size the byte buffer by the largest recent turn. | TurnLog::trim's share over live groups | "" |

## Not run

- Probe results: e211ba, e8c1ad and 407dbe were queued (69 jobs ahead) when this was written.
  F1 stands on file:line. e211ba's `inflight` case is its fails-without test as written: it fails
  at 8a865ee if F1 holds, and passes once fixed. F3 turns blocking if `forwarding` allocates at
  head and not at main. If 407dbe shows `after_busy - last` growing with the parked count, the park
  window misses a per-group cost: a new finding in park_count's class.
- The park-leak mutant 3ab3cd and the head park_count 632a2b are the contributor's and were queued.
- Host-level reachability of F1 (a Host loop closing or settling groups while its driver's turn is
  in flight) was not run. The TurnLog API allows it, which is enough.
- No sanitizer or platform runs; those are CI's, and no CI run exists at 8a865ee.
- After this review was handed back, e211ba, 407dbe, 632a2b and 3ab3cd were cancelled before they ran, while e8c1ad stayed queued. None of them reported. Rerun F1's probe at the fixed head with `run.sh inflight` (same scripts).
- 261226-051710-e8c1ad (baseline, aaa337e, turn_log.h at main) did report.
  - `driver` held 2,264,072 B after a 4,096-group peak left (34,448 B after a peak of 64). At main, TurnLog alone holds 1,150,360 B (job 4d59da), so the driver's own vectors hold about 1.1 MB, which supports F2.
  - `inflight` held 725,304 B (forget) and 1,413,264 B (evict) whether the groups left during the turn or after it. With no trim, the two cases match by construction, so this is only the baseline the head arm is compared against.
  - The `forwarding` case forwarded on none of its turns, so it does not test F3. A probe for F3 needs a workload that forwards: longer-lived records across more than retain_segments segments.

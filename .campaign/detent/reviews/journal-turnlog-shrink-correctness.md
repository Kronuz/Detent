# journal-turnlog-shrink review: correctness

Commit: journal:11e311178ab9
Verdict: CHANGES
Date: 2026-12-26

Reviewed `git log main..11e3111` (11 commits; the code is eb3274b, 11e3111 is docs only):
include/journal/turn_log.h (trim, Nodes::trim, the idle copies_ release), include/journal/host.h
(orphans_ swap), test/turn_log_test.cc (five new cases), CMakeLists.txt, docs/mechanisms/turn-log-pools.md.

## Evidence I relied on

- Suite 261226-052704-ef2b04 at eb3274b passed, and so did CI 51956602454 at 11e3111. That includes
  linux-asan-ubsan, which ran journal_turn_log_leaves_during_a_turn (stage, then forget or evict,
  then completed) and evict_trims_pools with no report. That is the use-after-free check for risk 1.
- e2f894 (A1/A2 values), the fails-without jobs c62208, 288d64 and 0d4cbf, A2 base 2199f1, and the
  design re-review's 3bfb1f against e8c1ad, as the design review read them. I did not rerun them.

## What I checked myself

Scripts are in `.scratch/detent/review-journal-turnlog-shrink-correctness/`. `run.sh CASES` builds
`probe.cc` against `$JOB_SRC`. `mutant.sh` builds the zero-only mutant from a `git archive` copy.

- 261226-092250-0fba3f at head and 261226-092251-fa1018 at main (9e507b4) ran survivors, oom, rotate
  and forwarding. 261226-092253-fefafc ran the zero-only mutant (exit 0: the gap is shown).
- 261226-115300-f5bb8d at head and 261226-115301-a7d37f at main ran forwarding with 600 B slices,
  so a forwarding run spans several turns.

Risk answers:

1. **Trim while a turn is in flight.** `trim` returns while `staged_` is set (turn_log.h:325). The
   stage vector, Staged::bytes and the next map all live in the staged turn (:186, :231), so nothing
   in flight is reachable from trim. The spare Nodes are owning node handles and are independent of
   any map. `completed` trims last (:272): after `keep_partial` copied the tail sector into
   `partial_` (:254, :497-500), after the notes, and after `spare_ = std::move(turn)`. The
   TurnWrite's `bytes` view is read only before `completed`:
   - TurnBarrier clears it at step 2 (turn_driver.h:93).
   - commit writes it before `completed` (:340-343).
   - append does the same (turn_log.h:168-172).
   - TurnDriver::completed only resets `write_` (:315-316).

   `failed()` frees the turn with `staged_` and never trims (:275). A later leave then trims a
   moved-from `spare_`, which is harmless. Both leave paths refuse a group in the turn (:89, :105).
   The Emitter clears the reused buffer before framing (turn_log_format.h:181), so a trimmed
   `spare_.bytes` loses no staged data. ASan in CI covers the in-flight sequence.
2. **Spares and rotation.** `trim` touches only `spare_.notes`, `spare_.bytes`, `next_nodes_` and
   `index_nodes_` (turn_log.h:327-333), never `spares_` (the Spares ring, :502-521, used by
   begin_segment :461-466). `Nodes::put` takes `spare.back()`, so pool order is not load-bearing.
   Probe `rotate` (0fba3f) shrinks 8 groups to 1 and then rotates 300 times after 100 of warm-up.
   The heap stays flat: 6768..6768 B with 1 spare and 6792..6792 B with 4 spares.
3. **bad_alloc inside trim.** Probe `oom` fails each allocation of the trimming call in turn, then
   continues, leaves every group but group 1, and recovers with TurnLog::read. The trim allocates
   3 times in forget, 5 in evict (2 of them evict's own) and 3 in completed after forget or evict.
   At main those counts are 0, 2 and 0. For every injected fault, the recovered records equal the
   unfaulted run's, and the bytes retained after every group leaves stay within 4 KiB of it, so a
   later trim recovers. TurnLog stays consistent, but forget, evict and completed can now throw
   bad_alloc after they took effect (N2).
4. **Test tightness.** At zero groups the 4096 B bound catches an untrimmed pool of any kind. At a
   4,096 peak each pool is far above 4 KiB (notes alone are 4,096 x 48 B), and the bound is checked
   at that peak. With survivors, though, nothing checks the share rule: the zero-only mutant passes
   all five quest tests (F7).
   - F6 (evict slack) is not blocking: `trim` is one function for both paths.
   - F3 (copies_ on idle turns) is measured below, and it is blocking.

Probe FAIL lines that are not findings, each root-caused:

- survivors "steady turns after a shrink allocate nothing": the never-peaked oracle in the same job
  allocates the same counts (49, 49, 44, 29 and 5 over 4 checkpoint turns). The head matches it,
  except +1 at 1 survivor, which is byte-buffer regrowth (N1's class). The check's zero target was
  wrong; the comparison with the oracle is the result.
- oom evict k 1-2 "the leave took effect": these are evict's own allocations before any change
  (turn_log.h:107, :112). The same 2 fail at main; that is the strong guarantee, as intended.
- First-run forwarding (0fba3f/fa1018): it forwarded only on reclaiming turns, and the head and
  main counts are identical (6/52). The rerun with 600 B slices replaces it.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F7 | yes | gap | this branch | No test checks the share rule while some groups stay. pools_shrink_as_groups_leave and evict_trims_pools bound only the zero-group case, and leaves_during_a_turn compares during against after (both untrimmed alike) with 1 survivor. A trim that fires only at zero groups (`if (groups != 0)` for `if (groups * 2 > groups_)` at turn_log.h:327) passes all five quest tests. At millions of indexes per host, a host rarely reaches zero, so that mutant keeps the peak. | fefafc: 5 of 5 quest tests pass on the zero-only mutant. leaves_during_a_turn retains 1,150,592 B during and after alike. The survivors probe kills it: 4096 -> 64 retains 1,162,536 B against a 63,472 B bound. At head (0fba3f) every survivor count is within 2x a never-peaked log + 4 KiB: 4096 -> 1024 retains 475,520 B (bound 955,280), -> 64 retains 41,952 B (63,472), -> 1 retains 1,904 B (6,608). | Add a survivors case: a peak of 4,096, then 1024, 64 and 1 survivors, each bounded by 2x a never-peaked log of that count + 4096 B (probe.cc `survivors`). Fails without: mutant.sh's zero-only mutation. | TurnLog::trim's share over live groups | "" |
| F3 | yes | defect | this branch | Releasing copies_ on every idle turn (turn_log.h:383-386) makes each forwarding run regrow it on its first turn. That turn rotates and reclaims nothing and runs at a stable group count. Main allocates 2 per start on those turns, and the head 6 to 7.6 (the rest is copies_ doubling). That is the lead's condition for F3: allocations on non-rotating turns that main does not make. | f5bb8d vs a7d37f, allocations on forwarding-start turns, head vs main: retain 1 with 8 hot, 56 vs 16 (8 starts); retain 1 with 64 hot, 318 vs 84 (42 starts); retain 2 with 8 hot, 24 vs 8 (4); retain 2 with 64 hot, 186 vs 62 (31). Every other non-rotating turn matches. | Options: (a) trim copies_ with the share rule in `trim()` instead of on idle; (b) keep copies_ capacity across idle turns up to the last slice's size; (c) the lead amends A2. Test for (a) or (b): probe.cc `forwarding` with the bound at main's 2 allocations per start. Fails without: the current head. | steady turns allocate nothing | "" |
| F6 | no | nit | this branch | The evict bound allows 160 B per group where one costs 104 B. It hides nothing today, because `trim` is one function for both paths. | test/turn_log_test.cc evict_trims_pools; hunt.md:105 | as hunt.md | TurnLog::trim's share over live groups | "" |
| N2 | no | gap | this branch | trim's shrinking allocations (`fit.reserve`, turn_log.h:329-330, :319) let forget, evict and completed throw bad_alloc after they took effect. TurnLog stays consistent, but TurnDriver::completed then fails the loop (turn_driver.h:315). At main, these calls made 0 allocations in this scenario. | 0fba3f oom: 3/5/3 trim allocations, every fault consistent on recovery; fa1018: 0/2/0 | Make the shrink best-effort: catch bad_alloc in `trim` and keep the old buffer, so trim is noexcept. | error paths leave state consistent | "" |
| N3 | no | gap | main | At main, a turn that starts a forwarding run allocates 2 times at a stable count. That turn is non-rotating, so A2's "nothing" claim does not hold for it before this branch either. This is a hunt candidate. | a7d37f: 16/8, 84/42, 8/4, 62/31 | Hunt row: name what the two are (likely the oldest segment's reader, turn_log.h:446-449) or exclude such turns from A2 explicitly. | steady turns allocate nothing | "" |
| N4 | no | nit | this branch | Host::commit's `orphans_` swap (host.h:584, 616) has no test. It means the same as `clear()` plus freeing the buffer, so the correctness risk is nil. | host.h:578-616 | none needed | — | "" |

## Not run

- No sanitizer or platform runs of my own (CI's; green at 11e3111).
- N2 at the Host level was not probed: whether a loop failed by a trim's bad_alloc reopens cleanly.
- I did not identify the 2 allocations main makes per forwarding start (N3).
- F3's fix is the next round's required probe: `run.sh forwarding` at the fix, compared with main's
  a7d37f. F7's fix needs `mutant.sh` to fail at the fixed head, or its survivors case added to the suite.

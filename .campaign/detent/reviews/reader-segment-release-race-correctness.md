# reader-segment-release-race review: correctness

Commit: Detent:3d3a2e39
Verdict: CHANGES
Date: 2026-12-15

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

The code is right and I would approve it as is. The one blocking row is evidence: A2 asks for
50 TSan runs on Linux, and the 50 runs queued are macOS.

## Evidence I relied on

- CI 49521575027 at Detent:0ba61949. Its src/ and tests/ match 3d3a2e39 (only the journal differs).
  The linux-tsan leg passed and ran the whole `test_reader_core`, fork_after_lookup and the R3
  fork_adoption included. The runner stops at the first FAIL, so a pass means every test ran.
  linux-x86_64-gcc and linux-asan-ubsan also passed. This is the only run of the fix with
  fork_after_lookup that passed under TSan.
- 261215-022133-035d61 and 261215-020649-d504cd: macOS TSan, fork_after_lookup alone at
  Detent:f4509822, with no fix. That function is the same at 17e2ea86. FAIL with status 16896
  (TSan exit 66) and five reports. One is the CI signature: the `vector<atomic<u64>>` bitmap is
  freed in `State::release` (lazy_page_access.cc:167) while T2 reads it in `verified_page_bytes`
  under `resolve` (lazy_page_access.cc:314). The other four are the view, the slots, `~PageTable`
  and `r.handle`. All are reads that a pinned lookup makes before its unpin. Mutant Detent:001ff378
  has the same src/ and tests/ as 17e2ea86, so the queued fails-without 261215-024429-3c7f9c tests
  the right thing.
- 261215-024309-78afe2: the suite at 4dfde6cc passed.

## What I checked myself

I ran no probe jobs. The load was ~100 with 32 jobs queued, and every question below was
settled from the code, the CI log and the existing job logs. The file:line references are at
3d3a2e39.

1. **The cause.** The CI report (tsan.log 1412-1519) shows these facts:
   1. The free is in pid 16640, the fork child. It runs under `detent_close` at main's
      test_reader_core.cc:1279, which is inside `if (child == 0)`.
   2. T18 has tid 16639, was the last thread created before the fork, and is reported
      "finished".
   3. TSan copies its thread registry at fork while holding the registry lock (ForkBefore).
      `ForkChildAfter` silences the child when `ThreadRegistry::OnFork` counts more than one live
      thread.

   So T18 had exited before the fork. No thread of the child can resolve, and the read happened
   in the parent's address space before the fork. This is not a use-after-free. The quest's
   Outcome line calls it one; that is wrong, and the contributor is right.
2. **No in-process path frees a segment under a resolve.** I re-derived all 9 rows of the table
   from lazy_page_access.cc and core.cc:
   1. Retire: the Dekker pair is `Pin::acquire` core.cc:362-369 against `current.store` seq_cst
      :666 and `free_retired`'s seq_cst `sum()` :172-176, :234. `current` is monotonic, so a reader
      whose slot index wraps still sees it moved.
   2. Adopt: `holders` +1 at :271 before the CAS at :288. A lost race calls `release(mine)` at
      :298, which drops only that +1.
   3. Offers: +1 under `refreshing` at :136 and :145. They are dropped only in `~State`.
   4. Residency cap: `admit` refuses before `mmap`, `Mapping` unmaps itself on a throw, and the
      `excess` check after the CAS throws with the segment kept in its slot.
   5. Fresh mapping that loses the race: never published.
   6. Failed refresh: tables never installed.

   Every `lookup` return in core.cc:695-737 happens with a pin held, and `answer` copies out only
   scalars (detent_get :834, detent_revision :858). A path the table omits but which is ordered:
   a thread whose last act was `refresh_locked` (`offer_from` reads the donor's segments) ends
   with the release store in `release_refreshing`. `fork_prepare`'s acquire CAS on `refreshing`
   (core.cc:262) pairs with it on the forking thread. I found no missed path for segments.
3. **The acquire pairing.** `exchange(0, acquire)` (core.cc:288) pairs with `Pin::release`'s
   `fetch_sub(release)` at :356 (and :371 on a retry). Both existed before this quest. Every
   other access to a stripe is an RMW, so the release sequence stays unbroken. `detent_get`
   gains no atomic: the diff touches only `fork_child`.

   The acquire orders only in TSan's model. The real ordering comes from `fork` itself: threads
   alive at the fork do not exist in the child, and TSan is silent then anyway. That is still the
   right fix, and it is free.
4. **R3.** The thread leak was macOS TSan's bookkeeping in the child, for a parent thread that
   finished but was never joined (e02ae8, test_reader_core.cc:1263). The reader library starts
   no threads, so detaching hides no product leak. The parent's acquire on `read` (:1303) orders
   every access the reader made before its store. That covers `r->handle`, the hook and `race`.
   `threads()` cannot hang on Linux's TSan background thread: the writer's retirement worker
   starts it before `before` is measured (T2 in the macOS reports).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| C1 | yes | gap | A2 asks for 50 of 50 runs of `test_reader_core` under TSan "on Linux, the CI tsan configuration". The five x10 jobs (261215-032904-1fda4b, -032905-222cbf, -032907-470e3f, -033629-a3a4c7, -033632-fe1f28) build with Apple clang TSan on this Mac. A local result does not stand for another platform, and the original failure was Linux-only (LLVM 18; `_Exit` and leak reporting differ from macOS, see e02ae8). Linux has one run with the fix: CI 49521575027. | `campaign job show 261215-032904-1fda4b` (macOS checkout); quest A2 | Run `test_reader_core` 50 times on linux-tsan, for example one dispatched CI leg with `ctest -R '^test_reader_core$' --repeat until-fail:50`. Or the lead records a decision that amends A2 to accept macOS TSan. |
| C2 | no | gap | The journal says 261215-022137-e02ae8 showed fork_after_lookup passing at the fix. It did not run that test. The runner goes in `tests[]` order, with fork_adoption (test_reader_core.cc:1373) before fork_after_lookup (:1374), and it returns at the first FAIL. fork_adoption failed, on the thread leak, so fork_after_lookup never ran. The pass is shown by CI 49521575027 linux-tsan instead. | e02ae8 log: one warning, then `FAIL fork_adoption`, no `ok` | Correct the journal's Evidence line. |
| C3 | no | gap | The residual the journal names: `opened()` reads `handle->namespaces` before any pin (core.cc:829, and in detent_revision). A thread whose last call returned NOT_OPENED, followed by a fork and a close in the child, gives the same TSan report class. It is not a real UAF, and no test reaches it (NOT_OPENED tests at :374, :859, :861 do not fork). | core.cc:829-830 | Optional, at no cost: check `opened` inside `lookup` after `pin.acquire`, so the hot path is unchanged and that call's last access is an unpin. Or keep it as documented. |
| C4 | no | nit | fork_adoption's parent waits `while (read == 0 \|\| threads() != before)`. A lookup that returns DETENT_OK with the value 0 hangs until the ctest timeout instead of failing the later CHECK. | test_reader_core.cc:1303-1304 | Use a separate done flag, or a sentinel other than 0. |
| C5 | no | gap | Question 4 (the shared_chain hunt row) is a different class from this quest, and neither this fix nor the table covers it. The test is single-threaded and does not fork, so nothing is freed while in use. It failed because the charge grew: `charged > steady` by 4336 B, about one 4 KiB delta mapping plus its Segment and bitmap. So one segment was kept, not freed early. My unverified hypothesis: which delta files survive `writer.collect()` depends on timing. The writer's generations retire on its RetirementRuntime worker (generation_writer.cc:108-109), and a lease still held defers the collection (disk_store.cc:61-62, :136-139). A surviving file stays `named()`, so the reader's next table carries it as an offer. | test_reader_core.cc:1207-1226; hunt.md:36 | Keep the hunt row open and point it at store collection and lease timing, not lazy_page_access offers. It is outside this quest. |

## Not run

- A Linux run of fork_after_lookup without the fix. The fails-without is macOS only. The
  mechanism is compiler-rt's common fork code, and the queued 261215-024429-3c7f9c is macOS too.
- Any reproduction of the shared_chain flake (C5). Its cause is a hypothesis, not a result.
- The agent and prepared path (`LazyPageAccess::retire_step` under RetirementDomain) beyond
  reading its call site. It is not in detent_reader's lookup path.
- The pending results of the queued A2 jobs and CI at 35da003a.

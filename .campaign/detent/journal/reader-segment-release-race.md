# reader-segment-release-race: journal

State: waiting on jobs 261215-024429-3c7f9c 261215-033629-a3a4c7 261215-033632-fe1f28 261215-032904-1fda4b 261215-032905-222cbf 261215-032907-470e3f, CI at the head
Quest: .campaign/detent/quests/reader-segment-release-race.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Evidence round at the fix (Detent:3d3a2e39; test commit Detent:17e2ea86; mutant Detent:001ff378).
Done: suite 261215-024309-78afe2 passed (245 tests, 100%); CI run 49521575027 at Detent:0ba61949:
linux-tsan green (test_reader_core Passed 39.46 s, 0 TSan warnings in the whole log, 243/243),
the other legs still running when this session ended. Pending: the fails-without and the five x10
TSan jobs, queued behind ~30 jobs at load 105.

## Next

1. Read 261215-024429-3c7f9c (must show FAIL fork_after_lookup with the TSan report) and the five
   x10 jobs whole; read CI 49521575027's remaining legs; fill Result; State ready for review.

## Blocked on

Nothing.

## The cause (A1)

Not a use-after-free in one process: a fork-child ordering gap that TSan reports.

- Where: the child of `fork_adoption`'s fork (pid 16640), at `detent_close` (test line 1279),
  frees the generation's `Segment` via `~detent_reader -> free_view -> ~Generation -> ~State ->
  release_one -> release`. T18 (tid 16639, the parent's `reader` thread, reported "finished") read
  `VerifiedPages::test` in `resolve` under `detent_get` in the parent, before the fork.
- Why TSan reports at all: LLVM 18's `ForkChildAfter` takes `ThreadRegistry::OnFork`'s count of
  running threads; with more than one it ignores every access and report in the child. So the
  report proves T18 had exited (`FinishThread`, under the registry lock `ForkBefore` takes) before
  the fork: its read precedes the fork in real time, and no thread of the child can resolve.
- The gap: nothing orders T18's lookup before the child's free. T18's unpin is a release
  `fetch_sub` on its stripe; `fork_child` zeroed the stripes with relaxed stores, so the child
  never acquired it. In the parent the same free is ordered by `free_retired`'s seq_cst `sum()`
  (retire) or by the caller's join (close).
- Interleaving: parent T18 resolves (reads the bitmap), unpins, exits; main forks; child
  `fork_child` drops the pins relaxed; child `detent_close` frees the segment. The flaky part in
  `fork_adoption` is only whether T18 exits before TSan's fork prepare runs.

## Class: every path that frees a segment or drops a holder (A1)

A raw `Segment*` or a span into its mapping lives only inside a lookup's pin (core.cc `lookup`;
`detent_get` copies the value out before the pin drops) or inside a `ReadView` holder (agent path).

| Path | Frees | Guard | Test |
|---|---|---|---|
| Retire: `free_retired -> free_view -> ~State -> release_one` (slot exchange, then offers) | generation's slots and offers | refresh holder only; `slot.sum()==0` seq_cst after `current` moved (D5 Dekker in `Pin::acquire`) acquires every unpin | test_reader_switch (Freeing window, pinned reader on the retiring slot) |
| Close: `~detent_reader -> free_view` | every view | C API: close is not concurrent with calls on the handle; the caller's join orders | fork_adoption parent (`reader.join()` then `delete r`), every `Opened` |
| Fork child: `fork_child` drops the parent's pins, then the child's close or `free_retired` frees | every view | fixed here: `exchange(0, acquire)` on each stripe acquires every unpin; threads alive at fork do not exist in the child (TSan ignores that case) | fork_after_lookup (new, deterministic), fork_adoption |
| Adopt: `publish` with an offer | nothing: `holders` +1 before the CAS; a lost race's `release(mine)` drops only that +1, the offer keeps it | offer holder (acq_rel `fetch_sub`, the last releaser acquires all) | shared_segments, shared_chain, fork_adoption |
| Lost publish race, fresh mapping: `release(mine)` | a segment never published | no other thread saw it | test_lazy_page_bitmap publish_window |
| Offers: `offer_from` | nothing: +1 per offer, under `refreshing`, donor alive in the installed view (only the refresh holder frees views) | donor's slot holds it until the offer's +1 | shared_segments, shared_chain (donor retired while the adoptee reads) |
| Mapping cap: `admit`/`excess` | nothing: refused before mapping, or published then throws with the segment kept in its slot | slot holder | capped |
| Failed refresh: `fresh` generations deleted | generations never installed | never published to a lookup | entry_failure |
| Agent/prepared path: `LazyPageAccess::retire_step -> release_one` | its table's slots (no donor, no offers) | RetirementDomain runs it after the last `ReadView` owner drops (shared_ptr acq_rel) | test_lazy_page_access (domain retirement) |

The only path without an edge was the fork child. Residual, outside the segment class: a thread
whose last call after its last lookup returned `DETENT_NOT_OPENED` read `handle->namespaces`
after its last unpin; a child's close after such a thread exits is unordered for TSan alone (the
read precedes the fork in real time). Not fixed: it needs a release on that path.

## Fix and cost (A1)

`fork_child` (core.cc): `stripe.count.exchange(0, std::memory_order_acquire)` instead of a relaxed
store. Cost: 4 x 64 RMWs per handle in the fork child only; `detent_get`'s path is unchanged (no
lock, no allocation, no new atomic).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | this journal: The cause; Class table |
| A2 | 261215-024429-3c7f9c (fails-without, TSan fork_after_lookup at the mutant Detent:001ff378, head with core.cc reverted; branch mutant/detent/reader-segment-release-race), macOS TSan test_reader_core 5 x 10: 261215-032904-1fda4b, 261215-032905-222cbf, 261215-032907-470e3f, 261215-033629-a3a4c7, 261215-033632-fe1f28, CI 49521575027 linux-tsan green at Detent:0ba61949 |
| A3 | 261215-024309-78afe2 (suite, passed), CI 49521575027 at Detent:0ba61949 (linux-tsan green; other legs pending) |

Probes (macOS TSan, Apple clang): 261215-020649-d504cd and 261215-022133-035d61, the test without
the fix: FAIL, child status 16896 (TSan exit 66), the CI signature (`~VerifiedPages` in `release`
against `VerifiedPages::test` in `resolve`) plus the view, slots and `~PageTable` frees of the same
gap. 261215-022137-e02ae8, the fix: fork_after_lookup passed; fork_adoption failed on a TSan
"thread leak" in the child (the parent's joinable reader, finished before the fork, is never
joined there); R3 fixes the test. 261215-024302-13cba7: cancelled by the tool (fails-without
at the ancestor test commit counts core.cc as changed); replaced by the mutant job 261215-024429-3c7f9c.
261215-024307-c908d5 (x25, half 2) cancelled: a run takes ~70 s on the loaded host, so 25 runs
meet the 30-minute cap; replaced by three x10 jobs.
261215-024305-967351 (x25, half 1): hit the 30-minute cap (exit 124) with no failure printed;
invalid, replaced by two more x10 jobs.

## Result

<pending>

## Rulings I made

- R1: the fix is the fork child's acquire, not a holder in `resolve`: every in-process free is
  already ordered (table above), and a holder per resolve would add an RMW to `detent_get`.
- R2: the deterministic test waits for the reader's exit by the kernel's thread count
  (`/proc/self/task`, `task_threads`), which TSan does not take as synchronization; a join would
  order the reads and hide the gap.
- R3: fork_adoption's reader is detached too (the parent waits on a release flag and the kernel's
  thread count): a joinable reader that ends before the fork is a thread leak to the child's TSan
  (macOS reports it), a test artifact, not the reader's.

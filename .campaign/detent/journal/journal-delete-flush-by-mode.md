# journal-delete-flush-by-mode: journal

State: ready for review
Quest: .campaign/detent/quests/journal-delete-flush-by-mode.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- 2026-12-26 (session 2): both dependencies landed; journal:3b56cc7 pins completion:202429c
  and faultlab:0159c48 (CMakeLists.txt, CHANGELOG line). Round 1 submitted.

- 2026-12-26: surveyed. completion (pinned c4d6fab = completion main) exposes no flush-mode query
  on `IO`: `PosixIOOptions::flush_mode` goes in, `detail::PosixFile::flush_mode()` is internal,
  `IO` has no accessor; journal's `Host` holds `shared_ptr<IO>` (PosixIO, PrefixIO, faultlab's
  `fl::io`, test wrappers) and cannot see it. API designed below; journal side written against it.
- journal:28c5905: the journal side (host.h gate + PrefixIO forward, test wrappers forward,
  host_delete_test full sweep from cut 0 / failed_flush in plain / new `flush_by_mode`,
  sync_mode_test predicate checks, mutant `delete-no-plain-flush` and the stale
  `delete-keeps-staged` anchor fixed, host-delete.md, sync-mode.md, CHANGELOG). Builds only
  against the new API: probe 261226-172746-211540 builds it against scratch copies of completion
  c4d6fab and faultlab b07c702 carrying the proposed patch
  (.scratch/detent/journal-delete-flush-by-mode/{completion,faultlab}, the patch the lead's task
  can take verbatim).

## Next

1. Lead: durability review D1's fix is docs-only at journal:d24d2f7 (host-delete.md "Cost": mean,
   p90, the one-in-five ~150 ms tail, cause unknown, not the flush). The review's acceptance
   confirms it by the committed text.
2. CI run 52037952720 at journal:3b56cc7 passed every job; d24d2f7 pushed, its CI running.
3. Correctness review: not yet launched (the lead's).

## Blocked on

Nothing for the lead: msg-1 ruled option (a). The final evidence waits on quests
completion-sync-flush-query and faultlab-sync-flush-model (this quest is after= both); journal
then pins both and runs the round.

msg-1 (lead: option (a); completion-sync-flush-query implements the API as written,
faultlab-sync-flush-model follows; Store::found's founding flush is a hunt row): done. The journal
side is written against the API at journal:28c5905 and probed against the patch in scratch;
founding flush left out of this quest.

### The API as proposed (record)

**completion API** (a contract: the lead's to order). completion has no query; the smallest API is
one predicate, named by the decision the caller makes, whose platform table stays in completion
beside `sync_call` (one place):

`include/completion/posix_sync.h`, after `sync_call`:
```cpp
// Whether flush_device() makes durable what a sync in `mode` may leave only in the drive's write
// cache: macOS plain. macOS full syncs are F_FULLFSYNC, Linux's fsync reaches the medium, and
// elsewhere the flush is the same fsync, so there it adds nothing.
constexpr bool syncs_need_device_flush(FlushMode mode, SyncPlatform platform = host_sync_platform) noexcept {
	return platform == SyncPlatform::macos && mode == FlushMode::plain;
}
```
`include/completion/io.h`, class `IO`, after `flush_device`:
```cpp
// Whether a sync may leave its writes only in the drive's cache, so they survive a power loss
// only after flush_device(). PosixIO answers by its mode (posix_sync.h). An IO that does not say
// answers true, so a caller that skips the flush on false never skips one it needs. A wrapper forwards.
virtual bool syncs_need_device_flush() const noexcept { return true; }
```
`include/completion/posix.h`, `PosixIO`:
`bool syncs_need_device_flush() const noexcept override { return <ns>::syncs_need_device_flush(sync_calls_.mode); }`
Plus: a test (static_asserts over mode x platform; `PosixIO` in each mode answers the function),
a flush-mode.md row, a CHANGELOG line (A3).

**faultlab model** (needed for A2's full-mode cases to run the no-flush path: `fl::io` would
otherwise answer the default true and flush in full mode too): `filesystem::syncs_need_device_flush()`
= `!persists(call_at(sync_site::file), platform_)` under its lock, and
`io::syncs_need_device_flush() const noexcept override` forwarding to it; a CHANGELOG line.
journal's sync_mode_test `table` then checks completion's function equals faultlab's for every
mode and platform, as it does for `sync_call`/`call_for`.

Options: (a) recommended: both, completion first, faultlab pinning it; (b) completion only, and
journal's test IO wrappers answer from `fl::persists` themselves (a second copy of the rule in
journal's tests). (c) a `HostOptions` field instead of an IO query: rejected, the mode is then
chosen twice and can disagree with the IO's.

**Lead decision, observed (not in this quest's scope)**: `Store::found` and a founding slot's
commits flush the device in every mode too (host.h `if (founding) { io_->flush_device(); }`, the
found's flushes); the same predicate would drop them in full mode and on Linux. Recommend a
follow-up quest; this one touches only the delete.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | exclusive row 261226-194312-68574e (journal:3b56cc7; arms --ref pre=journal:1c7dab5, pa=journal:416c509; 5 interleaved rounds x 50 deletes per arm and mode; script .scratch/detent/journal-delete-flush-by-mode/ab.sh). Full, median of run medians: head 109.4 ms (runs 107.3-114.9), pre 108.0 (106.6-108.6, A/A band 2.0), pa 127.1 (126.8-128.8): head +1.4 ms (+1.3%), inside the band, by the lead's ruling (quest Decisions, Detent:c4972df4) measured at the median. Means: head 118.8, pre 108.7, pa 128.6; p90 head 131-153, pre 110-113. Plain keeps the flush: head 28.8, pa 29.2, pre 1.47. Tail probe 261226-194959-609f73 (strict, not A1's evidence): head mean below head+flush in 6/6 paired rounds by 4-37 ms. The strict row 261226-193554-150ee9 is not cited (review N1: a strict hold does not keep the disk). |
| A2 | 261226-192624-131730: 10/10 journal_host_delete tests pass (crash, crash_finish, crash_plain, crash_finish_plain, crash_split_plain, flush_by_mode, ...); mutant delete-no-plain-flush 261226-200153-1526bc at journal:d24d2f7 (replaces 261226-192627-962cb4) killed: "crash plain, closed, mate closed late: ... failing cuts: 1 2 ... 21", "5950 host-delete checks, 552 failures" |
| A3 | 261226-192630-8d7ab6: journal host.h:368 `if (io_->syncs_need_device_flush()) { io_->flush_device(); }`, CHANGELOG.md:14 "as completion's `IO::syncs_need_device_flush()` answers"; completion:202429c CHANGELOG.md:13 "`syncs_need_device_flush`: whether a sync leaves data only in the drive's cache.", docs/mechanisms/flush-mode.md:38 "## `syncs_need_device_flush`: when the flush adds anything" |
| A4 | suite 261226-192632-fff70f passed (254/254, 365 s); CI run 52037952720 at journal:3b56cc7: every job green (macos-arm64 5m45s); CI at journal:d24d2f7 (docs-only) running; completion's suite and CI landed with completion-sync-flush-query |

Brief at journal:d24d2f7 (its A1 also lists the strict 150ee9, tagged --for A1 at submit; this
journal cites only 68574e, per review N1):
| A1 | 261226-194312-68574e (measured at 3b56cc735caf; ignores docs-only host-delete.md) |
| A2 | 261226-192624-131730 (passed at 3b56cc735caf); fails without: 261226-200153-1526bc |
| A3 | 261226-192630-8d7ab6 (passed at 3b56cc735caf) |
| A4 | 261226-192632-fff70f (passed at 3b56cc735caf); CI 52037952720 green at 3b56cc7 |

CI at main journal:32dd4f3 is green (run 52023405334); the earlier remark that it failed was wrong.

## Result

journal:3b56cc7 (code) + d82d7d0, d24d2f7 (docs): `Host::delete_group` flushes the device only
where `IO::syncs_need_device_flush()` (completion:202429c) answers true, macOS plain; pins
completion:202429c and faultlab:0159c48. Full-mode delete on APFS: median 109.4 ms against 108.0
before power-atomic and 127.1 with its flush (-17.7 ms, -14%); mean 118.8 against 108.7 and
128.6 (a one-in-five ~150 ms tail of unknown cause, not the flush). Plain keeps the flush (28.8
ms). Crash suite 10/10; the plain-flush mutant fails 552 of 5950 checks. Docs: host-delete.md
"Ordering" and "Cost", sync-mode.md, CHANGELOG.

Durability review (journal:3b56cc7): CHANGES, D1 (A1 at the median only) fixed docs-only at
d24d2f7 per the lead's ruling. Note for the lead: the ruling's "17-37 ms lower in 6 of 6" reads
4-37 in 609f73 (round 5: head mean 132.0 vs flushing head 136.1); host-delete.md says 4-37.
N2 (split in full/Linux) optional, not taken; N4 (strata wrappers do not forward) is strata's
follow-up; N5 (faultlab recorder) faultlab's.

## Rulings I made

5. CMakeLists.txt is outside the file set but holds the pins and the ctest list
   (flush_by_mode); the quest's Next requires the pin bump there.

1. The predicate is named by the caller's decision (`syncs_need_device_flush`), not as an exposed
   `FlushMode`: the mode alone does not answer it (Linux's syncs reach the medium in plain mode),
   and a Host deriving it would copy completion's platform table.
2. The default is true: an IO that does not answer keeps the flush (safe; only cost).
3. Pre-existing, fixed in my file set: mutant `delete-keeps-staged`'s anchor no longer matched
   host.h (its comment gained "; a failed flush keeps it"), so mutants.py refused it.
4. N7 (the durability re-review's nit) folded into host-delete.md: "A failure in step 2's commit".

# journal-delete-flush-by-mode: journal

State: waiting on jobs 261226-194959-609f73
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

1. Round at journal:3b56cc7 (pins completion:202429c, faultlab:0159c48; CHANGELOG names them): commit, State "ready for review", then submit, all at the head:
   - A1 strict, `--build` Release of journal_delete_bench into .scratch/dfm: after full x2 and
     plain x2 at the head (`--for A1`, env RUN=1/2), before full x2 at journal:1c7dab5
     (`--commit`, no --for, A/A band; cite their ids in Evidence before moving the head).
   - A2: `ctest -R journal_host_delete` (`--for A2`); fails-without: `--build "python3
     test/mutants.py --build delete-no-plain-flush"` then `.scratch/m-delete-no-plain-flush/
     journal_host_delete_test crash_plain` (`--for A2 --fails-without`).
   - A4: `campaign verify journal-delete-flush-by-mode --for A4`; push for CI.
2. host-delete.md "Cost": replace the table's after column with the round's numbers.

Previews (unversioned probes against scratch copies of the same patch; not evidence):
- 261226-172746-211540: builds; host_delete (all 10 cases incl. flush_by_mode), sync_mode
  (table incl. the predicate), host flush_device, store_found delete_tear: 15/15 pass.
- 261226-174108-1e2190 full: median 108.2 ms, p90 130.2 (before power-atomic 106, after 128).
- 261226-174109-45f9e1 plain: median 27.4 ms, p90 30.3 (keeps the flush; was 27.5).
- 261226-174110-9da639 mutant delete-no-plain-flush: killed, crash_plain fails "plain, closed
  late, cut 1 of 21" (group reads lost) and on.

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
| A1 | strict row 261226-193554-150ee9 (smoke 261226-193553-8d91f3), per-run medians, 5 interleaved rounds x 50 deletes: full head 107.0 109.3 112.3 150.2 160.2, pre (journal:1c7dab5) 105.0-107.1 (A/A band), pa (journal:416c509) 125.8-129.7; plain head 27.0-29.5, pa 26.5-29.0, pre 1.26-1.46. Full straddles (two slow head runs, whole run 30-31 s vs 21-23, setup included); exclusive row 261226-194312-68574e, full per-run medians: head 107.3 109.0 109.4 110.9 114.9 (median 109.4), pre 106.6-108.6 (108.0; A/A band 2.0 ms), pa 126.8-128.8 (127.1): head +1.4 ms (+1.3%) over pre, -17.7 ms (-14%) vs pa, 93% of power-atomic's 19.1 ms removed. Tail: head p90 131-153 ms, mean 116-122 vs pre p90 110-113, mean 108-109 and pa p90 131-134, mean 128-129. Plain: head 27.7-29.6, pa 28.1-31.0, pre 1.31-1.57 (flush kept). Tail probe 261226-194959-609f73 pending (head vs head flushing in full mode) |
| A2 | 261226-192624-131730: 10/10 journal_host_delete tests pass (crash, crash_finish, crash_plain, crash_finish_plain, crash_split_plain, flush_by_mode, ...); mutant delete-no-plain-flush 261226-192627-962cb4 killed: "crash plain, closed, mate closed late: ... failing cuts: 1 2 ... 21", "5950 host-delete checks, 552 failures" |
| A3 | 261226-192630-8d7ab6: journal host.h:368 `if (io_->syncs_need_device_flush()) { io_->flush_device(); }`, CHANGELOG.md:14 "as completion's `IO::syncs_need_device_flush()` answers"; completion:202429c CHANGELOG.md:13 "`syncs_need_device_flush`: whether a sync leaves data only in the drive's cache.", docs/mechanisms/flush-mode.md:38 "## `syncs_need_device_flush`: when the flush adds anything" |
| A4 | suite 261226-192632-fff70f passed (365 s); CI run 52037952720 pending; CI on the pushed branch; completion's suite and CI landed with completion-sync-flush-query |

CI at main journal:32dd4f3 is green (run 52023405334); the earlier remark that it failed was wrong.

## Result

<pending>

## Rulings I made

0. CMakeLists.txt is outside the file set but holds the pins and the ctest list
   (flush_by_mode); the quest's Next requires the pin bump there.

1. The predicate is named by the caller's decision (`syncs_need_device_flush`), not as an exposed
   `FlushMode`: the mode alone does not answer it (Linux's syncs reach the medium in plain mode),
   and a Host deriving it would copy completion's platform table.
2. The default is true: an IO that does not answer keeps the flush (safe; only cost).
3. Pre-existing, fixed in my file set: mutant `delete-keeps-staged`'s anchor no longer matched
   host.h (its comment gained "; a failed flush keeps it"), so mutants.py refused it.
4. N7 (the durability re-review's nit) folded into host-delete.md: "A failure in step 2's commit".

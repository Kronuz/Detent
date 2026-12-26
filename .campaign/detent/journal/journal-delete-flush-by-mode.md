# journal-delete-flush-by-mode: journal

State: working (journal side against the stated API; final evidence after completion-sync-flush-query and faultlab-sync-flush-model land)
Quest: .campaign/detent/quests/journal-delete-flush-by-mode.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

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

1. Lead opens the completion task (and the faultlab one) below; journal pins both once landed.
2. Journal side (written meanwhile, builds only with the new pins): `Host::delete_group` flushes
   only when `io_->syncs_need_device_flush()`; `PrefixIO` and `RecordingIO` forward it; mutant
   `delete-no-plain-flush` in test/mutants.py; host-delete.md (steps, ordering, cost, tests),
   sync-mode.md delete row, CHANGELOG.
3. Round: A1 strict benches (before journal:1c7dab5 full x2 as A/A band, after at head full x2,
   plain x2), A2 crash cases + fails-without at the mutant, A4 `campaign verify`.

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
| A1 | <no evidence yet> |
| A2 | <no evidence yet> |
| A3 | <no evidence yet> |
| A4 | <no evidence yet> |

CI at main journal:32dd4f3 fails (brief: "CI at 32dd4f387bbb: failed"): pre-existing, the lead's.

## Result

<pending>

## Rulings I made

1. The predicate is named by the caller's decision (`syncs_need_device_flush`), not as an exposed
   `FlushMode`: the mode alone does not answer it (Linux's syncs reach the medium in plain mode),
   and a Host deriving it would copy completion's platform table.
2. The default is true: an IO that does not answer keeps the flush (safe; only cost).
3. Pre-existing, fixed in my file set: mutant `delete-keeps-staged`'s anchor no longer matched
   host.h (its comment gained "; a failed flush keeps it"), so mutants.py refused it.
4. N7 (the durability re-review's nit) folded into host-delete.md: "A failure in step 2's commit".

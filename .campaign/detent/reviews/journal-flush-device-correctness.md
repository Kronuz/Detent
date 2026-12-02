# journal-flush-device review: correctness

Commit: journal:eac01058c77a4bf7a3e0bf1d2f877fe5cf3eef69
Verdict: CHANGES
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- A1 261201-184620-502a12 (`journal_host_test flush_device` at eac0105): exit 0, 7 checks, 0 failures.
- Fails-without 261201-184622-aeadf0 at journal:420d246 (`Host::flush_device() {}`, the only diff
  from eac0105): exit 1, 4 of 7 checks fail (one per call, each call its own, failure reaches the
  caller, flush after a failure). The mutant is killed.
- Suite 261201-184624-c176bc at eac0105 (macOS Release): 121 of 121 passed. Its build log has three
  new `-Wswitch` warnings (F4).
- CI run 46797596979 at eac0105: linux-tsan passed; linux-asan-ubsan, freebsd-x86_64 and
  linux-arm64-gcc failed (F1).

## What I checked myself

No probe jobs; the contributor's jobs and CI answer the named risks. Code reads at eac0105 and
completion:9ca83cc and faultlab:0d1d33d. Scratch dir `.scratch/detent/review-journal-flush-device-correctness/`
(`.purpose` only).

1. Wrappers: `PrefixIO` (`include/journal/host.h:62`) is the only `IO` implementation under
   `include/`, `bench/` and `examples/`; `host.h:82` forwards `flush_device` to `io_->flush_device()`,
   not to `sync_directory`. `Host::flush_device` (`host.h:121`) does the same. Test doubles:
   `RecordingIO`, `journal_reopen_test`'s and `sync_seam_test`'s wrappers forward; `inventory_test`
   and `journal_support.h`'s model throw (they never expect the call). Yes.
2. Failure: no catch on either path; `RecordingIO::flush_fails` throws `EIO` and the test checks
   the code by value (`host_test.cc:1201`). Yes.
3. The test checks counts by value (1, 3, 4, 5) and the mutant fails it (aeadf0). Yes.
4. The doc section names no platform call and overclaims (F2).
5. The faultlab pin breaks two host tests on three CI platforms (F1).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | faultlab:0d1d33d inserts `op::flush_device` after `sync_directory` in `enum class op` (`types.h:29`), so `create`, `replace`, `remove` become 4, 5, 6. `host_test.cc:286-287` and `:1165,1179` index a 6-entry `names[]` by `int(kind)`: `remove` reads past the array (UB), `create` and `replace` print the wrong name. | CI 46797596979: linux-asan-ubsan `runtime error: index 6 out of bounds` at `host_test.cc:287:30` and `:1179:32`; freebsd-x86_64 SEGFAULT and linux-arm64-gcc `basic_string: construction from null` in `journal_host_failed_close_crash` and `journal_host_staged_crash`. Passed on macOS Release (c176bc) only by luck. | Name ops with a `switch` over `fl::op` (no default, so `-Wswitch` flags the next enum addition), used at both sites. Test: the two failing tests under CI's asan-ubsan, FreeBSD and arm64 jobs, which fail at eac0105. |
| F2 | yes | defect | `docs/mechanisms/sync-mode.md` "Flushing the device on demand" (`:37-44`) and the CHANGELOG line call it the device cache flush "in any mode", and "plain included, where it is the one call that reaches the drive's cache". That holds on macOS only. Linux's `fsync`/`fdatasync` already reach the cache in both modes (the doc's own "What survives" row), and on FreeBSD it is a directory `fsync` with no cache flush guaranteed on UFS. The section never names syncfs, F_FULLFSYNC or the FreeBSD row, so a consumer relying on it for a power-loss promise (Xapiand strata) is misled on FreeBSD. | completion:9ca83cc `ARCHITECTURE.md:40`, `docs/mechanisms/flush-mode.md` "flush_device" table, `posix.h:290-300` | Add a `flush_device` row to "What each sync becomes": `F_FULLFSYNC` (through `owner.lock` or the directory) on macOS in both modes, `syncfs` on the directory on Linux, a directory `fsync` on FreeBSD with no cache flush guaranteed on UFS. Scope "the one call that reaches the drive's cache" to macOS plain. Link completion's flush-mode.md table. Make the CHANGELOG say the same in brief. Doc-only: no fails-without. |
| F3 | no | gap | `PrefixIO::flush_device` (`host.h:82`) has no test; a `{}` or `sync_directory()` mutant there survives the suite (no test calls `flush_device` on a view: `git grep flush_device` at eac0105). The docs and CHANGELOG claim it. | `test/host_test.cc:1189-1205` calls only `Host::flush_device` | In `flush_device`, call it on a group or loop view's IO and check `RecordingIO::flushes` goes up by one. |
| F4 | no | gap | The completion pin adds `SyncSite::device` and `SyncCall::syncfs`. `sync_mode_test.cc:78,280,329` don't handle them (`-Wswitch` in c176bc's log), and `sync-mode.md:91` ("equals faultlab's call_for for every site, mode and platform") now silently leaves out `device`. faultlab's `sync_site` has no `device` either (`types.h:62`), so parity cannot be checked yet. | suite 261201-184624-c176bc log lines 56, 67, 78 | Narrow line 91 to the four sites. Add `device` to the parity table once faultlab's `call_for` models it. |
| F5 | no | nit | The test's comment (`host_test.cc:1187`) says the flush reaches "never the other syncs". It checks only that no name is opened, created or removed, not `sync_directory` or `sync_files` counts. | `host_test.cc:1187,1199` | Reword the comment, or count `sync_directory` in `RecordingIO` and check it stays put. |

Note, outside this quest: other faultlab consumers that index by `int(fl::op)` hit F1's shift too.
The lead may want a sweep at faultlab:0d1d33d.

## Not run

- No local Debug or sanitizer build. F1 rests on CI 46797596979's logs.
- FreeBSD and Linux device behavior: read from completion's docs and source, not measured.
- No re-run of the suite with F1 fixed.

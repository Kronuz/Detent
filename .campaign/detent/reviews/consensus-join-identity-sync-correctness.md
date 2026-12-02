# consensus-join-identity-sync review: correctness

Commit: consensus:83c898571e499b1395ac491160732c7bbf2e4541 (the save logic; `admission_join.h` is byte-identical at consensus:854507b, whose `crash` case I probed)
Verdict: CHANGES
Date: 2026-12-02

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

The save logic is correct. The one blocking item is proof: at 83c8985 only sync counts run, and
counts cannot see ordering (R1). Its fix is consensus:854507b (faultlab linked, `crash` in ctest),
so this closes when `crash` passes there (d4612b) with its fails-without (b1b41d, 485371) and
the suite (25517d) and CI pass. No second review is needed.

## Evidence I relied on

- 261202-022009-d1c4c0 (done, exit 0, at 83c8985): `save` and `issue` pass. `save` compares
  `Syncs{fsync, F_FULLFSYNC, fdatasync}` by value per mode: macOS full gives 2/2/0 for
  `save_join_key` and 5/3/0 for `Joined::save`; plain gives 2/0/0 and 5/0/0. These match
  completion@9ca83cc: `files_sync` stages an fsync per file, then one F_FULLFSYNC per device
  (posix_sync.h `files_sync_devices`), and `sync_directory` does fsync, then `sync_call(directory)`
  (posix.h `sync_directory`).
- Not yet relied on, still pending: suite 25517d at 854507b; `crash` d4612b; its fails-without
  b1b41d (save-in-place) and 485371 (save-no-directory-sync); CI run 46861769617. The fails-without
  jobs at 83c8985 (f5fdb4, b28552, f90ab6, 411421) were cancelled as superseded and must pass at the
  landing head.

## What I checked myself

Scripts are in `.scratch/detent/review-consensus-join-identity-sync-correctness/` (`mutant.sh`,
`sweep.sh`).

1. Q1, the order in `join_detail::publish` (admission_join.h:431-456). It stages every file as
   `<name>.new`: `remove`, then `create_exclusive` (O_EXCL|O_NOFOLLOW, created 0600, then fchmod to
   the IO's mode). A secret is refused on `inspect().permissions & 077` before any write. Then
   `sync_files` on the batch, rename key and CA, `sync_directory`, rename the certificate,
   `sync_directory`, return. The data is durable before any rename, and every rename is durable
   before return, so the save is durable before the caller can send or use anything. A failure
   unwinds (the handles close first), removes every `.new` (ENOENT ignored) and rethrows. If the
   failure comes after the first directory sync, the key and CA are new and the certificate is old,
   which is the documented crash state. Torn files are possible only in macOS plain mode, and that
   is the journal's own plain promise (the `crash` control).
2. Q2, whether counts are enough: no. I ran two ordering mutants that keep every count, each in a
   fresh checkout at 854507b:
   - 261202-023014-96bdb6 `sync-after-renames` (the batch sync moved after every rename): `save`
     passes, but `crash` FAILS for both saves on both platforms.
   - 261202-023019-c728e0 `dir-sync-before-ca` (the mid directory sync moved before the CA's
     rename): `save` passes; `crash` keeps `save_join_key` ok and FAILS `Joined::save` on macOS
     full and Linux. That is the right reason: only the multi-file ordering broke.

   The control (macOS plain tears in 11 crashes) shows the model sees the IO's mode.
3. Q2, what the `crash` source covers (admission_nodes_test.cc, `crash_case`): every mutation cut,
   with 32 seeds per cut, on macOS full and Linux full. It covers `save_join_key` from an empty
   directory and `Joined::save` over a whole save. It checks each file is old or new (absent counts
   as old), the certificate is new only with the key and CA new, and every file is new once the save
   returned. That is the right property set.
4. Q3, the sweep. 261202-023736-845113 (at 83c8985, journal@dbd0dc4) is wider than 2236ae: it
   also matches unqualified `fsync`, `renameat`, `fopen`/`fwrite`, `::open`/`::write`,
   `std::filesystem` writes and `sync()`, and it covers tools/examples/fuzz. The two `include/`
   trees have no hits. The only extra hit is `fuzz/seed.cc:25` (a corpus writer, not durable state).
   A2 is complete.
5. Q4, the fails-without. Main fails only by not compiling (the old signature), which is the wrong
   reason. The mutants carry the proof:
   - `save-raw-fsync` is the original bug (a raw fsync outside the seam) and fails `save` on the
     values: no F_FULLFSYNC on macOS full, and the seam sees no fsync on Linux.
   - `save-no-directory-sync` fails on the directory-sync values.
   - `save-in-place` makes `stage` remove the live file, so the killed-save check fails.
   - `save-key-any-mode` fails the 0644-IO refusal.

   All four fail for the right reason by construction. No job result exists yet at the landing head.
6. Callers: no code outside consensus calls `save_join_key` or `Joined::save` (I grepped Detent,
   Xapiand and cluster), so the signature change breaks no build.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| R1 | yes | gap | At 83c8985, A1's only running proof is sync counts, and counts cannot see ordering: two mutants that keep every count pass `save`. The `crash` case is a stub there (`__has_include`, not in ctest). | 96bdb6, c728e0 (`save` passes; `crash` fails) | consensus:854507b links faultlab and registers `crash`. This closes when d4612b passes there, with b1b41d and 485371, suite 25517d and CI. |
| R2 | no | gap | `crash`'s fails-without mutants (save-in-place, save-no-directory-sync) are ones `save` already kills, so the ordering only `crash` proves has no registered mutant. | 96bdb6, c728e0 | Add `sync-after-renames` and `dir-sync-before-ca` (the patches in `mutant.sh`) to `admission_mutants.py`, failing `crash`. |
| R3 | no | gap | The identity directory's own entry is never synced. PosixIO makes it a caller precondition ("durably publishes this directory first", completion posix.h:74), but admission.md's save paragraph does not say so. A first join into a fresh directory can lose the whole directory on a power cut, which is the quest's own failure. The old code had the same gap (`create_directories` with no parent sync). | posix.h:74; admission.md (854507b) Joining | One sentence in admission.md: the caller creates the identity directory and syncs its parent before `save_join_key`, as for the journal's directory. |
| R4 | no | nit | admission.md says a failed "close" throws, but close errors are ignored now (`staged.clear()`, admission_join.h:440, `~PosixFile`). A PosixIO `std::runtime_error` (for example the device check in `open_file`) passes `naming` unnamed. | admission_join.h:398-404, 440 | Drop "close" from the doc, or name runtime errors too. |
| R5 | no | nit | `crash` folds whole, ordered and durable into one check, so a failure does not say which property broke. The realistic first join (key only, no CA or certificate) is covered only by generalization. | admission_nodes_test.cc `crash_case` | Split the check; optionally add a key-only `before`. |
| R6 | no | nit | 2236ae's pattern misses unqualified `fsync(` and `renameat`. The journal's A2 table omits `fuzz/seed.cc:25`. | 845113 | Cite 845113 as A2's evidence, or widen 2236ae's pattern. |

## Not run

- `crash` at the unmutated head, and its fails-without: these are the contributor's jobs
  (d4612b, b1b41d, 485371). I did not duplicate them.
- The suite, TSan and the Linux matrix (25517d, CI). Linux's `save` counts (fsync 2/5, fdatasync 0)
  run only in CI.
- Real power-cut hardware: faultfs is the model.
- Session title: I ran as a subagent, not a titled session.

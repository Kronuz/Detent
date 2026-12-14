# last-mile-reads review: design

Commit: a9f59af6
Verdict: CHANGES
Date: 2026-12-09

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Subject: `docs/design/last-mile-step3.md` (step 3, `.read` folded into a 512-byte `.image`, layout
3 to 4) and `docs/mechanisms/store-residency.md` (D201 (a)), against the code at Detent:a9f59af6.
The shape of both is right: one record read from one inode is stronger than two, the table and
`.live` keep their bytes, generation and segment ids hash the layout (`derived_ids.cc:44`, `:55`), so
no layout-3 name is ever a layout-4 one, and residency as a member of `AgentStore::Impl` keyed by
name and inode is the simple mechanism. What blocks is the upgrade path the design leans on: it
does not refuse a real layout-3 store, and rollback and version skew are unstated (F1, F2), plus
two rows of the residency lifecycle table (F3, F4). All four are text fixes plus one test each.

## Evidence I relied on

- The perf note's jobs as cited: fac827 (C2 S4 p99 1,027 us, step 7), c7d73e (marks, the 83 us slow
  `attach.metadata`), 5e1aeb (residency: S4 564 / 828 us, S1000 426 / 700 us), eddf61 (mlock refused
  at `RLIMIT_MEMLOCK` 0 and 16 KiB). I checked the arithmetic against their tables, not reran them.
- The control half of my probe 261209-043508-6ac9cb: `test_local_disk_store` passes as committed,
  including "newer ones fenced" (a newer layout makes the store open throw and keeps every file).

## What I checked myself

Scripts in `.scratch/detent/review-last-mile-reads-design/` (home checkout); rerun them at the fix.

- `layout3-refusal.sh`, job 261209-043508-6ac9cb (light, fresh checkout, exit 1 = defect
  reproduced): builds `test_local_disk_store`, runs it (passes), then deletes the two lines of its
  "table layout" case that forge a layout-2 trailing whole-table digest, so the older table is
  the current shape with its layout field lowered: exactly what a real layout-3 table is to layout-4
  code. The run throws `agent store table: digest` out of the store open: no `LayoutRefused`, no
  refetch.
- `mlock-double.sh` (`mlock-double.c`), job 261209-043509-0dc589 (light, exit 0): a 64 KiB file
  locked through two mappings under a 96 KiB `RLIMIT_MEMLOCK` gives `first: granted; second (same
  pages, other mapping): Resource temporarily unavailable`; `mmap` of length 0 gives `EINVAL`.
- Read by hand: the publish order (`agent_store.cc`: stage 382, link 393 / reuse 405 / orphan
  409, owner sync 428, payload sync 434, table sync 479, rename 483, directory sync 490, `change`
  493), startup's `verify` (`agent_store.cc:159-186`) and `rebuild_reached` (`:187-200`), `collect`
  (`:514-575`), `select_entry` (`generation.cc:139-182`), the recovery's `.image` mapping
  (`generation.cc:394-414`, `:569`), `PreparedReader::attach` (`prepared_reader.cc:106-176`),
  `TrustedRestart::open` (`trusted_restart.cc:40-70`), `make_disk_store`'s refusal
  (`disk_store.cc:478-494`), `PagedTable`'s layout check (`store_table.cc:268-279`), the reader
  core's attach (`core.cc:526-546`), and every `git grep` hit of `.read`, `ReaderMetadata`,
  `read_digest`, `agent_store_layout` and `prepared_metadata_bytes` in src, include, tests, tools,
  benchmarks, docs and the Python verifiers (`verify_local_format.py` is the one table parser;
  `managed.py`, `run_relay_pages.py`, `test_restart_capacity.py`, `dense_reader_measure.py` import it).

Answers to the five questions:

1. **Crash and atomicity.** Holds for publish, republish and collection. A cut before the rename
   (`:483`) leaves names no table reaches; a torn `.image` linked at `:393` before its sync at
   `:434` is never selected, and the same id's next publish unlinks and relinks it (`:409`).
   After the rename every payload was synced first, and `verify` must check size 512 and both
   halves' digests (the design says so). Root and metadata come from one `pread` of one
   descriptor, so they cannot come from two incarnations. The refusal path is where it breaks: F1.
   Decision 4 (collect any `generation-<32 hex>.<suffix>`) neither leaks a refused store's `.read`
   nor deletes anything a reader holds: held generations keep every name (`:533-553`).
2. **Completeness.** Sources are covered except `store_table.cc`'s older-layout branch (F1) and
   its test. Missing from the list, non-blocking: N5. No product reader accepts layout 3 after the
   bump: `PagedTable` refuses any layout but the current one, and the Python parsers go through
   `table_entries`.
3. **Latency.** Grounded but optimistic: N1.
4. **Residency's lifecycle.** Lock and unlock pair across select, republish, collection and
   shutdown. Locks end with their mapping, so none outlives it. Two holes: a grown `change` can be
   locked twice (F3), and a file that is absent or does not map is reported as an mlock refusal
   and stops the walk (F4). Several images are covered by stopping at the first refusal, and
   `limit` is reported.
5. **Rollback.** Neither direction refetches cleanly at this design: F1 (upgrade) and F2
   (rollback and skew). Neither loses data: the store is a copy the agent refetches, and the old
   files stay until collection.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | A real layout-3 store is not refused at layout 4. `PagedTable` recognizes an older layout only by layout 2's shape (a 64-byte header and a trailing whole-table digest, `store_table.cc:272-277`); a layout-3 table (72-byte header, index digest, pages) fails `refuse(..., "digest")` as a plain `TableRefused`. `make_disk_store` catches only `LayoutRefused` (`disk_store.cc:484`). Its generic catch swallows the reader's failure, then `AgentStore` startup's `decode_table` (`agent_store.cc:234`) throws out of `make_disk_store` (`disk_store.cc:494`), so the agent does not start and nothing is refetched. Decision 3 asserts the refusal, and the Sites list omits `store_table.cc`. `test_disk_store.cc:319-320` forges a layout-2 trailer, so the suite would stay green while every real upgrade fails. D43 asks for "one case (refuse, refetch) … whatever its version". | probe 261209-043508-6ac9cb: "agent store table: digest", exit 1; control passes | Refuse any whole `DTTABLE1` of a lower layout as `LayoutRefused` with no per-version shape check (D43), and add `store_table.cc` to Sites. Test: `older_layouts`' "table layout" case lowers the field of a current-shape table without forging a trailer (the probe's edit); it fails without the fix (the probe is that fails-without). |
| F2 | yes | gap | Rollback and version skew are unstated, and the release candidate tests both. (a) A rolled-back agent (layout 3) meeting a layout-4 table refuses it as newer (`store_table.cc:279`, `store_table.hh:68-70`). The store open throws and the agent does not start until someone removes the store. The suite asserts this ("newer ones fenced", passing in the probe's control). (b) In-process readers of the old library keep answering stale from the generations they lease (D4) and fail every new attach on a layout-4 table. Readers of the new library fail against a layout-3 table until the agent has refused it and published. (c) Between the refusal and the first publish, readers get `GenerationUnavailable` (no `selected`). | `store_table.cc:279`; `test_disk_store.cc:334-345`; `core.cc:514-519` | An "Upgrade and rollback" section in `last-mile-step3.md` stating (a) to (c) and the RC's rollback procedure. The owner chooses: 1. keep fencing newer layouts, with rollback meaning removing the store directory, documented for the RC; 2. refuse and refetch a newer layout too (D43's "whatever its version"), which helps only rollbacks to binaries that carry it, not to `main` today. The text is blocking; the choice is the owner's. |
| F3 | yes | gap | Residency can double-lock `change`. The publish row "wire … when `change` grew, its new mapping" does not say the old mapping is unlocked and unmapped first, nor that `wired` counts the file once. The kernel counts two locked mappings of the same pages twice against `RLIMIT_MEMLOCK`, so near the limit the new lock is refused (the walk stops, state partial) and the counters can count `change` twice. | probe 261209-043509-0dc589: second lock of the same pages `EAGAIN` at 96 KiB | State the order: the old `change` mapping is unmapped before the grown file is mapped and locked (or only the grown tail is mapped), and `wired` counts each name once. Test 1's second publish adds a namespace so `change` grows, under a limit above `wanted` but below `wanted` plus `change`'s size, and asserts on with `wired` equal to `wanted`. |
| F4 | yes | gap | The residency lifecycle table has no row for a wanted file that is absent or does not map for a reason other than the limit. Startup keeps a failed namespace's names reached (`agent_store.cc:241-246`), so its missing `.image` or pack is wanted. A fresh store has no `selected`, and the error list omits `ENOENT` and `EACCES`. As written ("any other `mmap` or `mlock` failure: the same as a refusal", "stop at the first refusal"), one missing file stops the walk and reports "mlock refused (ENOENT)": a false refusal, and the rest of the store goes unwired. | `store-residency.md` lines 28-32; `agent_store.cc:241-246` | `wanted` is the existing files of non-failed entries. An open, stat or `mmap` failure skips that file and counts it apart from refusals. Only `mlock`'s `ENOMEM`, `EPERM` and `EAGAIN` stop the walk. Test: a store with one namespace's pack removed (failed at startup) wires every other file and reports on with no refusal. |
| N1 | no | gap | C2 S4's 0.94 to 0.96 ms subtracts the marks build's slow median (c7d73e, the median of the 16 slowest reads) from a non-marks p99 (fac827). The p99 read's own `attach.metadata` can be smaller, so the honest range is about 0.94 to 0.99 ms. The 512-byte read stays one page and adds nothing measurable. The design says the exclusive before/after decides but not what follows a miss. | perf note, "Step 7's remainder" | Say that step 3 stays (owner-ruled), that C2 S4 then becomes A4's gap, and name the next lever (skipping the adoption re-check, about 20 us slow; or a collection count in `change`, another format change). |
| N2 | no | gap | Residency has no cap of its own. On macOS `RLIMIT_MEMLOCK` is unlimited by default (`ulimit -l` unlimited here, `vm.user_wire_limit` 27 GB), so the agent wires the whole store whatever its size. On Linux, one mapping per file (6,003 at S1000) counts toward `vm.max_map_count` (65,530); near it the agent's own later `mmap`s fail. | `store-residency.md` "What is wired"; perf note "Residency, if the owner takes it" | The owner's call: keep (D201 says within `RLIMIT_MEMLOCK`), or add a byte or mapping cap option. |
| N3 | no | nit | "Logs a line when they change": `wired` moves at every publish that adds a segment, which makes one log line a publish. The log examples and test 3 cover on and off, not partial. | `store-residency.md` lines 40-46, 63 | Log on a state change (on, partial, off) and on a new refusal; test the partial line too. |
| N4 | no | nit | Test 2 under root or `CAP_IPC_LOCK` on Linux is granted despite limit 0. On macOS, `msync(MS_INVALIDATE)` fails on pages wired in the same process, as the probe already counts (`last-mile-reads-probe.cc:525-526`). | `store-residency.md` tests | Skip test 2, or report it, when privileged; count `msync` failures and do not fail on them. |
| N5 | no | nit | Sites omits `docs/DISK_LIFECYCLE_ARCHITECTURE.md:7` (startup checks `.read`), `reader_metadata.{cc,hh}` (decision 6 removes `validate_reader_metadata_prefix`), the second `trusted_file` of the recovery (`generation.cc:569`), and `test_disk_store.cc` (F1). Frozen measurement sources under `docs/measurements/` name `ReaderMetadata`; CI does not build them. | `git grep` at a9f59af6 | Add the four; leave the frozen records alone. |
| N6 | no | nit | Two residency events have no row: a refused store (`selected` removed before `AgentStore` opens, so only `change` is wired) and a publish that throws (nothing changes; the store is poisoned until restart). | `disk_store.cc:482-487`; `agent_store.cc:505-508` | Add both rows; each does nothing. |
| N7 | no | nit | `DiskLedger::generation_peak`'s table constant `64 + 137 + 255 + 32` is layout 2's header and entry. Step 3 edits the same function (5 entries to 4). | `disk_ledger.hh:52` | Correct it there or leave it; outside the bar. |

## Not run

- No build of step 3 or of residency: neither exists yet. No exclusive measurement. N1 is
  arithmetic on the cited jobs.
- No Linux run: the mlock double-count probe ran on macOS only (Linux's `locked_vm` counts each
  locked VMA, so I expect the same result there, but did not run it). The `CAP_IPC_LOCK` and
  `max_map_count` notes are from the man pages, not runs.
- I did not run the in-process reader skew in F2 (b); it follows from `core.cc:514-519` and
  `generation.cc:127-131`, and F2 asks the design to state it, not to change it.
- The worktree holds uncommitted residency code (`store_residency.{hh,cc}`,
  `test_store_residency.cc`, and edits to `agent_store.cc`, `disk_store.cc` and
  `test_disk_store.cc`). I reviewed the design at a9f59af6 only, cited lines at that commit, and
  read none of that code.

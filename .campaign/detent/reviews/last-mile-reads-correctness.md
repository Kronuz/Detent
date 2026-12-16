# last-mile-reads review: correctness

Commit: bc37e3ce
Verdict: CHANGES
Date: 2026-12-09

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Subject: the three parts at Detent:bc37e3ce (code identical at the branch head Detent:71a1f3ad,
which adds only journal lines): residency (`store_residency.{hh,cc}`, `agent_store.cc` `wire`), the
layout rule (`store_table.cc:273`, `disk_store.cc:484-491`), and step 3 (one 512-byte `.image`,
layout 4). Durability questions carried. The publish, collection and reader halves are right; the
layout rule's refusal is only reached for a store whose table fits one entry's bound, so a
foreign-layout store with many namespaces (the release workload's S1000 shape) does not refuse
and refetch: the agent fails to start (L1).

## Evidence I relied on

- 261209-064038-c56513 (light, at bc37e3ce, exit 0, read whole: "100% tests passed out of 13",
  no FAIL): crash matrix with `one_record`, agent store (incl. `collection_suffixes`), disk store
  (`other_layouts`, `residency_reported`), reader metadata, trusted restart x6, reader core, partial
  reclaim, read counters.
- Pins 261209-064057-013d77 (exit 0).
- Residency fails-without at mutants parented on Detent:598bbf79 (store_residency.cc and
  test_store_residency.cc unchanged since): 354f69 (unreported), 191492 (refusal-throws), 0043c4
  (double-lock), 927b04 (skip-stops), each exit 8. Their head run at the current code is
  261209-064141-de44a2 (queued when I wrote this).
- Design review's probes 6ac9cb and 0dc589 for F1 and F3's premises.

## What I checked myself

Scripts in `.scratch/detent/review-last-mile-reads-correctness/` (home checkout); rerun at the fix.

- `wide-foreign-table.sh`, job 261209-064703-33a6a2 (light, fresh checkout at bc37e3ce, exit 1 =
  defect reproduced, log read whole): `other_layouts` with the published table widened by N extra
  entries before its layout field is rewritten. N=3 (730-byte table, under `table_bytes(1)` = 1,176):
  all three foreign cases refused once and refetched, the test passes. N=40 (6,182 bytes): the store
  open throws `agent store table: layout`, test exit 1.
- Read by hand at bc37e3ce, answering the five questions:

1. **Crash safety.** Publish order `agent_store.cc`: stage under `.tmp-` (413, 416), link or reuse
   or unlink-and-relink an orphan (424, 436, 440), sync owner records (459), sync payloads incl.
   `.image` (465), write and sync the table (502-510), rename over `selected` (514), sync the
   directory (521), bump `change` (524), then `wire` (540). Nothing reaches a generation before the
   rename, and every payload is synced before it. A reused reached name is compared over all 512
   bytes (`file.sum = digest(generation.image)`, :376; check :433), so a stale or corrupt metadata
   half under a reached name is a `ReachedNameMismatch`, not a reuse (crash test 3, mutant
   reuse-root-only). The reader takes root and metadata from one `pread` of one descriptor whose
   size must be exactly 512 (`generation.cc:148-156`, `generation_file_access.hh:34`), so neither a
   torn image nor two generations' halves can pair; attach checks the root's digest against the
   entry and binds the metadata to it (`prepared_reader.cc` attach). Trusted restart opens `.image`
   a second time but binds the tail by `root_checksum` and `.live`'s `read_digest`
   (`trusted_restart.cc:47-70`). Collection unlinks a generation's lease (exclusively leased) before
   its other names (`agent_store.cc:588`, `:593`); a cut between them leaves names with no lease,
   which the next collection removes. The any-suffix rule (`names.hh:43`) only groups unreached
   names, so nothing reached is deleted, and a stray beside a reached generation goes alone
   (`collection_suffixes`). A cut after `io->remove("selected")` (`disk_store.cc:489`, no directory
   sync) at worst brings `selected` back, which is refused again: idempotent, not a loop.
2. **The layout rule.** `PagedTable` refuses any other layout on its field alone (`store_table.cc:273`),
   and `decode_table` goes through it, so no product path accepts layout 3; nothing in src, include,
   tools or bindings opens `.read` (`git grep`). The one-namespace store is refused once and refetched
   with its generation recovered (`other_layouts`). The many-namespace store is not: L1.
3. **Residency.** Lock and unlock pair: every mapping is unmapped when its name leaves the wanted
   set, when a `changes` file's device, inode or size moved (before the new one is mapped: F3), when
   its name no longer stats, and in the destructor; collection unlinks only unreached names, and the
   wanted set is a subset of the reached one. Only `selected` and `change` can change under a wired
   name: other reached names are reused, never relinked. No double lock. A failed open, stat, `mmap`
   or a non-limit `mlock` error is a skip (`store_residency.cc` skip paths), only ENOMEM, EPERM and
   EAGAIN refuse, at most one refused call a pass, and `wire` is noexcept (never an error). Counters
   are recomputed each pass from the held mappings and the stats; the tests check them by value
   against sums of the directory.
4. **Tests** check values (record bytes, digests, names left, usage against the census, residency
   counters against summed files). Each step 3 rule has a mutant job (25bcc3, ead6b0, 097823, 9bb19a,
   7e2ded, queued when I wrote this); the layout rule's mutants (4cb955, e3cc43) ran before
   `store_table.cc` changed at Detent:e81150c5. No test covers L1, and none drives a real partial pass.
5. **Perf claims.** Below, P1. C2 S4's step 3 before/after (8719ce) had not run; the perf note
   claims nothing for it yet.

F1-F4 and N1-N7 of the design review: F1 honored for the one-entry table only (L1); F2's section
is in `last-mile-step3.md` and the code takes option 2 (newer refused too), but `store_table.hh:68-70`
still says a newer layout fences (L2); F3, F4, N1, N3, N4, N5, N6 honored; N2 is the owner's,
recorded; N7 left as the review allowed (L4).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| L1 | yes | defect | A foreign-layout store with more namespaces than one table entry's bound is not refused and refetched; the agent does not start. `make_disk_store`'s refusal pass calls `read_generation_selection(directory)` (`disk_store.cc:486`), which reads `selected` through `read_selected` with an empty name and so a bound of `table_bytes(1)` = 1,176 bytes (`generation.cc:189`, `:123`). A larger table fails that `require` before `PagedTable` sees the layout field, the generic catch (`disk_store.cc:490`) treats it as damage, then `AgentStore::startup`'s `decode_table` (`agent_store.cc:261`) throws `LayoutRefused` out of the store open. Seven or more namespaces cross the bound; S1000 (1,000 namespaces) is the release workload. The layout 4 bump makes every existing store foreign, so this is the upgrade path. `other_layouts` publishes one namespace, so it passes. The same one-entry read means a multi-namespace store's older-root refusal (`generation.cc:167`) is never reached either (on main already). | probe 261209-064703-33a6a2: N=3 (730 bytes) refused and refetched; N=40 (6,182 bytes) "agent store table: layout", exit 1 | Decide the refusal from the whole table: read it with the store bound (`read_store_table`), or better, refuse inside `AgentStore::startup` when `decode_table` throws `LayoutRefused` (remove `selected` there, under `owner.lock`, which also stops the refusal pass removing a running agent's `selected` before the lock is taken, L3). Test: `other_layouts` with a table of more entries than `table_bytes(1)` holds (the probe's N=40 edit), failing without the fix. |
| L2 | no | nit | `store_table.hh:68-70` says a newer layout "is not this agent's to remove: it fences like damage"; the code refuses and removes it (`store_table.cc:273`, test "newer table"). | `store_table.hh:68-70` | Say any other layout, older or newer, is refused once. |
| L3 | no | gap | The refusal pass removes `selected` (`disk_store.cc:489`) before `AgentStore` takes `owner.lock` (`agent_store.cc:235`). A second agent started over a running one (an overlapping restart across the bump, or a rollback that carries the rule) removes the running agent's table, and its readers get `GenerationUnavailable` until its next publish. On main for older layouts; this quest widens it to newer ones. | `disk_store.cc:484-491` | Folded into L1's preferred fix; otherwise state it. |
| L4 | no | nit | `DiskLedger::generation_peak`'s staged-table constant is layout 2's (`64 + 137 + 255 + 32`, `disk_ledger.hh:52`); a layout 4 one-entry table is up to 784 bytes, and a many-entry table is far larger. Pre-existing (design N7). | `disk_ledger.hh:52` | Leave or correct with the table size the publish writes. |
| P1 | no | gap | C3 with residency is labeled "met" on pooled p99 0.94 / 0.93 ms with 58 and 73 us of margin, while the head's own A/A at p99 is -30 us (S4) and -213 us (S1000), 6 of S4's 12 runs are over 1 ms, and p99.9 is 1.11 / 1.03 ms. The note states the tail honestly, but S1000's margin is inside its A/A, so "met" is not settled. Both were measured at Detent:71bcffee, before step 3; A3 still needs jobs at the landed code (`campaign status`). | perf note "Release table", d47571, 9f1ce8 | Label them "at the bar within the A/A" (or rerun with more samples at the landed head), and record C2 S4's step 3 result (8719ce) whichever side of 1 ms it lands. |
| T1 | no | gap | No test drives a real partial residency pass (some files wired, then the limit); the partial state is tested only through `residency_line`. | `test_store_residency.cc:362`, `:369` | Optional: a child under a limit between `change` and the whole set, checking state Partial and the counters. |

## Not run

- Linux: no residency run (`posix_fadvise`, `CAP_IPC_LOCK`, `max_map_count`); CI's.
- Sanitizers: CI's.
- C2 S4's step 3 before/after (8719ce), the smoke (eaf5c4), the native suite (0e4e8f), the step 3
  fails-without jobs and de44a2 were queued or running when I wrote this; I did not read them.
- I did not measure anything; P1 is arithmetic on the perf note's tables.
- No kill-at-every-syscall run beyond the existing crash matrix (c56513 covers it, with `one_record`).

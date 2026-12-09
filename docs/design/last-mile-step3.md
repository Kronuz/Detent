# Last-mile step 3: the reader metadata in the image record

Owner ruling D201 (b): R2 folds `.read` into `.image`, a format change, after one design review. This
note is that review's subject. Measurements: [`docs/perf/last-mile-reads.md`](../perf/last-mile-reads.md)
("Step 7's remainder", "Step 3, sized"). Greenfield (D43): no reader or writer of the two-file layout
stays.

## Decisions

1. **One record.** A generation's `.image` holds its 320-byte paged root, then its 192-byte reader
   metadata: 512 bytes (`image_record_bytes = paged::root_bytes + prepared_metadata_bytes`, beside
   `prepared_metadata_bytes` in `include/detent_local/generation.hh`). The metadata's bytes are
   today's `.read` exactly (`DTREAD02`, its own SHA-256 at 160); the codec in `reader_metadata.cc` is
   unchanged. The `.read` name goes away: `GenerationFile::ReaderMetadata` leaves `names.hh`.
2. **The table and `.live` keep their bytes; two meanings narrow.** The entry's `root_length` stays
   320 and `root` stays the SHA-256 of the root's 320 bytes, so `Descriptor::checksum` keeps meaning
   the paged root everywhere (reuse, compaction, recovery, `metadata.root_checksum`). The entry's
   `read` and `.live`'s `read_digest` become the SHA-256 of `.image`'s bytes 320 to 511. No table or
   `.live` encoder changes.
3. **The layout moves: `agent_store_layout` 3 to 4.** It is the one format marker. A table of any
   other layout, older or newer, is refused once (`LayoutRefused`) on its layout field alone, with no
   check of that layout's shape: `selected` is removed and the agent bootstraps a full copy (D43; rc5's
   design D5). `PagedTable` decides it (`store_table.cc`), built ahead of step 3 with the review's F1
   test: the current table with only its layout field lowered or raised is refused once and
   refetched. Generation ids hash the layout (`derive_generation`), so no name of a layout 3 store is
   ever a layout 4 generation's.
4. **Collection takes every name of a generation.** `parse_generation_name` keeps the three suffixes
   it writes (`.lease`, `.image`, `.live`) for every check, and collection treats any other
   `generation-<32 hex>.<suffix>` as its generation's: a refused store's `.read` files are removed
   with their generation, not left unreached and counted forever. This is one suffix-agnostic rule,
   not a recognition of `.read`. Alternative: leave unknown names alone (today's rule) and accept that
   a pre-release store refused once keeps 192 bytes a generation; recommended against.
5. **The reader adds no check and drops none.** It reads `.image` once (512 bytes, one page), checks
   the root against the entry's `root` (as `attach` does now), decodes the metadata (its own digest)
   and binds it to the root (`metadata.root_checksum == descriptor.checksum`, the counts against the
   root's), as it binds `.read` now. Both halves come from one open of one file, so they cannot come
   from two incarnations of a name.
6. **Dead code goes.** `PreparedReader::metadata_ready` has no caller; nor has
   `validate_reader_metadata_prefix` outside its own test. Step 3 removes them. `describe` stays: the
   tests' record helpers (`trusted_records.hh`, `prepared_client_probe.cc`) build metadata with it.

## Sites

Sources, about 45 sites in 14 files:

| File | Site |
|---|---|
| `src/detent_local/paged_publication_artifacts.cc` | one `.image` artifact (root then metadata); no `.read` artifact; `live.read_digest` over the tail |
| `src/detent_local/agent_store.cc` | `read_name`; `verify` (size 512, root and tail digests against the entry, `.live`); `publish` (`entry.root`, `entry.read` from the halves; the staged file's sum over all 512 bytes, which the reused-name check compares); `rebuild_reached` |
| `include/detent_local/agent_store.hh` | `PreparedGeneration::read` goes; the startup comment |
| `src/detent_local/disk_store.cc` | the artifact census (no `ReaderMetadata` kind) |
| `include/detent_local/disk_ledger.hh` | `generation_peak`: one file fewer (4 entries, not 5) |
| `src/detent_local/trusted_restart.cc` | metadata from `.image`'s tail, not `.read`; `live.read_digest` over the tail |
| `src/detent_local/generation.cc` | `select_entry` reads and checks 512 bytes; the recovery's `.image` mapping (both `trusted_file` sites' size, the root hash over the first 320 bytes) |
| `src/detent_local/generation_file_access.hh` | `Selected` carries the metadata bytes beside the root |
| `src/detent_local/prepared_reader.cc`, `.hh` | `attach` decodes `Selected`'s metadata (no open); `record`'s `.read` case; dead code (decision 6) |
| `src/detent_local/names.hh` | the suffix; collection's generation rule (decision 4) |
| `include/detent_local/derived_ids.hh` | the layout |
| `src/detent_local/store_table.cc` | another layout is `LayoutRefused` on its field alone (built: review F1) |
| `src/detent_local/reader_metadata.cc`, `.hh` | `validate_reader_metadata_prefix` goes (decision 6) |
| `docs/DISK_LIFECYCLE_ARCHITECTURE.md` | startup checks `.image`'s two halves, not `.read` |
| `include/detent_local/store_table.hh`, `src/detent_local/live_record.hh` | the `read` field's comment |

Tests, about 80 sites in 16 files: `test_reader_metadata.cc` (17; the prefix cases go with decision
6), `test_reader_core.cc` (16: the tests that hide `.read` to make an attach fail hide `.image`, with
the same `GenerationUnavailable` outcome), `test_agent_store.cc` (12), `test_paged_publication_artifacts.cc`
(7), `test_paged_root_partial_reclaim.cc` (6: cut `.image` records of every length 0 to 512),
`trusted_records.hh`, `agent_store_fixture.hh`, `test_agent_store_crash.cc`, `test_trusted_restart.cc`,
`test_foreign_generation.cc`, `test_prepared_collection.cc`, `test_paged_root_reclaim.cc`,
`test_read_counters.cc`, `prepared_client_probe.cc`, `derived_names_grep.sh`, `test_disk_store.cc`
(F1's layout cases),
`tests/detent_delivery/verify_local_format.py` (layout 4, a 512-byte `.image`, no `.read`), and the
CMake list. Docs naming `.read`: `docs/LOCAL_IMAGE_FORMAT.md`, `docs/HOW_IT_WORKS.md`, the mechanisms
(`trusted-restart.md`, `dense-pages.md`, `generation-writer.md`, `sync-groups.md`, `read-counters.md`).
A diff of 300 to 500 lines.

## Upgrade and rollback

1. **Upgrade (layout 3 store, layout 4 agent):** the agent refuses the table once, opens empty and
   refetches; the old generations' files go at collection unless a reader holds them.
2. **Rollback (layout 4 store, a layout 3 agent that carries the rule):** the same, in the other
   direction. A rollback to a binary without the rule (`main` before this quest lands) fences on a
   newer table: rolling back to it means removing the store directory, which the RC states.
3. **Readers across the skew:** an in-process reader of the old library keeps answering from the
   generations it leases (D4) and fails each new attach on a table of the other layout; a reader of
   the new library fails against the old table until the agent has refused it and published.
4. **Between the refusal and the first publish** readers get `GenerationUnavailable`: there is no
   `selected`.

## Crash and atomicity

The publish order does not change (`AgentStore::publish`): every file staged under `.tmp-`, linked
to its name, owner records synced as a group and payloads (`.image`, `.live`, packs) as another, the
table written, synced and renamed over `selected`, the directory synced, then `change`. Nothing
reaches a generation before that rename.

1. **A cut before the rename** leaves names no table reaches: `.tmp-` names go at startup, the rest
   at collection. A cut `.image` of any length is one of them; the partial-reclaim test cuts it at
   every length.
2. **A cut after the rename** finds an `.image` synced before it. Startup's `verify` checks its size
   (512), the root's digest against `root`, the tail's against `read`, and `.live`'s bindings; a
   mismatch fails that namespace (D10's repair), as a bad `.read` does today.
3. **One file is stronger than two.** Today a reader reads `.image` before its lease and `.read`
   after it, from two opens, so the pair can in principle come from two incarnations of a reused
   name and only the `root_checksum` binding catches it. After step 3 both halves come from one read
   of one inode, and the binding still holds.
4. **A collection between `select_entry` and the lease** removes `.image` with the lease. Today a
   `.read` missing after the lease throws `GenerationUnavailable`; after step 3 the reader never
   opens a second record: an `.image` missing at `select_entry` retries (as now) and a lease missing
   retries (as now). One error path fewer.

## C2 S4's p99: what step 3 removes and what stays

From strict 261208-192437-c7d73e (marks, head Detent:4c489d1e; "full" the median of twelve runs'
medians, "slow" the median of the 16 slowest unchanged reads), against the 1,027 us p99 of fac827:

| What | Full | Slow | After step 3 |
|---|---|---|---|
| `attach.metadata`: `.read`'s lookup, open, owner and ACL check, read, decode | 36 us | 83 us | gone but the decode (about 1 us) |
| first touch: 1 to 3 never-verified pages of the full segment hashed (`page.verify`, `page.first_touch`, over the changed read's) | 32 us | about 75 us | stays: the trust model hashes each page before its first use |
| step 7's name check of each carried offer, at every table built (`generation`) | 17.6 us | 52.2 us | stays |
| the adoption's name check (`seg.bitmap`) | 13.6 us | 32.2 us | stays |

Step 3 does not touch the other three; each is a check the tests require (`shared_chain`,
`replaced`; perf note "What a reader change could still take").

## Expected

- **C2 S4 unchanged, p99:** about 0.94 to 0.99 ms. 83 us is the marks build's slow median (c7d73e),
  subtracted from a non-marks p99 (fac827); the p99 read's own `attach.metadata` may be smaller, and
  the 512-byte read stays one page. Margin 10 to 60 us: thin. The head's 16 slowest unchanged reads
  in c7d73e sat at 1.00 to 1.19 ms, so some runs' p99 may stay over. The exclusive before/after
  measures it. Step 3 stays either way (owner-ruled); on a miss, C2 S4 becomes A4's gap, and the next
  levers are skipping the adoption's re-check (about 20 us slow, which `replaced` forbids today) or a
  collection count in `change` (another format change).
- **C2 S4 changed, p99:** 862 us to about 0.78 to 0.80 ms. **C2 S1000:** 35 to 47 us off p50.
- **C3, unlocked:** 0.20 to 0.25 ms off p50 (`attach.metadata` is 243 us of S4's 2,028 us of marks,
  225 us at S1000): still over, 2.0 and 2.4 ms. **C3 with residency** (D201 (a)): 36 to 83 us more
  margin under 0.56 / 0.83 ms (S4) and 0.43 / 0.70 ms (S1000).
- **Publish:** one file fewer to create, link and sync per generation; not on the bar.

## Cost and order

The file set widens to the sources and tests above. One round: the code, the tests by value (a
512-byte `.image` attaches; a 320-byte one or a `.read` beside it is not read; a cut `.image` at
startup fails the namespace; a refused layout 3 store collects its `.read` names), a fails-without at
a mutant that reads the metadata from a separate record, the suite, and one exclusive before/after of
C2 S4 and C3 against the quest head before it.

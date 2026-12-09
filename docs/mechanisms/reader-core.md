> Status: CURRENT (2026-11-23) Reader design D1, D2, D4, D5, D7 (C++), D10 (`docs/design/reader.md`, step S6), over namespace delivery's table (an entry per namespace, D150).

# Reader core

How `libdetent_reader` answers a lookup from the agent's mapped generation with no lock, allocation or syscall once warm, switches generations without a thread, and survives `fork`. Code: `src/detent_reader/core.cc`; public faces `include/detent/reader.h` (C ABI) and `include/detent/reader.hh` (C++); test seams `src/detent_reader/testing.hh`.

## Objects

```
detent_reader (handle)
  directory fd (trusted once)   ring[4]: Slot { 64 padded counters, atomic View * }   current (seq)
                                                       |
                  View (immutable): change *, store_seen, table *, entries[] (by name)
                         /                      |                         \
  Change { ChangeMapping, dev/ino, views }      |             Entry { name, Generation *, sequence *, seen }
                       Table { StoreTable, sequences[], views }          |
              Generation { name, slot, AttachedGeneration (lease fd, records), PageTable, PagedReadState, views }
```

- A **Generation** is one attached table entry, named by its namespace and `change` slot: the lease descriptor holding a shared `flock`, the checked records from `PreparedReader::attach` (which takes the store's directory descriptor, so attach never repeats directory trust), a `PageTable` (D3's segment table and verified bitmap; destruction drops its hold on each segment, and the last holder unmaps it) and the `PagedReadState` a lookup walks.
- A **Change** is one read-only mapping of the store's `change` file (`docs/mechanisms/change-file.md`), a member of every view built over it.
- A **Table** is one read of `selected`, namespace delivery's table (`namespace-delivery.md` D8): an entry per namespace, sorted by name, each naming its generation and its `change` slot (reader.md A1-A2). It keeps the sequences loaded before the read (D4 rule 1), through the highest slot it names.
- A **View** is what a lookup reads: the store word it loaded, the table it read after it, and its attached entries, sorted by name. `find` is a binary search of the attached entries alone, so a lookup's cost does not grow with the table and grows with the attached namespaces only logarithmically: over 20,000 knob pairs, a hot lookup's p50 is 958 ns with 1 namespace and 1,017 ns with 1,000 attached (steady_clock per call included; 0 allocations), and scattered lookups 1,503 and 1,280 ns (`benchmarks/reader_namespaces.sh`, job 261123-204301-53e01c, strict). Generations, tables and changes carry a count of the views holding them; only the holder of `refreshing` changes those counts, so they are plain integers.

## A lookup

1. Validate `ns:key` (split at the first colon, each part 1-198 name characters, 200 together) and the handle's namespace list (`DETENT_NOT_OPENED`). No handle state is touched for a refused name.
2. Pin (D5): load `current` (acquire), add 1 to this lookup's stripe of slot `current % 4` (seq_cst), reload `current` (seq_cst); a different value undoes the increment and retries. The stripe is a hash of a stack address (`>> 12`, multiplicative hash, 64 stripes), computed once per lookup.
3. Find the namespace's entry. Load its sequence (acquire) through the view's slot pointer. Equal to the entry's `seen`: walk the generation, evaluate (`detent::local::evaluate`), unpin. That is the warm path: two read-modify-writes on the stripe's line, two loads of `current`, one load of the sequence, the trie walk, and no clock, lock, allocation or syscall. Each page on the walk is a slot load and a bitmap test; a verified page is answered after comparing the reference's length, keys, height and digest with its header's raw fields, as `checked_page_bytes` does, and a first touch decodes the header, compares it, verifies the page and its nodes, then sets the bit. The walk then reads the page's external count raw to place its nodes end; every node and external decode refuses an end or offset outside the page.
4. A moved sequence: unless a failure is remembered at this store word or the refusal backoff is running, try `refreshing` (compare-and-swap). The winner unpins, refreshes, and retries on the new view. Everyone else answers from the installed view without waiting.
5. No entry (first lookup in the namespace): an unchanged store word whose table does not list the namespace answers `DETENT_UNAVAILABLE`. Otherwise the lookup takes `refreshing` and attaches that namespace's entry; a loser waits on `refreshing` (C++20 atomic wait) and retries, so no lookup answers a real knob with its default because it lost the race (D2).

`detent_get` is the one lookup: every knob holds one `int64` and takes the hash and switch alike (one-knob-type); a flag is fallback 0 or 1. It writes the caller's fallback for every status but `DETENT_OK`. The C++ `Reader::get_as<T>` returns the default when the value is outside `T` (for `bool`, other than 0 or 1).

## A refresh (only the holder of `refreshing`)

1. **Free, then the next slot.** Every refresh, whatever its outcome, first frees each view outside the installed slot whose counters sum to zero (seq_cst loads), returning its mapping charge to the cap; a view a lookup pinned across a commit is freed by the first refresh after the pin drops. If slot `(current + 1) % 4` still holds a view, the publish is refused before anything is built: `refused` counts it and a backoff starts (1 ms doubling to 200 ms, reset by a successful publish).
2. **Store.** With no `change` mapped yet (Q6), the open is retried at most once per 200 ms: directory trust (`open_publisher_directory`) the first time, then `change`. `detent_refresh` also re-stats `change` and remaps a replaced file (Limit 2).
3. **Load before read (D4 rule 1).** Load the store word and the sequences through the highest slot the last table named (4,096 at first, never the whole `change`, which may be large), then read `selected` whole. A table naming a higher slot loads through it and reads again; a slot past the mapping remaps `change` first (rule 4). A first attach (not `detent_refresh`) at the installed view's store word and `change` mapping reads nothing: it takes the view's table and the sequences loaded before it, so the first lookup after `detent_open` reads `selected` no more, and a publish since the open still moves its namespace's sequence.
4. **Build.** Every attached namespace follows its entry: kept while the entry names the same generation id at the same slot, attached again otherwise (A4: a regression within one incarnation is refused); one the table no longer lists keeps answering from its generation and watches the store word, so the publish that re-adds it at any slot makes its next lookup attach the new entry. The per-transition table is `docs/design/client-local-source.md` D7. A first lookup's namespace is attached from its entry. Each entry records its slot's sequence from step 3. Attach starts from the entry step 3 read, whose `.image` record (the root, then the reader metadata) it reads once, and takes the generation's lease; a lease already gone, or an image record already gone or unlinked between its open and its check, reads the namespace's entry again through `detail::read_selected`, up to three times, then reports the namespace unavailable. Nothing new: no publish. An entry whose slot has not moved is carried as it is, without reaching the table ("The walk across a publish" below). The walk keeps the installed view's order, so the entries stay sorted by name and a first attach is inserted at its place; nothing is sorted.
5. **Publish.** Count the new view's members, store the view in the next slot (release), store `current + 1` (seq_cst), then free every other slot whose counters sum to zero.

A namespace whose attach fails fails alone: it keeps its generation and records the sequence it failed at, so it retries when that sequence moves or at `detent_refresh`, which returns the status; the handle's other namespaces publish. A first attach that fails is remembered at the store word, as below. A failure of the whole refresh (store, `change` or table) frees what it built, keeps the installed view and remembers the status at the store word the attempt read; lookups answer from the installed view (or return that status for an unattached namespace) until the store word moves or a `detent_refresh` that does not fail; the next first lookup then attaches. A publish that lands during the attempt has already moved the word, so the lookup retries at once.

### The walk across a publish

The agent moves a slot's sequence, after the rename of `selected`, for every entry whose bytes differ from the previous table's, every dropped entry and every new one (`agent_store.cc`, `publish`). A new entry takes a slot past the previous table's highest, so no slot is dropped and reused in one publish; every start bumps every word; `change` is never replaced or shrunk (`change-file.md`); sequences only grow. So when a slot's sequence, loaded before the new table, equals the `seen` an entry recorded, no publish has changed, dropped or reassigned that slot's entry since the entry's generation was taken: the new table names the same namespace, generation and slot there, and `attach(find(name), previous)` would return `previous`.

An entry is **carried** (added with its generation and slot, recording the sequence loaded before the new table, which equals `seen`; no `find`, so no table page is reached or hashed and no record opened) when all hold: the refresh is not `detent_refresh`; the new view's `change` is the installed view's file (same device and inode); the entry watches its own generation's slot; that slot was loaded and its sequence equals `seen`. Every other entry takes the full path: `find` in the new table, then the attach check.

| Entry (installed view) | Watches | Since its `seen` | Moves | The walk | Answers after |
| --- | --- | --- | --- | --- | --- |
| Attached | its generation's slot | other namespaces published, added or dropped | other slots, the store word | carries it | its generation |
| Attached | its generation's slot | its entry names a new generation, or any other field of it changes | its slot | `find`, attach the new generation (A4 check) | the new generation |
| Attached | its generation's slot | dropped (its slot perhaps reused by another name since) | its slot | `find` misses: kept, watching the store word; re-added since, `find` hits its new slot and attaches it | its last generation, or the re-added one |
| Attached | its generation's slot | its publish renamed `selected` and has not bumped yet | nothing yet | carries it | its generation until the bump; the bump moves its slot, as in row 2 |
| Attached | its generation's slot | the agent restarted (`bump_all`) | every word | `find`, attach check: same generation and slot, kept | its generation |
| Attached | its generation's slot | `change` grew past the mapping (remapped, same file) | the store word, new slots | carries it, on the new mapping's word | its generation |
| Attached | its generation's slot | `detent_refresh`, or a replaced `change` | - | `find`, attach check | as the table names it |
| Attached | its generation's slot | nothing: a first attach of another namespace reuses the installed table | nothing | carries it | its generation |
| Attach failed, same slot | its slot, from the sequence it failed at | other namespaces only | other slots | carries it, no retry | its last good generation |
| Attach failed, same slot | as above | its slot moved | its slot | `find`, attach again | the new generation, or its last good one |
| Attach failed, at a new slot (re-added) | its entry's slot, not its generation's | any | any | `find`, attach again | as the table names it |
| Unlisted (dropped, or its table page damaged) | the store word | any publish | the store word | `find`: attached when listed again, else kept watching the store word | the re-added generation, or its last one |
| `want` (a first lookup) | - | - | - | `find`, attach; inserted at its place by name | its generation |

So the walk re-checks exactly the entries whose watched word moved, those watching the store word, those watching a slot other than their generation's, every entry at `detent_refresh` or across a replaced `change`, and `want`. `test_reader_core`'s `moved_together` publishes two attached namespaces in one publish and leaves a third, reads the first, then requires the second's new value and the third's old one: a walk that carries a moved entry answers the second's old value.

The Dekker pair: a reader's seq_cst increment and recheck against the publisher's seq_cst `current` store and counter scan. Either the recheck sees the new sequence and the reader backs off without reading the view, or the scan sees the increment and keeps the view. Sequences never repeat, so a reader that pinned a reused slot fails its recheck.

## Open and close

`detent_open` copies the store path and namespace list, takes `refreshing` itself and runs one refresh that attaches nothing: directory trust, `change`, the table. A handle opened with a namespace list attaches only those; one opened with none attaches any namespace the table lists, including later ones (A2). A store with no directory or no `change` yet opens (Q6 (a)); a `selected` without a valid `change` is refused (`DETENT_SOURCE_FAILURE`, D4 rule 5); an untrusted directory is `DETENT_UNTRUSTED`. `detent_close` runs alone (D1 item 7): it unregisters the handle and frees every slot. The core starts no thread and does not use a `RetirementDomain`.

## Bounds

Each handle charges one ledger, the mapping cap `detent_open_options.mapping_bytes` (reader.md D3, D143): 512 MiB when zero or when the caller's options struct ends before the field, as main's client mapping account (`src/detent_local/view.cc`). It counts each segment mapping rounded to pages and every allocation of each generation's page table: the segment table, the segment objects and the verified bitmaps. The page table takes it as both its heap and its mapping account; the core has no heap ledger. A cap below `DETENT_MINIMUM_MAPPING_BYTES`, one full pack and its bitmap, fails `detent_open` with `DETENT_INVALID_ARGUMENT`. An attach whose segment table the cap cannot hold fails with `DETENT_NO_MEMORY`, remembered like any attach failure. A cold miss past the cap maps nothing and fails that lookup alone with the fallback and `DETENT_NO_MEMORY` (the page access raises `ReadAdmissionRefused`, a `ReadSourceFailure` to its other callers); the generation keeps answering from the segments it holds. Nothing is evicted: segments leave with the last generation holding them (a namespace's next generation shares them, "Segments shared" below), when a refresh frees its last view (step 1 of a refresh), as on main's client, whose default account refuses the same way. A full read of a store larger than the cap needs a raised cap: `tests/detent_reader/reader_capacity_probe.cc` reads a store at the default and at a raised cap. `change` is not charged; it is mapped whole.

## Segments shared across a namespace's generations (R2 step 6)

A delta publish writes a namespace's changed path into a new segment and keeps the rest of its pages in
the segments earlier generations wrote. Without sharing, the new generation's `PageTable` opens, checks,
maps and hashes those again on first reference, though the previous generation's table holds them
mapped and verified: an unchanged knob's first read after a publish spent about 100 us of its 0.47 ms
there (`docs/perf/last-mile-reads.md`, "Step 4"). Design check: lead, approved with the conditions
below (identity, chain bound, measured win, fork test).

**Rule.** When a refresh attaches generation B of a namespace whose installed generation is A
(`attach(found, previous)` with `previous` = A), B's page table is built with A's as its donor if all
hold: the refresh is not `detent_refresh`; B's cursor has A's identity and a position at or past A's
(A4 already refuses a regression within an identity); B's `maximum_overrides` is at least A's; both
tables use the same directory, publisher and ledger. B then holds a reference to each segment published
in A's slots and to each of A's offers A never adopted whose file the directory still names (device,
inode and size as at its open): its **offers**, sorted by id, fixed after construction. A miss in B
on a segment it was offered **adopts** it when the directory still names the file A mapped: the
segment's name, `fstatat`ed, has the device, inode and size recorded at A's open. B then admits it
against its own pack-count and extent bounds exactly as a segment it maps itself, takes a reference and
publishes it into its slot: no open, `fstat`, `check_generation_file`, `mmap` or hash. Any mismatch opens the file as
a miss does. A segment is reference-counted: each slot and each offer holding it is one reference, and
the last release unmaps it and returns its charge.

**Why the identity check.** A segment's id is derived from its generation's id and its number
(`derive_segment`), and a generation's id from its profile, cursor, base and ordinal, so the same id can
name a new file: a collected generation published again (`readd_same_generation`), or a file rewritten
under the name. A's mapping keeps A's inode alive, so while A's file is mapped no other file has its
device and inode; equal device, inode and size therefore name the file A checked, which A's own later
lookups read without checking again.

**Why a bit set under A answers for B.** A mark says the page's bytes hashed to its header's digest and
passed first-touch checks at A's root position and override bound. B compares the reached header with
its own reference before using any mark, and every lookup checks the reference's length and key count
against its own generation's bounds before the mark; B's other checks are implied by A's: a namespace
node's revision at most the root position, a definition's revision at most its namespace's and its
override count at most the bound all hold at a larger position and bound.

| Segment S | B built from A | Miss in B on S | B reaches a page of S | A freed (refresh step 1) | B freed | Fork prepare |
| --- | --- | --- | --- | --- | --- | --- |
| Mapped by A only | offered to B: +1 reference; B's counts unchanged | - (not offered) | - | released: unmapped | - | as today |
| Offered to A, not adopted | its file still named: offered to B, +1 reference (carried); its file gone or replaced: not offered | - | - | A's offer reference dropped | - | - |
| Offered to B, not adopted | - | its file unchanged: adopt (B's bounds admit it; refusal as for a new mapping), +1 reference, slot CAS; a lost CAS drops it and answers from the winner. Its file replaced: opened as a miss | - | A's slot reference dropped; S stays mapped by the offer | offer released: unmapped | adoption runs inside the miss's preparation admission, so a fork waits for it or it backs out before its reference |
| Adopted by B | - | a hit | marked: bounds and header compare; unmarked: first touch under B's root and limits, then the bit | stays (B's slot and offer) | both released | - |
| Mapped by B itself | - | - | as today | - | released: unmapped | as today |
| Offered, A's generation failed verification | offered as any (a page fails before its bit is set, so no mark is wrong) | adopt | first touch of unmarked pages | as above | as above | - |

**Bound.** A table holds its own slots and its offers: its donor's slots, and its donor's unadopted
offers whose files the store still holds. A namespace's segments therefore stay mapped while the
store keeps their files; collection removes a segment file no current or reader-held generation
reaches, the next table built is not offered it, and it leaves when the last table holding it is
freed. Without collection the bound is the namespace's segment files in the store. A mapping held by
two generations is charged once. Neither `detent_refresh` nor a change of identity offers anything,
so both re-verify from the files.

Tests (`test_reader_core`): `shared_segments` (an unchanged knob after a delta verifies no page again,
also two deltas later when only changed knobs were read between; after `detent_refresh`, or with every
segment file replaced by a copy under its name, it verifies its pages again; values checked),
`shared_chain` (twenty deltas with collection between: the handle maps at most the full segment and
two deltas', and an unchanged read at the end maps nothing more), `fork_adoption` (a fork while a lookup
adopts: both processes' values, and no file of the store mapped in either once it closes the handle,
counted after the in-process writer, which maps its newest generations, is gone). ASan and TSan cover
them in CI.

## Fork (D10)

The first open registers `pthread_atfork` handlers; a refused registration fails that open with `DETENT_NO_MEMORY`, and the next open tries again. Later opens read one atomic flag and take no lock, so a child forked while another thread is inside `detent_open` opens too. Live handles sit on a list under one mutex that open and close take. Prepare takes the mutex, then every handle's `refreshing` (waiting out any refresh in progress). Parent releases each and the mutex. Child zeroes every counter of every slot of every handle (its one thread is not inside a lookup, D1 item 8), releases each `refreshing` and the mutex. The child's lease descriptors share the parent's open file descriptions.

## Fork and cold preparation

Each `PageTable` has a `frozen` bit and an active-preparation count. A cold segment miss waits for an unfrozen table, increments the count, then rechecks the bit. If freezing raced admission, it drops the count and retries. An admitted miss keeps its count until its candidate is published or destroyed. The sequence is the same counter-and-recheck shape as view pinning; all gate operations are sequentially consistent.

Prepare acquires every handle's `refreshing` flag before freezing the page tables reachable from all live ring views, then waits for each active count to drain. The flags pin those generations' lifetimes. Existing pinned lookups can remain parked while forking; only cold segment preparation must finish. Parent unfreezes every table. Child zeroes inherited view pins and preparation counts, then unfreezes the tables; neither handler allocates or performs file I/O.

1. A candidate segment owns no mapping or allocation before acquiring preparation admission. The warm segment hit bypasses this admission entirely.
2. Either prepare observes an admitted miss and waits for its candidate to become reachable or be destroyed, or the miss observes freezing and backs out before allocation. The sequentially consistent store, count increment and recheck establish this ordering.
3. A failed attempt may increment after prepare has observed zero. It cannot allocate while frozen. Child clears these inherited transient counts because those parent threads do not exist there; parent retains its counts for the live threads to release.
4. Every reachable table is frozen after all handle refresh flags are acquired, so generation replacement and destruction cannot race the table traversal. Shared generations appearing in several views may be frozen and thawed repeatedly.
5. Parent and child both reopen cold admission. Parent lookups retain their pins and active counts; child starts with neither. Each process frees its own candidate ownership and all published mappings on close.

Without the freeze, a fork while one handle is parked at `LazyPageWindow::Publish` beside a second live handle leaves the child an orphaned candidate mapping: both child reads succeed, but closing both handles leaves one mapping above the baseline. `test_reader_switch`'s cold-preparation cases (admitted miss in flight, miss starting across freezing, late count after the drain) require the child's mappings and descriptors back at baseline.

## Status mapping

`GenerationUnavailable` is `DETENT_UNAVAILABLE`; `bad_alloc` and ledger pressure `DETENT_NO_MEMORY`; `system_error` `DETENT_IO`; a refused directory `DETENT_UNTRUSTED`; everything else from a record, page or `change` check `DETENT_SOURCE_FAILURE`.

A cold segment miss whose open, `fstat` or `mmap` fails for want of a resource (`EMFILE`, `ENFILE`, `ENOMEM`, `EAGAIN`, `EINTR` on open; any `fstat` or `mmap` errno) raises a `system_error`: that lookup answers `DETENT_IO` with the fallback, the generation stays usable, and the next lookup of the key retries the miss. Any other refusal of a page or segment marks the generation failed, and every later lookup in it answers `DETENT_SOURCE_FAILURE` until a new generation is attached.

## Mapped bytes after verification

A page is verified once, at first touch, and later lookups read it in place from the private mapping (reader.md Limit 5). Only the publisher's account or root can write a generation file: packs, leases, records and `change` must be owned by the publisher, have one link, no group or other write, and a mode-only ACL (`generation_file_access.hh`, `change_file.cc`). On Linux a write to the file after first touch shows in the mapping until the page is copied on write; on macOS it does not. Either way the walk stays inside the page: it places a page's nodes end from the raw external count (`paged_read_state.cc`), and `decode_node` and `decode_external` (`paged_layout.cc`) refuse any end or offset past the page's bytes, so damaged bytes give an in-page read or a refusal. `test_dense_reads`' `damaged_counts` checks that under ASan.

## File admission and replacement

Required regular files (`change`, selected records, leases and packs) open with `O_NONBLOCK` before their descriptor-based shape, ownership, link, extent and ACL checks. A FIFO therefore reaches the regular-file refusal without waiting for a peer. Regular files retain their ordinary reads and mappings; `test_reader_files` checks their value alongside six refused shapes (FIFO, directory, symlink, hard link, mode, short) of each of five files (`change`, `selected`, image, lease, pack), with a two-second alarm per child.

`ChangeMapping` retains the device and inode from the descriptor it validates and maps. Explicit refresh compares the pathname with this identity. A replacement between mapping inode A and installing its view cannot label A as inode B. `test_reader_core` replaces the file in that window, requires an explicit refresh to remap it, and checks value and revision 2 after the next publication.

## Test seams

`RecordTesting` provides a hook, on the installing thread, after a record open and before its trust check. It also names each page of `selected` a reader hashes on its first reach (`selected page`): `refresh_pages` holds the first lookup after one namespace's publish, among 300 attached, to one page. The replacement regression publishes revision 2 in that window while opening revision 1, then requires the C reader to answer value 2 and revision 2. A check that rejects the now-unlinked descriptor without retrying fails this test.

Built only into `detent_reader_hooked` (`DETENT_READER_TEST_HOOKS`): park windows `ForkPrepared`, `BeforePin`, `Pinned`, `Refreshing`, `AfterFree`, `Attaching`, `Freeing`, `ChangeMapped`, `Registering`, per-handle stats (live views, publishes, refused, attached, generations, `current`, the mapping cap and its charge) and `refuse_atfork` (a failed fork-handler registration).

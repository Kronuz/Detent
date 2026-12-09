# Local image format, version 4

The managed agent publishes immutable paged generations into the agent store, whose table `selected` names each one. A generation is a 320-byte root (`DTROOT04`) and the page packs it references. The reader and builder libraries are available through `detent::local_view` and `detent::local_builder`.

## Encoding

All integers are big-endian. The root holds:

| Offset | Bytes | Field |
| --- | --- | --- |
| 0 | 8 | Magic `DTROOT04` |
| 8 | 4 | Format, 4 |
| 12 | 4 | Root length, 320 |
| 16 | 8 | Live page bytes |
| 24 | 4 | Records |
| 28 | 4 | Namespaces |
| 32 | 8 | Pages |
| 40 | 8 | Segments |
| 48 | 8 | Reserved, zero |
| 56 | 8 | Position: the namespace cursor's place in its incarnation |
| 64 | 16 | Cluster |
| 80 | 16 | Incarnation |
| 96 | 48 | Reserved, zero |
| 144 | 4 | Profile semantic id |
| 148 | 4 | Reserved, zero |
| 152 | 8 | Profile required capabilities |
| 160 | 68 | Tree reference: content (48) and placement (20) |
| 228 | 92 | Reserved, zero |

The cursor is the W1 namespace cursor (`distribution::NamespaceCursor`): cluster, incarnation and position. Cluster and incarnation are nonzero. Namespace watermarks and definition revisions cannot exceed the position.

The table `selected` (`DTTABLE1`, layout 4, `include/detent_local/store_table.hh`) holds the store's profile and, per namespace, its namespace cursor, `change` slot, nonzero 16-byte generation identity, build ordinal, root length and the SHA-256 of the root and of the reader metadata (`.image`'s first 320 bytes and its last 192). The entry's cursor equals its root's. Entries sit in name order in 4,096-byte pages of whole entries (the last page shorter, each zero-padded after its last entry); the longest entry, 392 bytes, always fits one page. A 72-byte header (adding the page count and the highest slot plus one) and an index of each page's SHA-256 and last name precede the pages, and the table digest, SHA-256 of the header and index, follows the index. A reader checks the header, index and table digest at its read and each page when a lookup first reaches it, marking it verified (`PagedTable`, [first-read-1ms](perf/first-read-1ms.md)); a damaged page refuses the lookups that reach it. The agent's whole read verifies every page, the entry count and unique slots. Filenames derive only from the hexadecimal generation identity: `generation-<32 hex digits>.image`, its empty `.lease` and its `.live`. Knob names never become filesystem paths.

## Other layouts

No other layout is read (D43). A read takes the table's layout before any size rule: a whole table of an older layout (its 64-byte header and trailing digest, 96 bytes when empty), or a whole root of an older format whose digest its entry names, is `LayoutRefused`: the agent refuses the store once (`DiskStore::refusal()`), removes `selected`, opens empty and bootstraps a full copy; collection removes the old files no reader holds. A newer layout or format is not this agent's to remove, and a root whose digest differs from its entry's is damage: both fence the store and keep every file.

## Verification and remaining gates

The local layout, view and builder suites cover dynamic images above the former 4 MiB limit, integer extremes, malformed metadata and rows, scope rejection, one-byte work budgets, rollout evaluation, retained view lifetimes, checksum corruption, and exclusive cleanup exclusion while copied views retain a shared lease. The three suites pass on native macOS, Linux and FreeBSD, and under macOS ASan/UBSan. The Linux fixture uses explicit private permissions rather than inheriting a group-writable umask.

Managed agent/SDK refresh integration has Stage 4 component acceptance. Sustained fleet qualification remains open. Exact-base delta/progress construction is now implemented as a library, with qualification recorded below. The complete [Stage 4 acceptance gates](DISTRIBUTION_ARCHITECTURE.md#whole-component-acceptance-gates) still apply; these reader tests do not establish production or fleet readiness.

## Construction measurements

The [local image benchmark](../benchmarks/local_image_bench.cc) forms 500,000 ordered definitions in one namespace: one quarter integers and three quarters booleans with both a global percentage and a per-switch percentage. The [three fresh-process samples](../benchmarks/local-image-measurements.json) produce a 14,233,697-byte wire object and a 41,000,219-byte local image. Image construction takes 296–304 ms over 119,383 budgeted turns; the largest observed turn is 571 µs. Validation takes 84–93 ms. Across 100,000 preconstructed keys permuted through the 125,000 integer records, lookups take 143–145 ms in total.

Peak RSS is 139.6 MB, including the retained wire object, decoded definitions, complete image and prepared query strings. This corpus differs from the codec comparison workload, so its RSS is not a before/after comparison. The benchmark excludes mapping, publication durability and cleanup. It does not establish sustained refresh throughput, tail latency or an aggregate retention budget.

## Publication

`AgentStore` (`include/detent_local/agent_store.hh`) is the directory's one writer; it holds `owner.lock` exclusively for its life. A cycle stages every file under a `.tmp-` name and links it to its derived name, syncs the owner records and reused names as one group and the payloads as another, writes the new table under a `.tmp-` name, syncs it, renames it over `selected`, syncs the directory and then bumps `change`. A reused name is kept when its bytes verify. `DiskStore` prepares each cycle on the owner and runs it on a worker; the cycle's peak is reserved before it starts and settled against the store's census afterward. A cut at any primitive leaves the table that was acknowledged or the one in flight, never a mix (T7, `tests/detent_agent/test_agent_store_crash.cc`). The wiring is in [status/namespace-s7.md](status/namespace-s7.md), "Wiring".

`RecoveredGeneration` is minted only by the file reader. It binds the validated view and the table's entry to a retained directory descriptor and its device/inode identity, so a generation copied from another directory cannot substitute for that directory's own.

## Storage admission foundation

`distribution::StorageLedger` grants move-only byte tickets before allocation. `PagedStorage` keeps text and future flat rows in stable pages with intrusive metadata, charging each full page (including its header and alignment) until the allocation is freed. Allocation failure rolls back the ticket. Retirement releases one page per call and forbids further allocations once it begins. The concurrent ledger must outlive its pages and outstanding tickets; each page arena remains single-owner.

The storage test covers quota exhaustion before upstream allocation, allocation failure rollback, stable addresses across page growth and ownership transfer, alignment, arithmetic overflow, and incremental refunds. Snapshots and deltas now use this mechanism for retained rows, text, override ranges and touched-index scratch. Completion-job admission still requires integration. Its metric covers requested upstream capacity; allocator metadata, allocator caches and whole-process RSS remain separate measurements. Disk admission and lease-protected generation cleanup remain pending.

`StableRows<T>` adds a three-level directory for trivially copyable wire rows. Indexing has fixed depth, row blocks and directory nodes share the page account, and growth never copies an existing index or row. `TextRef` borrows contiguous immutable bytes copied into the same arena. These references require the arena owner to remain alive. Tests traverse 70,000 rows across directory boundaries, preserve row and embedded-NUL text references through growth, and inject quota and upstream allocation failures at each initial directory/block allocation. Removing a row retains its physical page charge. These storage tests pass on macOS, Linux and FreeBSD, and under macOS ASan/UBSan.


## Decoded wire ownership and measurements

The unreleased distribution C++ API now exposes `StableRows`, borrowed `string_view` keys/names and `WireDefinition` values. A `WireDefinition` stores the scalar default, rollout percentage and rollout value, and an offset/count range into the owning update's override table; `snapshot.overrides(flag)` or `delta.overrides(flag)` returns a borrowed range. Keep the validated update alive while retaining row, text or override references. Validated updates are move-only, and moving invalidates the source Cursor. Core `KnobDef`, `Client`, authority storage and the serialized wire/image formats are unchanged.

`Limits::storage_bytes` bounds requested row/text/index page capacity per decoded update (256 MiB by default). Page capacity and allocation hooks are configurable through the same limits. `storage_capacity()` and `peak_storage_capacity()` report admitted capacity. Failed growth fences the decoder; `discard()` invalidates the update immediately and releases pages using byte credits across turns, refunding capacity only after each page is freed. Tests inject allocation failure at every page acquisition in both fixtures, verify retained capacity through moves, and exercise zero and just-insufficient quotas. Decoder, builder and publication suites pass on macOS, Linux and FreeBSD, and under macOS ASan/UBSan.

The [paired measurements](../benchmarks/wire-storage-measurements.json) rebuild the previous decoder/builder at `dc7f34f` and run the same instrumented benchmark sources in three fresh processes per version. The 500,000-record snapshot decodes in 199–206 ms versus 362–382 ms before, with 56,139,904 bytes of admitted row/text/index capacity. Peak RSS ranges overlap (135.6–139.6 MB after, 136.3–139.5 MB before), so these samples do not establish a memory saving. The 100,000-transaction sparse delta decodes in 40–51 ms versus 63–68 ms before and admits 17,117,424 bytes. All snapshot lookup oracle sums remain 24,999,700,000.

Snapshot retirement totals 15–36 ms after versus 35–39 ms before, but the largest measured retirement turn increases to 2.53 ms (0.694 ms before). Fixed page sizes bound release work units; they do not guarantee wall-clock callback latency. These samples do not identify whether the tail comes from freeing memory or scheduling. Retirement belongs on the build/cleanup workers. Fixed control owners, lexical/scope buffers, complete pipeline admission, mapping debt and asynchronous retirement integration remain outside this row-accounting guarantee. No service throughput, infrastructure cost or power saving is claimed.


`Limits::storage_account` optionally shares a concurrent `StorageLedger` across decoded updates. Each update retains the account through its own physical page lifetime, while `storage_bytes` still enforces its per-update ceiling. Per-update capacity counters stay separate from aggregate account counters. Admission uses atomic grant/refund operations and reports quota exhaustion as `StoragePressure`, distinguishable from schema failures while preserving `length_error` handlers. A pinned validated base therefore remains charged when a second decoder fails admission or is destroyed.

The shared-account tests fill a budget just below two complete fixtures, reject the second candidate, dispose its admitted prefix, and verify that the base remains charged. They destroy the first decoder before checking retained ownership and verify that retry succeeds after the base pages are actually released. Concurrent ticket tests exercise eight grant/refund threads. This extends the row-page guarantee across owners; control objects, mapping debt and disk artifacts still need their own admission integration.

### Charged image-write buffers

`distribution::OwnedBuffer` admits its complete backing capacity, including the intrusive page header, before allocation. Initialization advances within that fixed capacity; sealing removes mutable access. `ImageBuilder::bytes()` now returns `shared_ptr<const OwnedBuffer>` rather than `shared_ptr<const string>`. This is a change to the unreleased local-image API; the existing Core, Client, CLI, binary wire and local-image formats retain their contracts.

The builder uses the validated snapshot’s storage account, so retained rows and the candidate image compete for the same quota. The publisher also charges the temporary descriptor body to that account. The compatible completion-library byte-view overload retains each immutable buffer directly, without copying it into a string. Accepted originals retain the buffer and its charge through the final authentic preparation barrier, even if the initiating builder and publisher disappear. Physical release precedes the quota refund.

Tests reject an image whose quota is one byte short after retained rows are counted, verify that the failure leaves the row charge intact, and exercise an accepted image write after all initiating facades are destroyed. All targets build, and all ten distribution/local-image tests pass on macOS. The storage, builder and publication tests also pass under macOS ASan/UBSan and on Linux and FreeBSD. This does not yet bound fixed control allocations, mapped generations or disk artifacts. An image buffer’s standalone last owner can still call `free` synchronously on its build/IO worker. The `ReadView` ownership path now retires its root and byte lease on the cleanup worker, as described below.

Receive framing now shares the same optional storage account. Encoded bodies, sealed decoded output and the fixed zstd workspace remain charged through their physical lifetimes. The receive tests cover pressure before encoded allocation and during compressed overlap, decoder fencing, a caller retaining one fragment while the next fails admission, output surviving decoder destruction, and empty compressed/uncompressed final fragments. See [the framing contract](DISTRIBUTION_ARCHITECTURE.md#framing-and-bounded-parsing) for the unreleased receive API change.

### Inline lexical scratch

Snapshot and delta schemas bound individual lexical fields at 200 bytes. They now use an inline MessagePack token buffer instead of allocating a string per token. Only the populated prefix is copied; returned tokens own that prefix. The generic MessagePack `Decoder` and `Token` retain their string-based API. Oversized fields are rejected from their declared length before payload copying, and tests cover fragmented 200-byte strings, embedded NUL bytes, independent token copies and fencing at 201 bytes. Fixed decoder state still needs its own control-allocation charge.

The [paired 500k measurements](../benchmarks/inline-token-measurements.json) rebuild the previous parser at `70e3df5` and use the unchanged image benchmark in three serial fresh-process pairs after qualification builds finish. Decode time is 186–190 ms with inline scratch versus 200–203 ms before; all lookup oracle sums remain 24,999,700,000. Peak RSS ranges overlap, and no fleet throughput, latency, power or cost result is implied. The MessagePack, snapshot, delta, builder and publication suites pass on macOS, Linux and FreeBSD and under macOS ASan/UBSan.

### Accounted buffer controls

`StorageAllocator<T>` charges the complete upstream request, including its own aligned header, before allocation. It supports standard container growth and `allocate_shared`, accounting for replacement overlap and actual library control-block size rather than estimating it. Its header keeps the account alive, and deallocation refunds only after the upstream release. Constructor and allocation failures roll back admission. Allocator metadata and process RSS remain outside the requested-capacity metric.

`make_owned_buffer` uses this allocator for the buffer object and shared control block. Image/descriptor builders and receive/decompression buffers use this factory. Payload page counters remain distinct from aggregate account usage: even an empty owned buffer has a charged control allocation, and a weak owner can retain that control charge after the payload is destroyed. Tests exercise weak retention, container growth overlap, constructor failure, allocation failure, overflow, and quota rejection before upstream allocation. Other decoder, validator and completion controls still require this integration; last-reader retirement will use intrusive ownership to avoid freeing a shared control block on the lookup caller.

All targets build and all 58 native tests pass after the buffer-control integration. The storage, receive-framing, builder and publication suites also pass on Linux and FreeBSD and under macOS ASan/UBSan.

### Last-reader retirement

`ReadView` now owns its root through an intrusive handle. Its final release publishes the root’s already-admitted retirement node, sends a nonblocking wake, then publishes readiness. It does not destroy the root, release its byte lease, unmap its image, close its generation lease or free a shared-owner control block on the reader’s thread. The worker cannot read an unpublished chain link or reclaim a node before readiness. An early wake is covered by a bounded periodic poll while a handoff remains incomplete; an otherwise idle runtime waits for its wake signal. No hard wall-clock release guarantee is claimed.

The reusable `detent::resources` target has no Detent model, HTTP, codec or Asio dependency. `RetirementRuntime` owns one fixed pthread, a two-descriptor wake pipe, and a charged fixed registry of at most 32 domains (eight by default). Registry, domain-control and owner allocations are charged before exposure. The configured thread stack is 1 MiB by default and is reported separately as a fixed native baseline; OS guard pages, thread implementation metadata and allocator caches are outside managed heap capacity. Domain replacement does not create another worker.

Closing a domain rejects new owners while retaining admitted owners, queued handoffs and cleanup steps in its registry slot. Existing views remain usable and copyable. Parent owners can retire child handles or pages incrementally. The slot is released after physical cleanup, and an explicit drain token permits an application-shutdown wait. Waiting or joining from the cleanup worker is rejected. Permanent runtime shutdown stops domain registration, drains domains and joins the fixed worker from the application owner. The application must keep the runtime alive for its admitted views and authentic originals; a pinned view can postpone drainage indefinitely. This worker does not replace the native/fallback disk completion driver.

`ViewLimits::retirement_domain` selects an application-owned domain. Standalone readers otherwise share a process-lifetime default worker, an 8 MiB control account and a limit of 16,384 retirement owners. The default worker is intentionally retained until process termination; applications requiring ordered teardown supply an explicit domain. Closing a view no longer promises an immediately available exclusive generation lease: the lease remains held until actual worker cleanup.

Qualification pauses a last releaser after mailbox insertion, consumes its wake before readiness, and verifies that neither the node nor its domain drains early. It covers late release after close, accepted-owner retention on another thread, nested incremental cleanup, failed admission/constructors, exhausted registry slots and repeated domain replacement. An actual `ReadView` fixture checks that the final byte lease is destroyed on the cleanup worker after release on an SDK caller thread. Standalone resources and view integration pass macOS TSan; their changed source is instrumented, while the view fixture links existing uninstrumented Core/hash dependencies. All targets build and all eleven distribution/local-image suites pass natively. Retirement, view, builder and publication suites pass on Linux and FreeBSD and under macOS ASan/UBSan.

Mapped-byte tickets, decoder/completion control integration, disk admission and lease-protected generation reclamation remain open. This mechanism qualifies reader-root retirement rather than completing the full resource subcomponent or Stage 4.

### Mapped-capacity admission

`ViewLimits::mapping_account` optionally supplies a shared account for mapped virtual bytes. Standalone readers use a separate 512 MiB process-lifetime mapping account. Recovery rounds the validated image length up to the OS page size and admits that full capacity before `mmap`. This counter describes virtual mappings, not resident memory, physical disk blocks or managed heap capacity. Separate mappings of the same image each consume capacity; copies of a `ReadView` retain its existing mapping.

Mapping metadata and the opaque lease holder use the retirement domain’s heap account. The mapping is an intrusive retirement owner: final reader release schedules root cleanup, then mapping cleanup performs `munmap` and closes each descriptor on the fixed cleanup worker. Mapping capacity is refunded only after successful `munmap`. Failed cleanup retains ownership and charge on a bounded retry queue; it does not report successful drainage. Failed acquisition also retires its admitted resources. Directory control allocation precedes opening its descriptor and uses the same heap account.

Tests cover zero and one-byte-short mapping quotas, page-rounded charges, an exhausted account with a pinned base, retained copies, retry after actual unmapping, and usable views after domain close. Decoder/completion control integration, disk admission and lease-protected generation reclamation remain open; this completes mapping admission rather than Stage 4.

Mapping, directory-ownership, retirement and publication suites pass on macOS, Linux and FreeBSD and under macOS ASan/UBSan. The mapping-view and standalone retirement fixtures also pass TSan; the mapping fixture instruments changed resource/view source and links existing uninstrumented Core/hash dependencies. The retirement fixture keeps an unsuccessful cleanup charged while another domain drains, then permits the original cleanup to complete. No process-wide RSS or callback-latency guarantee is inferred from these capacity checks.

### Fixed receive and validation controls

`StorageOwner<T>` supplies unique ownership backed by the same charged upstream allocator used for shared controls. It reserves the object and allocation header before construction, rolls back constructor/upstream failures, retains the account and allocation hooks through moves, and refunds after actual destruction and release. Its deleter supports incomplete implementation types in public headers without allocating another control block.

Fragment decoder and image-validator implementation objects now use this owner. A fragment decoder’s fixed control charge therefore overlaps retained fragment bodies and decompression workspace. The validator’s control charge uses its retirement domain’s heap account and overlaps its admitted root. These are unreleased internal C++ layout changes; wire/image formats and lookup behavior are unchanged. Protocol decoder/storage controls, scope ownership and completion controls still require accounting, and no whole-process memory guarantee is claimed.

All targets build and all twelve distribution/local suites pass natively. The storage, framing, view, directory-ownership and publication fixtures pass on Linux and FreeBSD and under macOS ASan/UBSan. A saturated validator account rejects construction without admitting a reader root. Unique-control tests cover moves, constructor/upstream failure, rejection before upstream allocation, and full release after destruction.

### Protocol and construction controls

Snapshot/delta decoder implementations and validated storage controls now use charged unique ownership, with the same account and upstream hooks as their row/text/index pages. Decoder construction can reject immediately under a zero or exhausted account. A validated value retains its storage-control charge after budgeted page disposal; only actual control destruction refunds that allocation. Page capacity remains a distinct metric from aggregate account usage.

Configured subscription names are validated before retention, then copied into one charged vector of bounded inline names. This removes per-name heap ownership from the decoder and includes the vector’s actual requested capacity in admission. Namespace syntax and the existing 198-byte maximum remain unchanged. Scope disposal retains partial byte credit across small work turns. Caller input vectors and standalone account bootstrap remain outside the decoder’s managed capacity; service pipelines must pass their existing aggregate account.

Image-builder implementation controls also use the validated source’s account. The image-pressure fixture exhausts remaining capacity while retaining the source, verifies rejection preserves its charge, then releases competing capacity and successfully retries. The expanded allocation-failure fixture injects at every observed decoder, scope, storage and page allocation; it checks constructor rollback, fenced parsing cleanup, retained-base pressure, actual-free conservation and reuse. Native all-target build and all twelve distribution/local suites pass; focused snapshot, delta, builder and publication ASan/UBSan suites pass. Generic completion controls and disk admission remain open.

Snapshot, delta, builder and publication fixtures also pass on Linux and FreeBSD. The hooks now observe fixed controls and scope-vector allocations as well as pages; tests distinguish page retirement from control lifetime rather than treating an empty arena as zero aggregate usage.

The subsequent full native build passes all 60 Detent tests in 174.23 seconds, including authority, legacy agent/distributor, HTTP ownership/framing and distribution/local suites. This regression run does not close the remaining completion-control, disk, agent-integration or fleet gates.

### Admitted completion and publisher controls

`distribution::LedgerMemoryResource` adapts the storage ledger to PMR without pooling. It admits the complete upstream request, including ownership headers and alignment slack, before allocation and refunds after actual release. Its own shared control uses the existing `StorageAllocator`, avoiding self-allocation. The generic sibling completion module retains this resource through owned allocators, containers and weak shared controls; legacy contexts use the process-lifetime new/delete resource. Alignment, overflow, weak-owner lifetime and failure rollback pass on all three supported platforms and under macOS ASan/UBSan and fully instrumented standalone TSan.

Managed image factories admit outer jobs, nested prepared state and long names. Publication inherits its prepared context and does not consume selection on allocation failure. Managed POSIX factories admit backend/file/cursor/lock controls before native handle acquisition while preserving default unique-pointer interfaces. The native queue factory admits its object and shared control; Linux namespace names and capability probing use fixed inline storage. Thread stacks/runtime, kernel mappings/descriptors, libc directory buffers, exceptions and optional Asio allocation remain outside this managed heap accounting. Legacy owning directory scan results remain outside this accounting; the managed census uses caller-buffer scanning.

`ImagePublisher` now admits its implementation, owner, preparation/publication jobs, and recovery job/file holder. A fifth constructor argument configures a common storage ledger; `begin()` then rejects a builder using a different account before submitting IO. Without that argument, standalone publishers use a separate 4 MiB control account and preserve existing builder buffer accounting. For a common pipeline, callers also construct their backend and native queue through the managed factories using a resource backed by that same ledger. The ledger object's own bootstrap, caller-owned objects and native/runtime baselines remain separate; this is requested physical capacity, not allocator overhead or process RSS.

Generation names now have a bounded caller-buffer overload; the existing string-returning overload uses the same formatter. Publisher suffix assembly stays in fixed scratch storage until the managed job copies its name. Recovery preallocates an independent file holder before Open and aliases accepted file handles to that holder, so successful file adoption does not allocate a new shared control or create a self-ownership cycle. The holder retains backend and owner admission through any retained handle.

Tests fill the common account, reject preparation before Create, preserve the expected base, release competing admission and successfully retry. They verify charges survive accepted originals after all initiating facades disappear and remain through expired weak controls until final release. All targets build and thirteen distribution/local suites pass natively (7.04 seconds); publication, mapping-view and directory-ownership fixtures pass on Linux (0.37 seconds), FreeBSD (0.45 seconds) and under macOS ASan/UBSan (4.94 seconds). Existing publication IO-fault and recovery schedules remain covered. Disk inventory, generation accounting and lease-protected durable reclamation remain open.

The final native regression run for this control integration passes all 61 Detent tests in 178.42 seconds, covering authority, actual daemon/agent/distributor flows, transport lifecycle and the new resource fixtures. This establishes compatibility for the committed control extension, not disk lifecycle or fleet acceptance.

The subsequent Create-pressure fixture fills the common ledger after the managed backend has produced its successful Create result and before that original is consumed. Adoption advances to Write without new admission, with the ledger still full. The generic fixture also refuses every new PMR allocation throughout file adoption and sealing. These focused checks pass on macOS, Linux and FreeBSD and under macOS ASan/UBSan; they strengthen original-result admission coverage without claiming disk reclamation acceptance.

## Leases

A generation's `.lease` is empty. A reader holds it with a shared `flock` while it reads the generation, and matches the locked inode against the directory name before opening the image, retrying a removed or replaced lease. Collection takes it exclusively before it removes anything: a reader either holds it (and the generation stays) or finds it gone. A lease that does not open for any reason but a missing name counts as held. There is no older layout to read or migrate (D43).

## Disk accounting

`DiskLedger` counts logical named bytes, top-level entries and generations (one per `.lease`), with outstanding reservations and peak overlap reported separately. Its `used` is the agent store's census of its names. A flat publication reserves its `.image`, `.lease`, `.live` and a staged table of the longest name: four entries and one generation; a paged one adds each new pack and owner record. Existing usage is retained in full even above smaller current limits; additions fail with `DiskPressure`. The currency reserves no physical filesystem blocks.

## Collection

After each publication settles, `AgentStore::collect()` removes every generation the table does not reach, `.lease` first under an exclusive lock, and every segment no remaining `.live` names. A generation a reader holds stays with the segments its `.live` names, and `DiskStore` runs the collection again after a backoff of 1 s doubling to 30 s. Collection syncs nothing: a cut keeps any subset of its removals, all of names no table reaches. Names the store does not own are never removed.

### Exact-base delta and progress construction

`ImageBuilder` also accepts a shared validated delta/progress value and a `RecoveredGeneration`. A private source reads namespace, record and override rows from the validated mapping while retaining its shared kernel lease and directory identity. The complete base Cursor and profile must match before construction starts.
Scratch pages use the validated update's storage account. Construction gathers mutation references, performs stable bottom-up merge passes, collapses repeated keys to their final transaction, and merges the pinned base once. Untouched key revisions remain unchanged; changed keys and namespace watermarks use their transaction revisions. Deletes remove live definitions. Progress emits the same state with the new global Cursor. Namespace and final record limits apply before output allocation.

Work budgets cover merge phases and scratch retirement, including one-byte budgets. The existing count, initialization, row emission and hashing phases produce the same canonical image as snapshot construction. `discard()` terminates a failed or cancelled builder and retires scratch/output ownership under the caller's budget. The caller retains validated input until destroying the builder, then drains the input's own disposal cursor.

Publication checks `base_descriptor()` and `base_directory_identity()` against the store's actual selected generation before accepting a delta/progress image. Cancellation acknowledgement and an equal revision number cannot substitute for that evidence. Snapshot construction keeps its existing constructor and publication contract.

Focused tests cover repeated-key updates across 17 transactions, deletion/reinsertion, progress preserving state and revisions, exact-base rejection, saturated allocation admission and merged-record rejection. An independently spelled snapshot tuple stream supplies the final byte/checksum equivalence oracle. The three focused suites pass on macOS, Linux and FreeBSD, with ASan/UBSan (1.27 seconds) and TSan (5.79 seconds). The five native builder/publication regression suites pass in 85.87 seconds. These fixtures do not establish delivery throughput or production integration.

## Paged-root recovery

A generation's image is its exactly 320-byte root (`DTROOT04`). A root of an older format is refused as described in [Other layouts](#other-layouts); any other root that differs from its table entry's fences the store.

Paged dependencies use `segment-<32 hex digits>.pack` and `.owner`. Recovery locks the selected root's lease, verifies the root against its table entry, resolves only reachable dependencies, checks each full segment checksum, validates the complete semantic graph and records per-segment reachability. Before sealing the private leased-root capability, it rechecks named payload identities, owner records and the root image/lease identities. Unrelated files are not mapped. All views retain the root lease and admitted segment mappings, with cleanup on the retirement worker.

`ViewLimits::bytes` covers the root image plus complete reachable segment file lengths. String and per-definition override limits remain enforced. The standalone control ceiling is 8 MiB to accommodate bounded paged traversal scratch; its 16,384-owner limit includes mappings and registry/lease controls. These are admission ceilings, not process RSS reservations. Application-owned domains and mapping accounts remain supported.

`SnapshotSource` has a bounded preparation callback in its virtual interface.

### Paged profile-1 export

The recovered-generation snapshot adapter dispatches to a private paged source when the selected layout is v2. Bounded preparation collects the checked namespace subtree into admitted name/revision rows; definitions then stream in typed lexical order through fixed key scratch. The existing snapshot encoder counts and emits the same profile-1 bytes, rewinding the immutable definition cursor between passes. Export retains actual leases without reconstructing a legacy snapshot, rehashing old files or rescanning preceding records. Fixed definition framing and individual override reads use the already verified mapped body.

Native and ASan/UBSan export, v1-source and paged-recovery checks pass (3/3 in 1.15 and 2.90 seconds); the expanded native export fixture passes in 0.61 seconds. Linux and FreeBSD pass six source/recovery/cursor/progress/merge checks in 0.78 and 0.76 seconds. Fixtures compare exact wire bytes for empty roots, empty and overlapping-name namespaces, integers, booleans, percentage overrides, UTF-8 switch keys and a 20,000-record multi-segment image. Repeated encoding remains valid after file removal. TSan passes four related source/cursor/progress checks in 16.93 seconds. The full native and minimal reader-only builds pass, and the website builds 67 pages in 8.42 seconds. These gates do not activate paged writing or establish fleet throughput.

### Warm progress recovery

`GenerationReader` retains the actual recovered paged capability for its next worker refresh. Recovery reuses a registry only when the directory identity, admission accounts and complete physical state match, and the cursor identity remains unchanged with a nondecreasing global revision. It rechecks every named owner record and payload inode, verifies the newly selected root and lease, and applies the current string and observed per-definition override limits. Other heads follow cold recovery. The new capability shares the registry and retains only its own root lease; it does not retain the predecessor root. V1 reader ownership remains unchanged.

Native reader/recovery/progress checks pass (3/3, 0.86 seconds), with ASan/UBSan (four related checks, 2.31 seconds), TSan (3/3, 7.48 seconds), Linux (four checks, 0.53 seconds) and FreeBSD (four checks, 0.47 seconds). The reader-only and full native profiles build. A file-backed test permits only one additional root mapping, proving that progress does not remap a segment; cold recovery fails under that same admission limit. It also verifies SDK refresh, unchanged selection, stricter semantic limits, altered owner records, predecessor lease release, lookup after file removal and final heap/mapping conservation. The preceding profile-1 export regression passed all 47 local/distribution checks in 150.26 seconds. Private warm changed-path validation is now implemented; using it for changed-head recovery remains pending.

### Private warm changed-path validation

The warm validator verifies only new segment bytes and new page extents, and checks every reused subtree at its exact entering context against the actual base. It prunes those subtrees during an old-tree walk to compute removals, then validates namespace watermarks, definitions, live-page totals and override statistics. Its completed proof can populate an admitted registry after exact ownership and byte-identity checks. This remains a private validation seam: changed-head recovery and durable paged publication are not enabled by it.

## Maintenance

`compaction_interval_ms` defaults to 60,000; zero disables periodic compaction, and enabled intervals range from 1,000 to 86,400,000 milliseconds. Checks occur between upstream exchanges. Each attempt selects at most eight packs below 50% live occupancy, with fixed 32,768-recipe and 16 MiB output caps. Configured view limits also bound construction. Pre-IO admission pressure skips optional compaction; accepted publication still recovers and confirms the actual head. The collection that follows settles the disk credit.

Both generations and all dependencies can coexist during publication. Pinned readers may retain predecessor storage indefinitely within configured admission limits. The C++ `CoordinatorOptions` carries the compaction interval.


## Prepared paged readers

The prepared-reader candidate uses the existing v2 root and page bytes. The trusted publisher UID is explicit: `GenerationReader`'s `prepared_publisher` argument (`include/detent_local/reader.hh`) or `detent::Reader`'s `publisher_uid`, which enables synchronous first attachment. The reader authenticates protected directory ancestry, retains an independent shared generation lease, checks the selected root and verifies only visited page references. Each visited page is verified once per mapping, and mappings remain pinned by their views. A corrupt visited page reports `SourceFailure` (`DETENT_SOURCE_FAILURE` from the reader core, with the caller's fallback), never a missing knob. The default standalone reader still performs complete recovery.

A prepared paged generation's `generation-<id>.image` is 512 bytes: its 320-byte root, then a 192-byte big-endian reader metadata record (`DTREAD02`). The record binds the generation identity and root checksum to exact record, override and string counts, the maximum overrides per definition and total physical image bytes. The final 32 bytes contain SHA-256 of the preceding 160 bytes. The table entry's SHA-256 of these 192 bytes, protected ancestry and the root binding establish publisher provenance; the record's own checksum alone does not authenticate it. A reader reads both halves in one read of one file, so the root and its metadata come from one inode.

The publisher writes `.image` with the generation's other files, before the table names it, and collection removes it with them. Collection takes every `generation-<32 hex>.<suffix>` name as its generation's, so files of a refused older layout go with their generation.

Prepared mode rejects missing metadata and symlinked directory ancestors; clients never perform a complete scan as a substitute. Default activation, upgrade/rollback qualification, collection with unopened dependencies and first-read latency remain acceptance gates in the [fast-client blueprint](FAST_CLIENT_ARCHITECTURE.md).

## Live record and trusted restart

Each paged generation also includes `generation-<id>.live`, written with the generation's other files before the table names it and removed with them. It holds the per-segment live page and byte counts, the segment list and the override histogram that a full recovery derives from the pages, bound to the generation, its root checksum and its reader metadata digest, with a trailing SHA-256. The agent's cold start reads `.image`'s metadata and `.live` instead of hashing and walking the packs, maps each pack without reading it, and refuses a generation whose `.live` or metadata is missing or wrong. Pages are verified on first touch and the packs by a paced scrub. The byte layout, binding and failure behavior are in [trusted-restart.md](mechanisms/trusted-restart.md).

`scrub_bytes_per_second` (managed agent configuration) is the scrub's hashing pace; the default is 524,288 and zero disables the scrub.

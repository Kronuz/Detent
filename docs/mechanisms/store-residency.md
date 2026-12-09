# Store residency

Owner ruling D201 (a): the agent keeps the files its readers read resident (`mlock`), best effort
within `RLIMIT_MEMLOCK`; when the system refuses, readers page them in as before, and the agent
reports which happened. Measured effect: C3 (a read after eviction) 1.65 / 2.49 ms to 0.56 / 0.83 ms
at S4, 2.28 / 4.38 ms to 0.43 / 0.70 ms at S1000 (p50 / p99, `docs/perf/last-mile-reads.md`, "C3's
bounds"). Not built: this is its design, for the lead's design check.

## What is wired

The files a reader reads, of the table the store holds: `selected`, `change`, each entry's `.image`
(and `.read` until step 3) and the packs its `.live` names. Not `.live`, owner records, `.lease`
(empty) or `owner.lock`: no reader reads them. At S4 that is about 2.8 MB, at S1000 about 4.8 MB.

Each wired file is one read-only `MAP_SHARED` mapping of the whole file, then `mlock` of it, held in
`StoreResidency` (`src/detent_local/store_residency.{hh,cc}`), a member of `AgentStore::Impl`, keyed
by name with the file's device and inode. Readers map the same files themselves and share the wired
pages; they wire nothing.

## Lifecycle

States of the residency: **on** (every wanted file wired), **partial** (some wired, a refusal
stopped the rest), **off** (a refusal at the first file, nothing wired), **disabled**
(`AgentStore::Options::residency = false`). Wanted: the reached reader files above.

| Event | What it does | Counters |
|---|---|---|
| store open (after startup's checks) | wire every wanted file, in the order `selected`, `change`, images, packs; stop at the first refusal | wanted, wired (bytes, files); a refusal: `refusals` + 1, `last_errno`, `limit` (the `RLIMIT_MEMLOCK` soft limit) |
| publish, after the rename and directory sync | unwire `selected`'s old inode and every name that left the reached set; wire the new `selected`, the new generation files and, when `change` grew, its new mapping; when the last attempt was refused, try the files not wired once more, stopping at the first refusal | as above; a publish costs at most one refused call |
| collect | nothing more: names leave the wired set when they leave the reached set, before collection unlinks them | none |
| a refusal (`ENOMEM`, `EPERM`, `EAGAIN`) | the file's mapping is unmapped; the state becomes partial or off; never thrown, never fails the publish | `refusals`, `last_errno`, `limit` |
| any other `mmap` or `mlock` failure (`EINVAL`, `EBADF`) | the same as a refusal: residency never fails the store | the same |
| store close, `exec`, exit | the mappings go, and the locks with them (locks are per mapping, not inherited by `fork`) | none |

What a reader's lookup answers does not change in any state: the bytes are the same files'; only
whether its first touch waits on the device.

## Reporting

`AgentStore::residency()` returns the counters; `DiskStore::residency_stats()` passes them to
`CoordinatorStatus::residency`; `managed_host`'s monitor logs a line when they change:

```text
detent-agent: residency on: 2802822 bytes in 22 files wired
detent-agent: residency off: mlock refused (ENOMEM) with RLIMIT_MEMLOCK 65536, store reader files 2802822 bytes; reads page in
```

The agent has no health endpoint; its status is `CoordinatorStatus` and its log.

## Tests (by value)

In a test that publishes a store through `AgentStore`, then evicts every file of it (`msync(MS_INVALIDATE)`
on macOS, `posix_fadvise(POSIX_FADV_DONTNEED)` on Linux; both leave wired pages) and counts resident
pages with `mincore` on fresh mappings:

1. **Granted:** every page of every wanted file is resident after the eviction; the counters say
   on, wired equal to the wanted bytes and files (each file's size summed by the test), no refusal.
   After a second publish and a collection, the replaced `selected` and the superseded generation's
   files are not wired (wired bytes equal the new wanted set).
2. **Refused** (a forked child with `RLIMIT_MEMLOCK` 0): the publish succeeds, a reader reads
   every knob's value correctly, the eviction leaves pages out (the test sees it can tell), and the
   counters say off, `refusals` 1 after open, `last_errno` the refusal's, `limit` 0.
3. **The report:** the log line's text at on and at off.

The lever holds on this host: light job 261209-042854-eddf61 (exit 0) wired 64 KiB of a file in
children under `RLIMIT_MEMLOCK` 0, 16 KiB and unlimited: `EAGAIN`, `EAGAIN`, granted.

Mutants, each with a fails-without job: `residency-unreported` (the refusal not counted: test 2
fails on the counters) and `residency-refusal-throws` (a refusal fails the publish: test 2 fails on
the publish).

## Files

`src/detent_local/store_residency.{hh,cc}` (new), `src/detent_local/agent_store.cc`,
`include/detent_local/agent_store.hh`, `src/detent_local/disk_store.cc`,
`include/detent_local/disk_store.hh`, `src/detent_local/CMakeLists.txt`,
`src/detent_delivery/coordinator.cc`, `include/detent_delivery/coordinator.hh`,
`src/detent_agent/managed_host.cc`, `tests/detent_local/test_store_residency.cc` (new),
`tests/detent_local/CMakeLists.txt`, and this note.

# Store residency

Owner ruling D201 (a): the agent keeps the files its readers read resident (`mlock`), best effort
within `RLIMIT_MEMLOCK`; when the system refuses, readers page them in as before, and the agent
reports which happened. Measured effect: C3 (a read after eviction) 1.65 / 2.49 ms to 0.56 / 0.83 ms
at S4, 2.28 / 4.38 ms to 0.43 / 0.70 ms at S1000 (p50 / p99, `docs/perf/last-mile-reads.md`, "C3's
bounds").

## What is wired

The files a reader reads, of the table the store holds: `selected` (once it exists), `change`, and
for each entry that did not fail, its `.image` (the root and the reader metadata, 512 bytes) and the
packs its `.live` names. Not `.live`, owner records, `.lease` (empty), `owner.lock`, or a failed namespace's files:
no reader reads them. At S4 that is about 2.8 MB, at S1000 about 4.8 MB.

Each wired file is one read-only `MAP_SHARED` mapping of the whole file, then `mlock` of it, held in
`detail::StoreResidency` (`src/detent_local/store_residency.{hh,cc}`), a member of `AgentStore::Impl`,
keyed by name with the file's device, inode and size. Readers map the same files themselves and share
the wired pages; they wire nothing.

Outside macOS the store issues `mlock` as the system call (`syscall(SYS_mlock, ...)`), not through
libc's name: the ASan and TSan runtimes replace `mlock` with one that locks nothing and returns 0, so a
sanitizer build would count every file wired under any limit. macOS has no supported raw call, so a
macOS sanitizer build reports wiring it does not hold; the CI's sanitizer jobs run on Linux.

`AgentStore::Options::residency` and `DiskStoreOptions::residency` turn it on; both default off. The
managed agent (`managed_host.cc`) turns it on. Test writers (`GenerationWriter`) leave it off, so a
test that counts a reader's store mappings counts the reader's alone.

## Lifecycle

States: **on** (every wanted file wired), **partial** (some wired, the limit stopped the rest),
**off** (the limit refused the first, nothing wired), **disabled** (the option off). Wanted: the
reader files above that exist and map.

| Event | What it does | Counters |
|---|---|---|
| store open (after startup's checks) | a pass: wire every wanted file, in the order `selected`, `change`, images, packs | wanted, wired (bytes, files) |
| publish, after the rename, directory sync and `change` | a pass: unmap every name that left the reached set or failed; unmap `selected` and `change` when their inode or size changed, then map and lock the new file (a page is never locked through two mappings, and each name counts once); wire every wanted file not wired, retrying those the limit refused before | as above |
| collect | nothing: names leave the wired set at the publish that stops reaching them, before collection unlinks them | none |
| a publish that throws | nothing: the store is poisoned until restart, the wired set stays | none |
| a refused store (D43: `AgentStore::startup` removes `selected` under `owner.lock` before its pass) | the open's pass wires `change` alone; the first publish wires the rest | as above |
| the limit refuses an `mlock` (`ENOMEM`, `EPERM`, `EAGAIN`) | that mapping is unmapped; the pass stops wiring (it still sums the rest's sizes); never thrown, never fails the publish: at most one refused call a pass | `refusals` + 1, `last_errno`, `limit` (the `RLIMIT_MEMLOCK` soft limit) |
| a wanted file that does not stat, open or map (a race with a rename, `ENOENT`, `EACCES`, `EINVAL`), or another `mlock` error | the file is skipped, not wanted this pass; the pass goes on | `skipped_files`, `skip_errno` |
| store close, `exec`, exit | the mappings go, and the locks with them (locks are per mapping, not inherited by `fork`) | none |

What a reader's lookup answers does not change in any state: the bytes are the same files'; only
whether its first touch waits on the device.

## The cap

The agent wires at most a cap of bytes and of mappings (one per file), set by `managed.json`'s
`residency_bytes` and `residency_files` (`AgentStore::Options::residency_cap`, `DiskStoreOptions::
residency_cap`, `ResidencyCap`). The default is **256 MiB in at most 16000 files**, on both systems:

- Linux: every wired file is one mapping against `vm.max_map_count` (default 65530). 16000 is under a
  quarter of it (16382) and leaves 49530 for the process's other mappings (the readers' own, libraries,
  stacks). S1000's reader set is about 6,003 files (4.8 MB), so it wires whole under the default.
- macOS: `RLIMIT_MEMLOCK` is unlimited, so the bytes cap is the only bound: 256 MiB, about 50 times
  S1000's reader set, where an unbounded agent would wire a store of any size.

R2's release workload (the C3-resident cells, jobs 91b18f and 1d0ef8, `docs/perf/last-mile-reads.md`)
wires 2,802,822 bytes in 27 files at S4 and 4,762,618 bytes in 6,003 files at S1000; the default caps
neither (1.8% of the bytes and 38% of the files at S1000), so the measured residency stays whole on
both systems. `defaults` checks both by value.

A file wired by an earlier pass keeps its place, so a pass's order holds for the files not yet wired. The cap is checked against the opened file's own size (a rename between the stat and the open may have replaced it): a file that no longer fits is capped. `residency_files` and `residency_bytes` accept values past what the host allows (the default is the guard; a mapping the host refuses counts as a skip).

A pass wires the files in its order (`selected`, `change`, images, packs). A file that would pass
either cap is left unwired and counted as **capped** (`capped_files`, `capped_bytes`), still in
`wanted`, never as a refusal: no `refusals`, no `last_errno`, and its readers page it in as before. The
pass goes on, so a smaller file after it may still fit. `RLIMIT_MEMLOCK`'s refusal is separate (above)
and stops the pass; both can hold at once. A cap of 0 wires no bytes (state **off**, unless a zero-size file counts as wired). The state is
**partial** when the cap or the limit left a file out.

## Reporting

`AgentStore::residency()` returns the counters; `DiskStore::residency_stats()` passes them, as of its
open or last settled work, to `CoordinatorStatus::residency`; `managed_host`'s monitor logs a line
(`residency_line`) at a new state, a new refusal or a change in skipped files, not at every publish:

```text
detent-agent: residency on: 2802822 bytes in 22 files wired
detent-agent: residency off: refused (ENOMEM) with RLIMIT_MEMLOCK 65536, store reader files 2802822 bytes in 22 files; reads page in
detent-agent: residency partial: 65536 of 2802822 bytes in 3 of 22 files wired; refused (ENOMEM) with RLIMIT_MEMLOCK 65536; the rest page in
```

A pass the cap cut says `capped at 268435456 bytes in 16000 files, 3 files of 1536 bytes left out`
in place of (or after) the refusal; `ResidencyStats::cap_bytes` and `cap_files` carry the cap in force.
A skip adds `; 1 files skipped (ENOENT)`. The agent has no health endpoint; its status is
`CoordinatorStatus` and its log.

## Tests (by value)

`tests/detent_agent/test_store_residency.cc` evicts files (`fsync`, then `msync(MS_INVALIDATE)` on
macOS, whose failure on wired pages it ignores; `posix_fadvise(POSIX_FADV_DONTNEED)` on Linux; both
leave wired pages) and counts resident pages with `mincore` on fresh mappings:

1. **Granted** (a store the test writer published, opened by an `AgentStore` with residency on):
   every page of every wanted file stays through an eviction that drops a `.live` the store does
   not wire; the counters say on, wired equal to the wanted bytes and files the test sums; every knob
   reads its value. After the close, the eviction drops every page. On a synthetic store, after a
   second publish and a collection, the replaced `selected` and the superseded generation's files
   are not wired (the test keeps them open and evicts them) and wired equals the new wanted set.
2. **Remapped without a double lock** (review F3), each in a child spawned under a limit of exactly
   the pages wired after it, which a second lock of the same pages would exceed: a store whose last
   publish replaces `selected` and wires nothing more (a twin store measures the limit) stays on; a
   `change` grown from one page to two under a two-page limit stays on with both pages resident.
3. **Failed namespace and skipped file** (review F4): a store whose namespace lost a pack opens with
   that namespace failed and wires the rest, on with no refusal; a wanted name that does not exist is
   skipped and counted apart, and the rest is wired.
4. **Refused** (a child spawned under `RLIMIT_MEMLOCK` 0; skipped and stated when run as root, which
   the limit does not bind): the store opens and publishes, each costing one refused call
   (`refusals` 1, 2, 3); the counters say off, `last_errno` the refusal's, `limit` 0; the eviction
   drops every page but `change`'s (the store maps it to write); every knob reads its value.
5. **The cap** (`capped`): caps of 3 files, of `selected` plus `change` in bytes, of 0 files and of 0 bytes:
   wired files and bytes equal the cap's, `capped_*` the rest, no refusal, the line names the cap, and
   every knob reads. **The default** (`defaults`): 256 MiB and 16000 files, under a quarter of 65530, above
   S1000's 6003 files and 4.8 MB, the one both option structs carry; `test_managed_config` reads it from an
   empty `managed.json` and the two keys from a set one.
6. **A rename over the cap** (`renamed_over_cap`, review F1): a hook between a file's stat and its open renames a
   16-page file over a 100-byte one under a cap of 200 bytes: nothing wired, one file capped by the opened
   file's size.
7. **The report:** the line at on, off, partial, disabled, unlimited and with a skip.

`tests/detent_local/test_disk_store.cc` `residency_reported`: a `DiskStore` reports disabled by
default, and with the option on, after open and each publication, on with wired equal to the
selected table's reader files.

The lever holds on this host: light job 261209-042854-eddf61 (exit 0) wired 64 KiB of a file in
children under `RLIMIT_MEMLOCK` 0, 16 KiB and unlimited: `EAGAIN`, `EAGAIN`, granted.

Mutants, each with a fails-without job (branches `mutant/lmr-res-*`): `unreported` (a refusal not
counted: test 4 fails on the counters), `refusal-throws` (a refusal fails the open and the publish:
test 4 fails), `double-lock` (the old mapping unmapped after the new one is locked: test 2 fails) and
`skip-stops` (a missing file counted as the limit's refusal: test 3 fails).

Measured by the `core-resident` cell (`docs/perf/last-mile-reads.py`): C3p with the store held by an
`AgentStore` with residency on (`lmr_probe agent`); a build without residency holds nothing, so a
compare's base arm is C3p.

## Files

`src/detent_local/store_residency.{hh,cc}` (new), `src/detent_local/agent_store.cc`,
`include/detent_local/agent_store.hh`, `src/detent_local/disk_store.cc`,
`include/detent_local/disk_store.hh`, `src/detent_local/CMakeLists.txt`,
`src/detent_delivery/coordinator.cc`, `include/detent_delivery/coordinator.hh`,
`src/detent_agent/managed_host.cc`, `src/detent_delivery/configuration.cc`, `include/detent_local/store_residency.hh` (the counters, the cap and the
line), `tests/detent_agent/test_store_residency.cc`, `tests/detent_agent/CMakeLists.txt`,
`tests/detent_local/test_disk_store.cc`, and this note.

# resource-admission-cost review: correctness

Commit: allocators:48e2c90a7f56bc599615a19580523f300857ed92
Verdict: CHANGES
Date: 2026-11-30

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

The mechanism is correct as far as reading and every probe here can tell. The changes are two
missing tests: a mutant of the 2^63 - 1 ceiling and mutants of three of the four free-path memory
orders survive the suite. On this host's TSan, that suite cannot kill any order mutant.

## Evidence I relied on

- Suite 261130-184607-a97b75, ASan+UBSan 261130-184607-7a3476 and TSan 261130-184608-f19f54 at
  48e2c90: the head builds and passes its own checks.
- Mutants killed at 48e2c90: fetch-or-unchecked 5e6895, leaf-first 3c80da (ASan) and 6fc635 (TSan),
  zero-byte-retains 0902b4. They are use-after-free or leak mutants, which ASan and the block count
  see. They are not memory-order mutants.
- CI run 46563544692 at 48e2c90 (read through `gh api`): linux-tsan, linux-asan-ubsan, linux-arm64-gcc,
  linux-x86_64 clang and gcc, freebsd and macos-arm64 passed; macos-x86_64 was still queued.
- CI run 46551514210 at b8ffd96 (red linux-tsan, per the journal): the fails-without for the leaf
  refund's acq_rel, in its release-plus-fence shape.

## What I checked myself

Scripts are in `.scratch/detent/review-resource-admission-cost-correctness/` in the home. To rerun
them at a fix, submit `job-asan.sh` and `job-tsan.sh` with `--quest resource-admission-cost`.

- 261130-191322-8d9cf9 (ASan+UBSan, passed). `boundary.cc` checks the ceiling and paged storage at
  the ceiling. It also runs an exhaustive oracle over all 720 orders of {drop R, M, L handles;
  refund R, M, L charges} in a depth-3 chain. After every event it checks the live-state count
  against a model (a state lives while it has a handle, a charge, or a live child), and each held
  account's `used()` and `peak()` as values. `stress.cc` runs 200 rounds of a depth-8 chain: charges
  at random levels are refunded from 4 threads, shares at random levels admit and drop midway, and
  the main thread drops handles in random order. Every state is freed, and an observer at the root
  sees `used() == 0`. All of these pass at the head.
  - Mutant ceiling-unclamped (`ceiling(capacity)`): **the suite survives**; `boundary.cc` kills it
    (an unlimited account admits a byte past 2^63 - 1).
  - Mutant ceiling-off-by-one (`min(capacity, orphan)`): **the suite survives**; `boundary.cc` kills
    it.
- 261130-191319-c059dc (TSan, failed by design: the script fails when a mutant survives).
  `orders.cc` forces, for each order on a free path, the interleaving whose only happens-before edge
  that order provides. The head is clean: suite 3 runs, `orders.cc` 50 rounds, `stress.cc` 200
  rounds.
  - Mutants leaf-release (the leaf refund `release`), fetchor-release, fetchor-acquire and
    handles-release (the `drop` decrement `release`): **all four survive the suite and
    `orders.cc`**.
- 261130-194014-9b1107 (TSan calibration). `calibrate.cc` has a thread read a heap field and set a
  relaxed flag; main waits on the flag and deletes the block. With no synchronization at all, this
  host's TSan (Homebrew clang 23.1.2, macOS, -O1 and -O0) **reports nothing**. The local TSan gate,
  `sanitize.sh thread`, is blind to the read-then-free race class that the orders guard against.
  That explains the survivors above: the probe is right and the instrument cannot see the race.
- By reading (`include/allocators/resources.h:174-206`, `storage.h`, `charged_allocator.h`,
  `memory_resource.h`, `buffer.h`):
  - Q1. No free happens while a charge, handle or child refers to a state. Exactly one
    read-modify-write on the leaf's `used` frees it: the `fetch_or` that finds 0, or the refund that
    leaves exactly `ORPHAN`.
  - Q1, orphaning and admission. Admission needs a handle, so no admission can race orphaning. A
    child's hold keeps every ancestor's `handles` above 0, so an ancestor cannot be orphaned while
    a descendant admits.
  - Q1, memory orders. Each order is required and is the weakest one that works without standalone
    fences:
    - `drop`'s decrement needs acquire, for holders that drop without a later refund, and release.
    - `fetch_or` needs acquire when it finds 0 and release when it orphans.
    - The leaf subtract needs acquire when it frees and release for the other refunders.
    - `hold` and the ancestor subtracts can be relaxed: they reach the ancestor's free through the
      leaf's release and the `handles` chain.
  - Q1, fences. No other release-plus-fence shape remains: `atomic_thread_fence` appears nowhere in
    `include/`, `allocators.cc` or `retirement.cc`.
  - Q2. Admissions are bounded by `ceiling <= 2^63 - 1`, so `used + bytes` never sets `ORPHAN`, and
    `used()` and `peak()` (read through a handle) never include it. Each level holds a charge's
    bytes from admission until its refund, and refunds subtract the ancestors first, so no refund
    underflows. The oracle confirms the values.
  - Q3. `PagedStorage` is unchanged. Its `ledger_` is a share, so it is a handle. Pages refund
    before `ledger_` drops, and a move shares the account before the source drops its own. The
    oracle-style lifetimes hold for the single-page `OwnedBuffer` arena; `hierarchy()` covers paged
    storage outliving its account under ASan.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| R1 | yes | gap | The 2^63 - 1 ceiling has no test. Nothing in the suite admits near it, so dropping the clamp or moving it by one survives. The clamp is what keeps `ORPHAN` out of `used`. Without it, a public path (`PagedStorage::allocate(2^63)` on an unlimited account) admits past it, and the refund on `bad_alloc` matches `orphan \| bytes` and frees a held state. | 8d9cf9: ceiling-unclamped and ceiling-off-by-one survive the suite; `boundary.cc` kills both at `boundary.cc:25` | Add `boundary.cc`'s `ceiling()` checks to `test/resources.cc`: an unlimited account takes 2^63 - 1 and refuses one more, refuses 2^63 and `SIZE_MAX`, and keeps `limit()`; a limit of exactly 2^63 - 1 takes all of it; a limit of 2^63 refuses 2^63. Add one `--fails-without` job per mutant (both are in `common.sh`). |
| R2 | yes | gap | Three of the four free-path orders have no test that fails without them: `fetch_or` acquire, `fetch_or` release and `drop`'s acquire. The leaf refund's acq_rel has only CI's red run, in the old release-plus-fence shape. The local TSan gate cannot provide these tests: it does not report even an unsynchronized read-then-delete. | c059dc: four order mutants survive the suite and `orders.cc`; 9b1107: the calibration's plain race goes unreported | Add `orders.cc`'s four interleavings to `test/resources.cc` so CI's linux-tsan runs them. Show each of the four mutants (leaf-release, fetchor-release, fetchor-acquire, handles-release) failing on Linux TSan, for example with a CI run per mutant branch. Note in `sanitize.sh` that the macOS TSan gate does not see this class. |
| N1 | no | nit | A zero-byte charge whose account is freed keeps a dangling pointer. `absorb` then accepts a charge from a different account when a new state reuses the address, where main refused it. Accounting stays right: the bytes refund to the account that admitted them. Comparing an invalid pointer is implementation-defined. | 8d9cf9, plain build: "accepted (address reused)" | The owner's call. Options: keep it and document it beside `absorb`; or have `admit(0)` return a charge that names no state. |
| N2 | no | nit | On an unlimited account, a request of 2^63 bytes or more (paged storage, `ChargedAllocator`, the PMR adapter) now throws `ResourcePressure` (a `length_error`) where main reached the upstream allocator and threw `bad_alloc`. This follows from the documented ceiling. | 8d9cf9: "throws: ResourcePressure" | The owner's call: keep it, as the `limit()` comment already states the ceiling, or mention the exception beside it. |

## Not run

- Linux TSan on the order mutants or on `orders.cc`: that is CI's, and is R2's fix.
- macos-x86_64 CI at 48e2c90 (queued when read).
- Detent's re-pin and suite, and A1/A2 (performance; not this lens).
- Weak-memory hardware stress (arm64) beyond CI's linux-arm64-gcc and macos-arm64 suite runs.

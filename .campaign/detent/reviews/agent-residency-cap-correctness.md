# agent-residency-cap review: correctness

Commit: 6cbe01269ce043b3f24aeb4c4e8a334c9d9622a7
Verdict: CHANGES
Date: 2026-12-14

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

The probes ran at Detent:ed3d8b34 (the quest's head when they were submitted, because jobs queued at
6cbe0126 were cancelled when the head moved). Between the two commits, only one line changed in
`tests/detent_agent/test_store_residency.cc`, the type of mincore's vector on FreeBSD. The code
under review is the same at both.

## Evidence I relied on

- 261214-131157-d709a9: passed at 3e41d235. It runs test_store_residency (`capped`, `defaults`),
  test_managed_config and test_local_disk_store. On this macOS host, RLIMIT_MEMLOCK is unlimited, so
  `capped` ran and did not skip.
- 261214-131942-00e6e6: fails-without against mutant 50ce7bcf, which replaces the cap check
  (`if (false)`). Its log shows `FAIL test_store_residency: check failed at ...:419`, which is
  `capped`'s state check (Partial expected, On got). That is the right reason: with the cap ignored,
  every file is wired. A1's value checks come after this line, and the mutant would also break them.
- The suite (261214-144625-9ee240) was still running, so I do not rely on it.

## What I checked myself

The scripts are in `.scratch/detent/review-agent-residency-cap/`. `run_all.sh` appends the probes
in `residency_probe.cc` to the test in a fresh checkout and patches test_managed_config.

1. **Race (R1), job 261214-154828-f053eb: FAILED.** One thread renames `change` back and forth
   between a 1-page inode and a 64-page inode. Over 20 s, `StoreResidency::wire` ran with a cap of
   {1 page, 1 file}, on both fresh and persisting instances.
   - Result: 1,464,790 passes, and 1,363 of them ended with `wired_bytes` over the cap (at most
     262,144 against 4,096).
2. **Oracle (R2), same job: passed.** 60 lifetimes (each a restart at a random cap, including 0 and
   unbounded) of 40 passes each. Every pass uses a random wanted subset and order, renames files
   over (`changes` names and others), and includes zero-size files. After each pass, the probe
   compares every counter with an independent model.
   - Result: 2,400 passes match exactly, with 4,350 capped files seen.
   - No drift in `held_bytes_` across unwire, remap, skip or restart. `wired` stays within the cap,
     and `wired + capped == wanted`.
3. **Store (R3), same job: passed.** An `AgentStore` under a 3-file cap goes through two publishes,
   a collection, a restart at `selected`+`change` bytes, and a restart at {0, 0}.
   - Result: the cap holds at every step, `capped` is the rest, nothing is refused, and the reader
     opens.
4. **Parser (R4), same job: passed.** Both keys reject -1, 1.5, "8", true, 2^64 and null. They
   accept 0 (off) and 2^64-1 bytes or 1,000,000 files (see N2).
5. **Docs check (R5), job 261214-150123-83b665: FAILED.** It is `tests/docs/check_docs.py`, CI's
   Docs workflow, and it reproduces CI run 49395654195's failure.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | The cap is checked against the size `fstatat` gave (`src/detent_local/store_residency.cc:136`, `:158`). The file is then mapped at the size `fstat(fd)` gives after the open (`:174-176`), and the class's own comment (`:170`) says a rename may have replaced the file in between. In that case the pass wires past the bytes cap, silently, and nothing counts it as capped. | Probe R1, job 261214-154828-f053eb: 1,363 over-cap passes, up to 64x the cap. | Check the cap against the descriptor's `fstat` size, after the open and before the `mmap` (close the fd and count the file as capped when it does not fit). Test: R1's race as a bounded test asserting `wired_bytes <= cap_bytes` after every pass. It fails without the fix (it failed within 20 s here) and passes with it, because no window is left. A deterministic seam between the stat and the open works too. |
| F2 | yes | defect | CI's Docs check fails. The two new `managed.json` keys, `residency_bytes` and `residency_files`, are flagged `GAP source-only config` because the operator docs do not list them: `docs/USAGE.md:189` lists the other optional bounds and not these two. A4 is unmet. | Job 261214-150123-83b665 (`docs check: 34 gaps, 32 listed, 2 unlisted`); CI run 49395654195. | Document both keys, with their defaults (256 MiB, 16000) and what 0 means, next to `heap_bytes` and `mapping_bytes`. The Docs check passing is the test. |
| N1 | no | gap | The managed host logs residency only when `state`, `refusals` or `skipped_files` change (`src/detent_agent/managed_host.cc:84-85`). A publish that changes `capped_files` while the state stays Partial logs nothing new, although `CoordinatorStatus` still carries the counts. | Code read | Optionally add `capped_files` to the comparison. |
| N2 | no | nit | Both keys accept values up to 2^64-1 (`configuration.cc:172-175`), so an operator can set `residency_files` past `vm.max_map_count`. Past the limit, mmap's ENOMEM is counted as a skip, with no crash. Rejecting such values would narrow what operators can configure, so it is the owner's call. | Probe R4 | Options: (a) keep, since an explicit operator choice is legitimate; (b) cap `residency_files` at, say, 65530/2. |
| N3 | no | nit | The doc says "a cap of 0 wires nothing (state off)". With `residency_bytes` 0 and a nonzero file cap, a zero-size wanted file still counts as wired (0 bytes), which gives state On or Partial. | Probe R2's model, code `:158` | Either word the doc as "no bytes", or skip size-0 files when the bytes cap is 0. |
| N4 | no | nit | A file already wired keeps its place across passes. A grown `selected` can therefore be capped while images later in the order stay wired, so "wires the files in its order" holds only within one pass. | Code read, R2 model | Optionally document it. |
| N5 | no | gap | `capped` runs only when the RLIMIT_MEMLOCK hard limit is at least 1 MiB or unlimited. On a Linux CI runner with a 64 KiB hard limit, A1 skips. | `test_store_residency.cc` main | Check that the Linux CI log runs `capped`. |

## Answers to the named risks

1. **Every path.** Open (startup), publish and restart all reach `StoreResidency::wire`. Collection
   does not rewire, and it does not need to, because the publish already unwired what left. At the
   cap, a file is left unwired and counted as capped, with no crash and no refusal. The one
   exception is F1: a silent over-commit under a concurrent rename.
2. **Defaults.** 16000 files against 6,003 at S1000 is a 2.7x margin, and it leaves 49,530 of
   65,530 mappings. 256 MiB against 4.76 MB is 56x. The parser rejects non-integers, negatives and
   2^64, and accepts 0 as off (N2 covers the upper bound).
3. **Accounting.** The oracle (R2) shows no drift across 2,400 passes. `wire` runs on the store's
   own thread, so no eviction races a read in flight.
4. **A1.** The test checks values: bytes, files, capped counts, the status line and reads. The
   fails-without fails for the right reason.

## Not run

- Linux: no local Linux run. vm.max_map_count exhaustion was not exercised; that is CI's.
- The suite: 261214-144625-9ee240 was still running.
- Sanitizers: none run.

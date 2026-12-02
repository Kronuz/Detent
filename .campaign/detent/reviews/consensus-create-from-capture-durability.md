# consensus-create-from-capture review: durability

Commit: consensus:4dedd1851dbbe31952af63a85ab7070b992b26b1
Verdict: APPROVE
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

The correctness lens is in `consensus-create-from-capture-correctness.md`; both rest on the probes
below.

## Evidence I relied on

- 261201-230820-12cf51 (`driver_found_test found`, 63 checks, 0 failures): A1 by value: hard state,
  base, frontier (version 2, base sequence 1, one dependency), image bytes, configuration and roles,
  a leader at term + 1 placing at through + 2, epoch 0 accepted and epoch 1 rejected.
- 261201-230824-11497b (`cut`): 24 operations x 18 endings, 432 cuts: 422 absent, 10 whole, 0
  failures. The 24 operations match journal's group-lifetime.md Founding table (table commit,
  application, neighbor turn, bundle, publication write, barrier sync).
- 261201-230830-893e56 (mutant `found-by-create`, fails-without): fails for the right reason:
  "a cut at operation 8 (outcome 3): hard state ... term 0, commit 0 ... base 0 term 0", the
  check_whole value checks, not a crash or a build error.
- 261201-230826-40de43 (`refused`, `abandoned`), 261201-230837-8397eb (suite at 4dedd18, 197/197,
  the four `consensus_driver_found_*` entries included).
- CI run 46830266770 at 4dedd18: linux-tsan, linux-asan-ubsan, freebsd, linux gcc/clang/arm64,
  macos-arm64 green; macos-x86_64 still running when I wrote this (the lead's land gate tracks it).

## What I checked myself

Scripts under `.scratch/detent/review-consensus-create-from-capture-durability/`:
`make_probe.py` builds `found_probe.cc` (driver_found_test.cc at 4dedd18 plus `probe_cases.inc`);
each job copies it over `test/driver_found_test.cc` and builds it in Debug (asserts live).

| Probe | Job | Result |
|---|---|---|
| P1 `ack`: an acknowledged founding, then a power loss 18 ways; and the cut loop asserting no call is acknowledged on a dead disk and no candidacy before the record is durable | 261201-232221-6baf6f | 0 failures, 5908 checks: whole after every ending; 0 acknowledgements on a dead disk over 24 cuts x 18 |
| P2 `faults`: EIO on every write, sync, sync_directory, create, replace and remove of the founding, before and after its effect; then close, a retry on the same Host, a restart or a durable-only crash | 261201-235221-8babd0 | 0 failures, 96 runs: every faulted call fails; 88 retries found whole; 8 (barrier faults) refused with `system_error` "the group's loop failed: it is created once the host reopens: Input/output error", disk unchanged; every reopen absent or whole |
| P3 `cancel_every`: a cancel, and separately a `close`, at each of the 23 loop steps of the founding | 261201-235218-b22e58 | 0 failures: 9 abandoned (cancelled, row fenced, no Sink Fenced, absent after close, refounds at once), 11 cancelled after the publication started and finished whole, 15 closes absent, 9 closes after it closed into the table whole; every restart keeps the status |
| P4 `closed_recover`: three replicas founded and closed into the table, recovered | 261201-232228-9b6794 | 0 failures: term and base restored, image restored, leader at term + 1 |
| P5 `malformed` | 261201-232230-9b1179 | see correctness |

P3's first run (261201-232225-1a6ab6) failed 9 checks: "cancel at step N: the restart keeps the
status 1, reads 0". Root cause: the probe read `Host::status` while the abandoned row still held the
unpublished founding, which journal reads `stored` until the hold ends (group-lifetime.md, Founding
item 5); after `close` it reads `none`, as DRIVER.md says. The rerun closes first and passes. Not a
code defect; N4 below.

Code read: `Worker::founding_step`, `founded()` (runs at `MaintenanceKind::Publish` completion,
which journal's `StorePublication` reports only after the turn's barrier), `close_store` skipping an
unpublished founding, `retirement_turn` finishing an in-flight publication before closing, and
`Driver::admit` (no `Tick`, `Start` or inbox delivery until `Worker::ready()`, which needs the Core
`founded()` builds). The sync-storage branch of `Phase::Publish` never calls `founded()`, but a
founding requires a shared Store, whose Worker forces `async_storage` (worker.h:123), so it is
unreachable.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| D1 | no | gap | `cut` never crashes an acknowledged founding: at `!n.dead()` it breaks without a power loss, so "acknowledged, then lost" is unchecked in the suite, and the dead-disk branch does not assert the call was not acknowledged. | driver_found_test.cc `cut` (`if (!n.dead()) { ...; break; }`); P1 6baf6f passes both | Fold P1's two checks into `cut`. |
| D2 | no | gap | No suite case for found's EIO on a failed loop (Q3): the refusal and the reopen are shown only by P2. | P2 8babd0 | Add a `failed_loop` case: fail the publication's barrier after its effect, retry, reopen whole. |
| D3 | no | nit | DRIVER.md "Crash outcomes" names only absent and whole; journal reopens a durable founding entry `lost` when the open finds damage anywhere in the log (group-lifetime.md, Founding item 3). Xapiand's refound should expect it. | docs/DRIVER.md "Create from a capture" | One sentence. |
| D4 | no | nit | An abandoned row's group reads `stored` in `Host::status` until the row closes. | P3 first run 1a6ab6 | Say so under "Ending early". |

Durability answers: Q1 absent-or-whole holds at every mutation (cut, P1) and every fault (P2), never
base 0, term 0; the mutant that founds with `create` is caught by value. Q2 no vote, Start or inbox
before the publication's barrier (P1: 0 acknowledgements on a dead disk; `admit` gating). Q3 found's
EIO surfaces as `std::system_error` EIO (the Store holds the id, so `opening_error` passes it
through) and the retry changes nothing; no internal retry exists.

## Not run

Crashes after `Start` (the founded group is an ordinary group then); a real asynchronous
completion (all probes use `j::InlineCompletion`, so a cancel lands only between loop steps);
layouts with a neighbor group or an earlier incarnation (journal's `store_found_test cut` covers
them); Linux locally (CI's).

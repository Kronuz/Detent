# journal-reopen-after-restore review: correctness

Commit: journal:9e507b4
Verdict: APPROVE
Date: 2026-12-16

Started at journal:87b0dfa as briefed; the lead moved the review to journal:9e507b4 (only
test/shared_store_test.cc differs). At 87b0dfa the suite was red (F1); 9e507b4 fixes it.

## Evidence I relied on

- 261216-193359-7ac274 at 9e507b4: `reopen_judged: 60 checks, 0 failures` (all three kinds now
  run to the end; at 87b0dfa the process could abort after the restore kind, F1).
- 261216-193403-c14621 (fails-without, journal.h at journal:fa01cde): 6 FAILs, all `restore:`
  non-setup checks (entry closed, files vs twin after another group's commit, host end, restart);
  60 checks ran, so the admit and hard-state kinds really do pass at base.
- 261216-193411-a0111e (mutant `reopen-before-restore` at 9e507b4): KILLED on the same 6 restore
  lines, no abort (A3).
- 261216-193415-395b35: suite at 9e507b4, 226 of 226 passed. CI run at 9e507b4: success.

## What I checked myself

Scripts in `.scratch/detent/review-journal-reopen-after-restore-correctness/`.

- Risk 1 (refusals before mutation), read at journal.h:701-711: in the table branch, `entry`,
  `admit`, `acquire_owner` and `restore_checkpoint` (decode_manifest, the unaligned check,
  validate_artifact_bound, each ArtifactReader's open and checksum, the caller's `restore`) all run
  before `reopen_group`. None of them writes: PrefixIO's `acquire_owner` returns a token
  (host.h:68), and ArtifactReader only opens and reads (artifact.h:529-545). The throws after
  `reopen_group` (`turns_->stage`, `host_->attach`) are not judges. Any of them leaves the entry open
  with no durable record, which is the "reopened before its first record became durable" state
  that this same branch already recovers. Earlier mutations (`hold`'s withdrawal of a staged
  deferred close, `lose` for a bounded group) apply to non-closed groups and are unchanged.
- Risk 2 (restore before reopen): restore depends on nothing that reopen sets up. Artifacts open by
  name through PrefixIO (host.h:69-74), with no scan. The range of `group_io` is published from
  the resident closed entry when the Journal is built (host.h:192-194). `reopen_group`'s `publish`
  (host.h:300) rewrites the same incarnation, mark and high, because reopen changes only `state`.
  On a Host restart the closed entry is resident again and takes the same path; the test's
  restart-then-recover covers it.
- Risk 3 (inventory after recovery): `reserve_append` calls `ready()`, which throws until the
  inventory is complete (store.h:683), so no production path can append first. consensus does the
  same as the test: `store_.recover` (worker.h:234), then `inventory_step` turns while
  `!accounting()` (worker.h:628) before any `reserve_append`.
- Risk 4 (values; is A2 real): the test compares the entry by value (`same`), the files' bytes
  before and after the refusal, and the files against a twin disk after another group's commit,
  at host end and after a restart. Probe 261216-193619-f7b5a5 (`admit-mutant.sh`, reopen moved
  before `admit` at 9e507b4) KILLED both the admit kind and the hard-state kind, 6 non-setup FAILs
  each. A2's tests therefore guard the admit-first order: they are not documentation only.
- Risk 5 (once, no leak): a second `reopen_group` cannot happen, because it requires
  `held(group, closed)`. A4 checks state open, the same incarnation, base and manifest, then an
  append that survives a restart. The refused Store's owner lock is a PrefixIO token, and its
  `Hold` ends with its Journal. At 9e507b4 every host end in the test asserts
  `!holding(7) && !holding(9)` (`end_host`).
- F1 root cause: the abort in suite 261216-192234-e69bc8 at 87b0dfa, with backtrace job
  261216-193205-5d2487, runs ~StoreAppend → ~Journal → ~Hold → Host::unhold, which locks the
  freed `holds_mutex_` (host.h:222, 455). Superseded probes 261216-193053-609123,
  261216-193054-fdf235, 261216-193205-5f8bbb, 261216-193206-4de264, 261216-193208-5d2208
  (cancelled when the head moved) and 261216-193618-967d16 (cancelled; c14621 answers it).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no | defect | this branch | At journal:87b0dfa `reopen_judged` kept the `b1` append handle (which pins the Store's Journal) alive past `host.reset()`. ~Journal then ended a Hold on a freed Host: use after free, a flaky abort, and the suite red. Fixed at 9e507b4. | suite 261216-192234-e69bc8 (journal_shared_store_reopen_judged aborted); backtrace 261216-193205-5d2487; 87b0dfa test/shared_store_test.cc:436-438 | Done at 9e507b4: handle scoped, `end_host` checks no group is held at every host end; suite 261216-193415-395b35 green | a Host outlives every Journal on it | "" |
| N1 | no | nit | main | Nothing enforces "the Host outlives every Journal on it". Host has no destructor check, and `Hold::~Hold` calls `unhold` (noexcept) on whatever Host it references, so a misordered owner gets a use after free, not a diagnosis. Hunt candidate: assert `holds_` is empty in a `~Host` in Debug. The production owners borrow the Host (consensus driver.h:100, 1415); this quest does not change who owns what. | host.h:218-223, 455-459 | hunt row for the lead | Host lifetime contract | "" |

## Not run

- I did not audit the destruction order of Detent's or consensus's production owners (Driver,
  Worker, the Host's owner) beyond N1's reading. This quest does not touch it.
- Only the test-level ASan run was considered: CI's sanitizers at 9e507b4 passed, so I did not run
  a local one.

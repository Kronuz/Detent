# consensus-lazy-noop-close: journal

State: waiting on jobs 261202-092133-6a240f 261202-092138-0fc6f2 261202-092143-452f9f 261202-092147-5fe78d 261202-092151-30f8be 261202-092155-4ae298 261202-092207-3a1967 261202-092212-ec64dc
Quest: .campaign/detent/quests/consensus-lazy-noop-close.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

Code worktree: /Users/kronuz/code/Kronuz/consensus-wt/detent/consensus-lazy-noop-close (branch
quest/detent/consensus-lazy-noop-close, from consensus:6118511).

## Doing

Round 1: the A2 table below first, then Core (lazy NoOp, read clause, ChangeMembership, the
host's request), storage (closed hard state, Recovery::supersede), Worker (close over the ballot,
recovery merge, the continuation pack), Driver::append_noop, tests, docs/mechanisms/lazy-noop.md.

## Next

1. Round 2 code at consensus:cdf3b31, main merged at consensus:b2c59c5 (lazy_noop_test and the
   driver_close lazy cases pass locally). Jobs: lazy_noop batch_one and
   supersede, driver_close lazy_batch_one, the mutants lazy-ignores-batch, supersede-drops-vote
   and lazy-any-commit (its pattern moved) --fails-without, the suite at --minutes 60, TSan, CI.

Session 3 (2026-12-02): resumed after the correctness review (Detent:2deaf3e1, CHANGES).
- F1: condition (1) gains `retained.batch_entries >= 2` (`Core::defers_noop`, used by
  become_leader and reopen). The accounting stays: the NoOp takes a slot in the first write's
  batch, which never refuses the first write once a batch holds two. Class swept (every bound
  that counts the deferred NoOp, does it refuse a first write an elected NoOp would admit?):
  takes' batch_entries (the bug; fixed by the condition), the Worker's staged permit (sized
  staged + 1 + NoOp <= batch_entries by takes), the index bound and the log caps (refuse only
  where an elected NoOp leaves no room: same answer), pipeline depth and uncommitted bound (do
  not count it). Tests: lazy_noop_test batch_one, driver_close_test lazy_batch_one; mutant
  lazy-ignores-batch.
- F2: lazy_noop_test supersede gains the unvoted-bundle checks; mutant supersede-drops-vote.
- F3: suite rerun at --minutes 60.
- N1 taken: reads_at_commit's unreachable disjunct dropped (lazy-refuses-reads pattern moved).

Session 2 (2026-12-02): resumed; the uncommitted fixture and bound fixes reviewed and committed
as consensus:18439d6. Local suite at 18439d6 (light, Release): 200 of 201 passed;
consensus_consensus segfaulted (a use-after-free in the new compacted_index_exhaustion lines),
fixed at consensus:6a2770d (ASan debug run: 40016 checks, 0 failures). Main merged at
consensus:b15d64e (CHANGELOG conflict: one 2026-12-02 section); rebuilt, the consensus, lazy_noop,
driver_close, driver_pipeline, membership tests pass.

## Blocked on

Nothing. The lead added `test/driver_mutants.py` and `include/consensus/types.h` to the file set
(2026-12-02); the host's request (`AppendNoOp`, `Driver::append_noop`) stays.

## Contracts

- consensus:rpc-lane (consumed by xapiand:cluster): unchanged. The quest adds `AppendNoOp` to
  the host-side `Event` variant (types.h) and `Driver::append_noop`; no wire message, frame or
  rpc-lane type changes. A host that visits `Event` exhaustively gains one alternative.
- Provides consensus:close: no NoOp until the first write under condition (1); a lazy leader's
  `change_membership` answers NotReady once (NoOp appended) and passes on retry.

## A2: every path that appends or skips the NoOp

Condition (1) (`Core::defers_noop`): the elected node is the lone voter (`lone_voter()`), its
durable commit is its last index, and a batch holds two entries (`retained.batch_entries >= 2`). "Deferred" means `Core::noop_deferred_` is set: no entry of the term in the log.

| # | Path | NoOp | Test |
|---|---|---|---|
| 1 | `become_leader`, condition (1) holds (a Tick's campaign, a pre-vote quorum, a lone voter's TimeoutNow) | deferred; RoleChanged at once, after the ballot is durable | `lazy_noop_test election` |
| 2 | `become_leader`, several voters (VoteResponse quorum) | appended at election, as before | `lazy_noop_test several_voters` |
| 3 | `become_leader` after TimeoutNow, the D4 sequence (the target's commit lags its last) | appended at election | `membership_test` `lone_voter_handoff_cores` (mutant `lazy-any-commit` drops commit == last) |
| 4 | `become_leader` after recovery with commit < last (crash after a lazy leader's first entry persisted, before its commit did) | appended at election | `lazy_noop_test crash_commit_below_last` |
| 5 | The first proposal on a lazy leader (`take_staged`, from Propose or a Tick's flush) | placed ahead of the first accepted command, same batch | `lazy_noop_test first_write` |
| 6 | `ChangeMembership` on a lazy leader | appended; the change answers NotReady and passes once the NoOp commits | `lazy_noop_test change_membership` |
| 7 | The host's request (`AppendNoOp`, `Driver::append_noop`) | appended on a lazy leader (placed at its index); Current when the term has its entry | `lazy_noop_test host_request`, `driver_close_test lazy_append_noop` |
| 8 | A read on a lazy leader (local, or a learner's forwarded read) | stays deferred; admitted while no earlier-term entry sits above commit | `lazy_noop_test election`, `lazy_noop_test learner_read` |
| 9 | A reopen of a lazy leader's closed record (same process) | stays deferred (resumes the term); refused as stale unless condition (1) holds in the record | `lazy_noop_test reopen`, `driver_close_test lazy_close` |
| 10 | Leadership lost while deferred (follower()) | cleared | `lazy_noop_test several_voters` |
| 11 | `become_leader` or reopen with condition (1) but `retained.batch_entries` 1 (the NoOp cannot ride with a write) | appended at election; a lazy record reopens stale | `lazy_noop_test batch_one`, `driver_close_test lazy_batch_one` (mutant `lazy-ignores-batch`) |

## Evidence

Round 2, at consensus:b2c59c5 (pushed; CI runs on the push). Confirming job per finding:
F1 261202-092133-6a240f (lazy_noop batch_one, driver_close lazy_batch_one), fails without:
261202-092138-0fc6f2 and 261202-092143-452f9f (lazy-ignores-batch); F2 261202-092133-6a240f
(lazy_noop supersede), fails without: 261202-092147-5fe78d (supersede-drops-vote); F3 suite
261202-092207-3a1967 (--minutes 60). Moved mutants: 261202-092151-30f8be (lazy-any-commit,
membership_test D4), 261202-092155-4ae298 (lazy-refuses-reads, lazy_noop election). TSan
261202-092212-ec64dc. F3's slowness: the 17 simulation mutant ctest entries
(tools/mutants.sh) each rebuild the simulation with its fault, about 320 s each under load
90-110, so -j4 alone needs about 25 minutes of the 30; the build before ctest takes the rest.

Round 1:

All at consensus:b15d64e (pushed; CI runs on the push).

| Criterion | Evidence |
|---|---|
| A1 | 261202-054017-17865a (lazy_noop_test all cases; driver_close_test lazy_close, lazy_kill_after_reopen, lazy_created_close, lazy_append_noop; membership_test; consensus_test; driver_pipeline_test); mutants, each --fails-without: 261202-054029-8295b3 (lazy-any-commit, membership_test D4), 261202-054031-f3e099 (closed-bundle-only, driver_close lazy_close), 261202-054100-68b051 (closed-bundle-only, lazy_noop supersede), 261202-054036-df968f (closed-table-only, driver_close lazy_kill_after_reopen), 261202-054038-3a8c87 (ballot-close-ignores-log, driver_close lazy_created_close), 261202-054041-4586d4 (change-skips-noop, lazy_noop change_membership), 261202-054043-5a0b26 (lazy-refuses-reads, lazy_noop election), 261202-054045-6dd8c1 (lazy-index-ignores-noop, consensus_test), 261202-054048-b5bc43 (staged-counts-noop, driver_pipeline lone); suite 261202-054122-c6fc53 |
| A2 | [artifact] the table above; each row's test runs in 261202-054017-17865a |
| A3 | [artifact] consensus `docs/mechanisms/lazy-noop.md` (states x events, the close over the ballot, recovery's merge, crash points, mutants); CHANGELOG 2026-12-02 |
| A4 | 261202-054027-902360 (worker_test --continuation-pack pins 1191 bytes, 3 entries); 261202-054050-d0e762 (mutant pack-pre-clean-close-bound, the 332-byte bound, --fails-without) |
| A5 | suite 261202-054122-c6fc53; TSan 261202-054119-951a3c (lazy_noop, driver_close x3, worker, driver_pipeline, membership, consensus); CI linux-tsan on the push; journal pinned at dbd0dc4, a descendant of journal-clean-close's landed journal:0163834 |

## Result

<pending>

## Rulings I made

- F1: at one entry per batch the NoOp cannot share a write's batch, so condition (1) requires
  `batch_entries >= 2` rather than placing the NoOp alone at the first write: a NoOp-only flush
  would need a permit no Propose or Tick plan holds (Worker::ingest's staged/pack split), and a
  partial flush would leave staged proposals without a permit. Such a group elects as before the
  quest (NoOp at election), so it is released, not closed, when only read.
- N1 taken (reads_at_commit's `log_term(commit + 1) == hard_.term` was unreachable). N2, N3 left
  as documented trade-offs (owner's call).

- compacted_index_exhaustion at base max - 3: the deferred NoOp and one command fit (max - 2,
  max - 1, the last representable index), so the case checks that batch; max - 2 keeps the
  refusal that `lazy-index-ignores-noop` breaks.
- The deferred NoOp shares the first write's batch (two barriers, as an open group's write); it
  counts toward the log caps and batch_entries, not the uncommitted bound.
- ChangeMembership on a lazy leader appends the NoOp and answers NotReady (D3(a) stays literal);
  the retry passes once it commits.
- A close over the ballot needs no log change after the checkpoint (the Worker tracks
  `log_sequence_`), so a created group never checkpointed is released, not closed.
- `Driver::change_membership` on a lazy leader rejects NotReady once (the NoOp appended) and
  passes on retry: a change re-run inside Core after the NoOp commits would be a Persist no
  admission pack funds. Hosts that change right after an election call `append_noop` first;
  `can_change_membership()` stays false until the NoOp commits (documented in lazy-noop.md).
- Existing fixtures that need an entry of the term (worker_test, consensus_test,
  completion_asio_test, blocking_entry_test, driver_test) request the NoOp; tests that counted
  the election's barriers (driver_close reopen_barriers, simulation closing) count 3, not 5.
- `take_staged` returns proposals, not entries: counting the NoOp put depth-1 pipelines at 2 in
  flight (driver_pipeline_test lone depth 1 and fence caught it).
- A4's pin: consensus main pins journal dbd0dc4, a descendant of journal-clean-close's landed
  commit journal:0163834 (and of journal:015acdb, the owned-manifest bound); no pin move needed.

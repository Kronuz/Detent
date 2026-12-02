# consensus-lazy-noop-close: journal

State: waiting on jobs 261202-054017-17865a 261202-054027-902360 261202-054029-8295b3 261202-054031-f3e099 261202-054100-68b051 261202-054036-df968f 261202-054038-3a8c87 261202-054041-4586d4 261202-054043-5a0b26 261202-054045-6dd8c1 261202-054048-b5bc43 261202-054050-d0e762 261202-054119-951a3c 261202-054122-c6fc53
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

1. Jobs at consensus:b15d64e (A1 cases, mutants, A4 pin, TSan, verify A1/A5); read each whole.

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

Condition (1): the elected node is the lone voter (`lone_voter()`) and its durable commit is its
last index. "Deferred" means `Core::noop_deferred_` is set: no entry of the term in the log.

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

## Evidence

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

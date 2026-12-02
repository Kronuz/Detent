# consensus-lazy-noop-close: journal

State: working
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

1. Code and tests per the table; build and run under `quiet light`.

## Blocked on

Nothing.

## A2: every path that appends or skips the NoOp

Condition (1): the elected node is the lone voter (`lone_voter()`) and its durable commit is its
last index. "Deferred" means `Core::noop_deferred_` is set: no entry of the term in the log.

| # | Path | NoOp | Test |
|---|---|---|---|
| 1 | `become_leader`, condition (1) holds (a Tick's campaign, a pre-vote quorum, a lone voter's TimeoutNow) | deferred; RoleChanged at once, after the ballot is durable | `lazy_noop_test election` |
| 2 | `become_leader`, several voters (VoteResponse quorum) | appended at election, as before | `lazy_noop_test several_voters` |
| 3 | `become_leader` after TimeoutNow, the D4 sequence (the target's commit lags its last) | appended at election | `membership_test lazy_noop_d4` (mutant `lazy-any-commit` drops commit == last) |
| 4 | `become_leader` after recovery with commit < last (crash after a lazy leader's first entry persisted, before its commit did) | appended at election | `lazy_noop_test crash_commit_below_last` |
| 5 | The first proposal on a lazy leader (`take_staged`, from Propose or a Tick's flush) | placed ahead of the first accepted command, same batch | `lazy_noop_test first_write` |
| 6 | `ChangeMembership` on a lazy leader | appended; the change answers NotReady and passes once the NoOp commits | `lazy_noop_test change_membership` |
| 7 | The host's request (`AppendNoOp`, `Driver::append_noop`) | appended on a lazy leader (placed at its index); Current when the term has its entry | `lazy_noop_test host_request`, `driver_close_test lazy_append_noop` |
| 8 | A read on a lazy leader (local, or a learner's forwarded read) | stays deferred; admitted while no earlier-term entry sits above commit | `lazy_noop_test election`, `lazy_noop_test learner_read` |
| 9 | A reopen of a lazy leader's closed record (same process) | stays deferred (resumes the term); refused as stale unless condition (1) holds in the record | `lazy_noop_test reopen`, `driver_close_test lazy_close` |
| 10 | Leadership lost while deferred (follower()) | cleared | `lazy_noop_test several_voters` |

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | <no evidence yet> |
| A2 | the table above |
| A3 | <no evidence yet> |
| A4 | <no evidence yet> |
| A5 | <no evidence yet> |

## Result

<pending>

## Rulings I made

- A4's pin: consensus main pins journal dbd0dc4, a descendant of journal-clean-close's landed
  commit journal:0163834 (and of journal:015acdb, the owned-manifest bound); no pin move needed.

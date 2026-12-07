# consensus-lazy-membership-await review: correctness

Commit: consensus:70de859425b29c07beacf8ba601923f51cd2eb4e
Verdict: APPROVE
Date: 2026-12-07

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261207-090654-03b836 (A1, `driver_test rows` at 70de859): done, exit 0, log read whole: 30
  checks, 0 failures.
- Not yet finished when I reviewed, so not relied on: 261207-090658-cd07e1 (A2),
  261207-090701-236987 and 261207-090705-201c36 (fails-without at mutant `change-skips-lazy-noop`),
  261207-090708-1a04ca (suite, running), 261207-091744-4516f1 (A3 grep), CI run 47874838955
  (queued). `land` waits for them; my mutant probe below corroborates the fails-without reason.

## What I checked myself

Scripts in `.scratch/detent/review-consensus-lazy-membership-await-correctness/` (`probes.sh
[MUTANT]` splices `probes.inc` into `test/driver_test.cc`, builds `consensus_driver_test`, runs six
cases). Each case runs a lazy leader and a reference leader whose NoOp is already in the log (one
write first) and compares values.

- 261207-092744-309785, at 70de859: passes, 85 checks, 0 failures.
  - `review_two_changes`: two concurrent changes. Lazy places them at 2 and 3 after a single NoOp
    at 1; the reference places them at 3 and 4. Membership `b` is committed and the sink holds
    exactly one NoOp.
  - `review_write_and_change`: write then change, and change then write, each with a second write
    after. All calls are placed in arrival order, everything commits, and there is exactly one
    NoOp at 1, lazy and reference alike.
  - `review_append_noop_and_change`: with the host's `append_noop` first, the NoOp is placed at 1
    and the change at 2. With the change first, the change is placed at 2 and `append_noop`
    answers `Current`, as on a leader whose NoOp committed at election. There is one NoOp.
  - `review_close_waiting`: a change waiting behind the held NoOp batch, then `close`. It answers
    `closed`, identical to the reference change waiting behind a held write, and close completes.
  - `review_shutdown_waiting`: a change waiting at Driver shutdown is answered once, with the
    same error as the reference (`task cancelled`).
  - `review_stepdown_before`: a higher term reaches the Core before the change is admitted. The
    answer is `NotLeader` and no NoOp is appended (last stays 0), the same answer as the reference.
- 261207-092813-98a494, the same probes at mutant `change-skips-lazy-noop`: fails as expected
  (exit 1, 10 failures). Every lazy arm whose change reaches admission first answers `rejected 2`
  (NotReady), and in the close and shutdown cases the change no longer waits behind a held batch.
  This is the reason the fails-without jobs claim: the Core appends the NoOp itself and rejects the
  change NotReady. `review_stepdown_before` and the write-first arms pass under the mutant, as
  they should.

Code read against the named risks:

1. **No change before the NoOp commits.** The Core alone enforces D3(a) on the durable commit
   index (core.h:1018-1021), whatever the Driver submits. The Driver submits AppendNoOp{0} and the
   change in the same admission pass (driver.h:1033-1039). Once the NoOp is accepted, the Worker
   refuses the change as Busy (worker.h:892-893: `output_` is non-empty or the Core is busy), and
   admission stops at that waiter. Two waiters, or a waiter and a write, cannot both ask:
   - The break stops later waiters.
   - `noop_deferred()` is false once any NoOp or write is placed (core.h:739, 1649).
   - A staged write flushes with the NoOp ahead of it (core.h:739-741).
   - A write staged before the change rides the commit batch after the Driver's NoOp
     (core.h:725, take_staged).

   A request id of 0 routes no answer to any waiter (driver.h `find`: `if (!request) return
   nullptr`). The probes above confirm all of this by value.
2. **Every waiter gets one answer, the same as a non-lazy leader's.** While unadmitted, the change
   is answered by the same paths as any waiter behind a busy Core:
   - `begin_close` returns `closed`.
   - `fail_all` handles a fence.
   - Shutdown cancels the call.
   - A step-down reaches the Core before the change, which then rejects it `NotLeader`.

   Probes and `lazy_change_lost` show each case. Only an admitted change can be placed, and it is
   answered once by its ProposalPlaced or Reject.
3. **R2 (lone voter cannot lose leadership mid-NoOp).** This holds by code and by run:
   - The Worker refuses every non-proposal event while the Core is busy (worker.h:892-893).
   - `hold()` only buffers follower appends.
   - `Core::handle(Receive)` returns on busy (core.h:1214).
   - The NoOp's durability chains the commit batch in the same step (core.h:815-817, 1726-1740).
   - `lazy_change_lost` asserts committed == 1 before the term change takes effect.

   **R3 (the per-term guard is unreachable).** Holds by reading; see N2.
4. **Consumers.** No consumer path that relied on the old NotReady remains:
   - Detent main has no caller of `Driver::change_membership` (git grep).
   - Xapiand main maps NotReady to a retryable `busy` (src/database/shard_group.cc:869), which is
     unchanged.
   - The Xapiand cluster worktree's join flow (src/cluster/membership_root.cc:774-779) catches
     every `rejected` and replans on its next pass. It now succeeds on its first call and still
     handles the NotReady that D3(b)/(c) can give.
   - I found no metric that counts NotReady.
5. **Tests check values.** `rows` checks placement {1, 2}, committed == last == 2 and membership
   == next. `lazy_change_lost` checks the reason, role, term, membership, commit index and the
   write's placement on both arms. The mutant kills them for the reason claimed (98a494 above).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| N1 | no | nit | The `change-skips-noop` mutant's comment ("ChangeMembership on a lazy leader answers NotReady without appending the NoOp…") now sits above the new `change-skips-lazy-noop` entry, separated from its own entry. | test/driver_mutants.py:103-111 | Move the new comment and entry above the old comment, or below `change-skips-noop`. |
| N2 | no | gap | `Waiter::noop` (once per term) and the re-ask in a new term are untested. No run shows they are unreachable; by reading, the guard fires only if the Core refuses AppendNoOp while still deferred. That would need LogFull, but `become_leader` fails closed on the same predicate that `append_noop` checks (core.h:1635 = 1648). A reopened lazy leader has an empty log (closed_state needs base == applied == commit, core.h:332-333; reopen needs commit == last, core.h:346). Charged entries grow only by appends, which clear the deferral (retained_log.h:132, 163). A step-down answers the waiting change NotLeader before any re-election can make it re-ask. If the guard were ever reached, it would act correctly (no livelock; the Core answers LogFull). | driver.h:1033-1036; core.h as cited | None required. Optionally a Core-level property check that a deferred leader's AppendNoOp always appends. |
| N3 | no | nit | CHANGELOG says a higher term "before the NoOp" gets NotLeader. `lazy_change_lost` covers the term arriving after the NoOp's commit; the before case is shown only by this review's `review_stepdown_before`. Both answer NotLeader. | CHANGELOG.md 2026-12-07; probe 309785 | Optionally add the step-down-first arm to `lazy_change_lost`, or reword to "while the change waits". |
| N4 | no | nit | A learner promotion as the first change of a lazy term still answers NotReady (D3(c)) until the learner acknowledges the NoOp. A freshly elected non-lazy leader does the same, so this is not a regression; promoting join flows still need their replan loop. | core.h:1046-1051 | None; possibly a line in lazy-noop.md. |

## Not run

- I did not rebuild or rerun the suite, TSan or the platforms (A4: 261207-090708-1a04ca and CI run
  47874838955 were still pending), nor the contributor's queued A2 and fails-without jobs. `land`
  waits on them.
- No multi-node (several voters) probe: a lazy leader exists only under condition (1), a lone voter.
- No run exercises the N2 guard; its unreachability rests on the code reading cited.

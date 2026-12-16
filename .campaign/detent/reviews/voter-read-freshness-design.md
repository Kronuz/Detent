# voter-read-freshness review: design

Commit: Detent:e3b2b9051b1db1c911088247cc1d97e1c5a0f053 (consensus:fbb69f5f6aa58fb0a6df9ecc7a89e0c1d0480f36)
Verdict: APPROVE
Date: 2026-12-16

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

This re-accepts the design against the current quest file. It covers the converge ruling, D220, D221,
and the Answer gate lifecycle in `docs/design/voter-read-freshness.md` (lines 121-131). The code is
`src/detent_authority/service_runtime.cc` at e3b2b905. Every line number below is in that file at
that commit unless another file is named.

The ruling names the class correctly: a lease check treats a member whose apply trails its own live
lease as if the lease had ended. The mechanism that ends it is right. There is one gate,
`lease_gate()` (:632-643), with three outcomes: Leased, Trailing and Ended. One task-side state,
`Task::trailing` (`service.hh`), is set by `held_back` (:774-782) and resolved by `still_trailing`
(:784-795). Every site uses that pair, and each site has a killed mutant. Nothing blocks.

One gap is left. A member that stays behind waits until the request's deadline, not until "the
lease's end" as D221 and the doc's prose say (G1). How long that wait should be is the owner's call.

## Evidence I relied on

- 261215-211504-54477e (done, at Detent:e48ed642): read_lease (with the trailing phases), seal_stamp,
  cut-off, service, and multi_voter_persist x3. `git diff e48ed642 e3b2b905` touches only journal
  files, so this job stands for e3b2b905's code. Its log shows each trailing site at the lone voter
  waiting once and answering its leased reply: Open 200, layouts 200, file 404, idle Next 204,
  frames Next 200. No site answered 503. multi_voter_persist passed 3 of 3 with polls 0.
- Mutants at consensus fbb69f5, each killed (exit 8):
  - 261215-223411-24f027 lease-unchecked
  - 261215-223416-25e8f6 parked-next-trailing
  - 261215-223420-17fe3e parked-next-unleased
  - 261215-223425-4241f2 trailing-open-refused
  - 261215-223429-74cef3 trailing-frames-refused
  - 261215-223433-1b3fca trailing-idle-refused
  - 261215-223437-3273c8 trailing-history-refused

  These are the fails-without for every site D221 lists.
- consensus:fbb69f5 `test/worker_test.cc` `follower_batching` checks `held()` by value: 0 before,
  1 per sender while a persist is outstanding, and 0 after the held frames step.

## What I checked myself

I read the code and the doc. I submitted no probe jobs (see "Not run"). A copy of the runtime as
reviewed is at `.scratch/detent/review-voter-read-freshness-design/service_runtime.cc`.

**Risk 1: is the class complete?** Every lease check in `src/` at e3b2b905 is one of these: the
gate, `still_trailing`, the parked-Next lease-end refusal (:1947), and `/v1/health` `lease_ms`. Each
answer site goes through `held_back` or `still_trailing`:

- The Open: :1897.
- A Next's frames: :1932. `framing` is dropped, and `looked` is kept, so the Next recomposes once
  the application moves.
- The idle or seal 204: :1943.
- Layouts and files: `history_answer` (:2246-2252) and the `history_trailing` revisit
  (:2253-2260). Both routes enter only at :2274, and that is the single creation point
  (`service.cc:351,364`).
- A parked Next: it waits for the next application whether Leased or Trailing. It refuses only when
  `lease_held_until()` has passed (:1947).

Close (:1886), a `refused` reply (:1882) and session `begin` derive nothing from state, so leaving
them ungated is right. The v1 role checks (:1677, :2278) keep main's `source_not_leader`, which
main's `node.read` at a follower already returned. I found no missing site.

**Risk 2: can the wait outlive the lease, starve, or lose its wake?** It cannot outlive the lease:
`still_trailing` refuses once `lease_held_until() <= ceil()` (:789). The owner wakes on time for
each kind of wait:

- A frames wait sleeps to `min(deadline, lease_end)` (:1969-1970).
- A history wait sleeps to the same bound (:2486-2487).

No wake is lost between the check and the sleep:

- Only the owner applies entries (`node.service`, :1247).
- Any application during a pass moves `applied_seen`, which sets `rescan` (:2439-2441). That forces
  another pass before any sleep (:2463).
- What leads to an application wakes the owner: a storage completion or a peer frame (:1074).
- A lease dropped by a term change or `LeaderGone` is seen in the same pass, because `node.service`
  runs before the frames loop. Failing that, it is seen at the old lease end, at most 976 ms later.

It can starve up to the request deadline. That is G1.

**Risk 3: D220.** The change touches only the counter: `(retained || node.worker().held()) &&
persisting` (:2475). The sleep condition is unchanged, and it is right as it stands:

- A frame held behind a persist is woken by the storage completion.
- A frame the Worker can step makes `runnable()` true (consensus `worker.h:322`, `steps_held()`),
  so the owner does not sleep past it.

So the test's property is real. Under the lease the Worker, not Peers, holds the input. That turn
now counts, and `polls == 0` (`test_multi_voter_idle_persist.cc:240-243`) checks that no 1 ms poll
happens while it is held. `held()` is the right measure: `held_` is exactly "received, not yet
stepped" (worker.h:1474). One entry per sender is enough for a nonzero test.

**Risk 4: does D221 narrow user-visible behavior?** No, it only widens what D189 refused at once:

- A lone voter under writes waits microseconds and answers.
- Before D221 (round 6), the same requests were refused with 503.
- Compared with main, every refusal comes from D189's lease, which the owner decided, not from D221.

D221's one new visible effect is how a refusal arrives at a member that stays behind: after a wait
of up to 5 s, as `outcome_unknown`, instead of at once (G1).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|
| G1 | no | gap | A Trailing wait is bounded by the request deadline, not the lease end, when grants keep renewing the lease while the member's apply stays below every live entry (a follower lagging more than `l_F` behind its grants: catch-up after a stop or a slow disk). `still_trailing` re-reads `lease_held_until()` live (:789), and `held_back` re-arms `trailing` at each applied move (:777). The doc says "at most to the lease's end" (doc :131), and D221 says "bounded by the lease's end"; only the table's "Owner sleeps" cell (doc :126) names the deadline. Effect at such a member: an Open waits up to `timeout` (5 s, `service.hh:57`) and answers `503 outcome_unknown`, which the client still rotates on (`client.cc:63`). A Next waits up to `delivery_timeout + wait_ms` instead of answering 204 at `poll_deadline`. Each waiting task holds a `frames_tasks` slot meanwhile. No test covers a follower Trailing; the trailing phases run only at a lone voter. | file:line above | Owner's call; this sets how long a request may wait. (a) Keep the deadline bound, and say so in D221, doc :131 and the table. (b) Bound each wait by the lease end read when it starts (`trailing_until = lease_held_until()` in `held_back`; refuse at it), so a member that stays behind refuses within `l_F` as round 6 did. Test: a follower's apply held past `l_F` under live grants refuses within `l_F` plus one pass. Mutant: the live re-read. I recommend (b). It is what D221's text says, and it gives rotation at about 1 s rather than 5 s. | lease gate: a wait is bounded by one lease | round 7 (D221) |
| N1 | no | nit | The ruling says "the owner's sleep condition counts frames held by Peers or the consensus Worker". The code changes only the retained-turn counter (:2475). The sleep condition (:2455-2461) is unchanged, and correctly so (Risk 3). D220's own text ("counts a retained turn") is accurate. | :2475, :2455-2461 | Word the ruling as D220 does when it is next touched. | D220 measure | "" |
| N2 | no | nit | A waiting layouts or file task recomposes its whole reply, a full file export for an unranged file, at every applied move while it trails (:2256 then :2247). Under G1's lag that is one export per application per waiting task. | :2246-2259 | Optional: check `lease_until(applied)` before composing, and gate again after. | lease gate cost | round 7 (D221) |

## Not run

- No probe jobs. G1 rests on file:line, not a run: I did not hold a follower's apply past `l_F`
  under live grants to measure the wait.
- I did not check A2, A3 or A5 evidence at the merged head; those jobs are queued or running
  (261216-003626-17df08 and later). Their coverage is not verified here.
- TSan, sanitizers and other platforms are CI's.
- The consensus lease's own safety is outside this review. It was accepted earlier (D192).

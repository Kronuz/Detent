# hunt-rest-config-commit: journal

State: ready for review
Quest: .campaign/detent/quests/hunt-rest-config-commit.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Fix at consensus:05695b3 (core_receive.h:176-181): follower rest compared committed_membership() (membership_at(durable_.commit_index), not yet advanced by the frame) with membership(); now rests under membership(), which the frame's commit (covering the whole log) puts in force. Test quiescence_test cc; doc quiescence.md Rest. Mutant refs/mutants/hunt-rest-config-commit/durable-membership = consensus:6ec94b1 on head consensus:9d348e7 (b317be5 superseded) (core_receive.h reverted). Probes: 261227-144939-d7d471 failed (cc learner built with fixed voters: "invalid voters"; fixed in consensus:9d348e7, learner joins with an empty membership); 261227-145040-018f32 at 9d348e7 passed every case, cc learner and cc limits rest with 0 messages.

## Next

1. Wait for the correctness review's findings; fold them in by id.

## Blocked on

Nothing

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261227-145149-528471 |
| A2 | 261227-145149-528471; fails without: 261227-145152-d5a07e |
| A3 | 261227-145154-acf64b |
| A4 | docs/mechanisms/quiescence.md, Rest, "A follower rests" |
| A5 | 261227-145157-dde3db |

All at consensus:9d348e7 (mutant consensus:6ec94b1). A1: cc learner and cc limits, every replica rests, next_deadline() maximum, 0 messages and term unchanged over 2 x election_max. A2 at the mutant: FAIL "no term moves" for both changes (the voters elect against the resting leader; the new term's entry also fails "holds the change" and "the leader places the change"). A3: TSan build (CMakeCache: clang++, -fsanitize=thread), 5/5 passed: quiescence, membership, lazy_noop, driver, driver_replace_rest_1080. A5: 250/250. Other jobs: probe 261227-144939-d7d471 failed ("invalid voters": cc's learner built with the fixed voters; fixed at 9d348e7), probe 261227-145040-018f32 passed.
- msg (lead, A2 and merge): A2 was submitted with --for A2 --fails-without; status lacked the plain A2 run, so 528471's command was resubmitted --for A2 (reused) and d5a07e resubmitted as asked (reused). A local merge of main (dd58c66, never pushed) was reset back to 9d348e7 per "don't merge main yourself". No code change while the review runs.

## Result

consensus:05695b3 + 9d348e7: a follower decides its rest under membership(), the membership the frame's whole-log commit puts in force, not committed_membership() at its not-yet-advanced durable commit (core_receive.h:176-181). Before: the frame that commits a Configuration entry left voters awake under a resting leader, and they elected (A2 mutant: term moves for both changes). After: four replicas (three voters, a learner) rest on that frame, no timer, 0 messages and no term change in 2 x election_max (A1). Doc: docs/mechanisms/quiescence.md, Rest, "A follower rests". Leaves open: nothing found in the sweep (Rulings).

## Rulings I made

- The defect is the comparison at core_receive.h:178-180 (main 4116748): `committed_membership() == membership()`, with votes_in/leaving read from the durable membership. Since the rest needs request.commit >= verified == last_index(), hard_.commit_index == last_index() and membership_at(that) == membership(): the comparison is dropped and votes_in/leaving read membership(). Resting before the persistence completes is what the follower already does for every other frame (s2).
- Class: a rest or timer decision against the durable commit or committed_membership() must be re-evaluated when durable_ catches up, or be decided against the commit the frame establishes. Sites swept (main 4116748 lines):
  1. core_receive.h:178-180 follower rest: decided only on a frame, never re-checked at Persisted: the defect, fixed.
  2. core_drive.h:69-77 leader_at_rest (durable_.commit_index != last_index(), committed_membership(), peer.told != durable_.commit_index): re-checked after every step (core_lifecycle.h:122), the Persisted that advances durable_ included, so the leader rests once its commit persists. Not defective (probe 261226-153416-587fdc: the leader rests).
  3. core_drive.h:136-152 D4 removed-leader step-down: not a rest; leader_at_rest refuses a leader that does not vote in committed_membership(), so it stays awake and Tick-driven until it steps down. Not defective.
  4. core_membership.h:30-31 removal() and next_deadline core_drive.h:15: leader_at_rest refuses committed.leaving, so a pending removal keeps the leader awake and due. Not defective.
  5. core_membership.h:54 replicas() (committed members included) in leader_at_rest's peers_.size() check: evaluated at each step as 2. Not defective.
  6. core_lifecycle.h:119-123 reacknowledge: compares hard_ (not durable_) and waits on busy(); not against committed_membership(). Not defective.
  7. core_drive.h:13 follower election deadline: is_voter() reads membership(), not the durable one. Not defective.


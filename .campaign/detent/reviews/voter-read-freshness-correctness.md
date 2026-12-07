# voter-read-freshness review: correctness

Commit: Detent:00ab3789
Verdict: CHANGES
Date: 2026-12-06

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

No job by the contributor had passed at this code when I reviewed. The quest's A2, A5 and suite
jobs (261206-222634-c02d16 through 261206-222843-ed3184) were still queued. I took the A2 mutants
(confirmation-skipped, late-joins-round), the A5 x50 and TSan soaks and `check native` as pending
evidence, not as results. Consensus's follower half (`consensus:00207afb`, docs/mechanisms/follower-read.md)
is that quest's work; I read only how the authority uses it.

## What I checked myself

Scripts are in `.scratch/detent/review-voter-read-freshness-correctness/`, rerunnable as the jobs
below.

1. `idle_latency.py` sends 25 sequential layouts requests and 25 v2 Opens, 400 ms apart, to an
   idle follower and then the idle leader (3 voters, as test_relay_service starts them).
   - At the branch (261206-230704-9b1613), p50 is 93 to 95 ms on all four.
   - At main 5ea0d8af (261206-230714-147407), p50 is 0.84 to 0.98 ms.
   - At the branch plus `wake-after-round.patch`, which adds one `wake.raise()` after the round is
     submitted (`idle_with_patch.sh`, 261206-231427-4a7a7f), the follower's p50 is 2.7 to 3.5 ms
     and the leader's 1.8 to 1.9 ms. This root-causes F1.
2. `session_gate_probe.sh` with `session-gate-skipped.patch` skips only the v2 Open/Next round;
   layouts keep theirs. I ran the contributor's forced probe x2 against it (agents opened at the
   leader that a partition isolates; 261206-223710-85816c). The mutant was killed in 2 of 2 runs:
   the isolated voter kept answering (`idle=653`, `idle=630`) and no agent converged.
3. Code reading, by risk:
   1. **No path skips the round.**
      - Open and Next are gated before any state is answered (service_runtime.cc:1831-1837). Only
        an already-refused task and Close come before the gate.
      - Layouts are gated before `history_reply` (service_runtime.cc:2182).
      - `quorum_ready` is set only by the completion whose id is `fresh.request` (service_runtime.cc:1198-1213).
      - Each Next is a new Task, so a confirmation is never reused across requests.
      - `Node::drain` throws if a ReadReady precedes apply (node.cc:458). Consensus drops a
        response unless start, token, term and leader all match (core.h:1266).
      - A response queued during a stop still confirms only after the request arrived, so the
        answer stays linearizable. The Core rejects on any term or leader change.
   2. **No leader.**
      - With no leader known, consensus rejects at once (core.h:1101).
      - With the leader stopped, the forwarded read's deadline (`election_max`) is in
        `next_deadline()`. No request hangs.
      - Each refusal waits for the owner's next wake: F1.
      - The owner polls every 1 ms while tasks wait behind a round: N1.
   3. **Batching.**
      - A task enters `batch` only through the swap at submit (service_runtime.cc:2346-2351).
        A task that arrives while a round is in flight stays in `waiting`. The late-joins-round
        mutant is the contributor's (pending).
      - At most one round is in flight. Owner passes are bounded by the 1 ms poll (N1).
   4. **D1 seal and D9 skip.**
      - `sealed_` is set at apply (node.cc:610). A confirmed voter's seal is therefore at or past
        every committed seal at or below the index, so D1's "never older than the mirror" holds.
      - The refusal bodies (`not_ready` for layouts, `source_not_leader` for sessions) and the
        relay code are unchanged, so D9's skip applies as designed.
   5. **Lifetimes.**
      - `fresh` holds `shared_ptr<Task>`. `complete()` returns early on a settled task.
      - A batch task that expires or disconnects is settled and skipped when its round completes.
      - At shutdown, frames tasks are completed `stopping` first. `fresh` is completed after
        `pending` (service_runtime.cc:2596-2605), and only then are frames tasks reset.
      - Every `queue_` push holds `mutex_`. I found no use-after-free and no cross-thread access to
        `fresh`. TSan is the contributor's pending soak.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | An idle request waits about 100 ms for its round, at the follower and at the leader: p50 93-95 ms against main's 0.9 ms. The round's `node.read` runs at the end of the pass (service_runtime.cc:2343). Its frames (a follower's ReadIndexRequest, a leader's probe AppendRequests) go to `network_`, which is flushed only at the top of the next pass (service_runtime.cc:1171). A completion made at once (no leader known: Reject; a single voter: ReadReady) also lands in `node.completions_`, and nothing in `transient` covers it. The owner then sleeps until an unrelated wake. The design's "the leader's answer is a peer frame, which wakes it" misses the outgoing frame. A relay sync pays this twice (layouts, then Next), and every idle agent Open or Next pays it. A3's 333 Opens/s load hides it, because arrivals wake the owner every 3 ms. | 261206-230704-9b1613 vs 261206-230714-147407; root cause 261206-231427-4a7a7f (one `wake.raise()` after submit gives 1.8-3.5 ms) | Wake the owner after a round is accepted, or submit the round before the pass flushes network actions. Add a test of idle sequential Opens and layouts at a follower and at the leader, with p90 within a stated bound (for example 20 ms). Tag a run at 00ab3789 `--fails-without`. Fix the design doc's "Built" sentence. |
| F2 | yes | defect | `read_round_measure.py` cannot run: its `main` (lines 282-284) skips `run.write("/v2/open", ...)`, which test_relay_service's `main` does before `churn`. Every transaction is then refused and `churn` raises. A3 has no evidence path at this commit. | A3 baseline 261206-222819-b8b407 and A3 branch 261206-222829-9062ed both failed with `/v2/transactions was not applied`; my first probe 261206-223657-3b89b0 failed the same way before I added the write | Add the `/v2/open` write before `churn(12, 0)`, then rerun the A3 jobs. |
| F3 | no | gap | The v2 session gate has no fails-without job of its own. The A2 mutant skips both gates and is killed through layouts. A session-only mutant is killed by the forced probe, but only my review job shows it. | 261206-223710-85816c (`session-gate-skipped.patch` killed 2 of 2: both runs `managed agent 0 did not converge`, with agents at the isolated voter and it answering `idle=653`/`idle=630`; the run-0 `TypeError` is an ignored asyncio deallocator message, not the cause). The kill is attributed to the mutant once the unmutated forced probe 261206-222707-625113 passes at the branch; it is still queued. | Submit `session_gate_probe.sh` (or the same patch in `tests/detent_relay/mutants/`) tagged `--for A5 --fails-without`. |
| N1 | no | nit | `!fresh.waiting.empty()` in `transient` (service_runtime.cc:2398) makes the owner poll every 1 ms whenever a task waits behind a round in flight, up to `election_max` with a stopped leader. That is about 2,000 passes per round, and it contradicts "a task waiting on a round is no work for the owner's sleep". | service_runtime.cc:2398 | Count `waiting` as transient only while no round is in flight (that is, while `node.read` refuses submission). |

## Not run

- Contributor evidence still queued: the A2 x20 soak and both mutants, A5 x50 plain and TSan, the
  forced probe at the branch, and `check native`.
- A3: both runs fail on F2.
- Single-voter (`durable_single_voter`) latency. By code reading, its ReadReady arrives at once and
  waits for the next wake (F1). I did not measure it.
- The consensus follower-read half, beyond how the authority uses it.
- Linux and FreeBSD, and sanitizers (CI's).
- This review ran as a subagent, not a session titled `detent · reviewer voter-read-freshness correctness`.

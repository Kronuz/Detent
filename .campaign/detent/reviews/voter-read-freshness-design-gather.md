# voter-read-freshness review: design (delta: Gather)

Commit: Detent:5a350d490839d2bc9b0efc788c29251c774af07c
Verdict: CHANGES
Date: 2026-12-07

Scope: the "Gather" paragraph and its lifecycle table in docs/design/voter-read-freshness.md
(`git diff 962f8d89 5a350d49`), against the round-2 design (D185) and the round code it changes
(src/detent_authority/service_runtime.cc `fresh`, :584-593, :1198-1222, :2338-2360, :2399-2405).

## Evidence I relied on

- Journal M1 (fix round 1 strict measures, read as the contributor recorded them, not rerun):
  leader-served leader CPU main 4.42/4.87 s, branch 5.60/5.96 s per 20 s; follower-served leader
  0.07/0.12 s main vs 2.90/2.93 s branch; 5,920 rounds for 6,660 Opens (1.12 tasks per round);
  follower Open p99 +3.3 to +4.4 ms. Jobs 261207-011006-adaf81 261207-011011-f8adf4 (main),
  261207-011008-92b789 261207-011013-9e21d2 (branch).
- The clean A/B the gather values are to come from (261207-052303-329328 261207-052332-77dd1a
  261207-052319-f7fded 261207-052348-fc3831) is still queued; nothing here relies on it.

## What I checked myself

- Freshness, by reading the code the table changes: `await_round` is the only way into `waiting`
  (:589), `node.read` and `batch.swap(waiting)` run in one owner step (:2350-2358), and a completion
  marks only `batch` (:1198-1222). The gather moves only when that step runs. Walked every row:
  arrival before submission (in `batch`, its round sent after it), during submission (impossible:
  one owner step), during a flight (joins the new `waiting`), round success, refusal, leader
  change and `election_max` (consensus refuses the flight: `batch` refused, `waiting` untouched,
  next round), fenced and stopping (:2343-2346, :2603-2612), session settle (skipped), pass end
  (sleep to `since + gather`). No path answers a task from a round sent before it joined. Risk 1:
  holds.
- Discrete-event model of the table: `.scratch/detent/review-voter-read-freshness-design-gather/gather_model.py`
  (output `model.out`; rerun `quiet light ... -- python3 -I gather_model.py`), with `p99_seeds.py`
  (`p99_seeds.out`). Round time lognormal (sigma 1), median 0.75 ms, calibrated to M1's 1.13 tasks
  per round at gather 0 and 333/s. It asserts freshness per task and the bound per task, under
  refused submissions (30%), tasks settling while waiting (20%), late wakes (1 ms) and a 1 s burst
  at 33,300/s: all pass (exit 0).
  - Tasks per round at 333/s: gather 1 ms 1.40, 2 ms 1.71, 5 ms 2.68, 8 ms 3.66, 10 ms 4.32: the
    design's 1 + r x gather holds.
  - Latency (200 s, 3 seeds): a 1 ms gather adds +0.68 ms at p50 and -0.16 to -0.33 ms at p99; 2 ms
    adds +1.47 ms p50, -0.32 to -0.40 ms p99. A task stuck behind a long round does not wait out
    `gather` as well: its wait is max(gather, remaining flight) + its round. "`gather` + 2 rounds"
    is a correct but loose bound.
  - Continuous stream: no starvation (a round leaves at `since + gather` whatever arrives later);
    the batch is not capped: 370 tasks in one round during the burst.
- Cost arithmetic from M1 (in `model.out`): leader-served overhead scaled by tasks per round, over
  the four main/branch pairings, for an overhead that is 100%, 75% or 50% per round.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| G1 | yes | gap | The leader-served gate (+10%) is not shown reachable at the proposed 5 ms. The derivation assumes all of M1's overhead is paid per round, and it uses the mean of two runs. At 2.68 tasks per round (5 ms), the overhead is +6.3 to +14.6% if it is all per round, +8.4 to +19.6% at 75% per round, and +10.6 to +24.7% at 50%. Even 10 ms reaches 9.0% at the worst pairing only if all of it is per round. Main's own two runs differ by 10.2% (4.42 vs 4.87 s), which is the size of the gate. The per-task part (`await_round`, the confirmed task's extra pass) is not amortized by any gather, and nothing measures it, so one more A3 round could miss again on the same mechanism. | gather_model.py, `model.out` cost table; journal M1 | In "Gather", state the cost model (leader CPU = rounds x c_round + tasks x c_task). Fit c_round and c_task from strict leader-served runs at two gathers (0, and one long enough that rounds are negligible, e.g. 50 ms). Choose `gather` from the fit against main's A/A band. If c_task alone exceeds the gate, say so: that goes to the owner. The A3 strict jobs at both gathers are the check. |
| G2 | no | gap | The follower-served reading of the leader-CPU gate (owner's call). Read relatively, no confirming design can meet it. Main's leader spends 0.07 to 0.12 s per 20 s on a follower's Opens, so +10% allows about 13 rounds/s, which needs about 25 tasks per round, a gather of about 75 ms. That breaks the follower p99 gate. The modeled leader CPU per 20 s is 2.32 s at a 1 ms follower gather, 1.22 s at 5 ms and 0.76 s at 10 ms: 6x to 33x main's. A3 cannot close until the owner rules. | `model.out` follower-served table; journal M1 | Options for the owner: (a) an absolute budget, leader CPU per follower-served Open in us, or cores at the 10k-agent load (at 1 ms, about 0.12 core); (b) compare the whole cluster's CPU per Open with main's leader-served cost; (c) keep the relative gate, which rejects confirmation for follower reads and reopens D11 (Status option c). |
| N1 | no | nit | The follower's 1 ms gather spends latency for little. It cuts rounds by 20% (1.13 to 1.40 tasks per round), against a follower-served cost 19x to 33x over the gate. In the model it costs about 0.7 ms at p50 and nothing at p99. The p99 budget ("of which the round already spends 3.3 to 4.4 ms") is not the binding constraint the text implies. | `p99_seeds.out` | Keep it or drop it; settle it with the A3 rerun. Write the bound as max(`gather`, the flight in progress) + one round. |
| N2 | no | nit | `gather_tasks` is a Due trigger, not a batch cap. At 333/s and 5 ms about 1.7 tasks wait, so 64 fires only in a burst. A flight's `waiting` stays unbounded except by admission, as today. | model burst row (max batch 370) | Say "a trigger, not a cap". |
| N3 | no | nit | Table completeness. The Gathering row's join cell omits "Due once `gather_tasks` wait". Role change is not an event in the table, though the prose covers it ("read at submission"). The sleep deadline must also bound the owner's non-idle sleep (`until = now + 1 ms`, :2420), or a 1 ms follower gather overshoots by up to 1 ms. The planned test should kill a "deadline dropped" mutant as well as "gather skipped": with the deadline dropped, an idle task waits for the 250 ms health tick. | service_runtime.cc:2420-2436; model "g=1ms slack1ms" row | Add the cells; one bound assertion in test_relay_read_round covers both mutants. |
| N4 | no | nit | Failure mapping holds per request (risk 4). A gathered round's refusal still maps `batch` per task: layouts get `503 not_ready`, sessions get `read_failure` (:1205-1211). A task that expires or is fenced while gathering gets `503 outcome_unknown` (:2343-2346), as today, and the gather widens that window by at most `gather`. The relay skips any layouts 503 (http_upstream.cc:314-315), so no route changes. Every state reaches an answer: completion, expiry or fence, or the stop drain. | code read | None. |

Risk 3, as the reviewer reads it. Leader-served, the gate is reachable on paper only if most of the
overhead is per round (G1). Follower-served, the relative gate is not meaningful: it compares a
cost D11's closure requires against a leader that does nothing, and only the owner can choose the
reading (G2).

Out of scope, noted: the gather does not help Next under writes (M1). That stays with the proposed
consensus quest. The leader's 5 ms gather adds up to 5 ms to each of a relay sync's two rounds at
the leader, which no gate covers.

## Not run

- No build or measurement of the gather: it is not built. The model's round-time distribution is a
  fit to one M1 number, not a measurement; its latency results show the mechanism, not A3's values.
- The clean A/B jobs are queued and unread.
- Consensus's leader-side probe sharing for forwarded reads (whether reads admitted before one
  probe share it) was not examined. It is a lever on G2 outside this file set.
- This review ran as a subagent, not as a session titled `detent · reviewer voter-read-freshness design`.

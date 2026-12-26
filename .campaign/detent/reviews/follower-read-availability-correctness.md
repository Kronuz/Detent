# follower-read-availability review: correctness

Commit: db609b52ff31
Verdict: APPROVE
Date: 2026-12-26

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

Re-review of 612b25f..db609b5 for round 1's F1 (at 612b25f77a0d, CHANGES), with ReadIndex
confirmation reviewed as a whole mechanism.

## Evidence I relied on

- Suite 261226-065525-be4e5b at db609b5: 248 of 248, `consensus_follower_read` (with `reopen`)
  passed. Crash models 1fe8c0, b97a44 (exit 0). Not rerun.
- F1 fails-without, logs read for their FAIL lines: 261226-065449-ac688a and 261226-065453-1a8921
  run mutant consensus:c69d200c9d29, which is db609b5 with only `response.success ||` restored at
  core.h:1770 (checked by diff). ac688a: "FAIL an answer to probe 86 of the previous start
  confirms no read of the reopened start: ready at 3, below W at 5"; 1a8921: "FAIL a success
  echoing another start confirms nothing (F1)". N3's mutants: a58a80 lease-step-unready "FAIL read
  78: admitted at the lease step, done"; 127399 busy-deadline-unarmed "FAIL read 902's deadline ...
  18446744073709551615".
- My round-1 probe at the fix head, 261226-080112-8fb858: `review-cross-start` and
  `review-stale-term` pass.
- A2: d47d1d, c24954, bde83d, a1fbea at db609b5, logs read. Every arm and seed has at least 95% of
  taken reads ready within election_max. The lowest is 300-600 checkpoint seed 2 at 133 of 138;
  its other 5 were refused NotLeader at their deadline, not answered late. The A2 fails-without
  261226-101820-6e4a95 runs at bbc86e9 (db609b5 with main's core.h) and FAILs as it must: "2 of
  138".

## What I checked myself

- **F1 closure.** The class is "a read's ack proves leadership after its admission". I checked
  each site in the journal's F1 sweep against the code:
  - `acknowledge_read`'s only caller is now `credit_answer` (core.h:1770). Its gate is
    `response.start == start_`, and both callers require `response.term == hard_.term`
    (core.h:375, :1783).
  - Every AppendResponse a follower sends echoes `request.start`: `respond` (core.h:1398), the
    lease step's `answer` (core.h:1421) and the stale-term refusal (core.h:1665). The one that does
    not is the wake answer (core.h:715), and it carries probe 0, which acks nothing
    (core.h:1835).
  - The codec carries `start` (transport/codec.h:119, :241).
  - The Driver draws a nonzero 64-bit nonce per start (driver.h:972-975).
  - Lease credit (`ours`), `take_grant` and the follower's `ReadIndexResponse` check
    (core.h:1641) are unchanged and keep their tests.
- **Risk 1: stale, reordered or duplicated answers.**
  - A stale answer from an earlier term of this start is refused at the follower's term. It
    passes the term check, but its probe is below every read of the current term, because tokens
    rise within a start.
  - A reordered answer carries a smaller probe and confirms fewer reads.
  - A duplicated answer re-inserts into a `std::set`.
  - A learner's ack is not counted (core.h:777).
  - A refusal of this start now confirms without leases as well (it used to need `held_`). That is
    sound: a same-term refusal comes from a follower that took the frame's term after the probe
    was taken. compacted_replication (consensus_test.cc:882) checks it by value.
  - At the follower: the start, token, leader and term checks are unchanged, and `restart` and
    `identity` cover them.
- **Risk 2: no read below its floor.** No oracle in the suite checks read indices on the busy
  lease-step paths. driver_simulation runs with `lease_drift` 0 (driver_simulation.cc:109), so
  `lease_step` returns at once (core.h:369). simulation_test steps Cores directly. My probe
  `index_oracle.sh` adds a check to append_overlap_test's `reads` arms: each read records the
  highest index applied on any node when it was taken, and a ReadReady below that fails.
  - 261226-145010-4fe8fc at db609b5: 4 arms x 3 seeds, 0 stale of 1,152 reads checked. 1,148 sat
    exactly at the floor, so the oracle is tight.
  - Control 261226-145012-a08812 (`MUTANT=1`: forwarded reads admitted one below the commit
    index): FAILs in every arm, with 274 STALE lines.
  - Leader-local reads (PROBE_LEADER_READS): 0 taken. A persisting leader refuses Read Busy
    (core.h:1277), as the quest leaves it.
- **Risk 3: every exit from the pending state.**
  - Step-down refuses every read (core.h:811).
  - Fencing drops them (core.h:799), but fencing is terminal and that is pre-existing.
  - The Driver closes no group while a call waits (driver.h:325). A forwarded read that a closing
    or reopened leader drops expires at the follower `send + election_max` later (core.h:1466).
    `lease_tick` now runs that expiry while the follower persists.
  - During a transfer, reads stay pending until the T+1 frame steps the old leader down. Any
    quorum confirmed before then answered at T after admission.
  - Snapshot peers' keepalives carry the probe (core.h:2000), and their answers ack through the
    same gate.
- **Risk 4: CI attribution.**
  - TSan rotate_held-caller and -server fail 5 of 5 at the branch (828bc0: 17 to 1,997 of about
    14k echoes not ok) and 5 of 5 at main 9093b49 (a1e879), with the same A1 and A2 lines.
  - consensus_transport_rotate_test is rotate_test.cc plus rpc_hosts.h. I traced its 21-header
    include closure and it contains no core.h, worker.h or driver.h. The branch changes only
    core.h among headers.
  - The release peers runs pass 5 of 5 at both commits (573159, a0ad85), so the macos-x86_64
    peers failure is not reproduced.
  - None of these failures says anything about this branch's code.

Scripts: `.scratch/detent/review-follower-read-availability-correctness/` (`probe.sh` +
`cross_start.inc` round 1; `index_oracle.sh` round 2, `MUTANT=1` its control).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no | defect | this branch | Closed. A read is acked only by an answer echoing this start (core.h:1770); a same-term reopen's earlier start confirms nothing. | suite be4e5b (`reopen`); fails-without ac688a, 1a8921 at mutant c69d200; probe 8fb858 | done | a read's ack proves leadership after its admission | |
| F2 | no | defect | main | Closed with F1. Main's exact-token variant has the same gate. | core.h:1770; 8fb858 | done | a read's ack proves leadership after its admission | |
| N6 | no | gap | this branch | With `Start{0}`, every answer matches `start_` (0 == 0). The `<=` ack then lets a reopened leader's reads be confirmed by its previous start's answers, a wider hole than main's exact-match one. The host contract forbids 0 (types.h:210), and the Driver never gives it (driver.h:975). The Core accepts it silently: it refuses follower reads without a nonce (core.h:1451) but not leader reads (core.h:1277) or a reopen (core.h:406). | file:line | Options: refuse leader reads, or a reopen, without a nonce; or keep it as the contract. | a read's ack proves leadership after its admission | |
| N7 | no | gap | this branch | No suite oracle checks read indices on the busy lease-step paths this branch opens. The A2 harness checks only delay, and driver_simulation runs without leases. | driver_simulation.cc:109; core.h:369; probe 4fe8fc (0 stale) and control a08812 (FAIL) | Optional: fold `index_oracle.sh`'s check into append_overlap_test's `reads` arms. | | |
| N8 | no | gap | this branch | A2's denominator is reads taken. With attempts now printed (N2), the 300-600 ms arms take 9 to 12 of 1,000 attempted, and the 100-200 ms arms 43 to 51. The rest are refused at the Worker while it persists: the lead's follow-up row (msg-1558), outside this quest. | d47d1d, c24954 logs | none here | | |
| N4 | no | gap | main | CI at db609b5 is red only on transport tests that never compile core.h. They fail the same way at main (TSan rotate_held) or do not reproduce (peers). The land gate needs `--no-ci` with this attribution, or green reruns. | 828bc0, a1e879, 573159, a0ad85; rotate_test include closure | lead's call | | |

## Not run

- Leader-local reads under the busy paths: the harness's leader takes none (refused Busy). The
  Applied-while-busy completion of a leader read is covered by read-follower and read-answers by
  value, not by the oracle.
- Membership change while a read is pending: a learner's earlier ack counting after promotion.
  Pre-existing at main and outside this diff (round 1).
- A probe of N6 (nonce 0 plus reopen). It needs a host that breaks the contract; the case is
  argued from file:line only.

# consensus-fetch-off-group-loops review: correctness

Commit: consensus:82cd14e896579fa56bb0ba2523fce5d163833dd4 (re-review of the test diff from 9aac502;
the first review was at consensus:9aac5029090b, a merge of main into fcc8f45 touching no transport file)
Verdict: APPROVE
Date: 2026-12-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- A2 at fcc8f45: rpc_host fetch 5 x 10 (62cc38, b848fb, c19e5c, 5c13e4, effda0), fetch-stall x10
  (b64683, longest gap 107 ms of 1,001), bulk-loops and flood x8 (233c2e).
- TSan 899ef6: transport ctest 37 of 37 (bulk-loops included), fetch-stall x3 under TSan: host 2's
  bulk loop held 3,013-3,014 ms, Control loops' longest turn 1-2 ms, gaps 106-109 ms of 1,001.
- Mutants at fcc8f45, logs read: c28b09 bulk-on-group-loops (gap 3,027 ms of 1,002); 2c73d9
  remove-table-late fails readmitted for the named reason (the call after ends 4,
  connection_aborted, Bulk links "1, then 1": it took the stale table); 3e2884 accept-by-node;
  fc262e remove-control-only.
- I reread the code at 9aac502: host_transport.h (whole class), links.h (accept, adopt, remove,
  unroute), and the test diff.

## What I checked myself

Scripts: `.scratch/detent/review-consensus-fetch-off-group-loops-correctness/` (`stress.cc`,
`stress.sh`). The probe is a stress test with two hosts, each with L = 2 and B = 2. On each host,
four workers start calls and fetches (up to 300 KB) both ways on the bulk loops. Two senders queue
group frames on both lanes and both kinds from the group loops, each frame carrying a sequence
number per (group, lane, kind). Each host removes and re-admits the other on its Control loop in
four patterns: in one turn, with a pause, an admit alone, and remove twice. Checks: every call or
fetch's done runs exactly once; an ok echo or fetch is byte-exact; frames arrive strictly
ascending. After the churn, a call each way ends ok, and 64 x 30 KB of Bulk data per group, at a
128 KiB window, arrives whole each way (no credit lost). Finally both hosts `stop()` while the
churn, the calls and the frames still run, and every loop drains.

| Job | Run | Result |
|---|---|---|
| 261201-122530-13102f | release, 10 runs x 300 rounds | 10 of 10 pass; about 10,500 ops per run, 151-226 links per host, about 3,000 frames per side, disorder 0, never 0, twice 0 |
| 261201-122956-2331af | TSan, 5 runs x 300 rounds (fast churn) | 5 of 5 pass, no report; mostly the remove-while-dialing paths (6 ok results per run) |
| 261201-123611-8b70e4 | TSan, 5 runs x 150 rounds, pauses up to 100 ms | 5 of 5 pass, no report; 909-1,558 ok calls and 348-733 ok fetches each way per run, 254-290 links per host, 9,470-11,029 frames per side, disorder 0, never 0, twice 0 |
| 261201-124043-63a3a7 | control: the grant drops `owe` (lost credit) | fails as it must: phase 2 STALLED (553 of 617, 555 of 660) |

The answers to the five questions:

1. **Lifetime across loops: no defect.** Every post between loops captures `this`, node IDs,
   values (`Outgoing`, `Batch`) and generations, never a pointer to a loop's object. A grant
   rechecks its generation and link (host_transport.h:1321-1329). Both halves of `remove_node`
   and `admit_node` are posted from one loop, so they stay in FIFO order. A fetch's second ask
   rechecks `stopping`, `draining` and `routed` (1522-1528). An old link's end leaves a newer
   link alone (1143). `stop()` posts to every loop. Removing and re-admitting a node during a
   call, a fetch or `stop()` is clean under TSan with exactly-once ends (8b70e4).
2. **Credit: none lost, none counted twice.**
   - What the bulk loop posts to a group loop is bounded per group and connection: data up to
     `window`, or the link ends `overrun`; control frames up to `arriving` (1206-1221).
   - A grant for a link that ended is dropped while both ends reset (928-952, 1323).
   - After the churn, 64 frames per group cross a 128 KiB window whole. The lost-credit control
     shows that this check catches a stall.
   - What a group loop posts to a bulk loop is unbounded (F1).
3. **Order holds.** Posts are FIFO and each group's queue is FIFO. A replaced link's frames are
   refused (1200-1203), and the requeued test passes. In the stress runs, about 250 re-dials per
   host showed disorder 0.
4. **fetch-stall's 256 MiB cap is not a D152 loosening.** The bound (1,000 ms plus lag) is
   unchanged, and plain `fetch`, A2's 50-of-50 test, keeps its unbounded uploads. fetch-stall is
   new in this quest. It still proves the claim: the stall is armed at tick 2 and uploads run to
   tick 14, so uploads continue through the first 1.4 s of the 3 s hold. At the fix the gaps are
   106-109 ms under TSan; with the mutant, 3,027 ms. The CI failure came from the test's own
   open-loop uploader on host 2's group loop 0 (F1, F2).
5. **The two readmitted fixes do not change what it proves.** The assertion is unchanged: ok, on
   the bulk loop, exactly one new Bulk link. Without the pin, `NodePins::admit` drops a removed
   node's pin, so no link can form, on main too. Without consuming the response, an answered
   echo can never end. remove-table-late still fails the test for the stated reason (2c73d9).

## Re-review at 82cd14e: drain_deadline in drain-mid-send and shutdown (APPROVE)

Scope: `git diff 9aac502 82cd14e -- test/transport/rpc_host_test.cc` (the docs diffs in the range
are ea1eb68 and 1ce7918, accepted at 1ce7918; they word F3 and F5). No new finding.

1. **Checks exact and unchanged (D152).** The diff only passes `HostTransportOptions` with
   `rpc.drain_deadline` to host 1's `open` (rpc_host_test.cc:798-800, 1738-1740); every
   assertion, wait and call deadline is byte-identical.
2. **A hang still fails.** shutdown: drain 15 s < its wait 20 s (:808) and the call's 20 s
   (:805); drain-mid-send: drain 20 s (+1.5 s stall before `drain()` runs on the loop) < wait
   30 s (:1761). `drain_by` is a timer deadline (host_transport.h:1686, 1727), so a stalled
   echo is aborted before the wait ends and fails `outcome == ok`; a wedged loop fails the
   test's own `until`.
3. **No race hidden.** The 5 s failure is the documented deadline, not a race: attribution jobs
   8c7a6c (main port) and 07aa33 (fix), read whole: each 1 of 150 default runs fails, identically
   (ended 4 with 1,179,648 bytes at drain->finished 6,547-6,567 ms = 1.5 s stall + 5 s), with
   bytes moving every 100 ms up to the abort (07aa33 log, t=5,743-6,471); drain->finished
   2,980-6,582 ms over 154 runs at each commit. The deadline-abort row stays proven at 300 ms
   (fetch-removed, :1347-1352). At 82cd14e: deee59 bulk-loops 0 of 50 under TSan, d688aa 37 of
   37, CI 46777658825 green on all 9 jobs.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | no | gap | A group's Bulk frames have no bound before the hop. `send()` builds each frame and `flush` posts it to the bulk loop whatever that loop's state; `data_queue` applies only in `enqueue`, after the hop. So while a bulk loop is held in the kernel, the case D173 targets, an open-loop sender piles memory into that loop's post queue. The only Bulk group sender in production is the snapshot channel, which is windowed (snapshot_channel.h:162), so production stays bounded. The same path existed for any L > 1 cross-loop send. | host_transport.h:568-573, 862-875, 962; 899ef6: 197-200 frames of 1 MiB built, posted and dropped per fetch-stall run; CI run 46683141350: 1,656 | Owner's call. Options: keep it, documenting that senders pace themselves; or count queued bytes per (group, connection loop) on the group loop and drop at `send()` |
| F2 | no | nit | The fetch-stall comment says the uploads stop "as a group's window bounds them". A 256 MiB total cap is not a window. A paced uploader, such as fetch_bench's 16 MiB in flight, would match production's shape. | rpc_host_test.cc:1003-1005, 1018 | Reword, or pace the uploads |
| F3 | no | gap | A1 at 9aac502: the section names the cause (`sosend` M_WAIT, 3.5 s on CI, heartbeats stop) but not the before numbers from main (375dba: 3,042-3,053 ms of 1,001). It also does not say which heartbeat waited (host 2's Control link to node 1, on the loop that sent Bulk). A1 was amended at 12:17, after the last commit; its evidence row still names no file (`campaign status`). | host-transport.md:36-43 | One sentence in the section, and an A1 evidence row citing the path |
| F4 | no | gap | The suite has no stress test of the cross-loop events (proof standards: concurrency claims run stress under TSan). The probe above covers it and fails at the lost-credit control. | stress.cc, the four jobs above | Optional: adopt it as `rpc_host_test bulk-loops-stress` |
| F5 | no | nit | rpc-lane.md says a fetch is "never asked again" when this host removes the node. If `remove_node` and `admit_node` run in one turn, the second ask runs after the admit's route and goes to the re-admitted node. Main behaves the same; read from the code, not run. | rpc-lane.md:173; host_transport.h:514-521, 1522-1528 | Word the row: "`remove_node` (not followed by `admit_node` before its bulk half runs)" |

## Not run

- macOS x86_64 or CI platforms (CI's).
- An uncapped fetch-stall under TSan, to reproduce the 1,290 ms gap.
- `hold` and `release`, `drain()` and `reload` or `boot` in the stress probe: only their
  deterministic tests ran.
- A3 and A4 (7c075e queued) and A6.
- I am a subagent, not a session of my own, so the session-title rule does not apply.

# hunt-peers-close-throw review: correctness

Commit: consensus:a8123ac
Verdict: CHANGES
Date: 2026-12-29

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

## Evidence I relied on

- 261229-190442-270a6b (close-throw passes at 545592f): the helper calls both callbacks, once each,
  on every throw combination.
- 261229-190453-a54b09 (suite at 545592f, failed): read whole. Three failures, all attributed
  below; none is load. `include/` is identical between 545592f and a8123ac (a8123ac only re-anchors
  `test/peers_wake_mutants.py`), so its peers results hold at a8123ac.
- 261229-190447-e10789 (fails-without at fc1c587) was cancelled: no result.

## What I checked myself

Scripts in `.scratch/detent/review-hunt-peers-close-throw/` (home checkout).

- 261229-192028-587b1b (`mutants_apply.sh` at 545592f, failed): `peers_wake_mutants.py: lost: its
  search text occurs 0 times`. a8123ac fixes it.
- 261229-192036-80b065 (`all_mutants.sh` at 545592f, three mutants of `close()` from `mutate.py`,
  each run against close-throw plus every `consensus_transport_peers_*` and `peers_wake_*` case):
  `close-inline` (close() goes back to main's inline try, helper unused) **survived**, with
  close-stop **passing**; `close-skip` (no channel call) and `lost-false` were killed by close-stop,
  peers_wake_control and peers_wake_bulk.

Attribution of the suite's aborts (asked by the lead): a regression, not load.

1. `include/consensus/transport/peers.h:362` evaluates `node_->channel()` as an argument to
   `release_session`, outside any `try`. main's code called it inside the `try`. A host whose
   `channel()` throws now throws out of `close()`.
2. `consensus_transport_peers_close-stop` aborts in 0.16 s with `terminating due to uncaught exception
   of type std::runtime_error: host channel unavailable`: `ArmedHost::channel()`
   (`test/transport/peers_test.cc:1666-1672`) throws, and `stop()` is `noexcept` (`peers.h:167`), so
   it calls terminate. The main-shaped `close()` (the close-inline mutant in 80b065) passes the same
   case at the same commit.
3. `consensus_transport_peers` fails `refused-hellos` at `peers_test.cc:1501`: `ChannelFails` (line
   1404) throws from `close()` into the connection task, reported as `peer task: host channel
   unavailable`, the check at line 1537 expects none, and the lane never drains (connections != 0).
   That is also the half-updated state risk 2 asked about: once `close()` throws after
   `notified = true`, the lane's fetches are never failed or cleared.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | defect | this branch | `close()` lets a throwing `host.channel()` escape: `stop()` (noexcept) terminates, and `end()` leaves the lane's fetches unfailed and the lane open | suite 261229-190453-a54b09 (close-stop abort, refused-hellos at peers_test.cc:1501); `peers.h:362`; close-inline in 261229-192036-80b065 passes close-stop | Get the channel inside a `try` once, with no second call (close-stop checks `thrown == 1`). For example `try { auto &channel = node_->channel(); lost = release_session(channel, ...); } catch (...) { lost = true; }`. close-stop and refused-hellos are the fails-without tests that already exist; they fail at a8123ac | channel failures stay inside close() | r1 (545592f) |
| F2 | yes | gap | this branch | A1 claims a test shows that `close()` calls `session_closed` once for a channel whose `session_open` throws. close-throw only calls `release_session`, so a `close()` that stops using it passes every peers and peers_wake case | close-inline survived in 261229-192036-80b065 | One of two, and the lead chooses. (a) Let `PeerHost` take a channel type a test can supply, then drive `stop()` over two trusted lanes where one channel throws in `session_open`, checking each `session_closed` by value. That changes the transport contract, which the quest file does not name. (b) The lead rules, recorded under the quest's Decisions, that A1 holds at the helper, since the quest file already says the path cannot be reached through `SnapshotChannel` | criterion names close(), test reaches only the helper | "" |
| F3 | no | defect | this branch | At 545592f the refactor moved the text that peers_wake's `lost` mutant searches for, so mutants_apply failed | 261229-192028-587b1b | Fixed in a8123ac. The new anchor gives the same program as main's mutant (`lost = false`, `session_closed` still called), so its earlier kill still holds. Recheck that it still applies after F1's fix | mutant anchors follow the code | r1 (545592f) |

Notes (non-blocking):

- The helper's `catch (...)` still swallows `std::bad_alloc`, as main's did; nothing changes here.
- A2 holds for a `SnapshotChannel`: the normal sequence is still `session_open`, then
  `session_closed`. The order changes only on the throwing-`channel()` path, which F1 covers.
- There is no double close: `notified` limits each lane to one `release_session`, and `stop()`
  visits each lane once.
- I have no record of this session's own title.

## Not run

- Round 2's 261229-194621-3f759a (close-throw, close-stop, close-fenced at a8123ac) and suite
  261229-194631-d5f376 were still queued. Given F1, I expect close-stop to abort in both.
- No fails-without result for A1: 261229-190447-e10789 was cancelled.
- Sanitizers and Linux are CI's; I did not look at CI.

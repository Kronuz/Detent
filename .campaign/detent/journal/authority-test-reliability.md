# authority-test-reliability: journal

State: ready for review
Quest: .campaign/detent/quests/authority-test-reliability.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Nothing: waiting on A2 repeat 261130-165501-422bb3 and the A3 gate at the final head.

A1 moved to quest authority-restart-wake (lead's ruling, Detent:9a150415): its stop bound needs a
publish_health() after the stop's drain loop in service_runtime.cc, held by other quests. Baseline
for it, probe 261130-143357-7fc958 (8 runs 4 at once at 4d0a3564 + trace): starts up to 1126 ms,
storage up to 1022 ms, owner time at most 337 ms; stops 216, 217, 358 ms of 32, each a storage job the
shutdown itself issued after storage was idle (116 submitted = 116 completed), in flight 196-308 ms.
The start correction (4d0a3564, 095ada27) stays on this branch; job be8464 cancelled.

## Next

1. Lead: read 422bb3 (A2) and the A3 gate.

## Blocked on

Nothing.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | moved to authority-restart-wake |
| A2 | 261130-165501-422bb3 (100 runs at e32a1c78, --inputs; queued). Failed jobs examined: a57b84 (job script's binary path), c9e35b (test's pid source: the bug e32a1c78 fixes) |
| A4 | 261130-165819-f9c5ec (rerun at the final head; queued), 261130-144130-f8d220 (100 of 100, 4 at once, at c481cb64), 261130-144136-f48170 (fails-without at main) |
| A3 | 261130-165753-b4da26 (suite at the final head; queued); CI on the push at a63623a9 |

Probes, not evidence: 261130-103905-430b4c and 261130-143357-7fc958 (restart_wake traces),
261130-123932-cc9334 (history_ranges layout trace at main). bce9d7 failed (first start correction never
applied); efc585 and 2427a3 failed as fails-without must (A1, moved).

## Result

- A2: tests/detent_authority/test_daemon_ready.sh reads the daemon's pid from detent-authority-0.pid
  (--status keys its pidfile by the bound port, so it never named a --port 0 daemon), stops it and
  polls its exit (30 s bound) before rm; cleanup waits for every process under the directory.
  Commits fdbef4a5, e32a1c78.
- A4: tests/detent_authority/test_history_ranges.cc waits after each write for the layout at the latest
  seal (503 until history writes it), so writes never outrun history on a slow disk. Commit c481cb64.
- restart_wake start correction (4d0a3564, 095ada27): the 1 s start bound applies to start time minus
  the start's storage drive time; the stop part moved with A1.
- Open: `--status --port N` cannot find a daemon started with `--port 0` (product behavior, not changed).

## Rulings I made

- A2 cleanup: after SIGTERM and a 30 s wait, SIGKILL then 5 s; cleanup is not a check. The explicit
  daemon stop fails the test if the pid is missing or the daemon outlives 30 s (tighter than before:
  a missing pid used to skip the stop silently).
- A4: each layout wait keeps the 30 s `until`; the write loop is bounded by 200 writes (the traces
  needed 8 to 23). The 4x reply bound and every range check are unchanged.
- restart_wake: idle seal off (seal_after 1 min) so no seal writes during the pre-stop idle wait.

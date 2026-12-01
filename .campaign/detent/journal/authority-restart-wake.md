# authority-restart-wake: journal

State: waiting on jobs 261201-051234-c1db66 (patched-consensus diagnostic: close_store's frontier and retirement_turn's pending work per stop)
Quest: .campaign/detent/quests/authority-restart-wake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Lead ruled (options 1+2): test_restart_wake now times every sync in the hook and subtracts it per window (start, stop), clamped; round 0 must delay >= 1 sync in its stop. Commit 8d00e162 sets consensus.log_entries = 8, which the core rejects (job 261201-043743-df44fa: "invalid consensus limits or timing": control_entries 16 must be <= log_entries, and room is log_entries - control_entries). Diagnostic commit 34f3fb48 reads LE and CE from the environment; job 261201-043932-3c6904 runs pairs (LE,CE) = 16/2 12/2 24/2 32/4 64/16 128/16 and prints each round's stop (delayed syncs).

## Next

000. Job 261201-050224-9c5f51 read whole: a writing stop's delayed syncs are, in order, optionally the journal segment's sync (journal-...0001: fsync + F_FULLFSYNC, a batch persist in flight when the stop begins), then manifest.pending (fsync + FULLFSYNC) and the directory and owner.lock syncs: the host's group-table commit, i.e. Store::close (close_group). Checkpoint fields are 0 before the stop in every run (written or not), so close's `frontier.sequence == base_sequence` is not satisfied by a node checkpoint. 261201-051234-c1db66 builds a patched consensus (.scratch/diag.sh, in .scratch only) that prints close_store's closed/shared/fenced/seq/base and retirement_turn's pending work in each stop.

00. Lead: no setting is deterministic (12/2 0 of 3; 32/4 1 of 3; 64/16 1 of 3; 128/16 2 of 3) and the pre-stop checkpoint state is identical in writing and non-writing runs. Find what the delayed syncs in a writing stop are for (261201-050224-9c5f51 logs each one's file and stack), then make the test produce that condition by construction, not by setting.

0. Lead (msg): matrix 261201-043932-3c6904 wrote in round 0 only at 32/4 and 64/16; 24/2, 16/2, 12/2, 128/16 wrote nothing there, and the write moved to round 1 at 24/2 and 128/16: one run each does not show determinism, and the threshold (committed - base >= log_entries/2) does not explain a write at 64 in round 0 (round 0 commits far fewer than 32 entries). Diagnostic 261201-045606-8739ad prints committed, applied, checkpoint_due/attempts/captured/published before each stop; pick the setting only if the checkpoint rule explains it every time.

1. Read 261201-043932-3c6904: pick the smallest pair whose round 0 stop shows delayed syncs; hard-code it (drop the getenv DIAG lines and <cstdlib>), commit.
2. One light build; submit (a) x20 --for A2 at the head; (b) the same test with main's service_runtime.cc as a local mutant ref x20 --fails-without (must fail on the stop bound every run).
3. Push, campaign verify authority-restart-wake (A3), fill Evidence, ready for review.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261201-014807-050727 (restart_wake once at the fix: passes; round 0 stop 82 ms wall, 89 ms storage, so 0 ms of the owner's own time) |
| A2 | 261201-035306-138891 (fix x20, sync lag armed); fails-without 261201-035308-3d1925 (old runtime + the same test). Superseded, no lag in the test: soak 261201-014822-07c9de 100 of 100 at the fix; 261201-014824-2664a9 passed at main too, so it was not a fails-without. |
| A3 | suite 261201-034521-2e77c4 (running); CI after the push |

Jobs examined: all three above, failure included. No messages (msg-N) listed.

## Result

`Service::Runtime::run` publishes one more health snapshot after the stop's drain loop (src/detent_authority/service_runtime.cc: publish_health and its leader/serving lambdas moved out of the try; it runs once when the service started and did not fail). `test_restart_wake` reads the storage drive time before `begin_shutdown` and after `drain`, and subtracts the difference from the stop, as it does for the start. No bound changed (D152): the stop still must be under 200 ms.

Measured (A1 job, round 0): stop 82 ms wall, storage 89 ms, so the stop's own time is about 0 ms; the old probe (7fc958) had 196-308 ms of the 216-358 ms slow stops in this write. Soak: 100 of 100 at the fix. Open: A2's fails-without, which an idle host cannot show (Blocked on).

## Rulings I made

None.

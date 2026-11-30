# consensus-macos-x86-loop-kernel-wait: journal

State: waiting on jobs 261130-083257-794f7f
Quest: .campaign/detent/quests/consensus-macos-x86-loop-kernel-wait.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Diagnosis (A1): capture a spindump of the U-state loop on macos-15-intel.

Current main deb12f7, CI 45650726768 (macos-x86_64): fetch-alongside-consensus aborted; node 2
loop 0 (link to node 3) and node 3 loops 1 (group + link to node 1) and 3 (link to node 2) sat
~2,000 ms in state U while journal operations took <= 198 ms and the process stalled <= 78 ms;
the leader (node 3) lost term 1 because its group loop did not turn. The alarm's spindump ran
(spindump-loop-lags-29276.txt) but printed no thread (none matched write/socket; it started at
1.5 s, near the stall's end) and CI uploaded nothing. Prior art: groups-upload-loop-stall and
consensus-fetch-oversize-abort found the same runner's link loops in U inside
__sendto < BIO_write < SSL_write < Connection::flush, suspected m_clalloc 16 KB cluster growth,
reproduced only in whole suites right after CI's build.

Probe at consensus:1ad446d (temporary): LoopLags prints a loop in U at 250 ms (thread id, user
stack, trap/fault address, mbuf/page counters) and starts the spindump then; ci.yml uploads
build/spindump-* on the ci job's failure and runs 4 probe shards of CI's macos-x86_64 build +
suite that always upload them.

## Next

1. Job 261130-083257-794f7f at consensus:56cdb5d (compile + both fetch-alongside cases at once);
   when it passes, push the branch (GH_TOKEN=$(gh auth token --user Kronuz)) to start the probe.
   261130-082713-da65e5 at 1ad446d failed: both cases used journal dir groups-fetch-alongside, so
   running them at once failed "lock journal directory: Resource temporarily unavailable"
   (pre-existing on main since 624bebe); fixed at 56cdb5d.
2. Read the probe shards' and the ci job's artifacts: name the frame and the why (A1).
3. Rule A2 from that run; fix in the file set or name the Core/driver change under Blocked on.
4. Before landing: restore ci.yml (empty diff vs main), drop or keep the LoopLags note.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When ready for review: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- ci.yml is outside the file set; the lead's assignment asks for the temporary CI step. It is
  reverted before landing (diff vs main empty). The probe shards repeat CI's exact job (build,
  then the whole suite) because earlier probes reproduced the U stall only there.
- fetch-alongside-leader-sync's Cluster gets its own journal directory (56cdb5d), so ctest
  --parallel can run both cases at once.

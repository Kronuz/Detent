# consensus-macos-x86-loop-kernel-wait: journal

State: waiting on jobs CI 46485912167 (probe shards, consensus:64b1cd7)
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

1. CI 46485912167 (consensus:64b1cd7): read netstat -m at the alarm (.netstat), the runner's
   kernel (.kernel) to name the frames exactly, and the suite's before/after netstat.
2. Rule A2 and fix: in the file set (test bound or transport buffering) or Blocked on.
3. Before landing: restore ci.yml (empty diff vs main), drop the PROBE extras.

## Findings

CI 46464958589 (consensus:56cdb5d), probe shard 1 (job 142011005325; artifact probe-1): the
stall reproduced in 1 of 4 shards (ctest fails inside the shard; continue-on-error keeps it
green). fetch-alongside-consensus: node 2 loop 0 (link to node 3) and node 3 loop 1 (group +
link to node 1) 3,469 and 3,483 ms without turning, both in U at
`__sendto < BIO_write < SSL_write < Connection::flush`; journal ops <= 254 ms, process stall
79 ms; node 3 lost term 1 at 4,183 ms; slowest commit 3,847 ms. Counters at the alarm: 16 KB
clusters 349/357 active, mbstat wait +0 (counted on wakeup), vm free 5,071 MiB, swap 0. Runner:
Macmini6,2 x86_64, 4 CPUs, 14 GB, macOS 24G830, kern.ipc.nmbclusters 65536 (local x86 Mac:
262144). Spindump (spindump-loop-lags-35265.txt, thread 0x14f5a): 56 identical samples,
kernel stack below __sendto: unix_syscall64 < sendto/sendit < sosend < [uipc_mbuf static,
m_getpackets_internal's site] < [mcache.c] < [uipc_mbuf static, cslab alloc] < [mcache.c]
< [uipc_mbuf statics x3] < msleep0 < thread_block. Named approximately against the local
24H32 kernel (offsets drift; statics unnamed): the loop's non-blocking send sleeps in the mbuf
allocator (sosend allocates with M_WAIT whatever the socket's mode), waiting for a 16 KB
cluster. The other 3 shards and ci/macos-x86_64 passed; slow-sync (a follower's 6,003 ms sync,
every loop turning within 1 ms) kept the term in all 4 shards.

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

# consensus-macos-x86-loop-kernel-wait: journal

State: ready for review
Quest: .campaign/detent/quests/consensus-macos-x86-loop-kernel-wait.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Done at consensus:c61b5a6; A2 job 261130-115546-c8cd66 and CI 46500575295 (A3) queued.

## Next

1. Lead: read A2 job 261130-115546-c8cd66 and CI 46500575295 (ci:ci, macos-x86_64) at c61b5a6.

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

CI 46485912167 (consensus:64b1cd7, probe shards with netstat -m before/after the suite): the
stall did not recur (0 of 4); network memory 28-66 MB before the suite and 42-81 MB after, of
the 128 MB map (nmbclusters 65536 x 2 KB); 16 KB clusters 3-5 before, 757-986 after. So the
map never fills: in the failing run the 16 KB pool stood at 357 while it still had to grow,
and the sends slept until the kernel's mbuf worker grew it (mbuf_sleep wakes on a free or a
growth; xnu-11417 uipc_mbuf.c). Reproduction: 1 of 8 probe shards plus the ci job of CI
45650726768; 0 of 100 locally, where the pool is already 10,922 clusters (446 MB).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | [manual] CI 46464958589 job 142011005325, artifact probe-1: spindump-loop-lags-35265.txt thread 0x14f5a, 56 samples in `__sendto < SSL_write < Connection::flush`, kernel: sendto < sosend < m_getpackets_internal < mcache_alloc (16 KB composite) < mbuf_cslab_alloc < mcache_alloc < mbuf_slab_alloc < mbuf_sleep < msleep (named against the local 24H32 x86 kernel and xnu-11417 source; offsets drift by build, so statics are placed by their file's range). Why: sosend allocates 16 KB clusters with M_WAIT whatever the socket's non-blocking mode; the pool (349/357 active) had to grow and the kernel took 3.5 s. Limits: frames not symbolicated against 24G830's KDK; the worker thread's own stack was not sampled. |
| A2 | Ruling from runs: the protocol holds. A follower's 6,003 ms sync with every loop turning keeps the term (slow-sync, 8 of 8 probe shards); the leader's own 6,013 ms sync loses it by design (Core does not drive while persistence is out; leader-sync allowed). The failure on main is neither: the leader's group loop did not turn for 3,483 ms in the kernel while journal operations took <= 254 ms. The cause is the runner (A1): [manual] the evidence above. Fix in the bound: fetch-alongside counts a loop's uninterruptible kernel wait as the host's time (842211f). Job 261130-115546-c8cd66 (queued): fetch-alongside both cases and slow-sync at c61b5a6. No fails-without: the runner path needs none, and a U-state wait cannot be induced on demand. |
| A3 | CI 46500575295 at consensus:c61b5a6 (queued). |

Jobs examined: 261130-083257-794f7f (passed, 56cdb5d); 261130-104156-eb00f4 (cancelled,
superseded by c8cd66); CI 46464958589 (probe-1 reproduced, ctest failed under continue-on-error);
CI 46485912167 (0 of 4 reproduced).

## Result

consensus:842211f: LoopLags records, per loop, the longest run of U samples while it waits;
fetch-alongside adds it to the host's time (the 2 s commit bound) and allows a term change
when it passes the 1,000 ms election timeout, as a process stall does. In the failing run that
gives a bound of 5,816 ms against the slowest commit's 3,847 ms, and the term change is
allowed. consensus:c61b5a6: ci.yml equals main; the probe's capture extras are gone; LoopLags'
U-wait line (thread, user stack, kernel entry, mbuf/page counters, a spindump on CI) stays as a
permanent diagnostic that costs nothing unless a loop waits in the kernel. 56cdb5d stays.
Open: the stall itself remains possible on a fresh runner (kernel behavior); a transport-side
cap on socket buffers would cut the 16 KB demand but changes WAN throughput, so it is not done.

## Rulings I made

- ci.yml is outside the file set; the lead's assignment asks for the temporary CI step. It is
  reverted before landing (diff vs main empty). The probe shards repeat CI's exact job (build,
  then the whole suite) because earlier probes reproduced the U stall only there.
- fetch-alongside-leader-sync's Cluster gets its own journal directory (56cdb5d), so ctest
  --parallel can run both cases at once.
- A2 takes the runner path: the kernel wait is the host's, like a process stall, and the
  fix widens fetch-alongside's bound by the measured wait instead of changing transport or Core.
- The PROBE commits stay in history; c61b5a6 restores ci.yml and reduces the probe to the
  U-wait line (permanent, in the file set).

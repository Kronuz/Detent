# consensus-macos-x86-loop-kernel-wait: journal

State: ready for review
Quest: .campaign/detent/quests/consensus-macos-x86-loop-kernel-wait.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Correctness review CHANGES at c61b5a6 folded in at consensus:466d590 (pushed); jobs queued.

## Next

1. Lead: read the A2 jobs (c8ac9a, 574b23, 735477, ad43e9, 3da8e2) and CI for 466d590 (A3).

## Review fixes (correctness, c61b5a6)

- F1 (compile: method `kernel()` beside member `kernel`): renamed to the per-loop
  `kernel_wait(node, loop)`; syntax-checked under quiet light before commit. Class: the build of
  every file the quest touches; tests: the suite build in c8ac9a and CI at 466d590. I shipped
  c61b5a6 without building it; every later round builds locally before queuing.
- F2 (the count stops at the 1.5 s alarm): the alarm no longer dumps all stacks when the late
  loop reads U (its U line and the spindump already carry its stacks), so the sampler keeps
  counting and the process is not frozen. Class, the transitions that stop a U run's count:
  (1) the alarm's dump on a U loop: fixed, tests 574b23 (passes at the fix) and ad43e9
  (fails-without at mutant 6ab0f98, the dump restored); (2) the 250 ms U line: suspends the
  thread for microseconds, the sampler goes on; (3) a dump raised by another loop's W lag
  during a U run: still undercounts that run, an accepted edge (one dump per run).
- N1 (lead ruling D152): only loops that carry the group (each node's group loop, the leader's
  links to its followers, each follower's link to the leader) count, for the bound and the
  term. Test 3da8e2: a 3.5 s user-space stall on the leader's group loop beside a non-group
  loop in U must fail.
- N6: FETCH_ALONGSIDE_STALL=kernel|follower-kernel|user:ms forces LoopLags' state read as the
  review's fake-u did. 574b23 (kernel and follower-kernel pass), 735477 (fails-without at mutant
  142413f, the wait counted 0). fb7223 (review's killed: five user-space stalls still fail) is
  A2 evidence too.
- N2: A1 stands as [manual] with its limits (raw frames named from 24H32 and xnu source;
  `kern wait +0` does not confirm; the run's 5,775 ms dump freeze also hurt that term).
- N3: accepted as is (any U counts on a group loop; the U line prints the user stack on CI).
- N4: the owner's (transport options a-d); not changed here.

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
| A2 | Protocol ruling as before (follower's 6 s sync keeps the term, 8 of 8 probe shards; the main failure is a group loop's kernel wait). Runner cause: A1. Jobs at 466d590: 261130-134300-c8ac9a (plain cases), 261130-134302-574b23 (forced kernel wait, leader and follower, passes), 261130-134305-735477 (fails-without, mutant 142413f), 261130-134308-ad43e9 (fails-without F2, mutant 6ab0f98), 261130-134311-3da8e2 (N1 must-fail); 261130-121230-fb7223 (review, user-space stalls killed). |
| A3 | 261130-164936-f6c70f (suite at the merged head consensus:b18b1e5); CI on the push of b18b1e5. |

Jobs examined: 261130-083257-794f7f (passed, 56cdb5d); 261130-104156-eb00f4 (cancelled,
superseded by c8cd66); CI 46464958589 (probe-1 reproduced, ctest failed under continue-on-error);
CI 46485912167 (0 of 4 reproduced).

## Result

consensus:842211f + 466d590: LoopLags records, per loop, the longest run of U samples while it
waits (the 1.5 s alarm skips its dump for a loop in U, so the count runs through the wait);
fetch-alongside adds the longest such wait on a loop that carries the group to the host's time
(the 2 s commit bound) and allows a term change when it passes the 1,000 ms election timeout.
FETCH_ALONGSIDE_STALL forces the U read for tests. consensus:c61b5a6: ci.yml equals main; the probe's capture extras are gone; LoopLags'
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

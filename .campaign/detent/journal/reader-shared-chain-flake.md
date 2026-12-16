# reader-shared-chain-flake: journal

State: blocked on lead: D1 fixed at a8ddde18; job submit and rerun are refused while the converge item stands
Quest: .campaign/detent/quests/reader-shared-chain-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

A4 (round 2, Detent:41710f7d, Detent:15a87f15): fork_adoption and fork_after_lookup wait on the threads started since
`before`, not a count. Main's hang (probe run 49648607146 at Detent:574814fe on main's tree: 10 of
33 hung idle, 10 of 54 beside 6 hogs, every one `before=2 now=1`; CI 49630143305's macos-arm64
watchdog kill): `before = thread_count()` was taken right after `writer.reset()` joined the
retirement worker (allocators retirement.cc:249-264, 344), which macOS task_threads can still
list (a writer's worker listed after its destruction in 24 of 200 idle, 62 of 200 beside hogs; a
joined std::thread in 1593 of 2000). Once it left, the count never came back to `before`.

The fix (tests/detent_reader/thread_count.hh; test_reader_core.cc `await_started_gone`):
`thread_ids()` lists the kernel's thread ids (macOS thread_identifier_info, FreeBSD ki_tid, Linux
/proc/self/task); `before` is that list; the wait ends once no thread missing from `before` is
listed (`threads_started_since`), and fails past 30 s naming the counts. It proves what the count
proved (D152): the reader has exited and the core left no thread behind, whatever a thread of
`before` does later. The count could also end early (worker gone, reader still listed: count ==
before); this wait cannot. thread_count() is the list's size (test_reader_switch unchanged).

Hook: `fork_adoption_lagging_list`, `fork_after_lookup_lagging_list`: two threads listed in
`before` leave the list before the reader starts (`ListedThenGone`), so a count reaches at most
`before - 1`: main's wait hangs every time (the mutant fails at the 30 s give-up); the fix passes.
Mutant: local branch mutant/detent/reader-shared-chain-flake-a4 (Detent:23285eae: the fix with
main's count condition in the wait).

Round 2 first try: 261215-145049-c6ff79 (x20) and suite 261215-145055-ce84cf failed at
Detent:550f138c on my test bug, `FAIL fork_adoption_lagging_list: reader core invariant at line
1331`: a variant run after its plain test in one process reused its store directory (generation 1
taken). Fixed at Detent:15a87f15 (a store per variant). Probe run 49667564937 (Detent:414c3f99)
got no macOS runner ("not acquired ... after multiple attempts"); replaced, not rerun, since the
test code changed.

Probe at the fix: branch probe/detent/reader-shared-chain-flake-a4 (the fix's tree plus
.github/workflows/probe-fork-wait.yml): fork_adoption + fork_after_lookup, 3 at once,
120 runs idle and 120 beside 6 CPU hogs, plus 30 + 30 lagging-list runs; a 60 s alarm is a hang.

## Next

1. CI 49671984519 attempt 2's macos-arm64 leg (A3's last leg): when it ends, cite it in A3. If it
   is cancelled with no runner again, dispatch CI at the head (`gh workflow run ci.yml --ref
   quest/detent/reader-shared-chain-flake`) rather than rerunning that attempt a second time.

## Blocked on

- Lead: main's tests/support/bound_port.sh (bound-port-log-race, Detent:d23f9d6c; outside this
  quest's file set) races: it reads the log, then `kill -0` finds the pid gone and returns 1
  without reading the log again, so a daemon that logs and exits between the two loses its port
  (test_bound_port.sh:15-17, its "direct" case). Seen: CI 49671984519 linux-arm64-gcc
  `test_bound_port.sh: line 17 exited 1`, direct.log holding the port line. Fix: read the log once
  more after the pid is gone. Probe at main 261215-153850-b30db7 (Detent:41df9b63, this host): 15 of 400 failed (9 at line
  11's late log, 6 at line 17's direct case). Not this quest's; A3's CI waits
  on it or a rerun.

## The cause (A1)

A test race, not a product bug: the oracle reads the charge while the writer still holds a
superseded generation's lease, which the documented bound allows the reader to keep offered.

1. The writer's recovered head takes a shared `flock` on its generation's `.lease`
   (src/detent_local/generation.cc:383-387) and keeps it in a retirement handle
   (`RootLease`, generation.cc:531-535). When `settle` confirms the next head
   (src/detent_testing/generation_writer.cc:190-197), the old head is retired to the
   `RetirementRuntime`'s worker thread, which destroys it asynchronously: allocators
   retirement.cc `step` leaves a node not yet `ready_` waiting and the worker polls again in
   20 ms (`Wake::tick`, retirement.cc:78-80, 136-139; allocators docs/retirement-wakeup.md).
2. Collection keeps every generation whose lease does not take an exclusive lock, and the
   segments its `.live` names (src/detent_local/agent_store.cc:595-611). So while the worker has
   not released head k, the collections after delta k+2 (settle's and `writer.collect()`) keep
   delta k's segment file.
3. The reader's table for k+2 is built from donor k+1, whose unadopted offers include delta k's
   segment (carried from k); it is carried again because the directory still names its file
   (src/detent_local/lazy_page_access.cc:141-146, reader-core.md "Bound": "its donor's unadopted
   offers whose files the store still holds"). The handle then maps the full segment and three
   deltas, one delta's charge (4336 bytes = 492028 - 487692) over the tenth delta's.
4. The check (test_reader_core.cc shared_chain, `charged > steady`) assumed one collection
   removes every superseded delta. Nothing orders the writer's worker before it.

Not reader-segment-release-race's class: no free or pin is involved; the reader never holds
more than its one generation (the probe prints its `generations` stat).

Reproduction under load, Linux gcc (probe branch probe/detent/reader-shared-chain-flake,
Detent:9ee27f91, never lands; CI run 49626769608, ubuntu-24.04, gcc RelWithDebInfo
-D_GLIBCXX_ASSERTIONS as the CI leg, 4 vCPUs): main's shared_chain, copied as `probe_chain_main`
with the store's lease and pack counts after each collection and the reader's `generations` stat,
4 at once beside 8 CPU hogs: **49 of 400 failed**, each with the CI signature (492028 held vs
487692; 487700 or 492028 when a lag also hit n=11). In all 49 the failing publish's collection
kept 4 leases and 5 packs (want 3 and 4) while the reader held 1 generation: the extra holder
is the writer, and the extra pack is the superseded delta it kept. The fix's shared_chain, same
load: 0 of 400; idle: 0 of 50.

Hook that forces the ordering: `shared_chain_late_lease` holds the lease of the delta read at
13 until the first collection at 15, as a worker lagging one delta does. At main's single
collection it fails at publish 15 with 492028 vs 487692, leases kept 4 (the probe's
`probe_late_lease_once`, same run); at the fix it passes (same run).

Fix (Detent:54c10c52): each delta's collection runs again (1 ms apart, at most 10 s) until the
store keeps exactly the table's two generations and the reader's one; past 10 s it fails naming
how many it keeps and how many the reader holds. The charge check is unchanged (D152).

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | this journal, The cause: mechanism with file:line; CI run 49626769608 (probe Detent:9ee27f91): main's test 49 of 400 failed under load, all 49 with a fourth lease and fifth pack kept while the reader held 1 generation; the late-lease hook fails at main's single collection with the CI numbers |
| A2 | 261215-112955-5e3602 (fails-without, shared_chain_late_lease at the mutant Detent:38574c68), 261215-113002-13e67d (shared_chain and shared_chain_late_lease x50 at the fix, macOS), CI run 49626769608 (Linux gcc: the fix's shared_chain 0 of 400 under load, 0 of 50 idle; late lease passes), CI run 49630143305 at Detent:45a4ed96: linux-x86_64-gcc passed (the suite, shared_chain included) |
| A3 | 261215-151601-9961b1 (suite at Detent:71245085: 247 of 247); CI run 49671984519 at Detent:71245085 attempt 1: every Linux leg green but linux-arm64-gcc (test_support_bound_port, main's: Blocked on); macos-x86_64 failed on test_authority_restart_wake (main's timing check: "round 3 published 226 ms of storage for 288 ms of syncs"); macos-arm64 and bindings-macos-15 got no runner. Attempt 2 (those legs rerun once): linux-arm64-gcc, macos-x86_64 and bindings-macos-15 passed; every leg green but macos-arm64, still queued |
| A4 | 261215-145042-f3c80c, 261215-145045-927668 (fails-without at the mutant Detent:23285eae, main's count wait: both lagging-list hooks fail at the 30 s give-up, "1 listed, 3 before it"); 261215-151551-743ea7 (fork_adoption, fork_after_lookup and both lagging-list hooks x20 at Detent:71245085: 20 of 20 ok); probe run 49671978019 attempt 2 at Detent:15240867 (the fix's tree, macos-15 arm64, 3 CPUs): fork_adoption + fork_after_lookup 120 of 120 idle and 120 of 120 beside 6 CPU hogs, no hang; lagging-list hooks 30 + 30 passed (main: 10 of 33 and 10 of 54 hung); checked at the fix's test code by 261215-164351-8191fd |

Failed at my test bug, superseded: 261215-145049-c6ff79, 261215-145055-ce84cf (Detent:550f138c,
a lagging-list variant reused its plain test's store). Probe 261215-153850-b30db7: main's
test_bound_port.sh x400 at Detent:41df9b63. Probes examined: 261215-112001-45f8d4 and 261215-112004-b4c31e (local compile probes, cancelled:
the evidence jobs above run the same commands at the same commits).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- R1: the fix is in the test, not the reader: the reader keeps exactly what reader-core.md's
  bound allows (a delta whose file the store still holds), and the probe shows its own holding
  is one generation in every failure. The test now waits for a settled store instead of
  assuming the writer's retirement worker has run; the charge check is unchanged (D152).
- R2: the wait counts `.lease` files (table's two plus the reader's one) rather than draining
  the writer's retirement domain: generation_writer.cc is outside this quest's file set and the
  domain has no drain short of close. A reader that kept a second generation would fail the
  wait after 10 s, naming its `generations` stat.
- For the lead: reader-core.md's Tests line for shared_chain could name the wait and
  shared_chain_late_lease (docs are outside this quest's file set). The probe branch
  probe/detent/reader-shared-chain-flake (pushed) and the local mutant branch can be deleted
  after landing.


## Design review D1

D1: fixed at Detent:a8ddde18 (ListedThenGone and await_started_gone in thread_count.hh; leave waits on its
threads' kernel ids to 30 s; both failures name ids; the thread_count-comparison grep prints nothing).
Not yet confirmed by jobs: `campaign verify --for A4`, the x20 fork job, the grep job and the rerun of
261215-165858-01ec0e were all refused with "converge ... waits for a design-lens APPROVE". Lead: clear
the converge item (or submit them at this head), then they are the evidence for D1.

# reader-shared-chain-flake: journal

State: blocked on lead: CI's macos-arm64 hang is main's fork_adoption (reader-segment-release-race's wait), not this quest; route its fix
Quest: .campaign/detent/quests/reader-shared-chain-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Attributing CI run 49630143305's macos-arm64 failure at Detent:45a4ed96: test_reader_core
"Subprocess killed" after 316 s, killed by the suite's hang watchdog. Its `sample` (artifact
failure-macos-arm64, tests/detent_delivery/.scratch/hang-watchdog/watchdog.log) shows one thread
left, main, spinning in fork_adoption's wait `while (read == 0 || thread_count() != before)`
(test_reader_core.cc fork_adoption, in task_threads/yield): not this quest's collection wait
(shared_chain's loop gives up at 10 s and prints; the output was empty). With one thread left,
`before` counted a thread that was gone later: hypothesis, the writer's retirement worker, joined
by `writer.reset()` just before `before`, is still listed by task_threads after pthread_join
returns. fork_adoption is main's code, unchanged by this quest: the wait came with Detent:17e2ea86
("Test a child closing after a finished lookup on another thread"), landed by
reader-segment-release-race (Detent:097651f0); fork_after_lookup has the same shape (the writer's
scope ends just before its `before`). The writer's destructor joins the worker
(allocators retirement.cc:249-264, `RetirementRuntime::~RetirementRuntime` at 344).

Local check of the mechanism (this host, macOS x86_64; .scratch linger.cc, never lands): after
`std::thread([]{}).join()`, task_threads still lists the joined thread in 1004 of 20000 joins
(longest 68 polls). A `before` taken in that window never comes back once the thread is gone.

Probe (never lands): branch probe/detent/reader-shared-chain-flake-macos, Detent:574814fe, main's
tree (Detent:8b1e9e16) plus probe_fork_adoption (main's test with a 30 s give-up printing
before/after_reset/now) and probe_linger (threads counted right after a writer's destruction and
after a joined std::thread), run under load on macos-15: CI run 49648607146 (attempt 1 cancelled
at 22:10 UTC with no runner after 58 min; rerun once, attempt 2 pending). Main's own CI run
49624095818 at Detent:9fa0e1af: macos-arm64 passed (one run; a rare race needs the probe's rates).

Result of the probe, CI run 49648607146 attempt 2 (macos-15 arm64, 3 CPUs, main's tree
Detent:8b1e9e16 plus probes at Detent:574814fe), stopping each set at 10 hangs:

- main's fork_adoption verbatim, 3 at once beside 6 CPU hogs: **10 of 54 hung** (60 s alarm).
- main's fork_adoption verbatim, 3 at once, no hogs: **10 of 33 hung**.
- probe_fork_adoption (main's, 30 s give-up): 10 of 102 hung, every one
  `HANG before=2 after_reset=2 now=1 read=12345`: the reader read its value and exited; `before`
  counted a second thread right after `writer.reset()` that is gone later.
- probe_linger: right after a writer's destruction, task_threads still lists its joined
  retirement worker in 24 of 200 (idle) and 62 of 200 (beside 6 hogs); a joined std::thread in
  1593 of 2000 and 1891 of 2000.

So the hang is main's: fork_adoption's `while (read == 0 || thread_count() != before)` never ends
when `before` counts the writer's worker in the window between pthread_join's return and the
kernel's removal of the thread. Not this quest's collection wait (which gives up at 10 s and
prints; the CI output was empty, and the watchdog's sample shows only main's thread in
fork_adoption). That run's 316 s CI kill matches.

## Next

1. Lead routes the fork_adoption fix (see Blocked on); then rerun CI at this quest's head for A3.

## Blocked on

- Lead: main's fork_adoption (and fork_after_lookup, same shape: the writer's scope ends just
  before its `before`) hangs on macOS when a joined thread is still counted. It is in this
  quest's file (tests/detent_reader/test_reader_core.cc) but not this quest's outcome. Options:
  1. A quest of its own (owner of reader-segment-release-race's test), recommended: the fix
     changes what the wait proves (the reader's thread gone before the fork, for the child's TSan).
  2. Extend this quest to fix it here.
  A fix that keeps the proof: wait for the reader's own thread to leave the kernel's list
  (record its mach port/tid in the thread, wait until task_threads, /proc/self/task or the
  FreeBSD sysctl no longer lists it), or take `before` only once the count has settled after
  `writer.reset()` (weaker: a late-dying thread from elsewhere still breaks it). Recommendation:
  the reader's own id. This quest's A3 (CI green at the head) waits on it; A1 and A2 stand.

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
| A3 | 261215-113009-615abc (suite); CI run 49630143305 at Detent:45a4ed96: every leg green but macos-arm64 (main's fork_adoption hang, CI run 49648607146; bindings-macos-15 cancelled with no runner): blocked on lead |

Probes examined: 261215-112001-45f8d4 and 261215-112004-b4c31e (local compile probes, cancelled:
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


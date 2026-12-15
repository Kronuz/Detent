# reader-shared-chain-flake: journal

State: working
Quest: .campaign/detent/quests/reader-shared-chain-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 1 probes. Fix Detent:54c10c52 (test only); mutant Detent:38574c68 (branch
mutant/detent/reader-shared-chain-flake: the fix's wait reverted, the late-lease test kept).
Probe branch probe/detent/reader-shared-chain-flake (Detent:9ee27f91, never lands): CI run
49626769608 on ubuntu-24.04 gcc: late lease at main's single collection (must FAIL, numbers),
main's test x400 under 8 CPU hogs with per-collection lease counts, the fix x400 under load and
x50 idle. Local probes: 261215-112001-45f8d4 (fix: both tests), 261215-112004-b4c31e (mutant).

## Next

1. Read run 49626769608 and both probes whole; fill The cause's evidence; then the round:
   State ready for review, A2 jobs (fails-without at the mutant, the fix), campaign verify A3,
   push the quest branch.

## Blocked on

Nothing.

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

Reproduction: `shared_chain_late_lease` holds the lease of the delta read at 13 until the first
collection at 15, the ordering a worker lagging one delta produces. At main's single collection
(the mutant) it fails at publish 15 with one delta's charge over; evidence below.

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
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

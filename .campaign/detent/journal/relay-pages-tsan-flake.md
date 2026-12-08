# relay-pages-tsan-flake: journal

State: waiting on jobs 261207-161029-dc8942 261207-161031-603cf0 261207-161034-178d28 261207-161037-d2c311 261207-161055-395ba5
Quest: .campaign/detent/quests/relay-pages-tsan-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Cause (A1): NamespaceRelay::Impl::delta() answers a delta below the head with records when a build is in
flight at an OLDER head than the namespace's. build() starts nothing while any build is in flight
(`held.building`), and delta() set `wait = may_win && held.building == history.head()`, false for the older
build, so the poll fell to records (delta_records 1) while the older build landed later (builds 2,
incremental 1: the cold build plus one incremental). That is the CI signature in both failures (records answer
of the whole delta, 2397540 bytes). The first candidate of the two. The probe job 261207-144500-18ebd6 (8 TSan
runs) never failed: every run logged the pages decision (head 39, base 25, pages sent 15036 against records sent
~40000, so the second candidate, sizes, is ruled out: pages win by 2.7x with margin) and run 7 shows the
in-flight window, a second delta call at `building 39` after a call at `building -1`, so builds in flight at
the head are common; one at an older head needs the agent's poll to land between two syncs, which TSan's
slowdown makes possible and which the 8 runs did not hit. The failure is not reproduced by the system test;
the unit test below reproduces the state deterministically.
first-read-1ms's change to run_relay_pages.py is a parser refactor (no semantic change); the race is in the
relay's delta(), reachable since the page-window deltas landed, and the timing (TSan slowdown) exposed it, so
it did not introduce the defect.

Fix: `wait = may_win && held.building.has_value()` (namespace_relay.cc). The older build's landing wakes the
parked poll (mirror_service take_built/collect), which then builds at the head. A failed older build clears
`building`, so the poll then builds at the head or answers records as before.
Test: tests/detent_relay/test_relay_pages.cc `delta_waits_for_older_build` holds every build, moves the head
while the build at h1 is in flight, expects no frame and no delta_records, then a pages delta after both land;
prints `FAIL a delta waits for the build in flight at an older head` without the fix. Repro commit
1b9b79ed (test, fix missing); fix commit follows it. Probe prints removed (revert d60138d6).

## Next

1. Jobs: A2 fails-without at 1b9b79ed; relay pages system test under TSan x30 as 3 jobs of 10 (30 min cap).
2. Push for linux-tsan CI once jobs are submitted.

## Blocked on

Nothing.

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

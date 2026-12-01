# consensus-admission-boot-flake: journal

State: waiting on jobs 261130-201819-ac03b3 261130-201822-937e11 261130-201828-5d5149 (suite); ready for review when they pass and CI at consensus:2357649 is green
Quest: .campaign/detent/quests/consensus-admission-boot-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Head consensus:6109e3e. Lead's question (msg: does the crossed order converge?): by the contract
and the code, yes, and the suite now asserts it. In the crossed order node 2's call ends with the
link node 1's refused dial started; node 1's dials repeat only while its own call d waits (redial
50 ms, to d's 1500 ms deadline), then stop; node 2's boot change to B then links and echoes both
ways (the case's later phases, run in both orders). Nothing is left wrong after the 1.5 s. `boot
crossed` (ctest `boot_crossed`, node 1's dial held, so it cannot flake) asserts: node 2 hears nothing,
node 1's refusals stop (none in 300 ms past the calls), and the rest links. The sequential `boot`
keeps the hearing check. Jobs prove it: if `boot_crossed` fails, this is a transport defect and I
stop. Fails-without: `boot crossed hears` (the old hearing check on the crossed order) must fail.

## Round 2 (lead's results at 6109e3e)

058f00 (fails-without) failed as required; 37a2a7 (boot_crossed x100) passed, so the crossed order converges (A2); 59eaca (main, old order, 300 under load) passed: the flake did not reproduce, the crossed case is the deterministic proof. 003646 failed (exit 8) on my new check "node 1's refused dials stop...": 54 refused = 27 node 2's dials during c (heard 27) + 27 of node 1's own during d; node 2 established 27 = node 1's dials. Nothing in the counts says a dial outlives its call; the check read the count at d's end, when a redial in flight (started before the 1500 ms deadline) still finishes and is refused: hello.md/the pump arm a redial only while a call waits (host_transport pump/redial), so one in-flight dial is the end condition, not a defect. Fix at consensus:5af18c1: wait for the count to hold 150 ms, then require it exactly unchanged over 300 ms (no bound loosened; a dial that never stops still fails, settle capped 3 s). Job 30cb17 prints "N refusals after the calls ended" for 10 runs of each order to show N is 0 or 1; if N grows, I stop and record a transport defect.

## Next

1. Read the crossed job's stats lines: node 1 refused N, node 2 heard 0, established/abandoned: they must match CI's "28 refused, 0 heard".
2. Push the branch; CI green incl. linux-arm64 (A3); `campaign verify consensus-admission-boot-flake --for A3`.
3. Fill Evidence and Result.

## Blocked on

<What, and who decides. "Nothing" when nothing.>

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | [manual] CI run 45662192244, job 139374765854 (linux-arm64-gcc, consensus:deb12f7b), log kept at ~/.scratch/detent/admission-boot/j1.log: `node 1 refused 28 hellos; node 2 heard 0 refusals`, `node 2 hears node 1's refusal and its reason: duplicate: FAILED`, every other check ok, 1.64 s. Cause: node 2 hears a refusal only on a dial of its own (hello.md: a call node 2 binds to the link node 1's dial started ends with it, not sent again, and node 2 dials nothing); the test started both calls at once, so when node 1's dial reached node 2 first, node 2's call ended with that link and only node 1's dials repeated (28 in the 1.5 s of d's deadline at redial 50 ms). The other failed CI jobs of those days (139468752877 mutants, 139334388022 and 139198179571 groups_fetch-alongside-consensus, 142037179726 driver_close, 142153529157 groups_test compile) are other tests. |
| A2 | AT 2357649: 261130-201822-937e11 (boot both orders, 100 under load), fails-without 261130-201819-ac03b3. At 5af18c1 (sequential `boot` and `boot_crossed` as separate entries): | fix repeats: 261130-192816-509da8 (boot, 300 of 300 under 4 busy loops), 261130-192813-1002bd (boot_crossed, 100 of 100), 261130-192815-30cb17 (0 refusals after the calls ended, 20 of 20 runs, both orders); fails without: 261130-192811-bf298e (`boot crossed hears`, the old hearing check on the crossed order, fails 20 of 20; earlier 261130-182055-058f00 at 6109e3e). Not loosened: 261130-182101-003646 failed my first stop-check at 6109e3e (an in-flight redial), fixed at 5af18c1 to settle then require exact stability. Main`s old order did not flake on macOS under load: 261130-181928-59eaca (300 of 300). |
| A3 | CI at consensus:2357649 (pending), suite 261130-201828-5d5149 (queued); CI at 5af18c1 was green incl. linux-arm64-gcc (run 46568778496) |

## Result

<When ready for review: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- Lead's ruling (msg): CMakeLists.txt reverted (driver-pipeline holds it); hello.md stays (widened). `boot` now runs the sequential order, then the crossed one, in one process (consensus:2357649); `boot crossed [hears]` runs the crossed order alone for the fails-without job. Evidence rows below at 5af18c1 for the repeats are superseded by 261130-201822-937e11 (boot, both orders, 100 under load) and 261130-201819-ac03b3 (fails-without) at 2357649.
- (Superseded) Outside the file set, both needed: CMakeLists.txt registers `consensus_transport_admission_nodes_boot_crossed` (the lead asked for the crossed order as a suite case); docs/mechanisms/hello.md states that the acceptor hears no refusal from a crossed dial and names what `boot` and `boot crossed` check. Widen the set, or tell me to revert the hello.md lines.
- The fix is the test's order, not the transport: hello.md already specifies that the acceptor hears nothing from a crossed dial. No check is loosened; the case now runs the two directions in turn (about 1.5 s longer).
- `boot crossed` is a ctest entry (boot_crossed) asserting the crossed order's documented outcome (lead's message); `boot crossed hears` is the fails-without mutant of it.

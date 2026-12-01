# consensus-admission-boot-flake: journal

State: waiting on jobs 261130-181907-14a2a0 261130-181911-4b433b 261130-181928-59eaca
Quest: .campaign/detent/quests/consensus-admission-boot-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Fix committed at consensus:1ea9998 (admission_nodes_test boot: node 2's call first and alone;
`boot crossed` replays the old order with node 1's dial held so it lands first). Waiting on jobs:
261130-181907-14a2a0 (crossed fails the hearing check 20/20, --fails-without), 261130-181911-4b433b
(fix, 300 repeats under 4 busy loops), 261130-181928-59eaca (main's old order, 300 under load: does it
flake on macOS). Then push for CI (linux-arm64) and `campaign verify`.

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
| A2 | jobs above |
| A3 | pending |

## Result

<When ready for review: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- The fix is the test's order, not the transport: hello.md already specifies that the acceptor hears nothing from a crossed dial. No check is loosened; the case now runs the two directions in turn (about 1.5 s longer).
- `boot crossed` stays in the test as the deterministic injection for the fails-without job; it is not a ctest entry.

# agent-residency-cap: journal

State: waiting on jobs 261214-144625-9ee240 (suite; ready for review at the head, main 9a66d443 merged)
Quest: .campaign/detent/quests/agent-residency-cap.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Cap built: ResidencyCap {bytes 256 MiB, files 16384} in include/detent_local/store_residency.hh; options on AgentStore/DiskStore; managed.json residency_bytes/residency_files; counters capped_files/capped_bytes/cap_bytes/cap_files; doc section "The cap". Tests: capped, defaults (test_store_residency), test_managed_config.

## Next

1. Run test_store_residency, test_managed_config, test_local_disk_store; mutant (cap ignored) for A1 fails-without; then verify A4.

## Blocked on

<What, and who decides. "Nothing" when nothing.>

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | fails-without 261214-131942-00e6e6 (mutant/arc-cap-ignored 50ce7bcf: cap never applied; capped test must fail); passing run 261214-131157-d709a9 |
| A2 | 261214-131157-d709a9 (`defaults`, test_managed_config) |
| A3 | docs/mechanisms/store-residency.md, "The cap" |
| A4 | suite 261214-144625-9ee240 (261214-132015-be69fb failed on main's certificate_fingerprint, fixed at 9a66d443) |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- FreeBSD (rc5-platforms run 49388285304): CoreVector is `char` on FreeBSD as on macOS (mincore takes char *); one line in test_store_residency.cc, accepted by the lead with --fix-scope. Proof: CI's freebsd-x86_64 leg.

- Lead: file set now names agent_store, disk_store, configuration.cc, test_managed_config.cc (agent_config* never existed); recorded.
- Lead's requirement met: doc and `defaults` state R2's S4 (2,802,822 B, 27 files) and S1000 (4,762,618 B, 6,003 files) fit the default; no Linux change needed.

- Files outside the quest's file set were needed (there is no agent_config*): src/detent_delivery/configuration.cc (managed.json keys), include+src of agent_store/disk_store (options), tests/detent_delivery/test_managed_config.cc.
- One default for both systems (256 MiB, 16384 files): Linux's file cap leaves 49146 of 65530 maps; macOS is bounded by bytes.

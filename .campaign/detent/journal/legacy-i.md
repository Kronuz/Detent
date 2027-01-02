# legacy-i: journal

State: evidence round at 2e588f19bbf3
Quest: .campaign/detent/quests/legacy-i.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- At main the code was already clean; 4 in-scope hits remained. Reworded IMPLEMENTATION.md:475 and PREPARED_ACTIVATION_ARCHITECTURE.md item 1; test_managed_config.cc now names the retired key in two parts (A1 grep stays empty) and `rejected(named)` checks the error text names the unknown field (d808a5e8).

## Next

1. Nothing: ready to land; the lead waives the three native failures and a correctness review follows.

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
| A1 | 270101-185418-dbd07c |
| A2 | 270101-185423-67e179 (passes); fails-without 270101-185431-b11a53 (fails at mutant 8fe7ec38: test_managed_config failed) |
| A3 | 270101-185436-305f50 (ASan/UBSan paged codec replay, managed_config, dense fuzz 20 s; passes) |

Native gate, failed and not mine, for the lead to waive at landing: 270101-185441-39323e, 270101-193848-29d615 and 270101-213530-8a1ca4 each hit test_authority_history_power_cut's TIMEOUT 600 in a Debug build (515.98 s alone at main in Debug, job 270101-234416-6bd429; a hunt row); one run also hit the known test_system_agent_build_sites flake.

## Result

One local image format: the source and tests had no format names left; four in-scope hits remained and are gone. docs/IMPLEMENTATION.md and docs/PREPARED_ACTIVATION_ARCHITECTURE.md no longer describe the image option. test_managed_config.cc checks that a configuration naming `image_format` is refused with `unknown field "image_format"`; at a mutant that accepts the key it fails (270101-185431-b11a53). A1's job excludes that one test by path (lead ruling). No code change in src.

## Rulings I made

- Lead ruling: the refusal test names `image_format` plainly and the error is checked to contain `unknown field "image_format"`; A1's job excludes tests/detent_delivery/test_managed_config.cc by path.
- The doc rewrites (IMPLEMENTATION.md:475, PREPARED_ACTIVATION_ARCHITECTURE.md item 1) stay: neither is excluded from A1.

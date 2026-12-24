# generation-from-open: journal

State: waiting on jobs 261223-201043-c18109 261223-201059-e09b96 261223-201103-f98881 261223-201107-9941f1 261223-201110-09e38d 261223-201113-59e61b (fails-without) 261223-201119-14a434 (suite) and test_relay_seal_shortwait (seal_window.py)
Quest: .campaign/detent/quests/generation-from-open.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Code done: Pair (bench/idle-wakeups/pair.py) opens a second producer "first" before the writer and keeps `generation`; callers (test_relay_idle/seal_missing/seal_stamp, seal_window, relay_latency) send pair.generation. test_relay_follower_trailing.cc opens "first" then the writer and sends the answered generation (credential added in test_relay_service.py Run.configure). test_managed_process.sh: `open_both` opens a "first" producer, then the writer, for each authority incarnation. docs/SCALE_TARGETS.md says 185.
- Site 4 (test_relay_chain.cc:45) is NOT this class: it drives a state-level Cluster whose `Kind::Open` command sets its own generation, with one producer; unchanged.
- Mutant: tests/detent_relay/mutants/pair-generation-one.patch sends 1 at Pair.start's transaction line.

## Next

1. Jobs: each changed test at the head (build dir .scratch/build-gfo), the Pair fails-without, the suite.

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
| A2 | docs/SCALE_TARGETS.md: "185" |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

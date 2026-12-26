# canonical-digest-removal: journal

State: waiting on jobs 261226-091051-a37090
Quest: .campaign/detent/quests/canonical-digest-removal.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Round 2 (repeated --for took only the last; resubmitted as --for A1,A2,A3): first suite job 261226-083453-2eead2 failed to build (benchmarks/command_work_bench.cc called digest()); lead added the file to the set; bench sample, check and column removed, baseline json left as recorded; git grep sweep of examples/bindings/benchmarks/bench/tools/include found no other caller.
- Removed digest(Command), ValidatedCommand digest/canonical_digest(), the decoder's Hash phase and sha256 include (state_codec.cc, state.hh); tests check encode() bytes instead; docs/BOUNDED_APPLICATION.md updated. Code at the commit before this journal commit.

## Next

campaign wait on the round-2 suite job (see State).

1. campaign wait 261226-083453-2eead2 (suite, A1-A3; includes test_set, test_authority_state, test_authority_service); then write Result and Evidence table.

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

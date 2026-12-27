# hunt-rotate-held-tsan: journal

State: waiting on jobs 261227-050348-cd2a7f 261227-050351-8fc56f 261227-050353-f882f6
Quest: .campaign/detent/quests/hunt-rotate-held-tsan.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Baseline at consensus:808386f (diagnostic print only), light jobs 261227-045858-b80082 (rel, 2 runs each case) and 261227-045859-ec2dc8 (TSan held-caller): outside 64 MiB stream rel 1.36-1.45 s, p99 echo 23-27 ms, all pass; TSan 24.1 s (17x), p99 echo 427 ms (17x), then the held stream (62 MiB after the rotation, drain_by 30 s) ends connection_aborted at 56.2 of 64 MiB, rotate_aborted 1. No race report in any run. So far: pure ~17x slowdown against fixed 30 s `by`; D152 forbids raising it.
- H1 (running): the callback checks every byte with 2 instrumented atomics (rotate_test.cc Stream::events) and the generator writes every byte instrumented, on the host loop thread. Fix attempt consensus:dc75b8b: uninstrumented generator, memcmp compare (TSan checks the transport buffer as a range). Jobs: build 261227-050124-44b87c, run 261227-050131-8cc005: CONFIRMED. Outside 64 MiB stream under TSan 3.7-4.1 s (was 24.1 s; rel 1.4 s), p99 echo 107-127 ms (was 427 ms), the held stream ends ok, rotate_aborted 0, 4 of 4 runs pass (2 each case) with 0 echoes not ok.

## Next

1. Read cd2a7f (A2, 5 runs at dc75b8b), 8fc56f (A2 fails-without at 97f4b87), f882f6 (A3 suite); paste brief's Evidence table, write Result, push branch.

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
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

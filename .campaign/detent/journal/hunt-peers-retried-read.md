# hunt-peers-retried-read: journal

State: ready for review at 69ae47a (consensus quest branch)
Quest: .campaign/detent/quests/hunt-peers-retried-read.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Target confirmed at consensus 97f4b87 (peers_test.cc:1245). CI logs (52080585622 macos-x86_64: `timed_out`, 1275 ms; 52043680604: `timed_out`, 3975 ms; both 0 bytes, fetch_deadline 1 s). linux-tsan leg of 52080585622 fails a different line (1618, late_append), not this one.
- Job 261227-044701-fd1dbb: fetch-failures passes 20/20 on this x86_64 mac at light load.
- Job 261227-044833-11d805 (knobs): PEERS_RETRY_LAG_MS>=1100 reproduces CI's signature exactly (error 60 timed_out, ~1115 ms, peers_test.cc:1245); lag<=900 passes; PEERS_THAW_LAG_MS>=1100 fails differently (error 57 not_connected, 0 ms: stalled's second deadline closed the bulk lane, find() skips a closing lane).
- Hypothesis: the retry's 2 MiB reply (32 frames of 64 KiB) moves only as fast as the test's 1 ms pump ticks; a loaded CI VM slows the ticks, so the reply does not finish in the 1 s fetch_deadline. Job 261227-045050-a546c8 measures the retry time idle and under 8/24/48 parallel copies (commit 5b79813 prints it).

## Next

1. Read job a546c8; if load makes the retry slow, find the per-tick cost and the fix; A2 job (20/20 at fix, fails-without at main) under the same load.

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

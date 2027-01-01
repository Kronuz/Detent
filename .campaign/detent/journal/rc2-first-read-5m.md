# rc2-first-read-5m: journal

State: ready for review (lead: all 12 jobs passed; 5M results in docs/results/first-read-repeat.md)
Quest: .campaign/detent/quests/rc2-first-read-5m.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- f86e5a78/505f69cf: stale docs/perf md deleted, script docstring points at docs/results.
- 6d6ad7e6: first_read_export writes one generation and one table entry per namespace (D8);
  trusted_records.hh select/stage/derive/install take an optional entry name (default keeps the
  one-entry table); script gains `verify OUT` (40 keys on the 1-ns store, then a 1,000-ns export:
  the 40 keys plus one knob of each side1..side999). Probe job 261230-094131-3bdefb (no --for) compiles
  and runs it: Probe passed (done exit 0, 178 s): REPEAT verify records 5,099,900, namespaces 1000, values 1079 read by value (40 + 40 + 999).

## Next

1. Round 2 at bbf71337 (lead's decision: GenerationWriter takes WriterLimits{records,bytes}; publish-into passes
   5,099,900 / 4 GiB; script teardown kill+wait+rusage delta; script `probe`). Probe 261230-111037-d9b483 passed
   (publisher started on the 5M store, 40 keys read by value). Round-1 jobs (52a117a1) are void.
2. When the round's jobs end: `campaign brief`, then write docs/results/first-read-repeat.md (5M section, every job id;
   slowest-sample phases for runs under 200/200). Do not change code (strict evidence).

## Blocked on

Nothing. msg-1 (writer limits) answered by the lead; done at bbf71337.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | 261230-111627-8476ac |
| A2 | 5m-stopped 261230-111517-54dbd6, 261230-111525-e513a5, 261230-111531-1e1cbb, 261230-111536-9a3bf3, 261230-111542-d501f3; 5m-running 261230-111548-1cbcf8, 261230-111555-cb8293, 261230-111603-c7f352, 261230-111610-7a239b, 261230-111619-3a946b; results in docs/results/first-read-repeat.md, "## 5M" |
| A3 | the same ten jobs (each log's slowest-sample phases) |
| A4 | 261230-111635-958ff9 |

## Result

The export writes one entry per namespace; GenerationWriter takes one limits value for open and recovery (the publisher could not open 5M records under the 500,000 default). 5M first read, 20 strict runs: publisher stopped 1,996/2,000 below 1 ms, p99 715-983 us in 10/10; running 1,989/2,000, p99 under 1 ms in 9/10 (775-987 us), 1,223 us in one. The 5M tail is lookup CPU and faults, not stalls. Results: docs/results/first-read-repeat.md (lead wrote the section). Earlier failed jobs: 261230-095856-223881, -095904-38da7c, -095911-57e6a4, -095917-710c63, -095922-b343ac (the publisher's limits).

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

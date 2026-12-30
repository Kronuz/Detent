# rc2-first-read-5m: journal

State: waiting on jobs 261230-095744-55266f 261230-095827-eeb3ff 261230-095832-e07bd5 261230-095838-61f62c 261230-095844-74c063 261230-095849-9aa68a 261230-095856-223881 261230-095904-38da7c 261230-095911-57e6a4 261230-095917-710c63 261230-095922-b343ac 261230-095928-13525b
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

1. Jobs submitted at 6d6ad7e6: A1 261230-095744-55266f (light); A2/A3 strict 5m-stopped 095827-eeb3ff,
   095832-e07bd5, 095838-61f62c, 095844-74c063, 095849-9aa68a and 5m-running 095856-223881, 095904-38da7c,
   095911-57e6a4, 095917-710c63, 095922-b343ac (prefix 261230-); A4 suite 261230-095928-13525b.
   When they end: `campaign brief`, then step 2. Do not change code (strict evidence).
2. Write the results into docs/results/first-read-repeat.md (5M section, every job id; slowest-sample phases for runs under 200/200).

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

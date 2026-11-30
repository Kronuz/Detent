# authority-test-reliability: journal

State: waiting on jobs 261130-103905-430b4c 261130-103925-a57b84
Quest: .campaign/detent/quests/authority-test-reliability.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

A1 cause: probe job 261130-103905-430b4c (restart_wake at main with sleep/wake instrumentation in
service_runtime.cc, patch in .scratch/atr/probe.patch, never committed), 24 runs 4 at once. It tells
a 250 ms sleep that expires with its I/O already done (lost wake: authority defect) from one woken
late by slow I/O (load: test race/bound).

A2 done in fdbef4a5: the script polls the daemon pid (30 s bound) after SIGTERM, and cleanup waits
for every pid under $root before rm. Repeat job 261130-103925-a57b84 (100 runs).

## Next

1. Read the probe; fix restart_wake per its cause.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what), name every job you examined, failures included (`campaign brief` lists failed
jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| <A1> | <from `campaign brief`> |

## Result

<When ready for review: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

<Decisions inside the quest's scope, so the reviewer can check them.>

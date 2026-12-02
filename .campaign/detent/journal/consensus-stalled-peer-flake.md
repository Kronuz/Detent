# consensus-stalled-peer-flake: journal

State: working
Quest: .campaign/detent/quests/consensus-stalled-peer-flake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Reproducing on CI with the f441e0b diagnostics. Temporary loop commits on the quest branch
(CMakeLists.txt, reverted before review): 30 extra stalled-peer ctest entries, RESOURCE_LOCK'd.

Survey of macos-x86_64 jobs 2026-11-22..12-02 (latest attempts, 135 with a stalled-peer result):
it failed in 3 (6d710cb, 217481b, 67c118e) plus attempt 1 of run 46809477108 (job
143215948811): about 3%. All four: ~10 s (passing runs take 4.5 s); the echo to host 3 ok and
before; pools freed; started while call-full ran in the other ctest slot; fetch in those jobs took
22-29 s against 19-20.5 s in passing jobs (a slow runner at the time).

Loops so far, all on macos-x86_64, all passed: alone 30/30 (run 46841767146), beside fetch 30/30
(46854171714), in the failing sequence call-full, hold, idle-race, shutdown, fetch 30/30
(46862317911); locally (arm64) 30/30 beside fetch and 30/30 in the sequence. Now: beside 2-11 busy
loops (run 46873530363, 70656a7).

Local probe (uncommitted): `stalled-peer-worst`, the stall at 5 s (4 s plus host 2's 1 s
keepalive), fails every time with CI's printed signature: host 1 `dead 1`, held calls outcome 4
ended ~5,000 ms after the stall, but the run takes 5.1 s, not CI's ~10 s. So CI's failure is not
yet shown to be that path.

Candidate: macOS x86's sosend M_WAIT sleep in a non-blocking sendto (host-transport.md, Bulk loops)
holding host 2's bulk loop past the stall.

## Next

1. Read run 46873530363's macos-x86_64 diagnostics; if none fails, raise the load or emulate the
   kernel wait.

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

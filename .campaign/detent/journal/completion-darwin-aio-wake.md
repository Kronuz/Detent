# completion-darwin-aio-wake: journal

State: working
Quest: .campaign/detent/quests/completion-darwin-aio-wake.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Harness first (may land early): bench/write_latency_probe.cc (the four arms, stage stamps),
test/queue_wake_test.cc (A1: the queue's descriptor wakes on every finished write/read/sync, no
timer), test/completion_stress_test.cc (A3). Then the fix: Darwin runs every primitive on the
worker (EVFILT_USER wake); FreeBSD keeps aio + SIGEV_KEVENT; Linux untouched. Fix diff parked in
~/.scratch/detent/completion-darwin-aio-wake/fix.patch until the harness commit exists.

## Next

1. Build harness at the base, commit; apply fix, commit; local suite; jobs: A1 fails-without,
   A2 exclusive at both commits, A3 TSan, suite.
2. A2 handoff breakdown (msg from lead: driver p50 must be within noise of inline-loop):
   admit / to-io / io / wake / resume per arm from the probe.

## Probe: what Darwin supports (macOS 15.8.1, 24H32, x86_64)

~/.scratch/detent/completion-darwin-aio-wake/aio_probe.c: aio_write with SIGEV_KEVENT -> EAGAIN;
SIGEV_THREAD -> EAGAIN; EVFILT_AIO EV_ADD -> ENOTSUP; SIGEV_NONE accepted, no kevent; SIGEV_SIGNAL
accepted and observable by EVFILT_SIGNAL, but only with a process-wide signal disposition
(rejected: a library may not take a signal from its host). So no kernel notification reaches a
kqueue from Darwin AIO; the only prompt wake is EVFILT_USER from a thread that finished the IO.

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

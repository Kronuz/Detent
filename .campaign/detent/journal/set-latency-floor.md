# set-latency-floor: journal

State: waiting on jobs 261226-151231-52aefd
Quest: .campaign/detent/quests/set-latency-floor.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- A1 probe: benchmarks/set_latency/{interpose.c,build.sh,probe.py}. interpose.c is a DYLD_INSERT_LIBRARIES
  dylib timestamping flushes, socket I/O and blocking waits in detent and detent-authority on
  CLOCK_UPTIME_RAW; probe.py runs a plain arm (the benchmark row) and a probed arm, joins both
  processes' logs per set and tables the phases. Smoke first (light), then the exclusive row.
- Code read so far: detent set (src/detent_agent/producer.cc) talks to the authority directly, no agent
  hop; per set it saves S/producer/<cluster> twice (before send, after the answer), each save a
  F_FULLFSYNC of the file and one of the directory (4 full flushes, ~20 ms each on this host), and
  opens a fresh TCP+TLS connection (keep_alive false).
- Smoke 261226-144942-4c8684 (light, 1 rep, probe at 4c8684's commit): plain p50 196 ms, probed 231.
  Six serialized device flushes per set, ~21 ms each: CLI StateFile::save (producer.cc:226) x2 saves x
  (file F_FULLFSYNC + dir F_FULLFSYNC) = 88 ms; authority journal turns x2 (Batch 24+340 B, then
  HardState 24+34 B; consensus applies only through durable_.commit_index, core.h:2056-2062) = 44 ms
  + 2.6 between. Startup: detent 20 ms then exec'd detent-agent 35 ms before its first write. Admit
  7 ms (owner's 1 ms polls), TLS+request 3.4 ms, answer 1.6 ms. No timer or batching window.

## Next

1. Exclusive A1 row of probe.py at 100k, 5 reps; then write docs/mechanisms/set-latency.md and message
   the lead with the fix paths.

## Blocked on

Lead (messaged 2026-12-26): the fix's file set (src/detent_agent/producer.cc,
docs/mechanisms/producer-state.md, tests/detent_agent/{test_set.py,CMakeLists.txt}); ruling (a) settle
save ordered-only (recommend yes); (b) consensus HardState-in-Batch-turn as its own quest (recommend).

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

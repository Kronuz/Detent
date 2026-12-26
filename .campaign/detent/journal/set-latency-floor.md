# set-latency-floor: journal

State: waiting on jobs 261226-160450-cc50ce 261226-160456-0e90d3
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
- Cause (recorded for the lead's ruling): ~150 ms is six serialized device flushes of ~21 ms:
  StateFile::save (producer.cc:226) runs twice per set, each F_FULLFSYNC of the file and of
  S/producer (4); the authority's Batch turn and HardState turn each a full flush (2).
- Fix round 1 (lead's ruling, quest Decisions at Detent:3d20322f): on macOS a save orders the file
  with F_BARRIERFSYNC (F_FULLFSYNC where unsupported, as completion's PosixIO barrier), renames,
  then F_FULLFSYNC on S/producer: 6 flushes -> 4 per set, expected ~-42 ms. Linux fsync + fsync.
  Test-only DETENT_SET_SYNC_LOG (DETENT_SET_HOOK) logs each sync call and rename;
  tests/detent_agent/test_producer_sync.py asserts the exact sequence per save (first set: dir
  create + 4 saves; with a session: 2 saves; kill at persisted: 1 complete save; rerun: 3).
  docs/mechanisms/producer-state.md states the save rule with a platform table.
- For the consensus quest (lead's ruling 3): the authority's two flushes per commit, Batch 24+340 B
  then HardState 24+34 B, ~21-24 ms each plus 2.6 ms between (smoke 261226-144942-4c8684); the
  A1 row 261226-151231-52aefd gives the exclusive numbers: authority flushes 41.5 ms of a 44.2 ms
  durable phase (2 F_FULLFSYNC, p50 20.75 ms each), 2.7 ms between them.
- Results: before 52aefd plain p50 168.2 ms, after c2f887 131.3 ms (-36.9). Per call: F_FULLFSYNC
  p50 20.75-20.84 ms, F_BARRIERFSYNC 0.78 ms (400 calls). After's connect/admit medians were nan
  from 1 of 200 sets without a found request read (probe quirk); the note gives the other 199's.

## Next

1. Round 1b: A3 at the head and at its mutant (src/detent path); read logs whole, fill A3; push.
2. Lead, once operator-input-doors lands, registers A3 in tests/detent_agent/CMakeLists.txt inside
   `if(Python3_FOUND)`, after test_set's properties:
   `add_test(NAME test_producer_sync COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/test_producer_sync.py $<TARGET_FILE:detent-reader> $<TARGET_FILE:detent-authority> $<TARGET_FILE:test_set>)`
   and `set_tests_properties(test_producer_sync PROPERTIES TIMEOUT 120)`.

## Blocked on

Nothing: the lead ruled the file set and (a)/(b) in the quest's Decisions (Detent:3d20322f).

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | [artifact] docs/mechanisms/set-latency.md: phase table from exclusive row 261226-151231-52aefd at Detent:f6bc2ece (100k knobs, 5 reps, 200 sets); names StateFile::save (producer.cc:226 there), 4 of 6 full flushes, 83 ms |
| A2 | plain p50 168.2 [166.8, 169.1] (261226-151231-52aefd, Detent:f6bc2ece) -> 131.3 [129.3, 145.4] (261226-152224-c2f887, Detent:1ba43cc9): -36.9 ms; probed 186.8 -> 148.8; named phase (2 full flushes) 41.5 ms less 2 barriers 1.6 ms; fails-without 261226-160456-0e90d3 (pending) at mutant Detent:e44e6192 |
| A3 | pending: test_producer_sync at Detent:5b2497d6 261226-160450-cc50ce; fails-without 261226-160456-0e90d3 at mutant Detent:e44e6192 (refs/mutants/set-latency-floor-full-file) |
| A4 | after operator-input-doors lands and the lead registers A3 |

Examined: 261226-152202-22c7fd and 261226-152209-1f8bfa (A3 at 1ba43cc9 and its mutant) exited 2 at
setup, no check ran: the reader target's binary is .scratch/build/src/detent, not detent-reader.
Superseded by round 1b at the head that adds the note; their code no longer counts.

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- The barrier falls back to F_FULLFSYNC only on ENOTSUP/EOPNOTSUPP/ENOTTY, any other error fails the
  save (completion posix_sync.h's barrier rule); the existing F_FULLFSYNC -> fsync fallback stays.
- S/producer's creation syncs (directory, parent) stay full: once per host, not per set.
- A3's test reuses test_set.py's Case by import (no copy of the fixture); the mutant for its
  fails-without is a commit under refs/mutants/ reverting the file's barrier to the full flush.

# agent-start-at-scale: journal

State: working
Quest: .campaign/detent/quests/agent-start-at-scale.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Investigation (A1). Prior evidence, read from benchmarks-user-paths' 5M sandbox
  (~/.scratch/detent/benchmarks-user-paths/stores/5000000, not mine; read only):
  - job 261226-115605-369d9f: load ended ~14:24:21; the agent (14:24:50 on) got 14 resets
    `distribution session reset: unavailable` (one `not_leader`) over 3 min and never a first
    image: the authority that just loaded 5M knobs answers 503 to the agent's sessions.
  - a later manual restart (14:32, authority restarted on the same state): the agent was ready in
    29.1 s from its first log line: build (records_full_copy, 267 MB hashed) 22.8 s, publication
    sync 6.0 s. 500k: build 1.35 s, sync 0.62 s; 100k: 0.35 s, 0.64 s.
  - so two costs: (a) the just-loaded authority refusing sessions (the 120 s failure); (b) the
    cold start against a settled 5M authority ~29 s, over A2's 25 s.
- Probe: benchmarks/agent_start/{build.sh,run.py} (prepare: load + time the start against the
  just-loaded authority, then keep an authority-only store; probe: cold starts on clones, polling
  /health at 0.25 s). The monitor logs `start phase frames|build` at debug (96a23ee9).
- Stores: ~/.scratch/detent/agent-start-at-scale/stores/{100000,500000,5000000}.
- Smoke job 261226-143918-975101 (light, failed in its probe step): loaded-start 100k 2.28 s,
  500k 3.92 s (ready); its 500k probe failed: `detent-authority --daemonize` timed out (30 s) on
  the clone. Cause (probe bug): the founded detent-authority.json names its `directory` by
  absolute path, so a clone's authority ran on the source store's journal; fixed in clone().
  The 500k restart itself replays an un-checkpointed journal past 30 s: probes now start the
  authority in the foreground and time its restart (authority-side; not this quest's files).
  L_DEBUG compiles out of release: the phase lines are L_INFO (bb949068).
- Jobs: 261226-144517-e4a8ab (light) prepare 5M + the just-loaded start (at bb949068);
  261226-144827-5ec293 (exclusive, after it) probe 100k,500k x3 cold starts.

## Next

1. Read both; then exclusive probe 5M cold starts (one authority restart, 2 reps).
2. Name the phase that breaks the scaling (just-loaded vs settled authority) and write
   docs/mechanisms/agent-start-at-scale.md.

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

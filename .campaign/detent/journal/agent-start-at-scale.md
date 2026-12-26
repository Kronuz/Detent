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
- 261226-144517-e4a8ab (light, passed): 5M loaded in 964 s; the agent against the just-loaded
  authority: 13 resets `unavailable`, never framed, preparation timeout at 180.7 s. Authority
  /health: each session's answer ends with `distribution_export_limits` +1 (13 of 13), ~2 s
  after the session opens; frames_errors 0, export_expired 0, lease_refusals 0, checkpoint idle.
  So the authority's frames export throws std::length_error (service_runtime.cc's catch counts
  export_limits, answers 503 distribution_unavailable, which the agent retries forever).
  allocators::ResourcePressure (StorageLedger pressure) derives from std::length_error: the
  candidates are the delivery ledger (delivery_limits.heap_bytes, default 128 MiB; the 5M
  capacity profile sets only wire_bytes) or a SnapshotEncoder/messagepack bound.
  FramesExport buffers the whole answer's chunks in the delivery ledger before sending.
- Diagnosis jobs (light): 261226-151357-1d91f0 500k cold start at delivery heap 8..128 MiB;
  261226-151359-469c1b 5M cold start (restarted authority) at default and 1 GiB heap.
  Exclusive probes 261226-144827-5ec293 (100k/500k) and 261226-151208-a32d7e (5M) wait for a
  quiet machine.

## Next

1. Read the diagnosis: the heap a first image needs per knob; whether 5M fits at 1 GiB.
2. The fix is in the authority's export (not this quest's files) or in the agent's request
   shape (delivery, mine): decide with numbers; stop and ask the lead if authority.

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

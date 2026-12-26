# agent-start-at-scale: journal

State: ready for review (round 1, code at Detent:111a88b5)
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
- Diagnosis (light jobs; table and cause in docs/mechanisms/agent-start-at-scale.md):
  - 261226-151359-469c1b: the restarted 5M authority fails the same way at the default heap
    (13 export_limits); at delivery heap 1 GiB the cold start is ready in 47.2 s (frames 2.7,
    build start 10.7, built 42.9, published 46.6). benchmarks-user-paths' manual 14:32 success
    had `delivery_limits.heap_bytes` 2 GiB in its config: that is why it worked.
  - 261226-151357-1d91f0, 500k: 8 MiB not admitted; 16 MiB 15 export_limits, never ready;
    32/64/128 MiB ready (15.2/7.1/21.9 s, publish noisy on the shared machine). A 500k first
    answer needs 16-32 MiB of delivery heap: 5M needs 160-320 MiB > 128 MiB default.
  - Cause: FramesExport keeps the whole encoded answer in the delivery ledger before framing
    (DTDIST01 fragments carry the total length); ResourcePressure is a std::length_error, counted
    as export_limits, answered 503 distribution_unavailable; the agent retries it forever. The 5M
    capacity profile raises wire_bytes to 512 MiB but not heap_bytes.
  - Not the agent: once the heap admits the answer, 5M starts (47 s light). Build is then the
    largest phase (32 s light vs 2.1-2.5 s at 500k); exclusive numbers pending.
- Exclusive probes pending (machine busy): 261226-144827-5ec293 (100k/500k x3, default heap),
  261226-152832-1dbb0a (5M x2, DELIVERY_HEAP=1 GiB; replaced cancelled 261226-151208-a32d7e,
  which would have timed the known failure).

- Fix (round 1, resumed contributor): two-pass FramesExport (Detent:a3022643): pass 1 counts
  (bytes discarded, wire bound checked), pass 2 re-creates the encoder over the same frozen
  histories and hands each 64 KiB chunk to the fragment encoder; std::logic_error if the second
  pass is longer or shorter than the count (before the final fragment). The probe gets BOUND
  (Detent:92a65187) and a FAIL line (Detent:111a88b5). Main merged in.
- Iteration 261226-154225-c36ed3 (light, passed): 100,000 knobs, 2,425,982 body bytes through a
  1 MiB ledger, ledger peak 133,232 B (2 fragments + pages); body == encode_session_frames.
  The test's peak bound is now < 3 fragments. (261226-154100-77cefc: cancelled by my own commit.)

## Next

1. Jobs: A3 plain test + fails-without at the mutant (head with frames_export.* from main);
   A2 smoke (light 100k) then exclusive 5M x2 and 100k/500k x3 at the default heap, BOUND=25 on
   5M; A2 fails-without at main; A4 verify. Ids under Evidence.
2. Fill the doc's table from the exclusive probes; if 5M misses 25 s, report phases to the lead.

## Blocked on

Nothing. The options as asked: 1 two-pass export (chosen); 2 raise delivery heap_bytes in the
5M profile (rejected); 3 logging of the deterministic refusal (hunt row). The authority's
restart replaying 45-73 s at 500k and 149-168 s at 5M, past `--daemonize`'s 30 s bound, is a
hunt row too.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | `docs/mechanisms/agent-start-at-scale.md` (light-job table; exclusive 261226-144827-5ec293, 261226-152832-1dbb0a pending) |
| A2 | <todo: exclusive 5M default-heap probe after the fix> |
| A3 | <todo: test_frames_export_buffers + fails-without> |
| A4 | <todo: campaign verify> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- The probe restarts authorities in the foreground: `--daemonize`'s 30 s bound is the
  authority's (not this quest's) and the restart replays past it.
- Phase lines log at info (`start phase frames|build`, managed_host.cc): debug lines compile out
  of release builds. Two lines per start.
- Diagnosis ran as light jobs: the cause is a deterministic failure, not a timing; timings for
  decisions wait for the exclusive probes.

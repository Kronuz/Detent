# rc3-round-attribution: journal

State: blocked on lead: per-round timestamps the runtime lacks (file set widening, sites and cost below)
Quest: .campaign/detent/quests/rc3-round-attribution.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Survey at Detent:9c586591 (no runtime code, no jobs): what per-round timing the runtime exposes.
  1. /health: cumulative histograms only (count, sum, buckets: `io_job_settlement_ns`,
     `append_emit_to_response_ns`, `owner_turn_ns`, ...), and the snapshot is republished every
     250 ms (service_runtime.cc:1785), longer than a 167-174 ms round: polling cannot place a round's
     events, and each poll is a TLS handshake on the leader.
  2. Logs: none. main.cc has only test hooks (HOLD_AT, STOP_AT) and fatal messages.
  3. Host tracing: `fs_usage`, `dtrace`, `tcpdump` need root; `sudo -n` asks a password. `sample`
     has no timestamps.
  4. Client: per-transaction admission and receipt times (MixedWriters) only; no server split.
  Conclusion: A1's timestamps are missing; Blocked on names the sites and cost.

## Next

1. On the lead's ruling: write the lifecycle table of the round trace (events x sites) in
   docs/perf/ingestion-calibration.md, commit, State "blocked on lead: design check"; then the
   runtime trace, a light smoke (2000 records, every event kind non-zero on every voter), the
   harness's round attribution, three strict 500k seeds at one commit with verifies `--after`.
2. Fold in F2 (rc3-ingestion-calibration): the verify copies the kept state per attempt.

## Blocked on

Lead (file set): the runtime exposes no per-round timestamps (survey above). Proposal, Detent-only,
no API, wire or format change: an env-gated round trace in `src/detent_authority/service_runtime.cc`
(`DETENT_AUTHORITY_ROUND_TRACE=<path>`, read in `main.cc` beside the HOLD_AT hooks; unset, each
site costs one predictable branch). Each event is (kind, value, steady_clock ns); the three voters
share the host's steady clock, so their events line up without a client mapping. Sites (at 9c586591):
1. Job admitted, `storage_flight.emplace` (:379), value = the operation's first primitive kind
   (Write vs Scan/Next): the leader's and each follower's journal append start.
2. Driver end, the completion callback `active = false` (:394); owner observes it, settlement
   observe (:368): append end and its reaping.
3. Sends, the `take_network_actions()` loop (:1132): AppendRequest (peer, previous + entries) on
   the leader, AppendResponse (matched) on each follower: replication out and the follower's ack.
4. Commit advance: `worker().committed()` compared after `node.service` (:1121), value = index.
5. Receipt: the completion loop after `take_completions` (:1154), value = request id.
6. Owner turn start and end (the loop head and the `owner_turn.observe` site): owner turns.
The leader's receipt of an ack is not visible in Detent (consensus peers.h:806 holds
`received_at`); the round puts ack-send to commit-advance as "transit and leader turn". A
consensus hook would split it, a second repository: not recommended for this quest.
Cost: about 100 jobs per round on the leader (106,000 per seed), so about 250 events per round,
270k per voter per seed, 24 B each = 6.5 MB, written once at stop (preallocated, no allocation on
the path); at ~30 ns a clock read and store, 8 ms of CPU per 180 s seed (under 0.01%). Job sites
already read the clock (:379), reuse it. Widening asked: `src/detent_authority/service_runtime.cc`,
`src/detent_authority/main.cc`, a suite test of the trace (file at stop, every kind present, commit
values increasing), and the harness/doc already in the set. Recommendation: widen as above.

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

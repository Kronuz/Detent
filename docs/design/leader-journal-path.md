# The leader's journal leaves the replication path

> Status: design, 2027-01-02, for quest leader-journal-path-design (D287). Model:
> `tests/detent_authority/model_leader_journal_path.py`. Changes `consensus`'s host contract
> (ARCHITECTURE.md, "The core: host contract"), so Xapiand consumes it.

A 500k-seed commit round spends 78 to 81 ms of its 170 to 171 ms in the leader's serial storage,
65.7 to 69.3 ms of it between the proposal and the commit, overlapping the followers' journals by
about 1 ms ([ingestion-calibration](../perf/ingestion-calibration.md), "Round attribution"). This
design takes both of the leader's barriers off that path: the AppendRequest leaves beside the
leader's own append (D1), and delivery follows the commit the leader knows instead of waiting for
a commit record of its own (D2). Nothing acknowledged depends on a barrier it no longer waits for.

Code is cited at the pins Detent runs: consensus `7c511340` (`core.h` is one file there; consensus
`main` at `3ffcd17` splits it, and each citation gives both) and journal `9e507b4b`.

## The round today

One leader round, entry `n`, three voters, `Flow::pipeline` 1 (Detent sets no `Flow`), one storage
job in flight (Detent `service_runtime.cc:399-420` dispatches one IO operation at a time and
throws on overlap).

| Step | What happens | Where |
|---|---|---|
| 1 | The owner proposes; Core stages the command and, idle, persists a batch with the entry | `core.h:1237-1246`, `persist` and `take_staged` `core.h:821-855` (main `core_log.h:26`, `:111`) |
| 2 | The Worker turns the batch into one journal append: header Write, payload Writes in 64 KiB chunks, one `SyncData` barrier (`F_FULLFSYNC` in full mode) | `worker.h:655-663`; journal `mutation.h:228-240`, `artifact.h:92`, `docs/mechanisms/append.md` |
| 3 | The barrier returns; `Persisted` releases the batch's deferred actions (`ProposalPlaced`), `advance_commit` finds no quorum yet, and `drive` replicates: the AppendRequest leaves only now | `core.h:920-932`; `drive` returns while busy, `core.h:1844` (main `core_log.h:63`, `core_drive.h:92`) |
| 4 | A follower appends the entries (one barrier) and answers | `core.h:1461-1500` (main `core_receive.h:25`) |
| 5 | The answer reaches the leader; while any batch persists Core ignores it and the Worker holds it | `core.h:1465` |
| 6 | `advance_commit` counts the leader at `last_index()` and the follower's match, sets `hard_.commit_index`, and persists a batch of the hard state alone: a second journal append and barrier | `core.h:2044-2058`, self at `:2048`, the record at `:2057` (main `core_replication.h:148`, `:153`) |
| 7 | That barrier returns; only then `deliver` hands the entries to the application (it reads `durable_.commit_index` and waits while busy), the receipt follows | `core.h:929-931`, `deliver` `core.h:2059-2069` (main `core_log.h:139`) |

`committed()` is the durable commit (`core.h:181`, main `core.h:140`), so the round trace's Commit
event (`service_runtime.cc:1170`) fires at step 7: `to_commit` holds step 6's barrier.

### How many barriers a round

D287 reads "about 4.5 Write jobs a round". The counters say 4.5 Write *primitives*, and two
journal appends. From the three traced seeds' `summary.json` (jobs 270102-040915-b04b1f,
270102-040920-2594db, 270102-040926-a083e4):

| Voter | Write primitives per round | Bytes written | Sync-call wait per round |
|---|---|---|---|
| Leader | 4.52 to 4.53 | 80.6 to 80.9 MB | 47.9 to 50.5 ms |
| Followers | 3.48 to 3.53 | 81.1 to 81.6 MB | 36.8 to 43.6 ms |

An append is one header Write plus one Write per 64 KiB of payload and one barrier. The leader
writes the same bytes as a follower and one Write primitive more per round, and waits on syncs
about 10 ms more: the entry append (the follower's too), plus the leader's commit record (a header
and a payload of a few bytes). So the leader runs two barriers a round on the path, one before the
send (step 2, `leader_send`'s 28.5 to 29.8 ms of storage) and one after the ack (step 6, in
`to_commit`'s 37.3 to 39.5 ms with the reclamation listings, ~100 Scan and Next jobs a round), at
about 24 ms of sync wait each. This is inferred from counters, not traced per job; the first code
step tags each job with what it serves and confirms it (S1).

Consequence for D287's bounds: "one write job a round instead of about 4.5, up to 54 ms" counts
primitives as jobs and overstates. The leader has one avoidable barrier a round, the commit
record, and its bound is `to_commit`'s leader storage, 37.3 to 39.5 ms.

## Proposed order

```text
today:    propose -> E(n) -> send -> F(n) -> ack -> C(n) -> deliver, receipt
proposed: propose -> send ─┬─> F(n) -> ack ─┐
                           └─> E(n) ────────┴─> commit known -> deliver, receipt
          C(n) rides E(n+1), or a Tick flushes it when no proposal comes
```

E is the leader's entry append, F a follower's, C the commit record.

| Step | Proposed | Change |
|---|---|---|
| 1 | Propose: Core places the entry and persists E(n) carrying the hard state when it differs (the lagging commit, D2) | unchanged, `take_staged` already adds `batch.hard` when `hard_ != durable_` (`core.h:848`) |
| 2 | In the same step, the leader replicates the new entries to each peer | D1: `drive`/`replicate` no longer wait for the leader's own log batch |
| 3 | Followers append and answer, as today | none |
| 4 | Answers count at once, busy or not | D1: `Receive` of an AppendResponse is stepped while a leader log batch persists |
| 5 | E(n)'s barrier returns: the leader's own match becomes `n` | D1: the leader counts its durable log end, never `last_index()` |
| 6 | A quorum of durable matches sets the known commit and delivery follows it | D2: `deliver` reads the known commit and is not held by a pending batch |
| 7 | The known commit becomes durable with the next batch; a Tick with none staged flushes it | D2 |

The model explores every interleaving of steps 1 to 7 over two rounds.

## Decisions

### D1: the AppendRequest leaves at the proposal; the leader counts only its durable log

The leader sends a batch's entries to its peers when it persists them, and its own match in
`advance_commit` is its durable log end (a `durable_last_` that `Persisted` of a log batch
raises), not `last_index()`. Acknowledgements are stepped while the leader's batch persists; a
quorum may form from the followers alone. This is Raft's "the leader may write its log in parallel
with replication" (Ongaro's thesis, 10.2.1).

Crash at each step, what is lost, and why no acknowledged write is:

| Crash | Lost | Why no receipt is lost |
|---|---|---|
| Leader, before E(n) is durable, followers have it | the leader's copy of `n` | `n` was receipted only if a quorum of *durable* matches had it; without the leader that is both followers, and either one's longer log wins any election (the up-to-date check) |
| Leader, before E(n) is durable, one follower has it | `n` may be lost | not committed: the leader did not count itself, so no receipt went out |
| A follower, before F(n) is durable | its copy | its ack never went out |
| Leader after E(n), before any ack | nothing durable | no receipt without a quorum |
| Any voters after commit | nothing a quorum holds durably | the entry is durable on a quorum |
| The leader's batch fails (fence) after the send | the leader | a fenced leader delivers nothing; the followers may commit `n` under a new leader, and the client retries into the idempotent request id |

`ProposalPlaced` keeps its meaning, local durable placement (`core.h:843`): it is still released by
E(n)'s `Persisted`. Only one storage batch is still outstanding; what changes is that replication
and acknowledgement no longer wait on it.

The model's mutant M1 counts the leader's pending entries (`last_index()`, today's `:2048` with D1's
early send): it loses a receipt in 160 of 1,743 crash cases, first when the leader takes one
follower's ack before its own barrier and then crashes.

Alternatives:
- Pipelined proposals (`Flow::pipeline` > 1): overlaps the next proposal's E with this round's
  replication, not this round's E with its own F; the closed loop has one batch a round, so it
  buys nothing here.
- Leader leases or quorum-without-self only: the same change with a narrower rule; counting
  durable matches is the general one and covers the lone voter (its commit waits for its own
  barrier, as today).

Bound: the smaller of the two parallel branches, the follower branch's 28.5 to 30.9 ms a round
(17 to 18%).

### D2: delivery follows the known commit; the commit record rides the next batch

`advance_commit` raises `hard_.commit_index` and delivers at once; it persists no batch of its
own. The commit record becomes durable in the next batch (E(n+1) carries `hard_` already), or, when
none is staged, in a flush a Tick issues once Core is idle (as a staged proposal's flush is today,
`core.h:895`). Followers already persist the commit with their next append (`core.h:1722`).

What a crash before the record is durable loses: the restarted voter's durable commit is behind
what it applied and receipted. It replays through its durable commit and learns the rest from the
leader; nothing receipted is lost, since `n` was durable on a quorum before delivery. So the known
commit, not the durable one, must serve everything that answers a client or gates local work.
That is the invariant this change sweeps:

**Every consumer that answers a client or admits work reads the known commit; only recovery
starts from the durable one.** Its sites at the pin (each gets a value-checking test in the code
quest):

| Site | Today | Under D2 |
|---|---|---|
| `committed()` `core.h:181` (main `core.h:140`), Worker `worker.h:290` | durable | the known commit; `durable_committed()` added for recovery-facing callers |
| Read index, local `core.h:1271` and forwarded `:1620` (main `core_reads.h:32`) | durable | known: a read after a receipt must cover it (model I3, mutant M2) |
| Read lease readiness `core.h:398` (`applied_ != durable_.commit_index`) | durable | known |
| Membership change guard `core.h:1132`, `:1167` | durable | known (a committed entry of the term) |
| Uncommitted-entries limit `core.h:1253` | durable | known |
| Checkpoint guard `core.h:1035` (`applied_ > durable_.commit_index` refuses), main `core_snapshot.h:193` | durable | known; the capture's persistence carries `hard_`, so a published checkpoint never sits above the durable commit |
| `deliver` `core.h:2060` | durable, held while busy | known, not held |
| Clean close: `ClosedState{durable_, ...}` `core.h:400` (main `core_lifecycle.h:99`) | durable | the close flushes the lagging commit before writing it: a resumed leader's first read must cover what it receipted (model I3, mutant M3) |
| Detent: `node.cc:690` (checkpoint threshold), `service_runtime.cc:1093` (applied behind committed), `:1170` (trace Commit) | `worker().committed()` | unchanged calls, the known commit; the trace's Commit event then fires at the ack |

Detent's history is already safe ahead of the replayed state: a table past the state's seal is
adopted and replay re-applies those seals (`history.cc:440-458`, D6 "Recovery").

Alternatives:
- Keep the record before delivery, folded into the next E: delays every round's delivery to the
  next proposal, longer than the barrier it saves.
- Drop the commit record entirely (Raft keeps `commitIndex` volatile): a clean reopen then resumes
  with commit 0 and replays nothing until the leader answers, and checkpoints lose their durable
  ceiling; lagging persistence keeps both at the cost of no barrier.

Bound: `to_commit`'s leader storage, 37.3 to 39.5 ms a round (22 to 23%).

### D3: both changes live in consensus; Detent bumps the pin

Neither change needs Detent code beyond the pin bump: the round is Core's. Detent's consumers of
`committed()` keep their calls (D2's table). Detent's follower-side hard-state appends (the
followers write 0.5 Write primitives a round more than one append per round explains; a commit
learned from an empty AppendRequest persists alone) are off the leader's path and out of scope.

## Repositories and contracts

| Repository | Change | Contract change |
|---|---|---|
| consensus | D1: early replication, durable self-match, acks stepped while a leader batch persists | ARCHITECTURE.md's "Stage changes internally, but never release dependent protocol replies ... before the matching completion" narrows: an AppendRequest is not a dependent reply; the leader's self-acknowledgement is. `ProposalPlaced` unchanged |
| consensus | D2: delivery at the known commit, lagging commit record, the sweep above | "Commit-index advances are persisted before application delivery" is removed; `committed()` means the known commit; `durable_committed()` is new; `ClosedState` carries a flushed commit |
| Detent | pin bump; the trace's Commit event moves with `committed()` | none outward |
| Xapiand | consumes consensus (`--consumes consensus`): its cluster reads `committed()` and relies on delivery order | the lead tells Xapiand's lead before the consensus quests start |

No wire or storage format changes: AppendRequest and the journal's batches keep their bytes; only
the order of sends and barriers changes.

## Expected gain

| Change | Removes at most (ms a round, r1 to r3) | Source |
|---|---|---|
| D1 | 28.5 to 30.9 (the follower branch, overlapped with E) | `to_follower` + `follower_write` + reaping and ack |
| D2 | 37.3 to 39.5 (the commit record and the listings it waits behind) | leader storage inside `to_commit` |
| Both | 65.8 to 70.4, the attributed 65.7 to 69.3 | |

A round of 170 to 171 ms would fall to at least about 101 to 105 ms, four producers at most 38 to
40 receipts/s instead of 21.4 to 22.5. These are bounds, not predictions: the three voters share
one device, so E and F now run their `F_FULLFSYNC` at the same time and may each take longer; the
reclamation listings may land elsewhere on the path; and the 20 to 22 ms unnamed wait between
commit and reply is untouched. The gain is what S4 measures.

## Checks

| Criterion | Rerunnable check |
|---|---|
| A1 | this file: the order by file:line, per-step crash table (D1, D2), repositories, bounds |
| A2 | `python3 -I tests/detent_authority/model_leader_journal_path.py`: D0 and D1+D2 pass every crash case; M1, M2, M3 each caught; the fails-without job runs it at a commit where D1+D2 counts the leader's pending entries |
| A3 | the lead's PLAN.md row from the quest list below |

The model: 3 voters, one leader term, two closed-loop rounds; every reachable state (103 today,
249 proposed), each crashed in the 7 nonempty voter sets, every election the recovered logs allow;
checks I1 (receipts survive, by value), I2 (recovered and delivered prefixes of the elected log, by
value), I3 (live and resumed reads cover every receipt), and liveness (both rounds receipted).
Election safety across terms, log matching and repair stay with consensus's
`test/simulation_test.cc`, which the consensus quests extend with D1 and D2.

## Open questions

- Q1 (owner): D2 removes a stated consensus contract, "commit-index advances are persisted before
  application delivery". Options: (a) remove it, as designed; (b) keep D1 only and leave D2 for
  later. Recommendation (a): nothing acknowledged depends on it, the model shows the two sites that
  did (reads, close), and it is the larger half of the bound.
- Q2 (lead): tell Xapiand's lead before S2 starts (the quest's contract rule).

## Quests and first steps

| Step | Quest | Repository | Risk | Needs | Attributed cost |
|---|---|---|---|---|---|
| S1 | `leader-job-tags`: tag each leader storage job in the round trace with what it serves (entry, commit record, listing, checkpoint) and confirm the two barriers a round | Detent (`service_runtime.cc`, harness) | low | | measures 65.7 to 69.3 ms |
| S2 | `consensus-early-append`: D1 with simulation and Worker tests, a mutant counting `last_index()` | consensus | high | S1 | 28.5 to 30.9 ms |
| S3 | `consensus-lagging-commit`: D2 and its site sweep, one value-checking test per site, mutants M2 and M3 as Core tests | consensus | high | S2 (same files), Q1 | 37.3 to 39.5 ms |
| S4 | `leader-path-adoption`: pin bump, three strict 500k seeds against D287's rounds | Detent | medium | S2, S3 | measures both |

S1 is buildable now and decides nothing irreversible; S2 and S3 each take a durability review.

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
| 4 | Answers count at once, busy or not | D1: a success of the leader's own term is stepped while its log batch persists |
| 5 | E(n)'s barrier returns: the leader's own match becomes `n` | D1: the leader counts `durable_last()`, never `last_index()`, at every self-match site |
| 6 | A quorum of durable matches sets the known commit and delivery follows it | D2: `deliver` reads the known commit and is not held by a pending batch |
| 7 | The known commit becomes durable with the next batch; a Tick with none staged flushes it | D2 |

The model explores every interleaving of steps 1 to 7 over two client commands, across terms and leader restarts (Checks).

## Decisions

### D1: the AppendRequest leaves at the proposal; the leader counts only its durable log

The leader sends a batch's entries to its peers when it persists them, and its own match is its
durable log end, `durable_last()` (`core.h:1397`, derived from the outstanding batch's first
index, so it falls with the log on a truncation or an install; no counter), never `last_index()`.
A success of the leader's own term is stepped while its batch persists (every other frame stays
held, `core.h:1465`: a higher term needs a persist, which would overlap, `core.h:822`); a quorum
may form from the followers alone. This is Raft's "the leader may write its log in parallel with
replication" (Ongaro's thesis, 10.2.1).

**A resumed leader runs today's order until its first batch lands.** `reopen`
(`core.h:405-414`, `Start` `:865-866`) resumes a closed term on a record that matches the
recovered state exactly, and consensus argues it safe because a leader's log "holds every entry
it sent in `T`" (`docs/mechanisms/quiescence.md:185-186`). D1 and D2 each break that premise for
one window, the time before a resumed leader's first durable write:

1. D1: a resumed leader that sends E(n+1) and crashes before it is durable recovers exactly the
   record's state, the host hands the same record back (it keeps the last one even once stale,
   `simulation_test.cc:129`, `:345`), and the leader leads `T` again without the entry it sent.
   Its next proposal is a second value at `n+1` in `T`: followers throw "same-index same-term
   content conflict" (`core.h:1667-1669`) and fence, and when both held the first value it was
   receipted (review probe 270102-052928-eea596; model I4, mutant M4).
2. D2: a resumed leader whose record has a durable uncommitted tail learns its commit from an
   acknowledgement, delivers and receipts it, and crashes before the flush: the record matches
   again and the leader resumes at the record's lower commit, serving reads that miss the receipt
   (model I3, mutant M5).

So from `reopen` as leader until a durable write changes what the record names (an entry past its
last index, or a commit above its own; a checkpoint does not), the leader replicates through
`durable_last()` only and persists a commit advance before it delivers, as today. That write makes
the record stale, `reopen` refuses every later recovery (`core.h:408`), and the restart elects. An
elected leader needs no window: a record of its term exists only from a close, after which that
Core is gone (the Driver takes the record, then closes, `docs/DRIVER.md`; simulation `close`,
`simulation_test.cc:645-657`), so the next Core to lead the term is a resumed one. Invariant: **a
leader's term holds every entry it sent and every commit it delivered, or it never leads that
term again.** Cost: the first round after a leader's reopen runs today's order; nothing in the
steady-state bound. Rejected: refusing `reopen` as leader (an election on every reopen, and a
consensus behavior `driver_close_test` pins), and a reopen in a new term (a term needs a ballot).

The leader's own match at every site (the invariant: the leader's match is its durable log end):

| Site at the pin | Today | Under D1 |
|---|---|---|
| `advance_commit` self match `core.h:2048` (main `core_replication.h:148`) | `last_index()` | `durable_last()` (mutant M1) |
| `data_matched()` `core.h:2037`, the witness truncation bound every AppendRequest carries (`:2028`, read at `:1721`, `:1036`, D9) | `last_index()` | `durable_last()`: a witness never truncates through an entry the leader does not hold durably |
| `progress(local)` `core.h:338`, read by the promoted-learner guard `:1167` and hosts | `last_index()` | `durable_last()` |
| Transfer's `found->second.matched != last_index()` `core.h:1229` | `last_index()` | kept: a condition on the target, not the leader's match; the target holds every entry the leader sent, a stronger wait than the durable end |
| `leader_at_rest()` `peer.matched != last_index()` `core.h:724` | `last_index()` | kept: at rest nothing persists, so `last_index()` is `durable_last()` |
| A follower's answer `min(verified, durable_last())` `core.h:1422` | `durable_last()` | unchanged |

Crash at each step, what is lost, and why no acknowledged write is:

| Crash | Lost | Why no receipt is lost |
|---|---|---|
| Leader, before E(n) is durable, followers have it | the leader's copy of `n` | `n` was receipted only if a quorum of *durable* matches had it; without the leader that is both followers, and either one's longer log wins any election (the up-to-date check) |
| Leader, before E(n) is durable, one follower has it | `n` may be lost | not committed: the leader did not count itself, so no receipt went out |
| A follower, before F(n) is durable | its copy | its ack never went out |
| Leader after E(n), before any ack | nothing durable | no receipt without a quorum |
| Any voters after commit | nothing a quorum holds durably | the entry is durable on a quorum |
| The leader's batch fails (fence) after the send | the leader | a fenced leader delivers nothing; the followers may commit `n` under a new leader, and the client retries into the idempotent request id |
| A resumed leader (reopened on a matching record), before its first batch is durable | that batch | nothing above the record went out or was delivered: it sends through `durable_last()` and persists a commit before delivering it, so a crash recovers the record's state with no follower holding another value above it and no receipt above its commit (model I3, I4; mutants M4, M5) |
| A resumed leader, after its first batch is durable | as the rows above | the record no longer matches (`core.h:408`): the restart elects a later term, whose leader holds every receipt (the up-to-date check) and serves reads only once its NoOp commits (`core.h:1293`) |

`ProposalPlaced` keeps its meaning, local durable placement (`core.h:843`): it is still released by
E(n)'s `Persisted`. Only one storage batch is still outstanding; what changes is that replication
and acknowledgement no longer wait on it.

The model's mutant M1 counts the leader's pending entries (`last_index()`, today's `:2048` with D1's
early send): it loses a receipt (I1) in most of its crash cases, first when a leader takes one
follower's ack before its own barrier and then crashes (job counts in Checks).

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

**Every consumer that answers a client or admits work reads the known commit; recovery, the
close and the lazy election read the durable one.** The sweep is every line of `core.h` at the pin
that names `durable_` (`grep -n 'durable_' core.h`: 50 lines, 47 reads of the member, plus the
declaration, `durable_last()` and its caller), then every consumer of `committed()` and
`committed_membership()` in Worker, Driver and Detent. Verdicts: *known* reads `hard_.commit_index`,
*durable* keeps `durable_`, *term* reads `durable_.term` (D2 does not move term persistence:
unchanged). Each changed row gets a value-checking test in S3.

| `core.h` line | Site | Verdict under D2, and why |
|---|---|---|
| 127 | constructor `durable_(hard_)` | durable: recovery, known equals durable at open |
| 181 | `committed()` (main `core.h:140`) | known; `durable_committed()` is added for recovery-facing callers |
| 246 | `snapshot_active` | term |
| 307 | `durable_hard_state()` | durable: the closed hard record (`worker.h:856`), the snapshot's term (`worker.h:1443`) |
| 312 | `committed_membership()` | known: one commit for every consumer; after a restart it is the durable one, so a restart still shows only a membership persisted as committed, but it may show an older one than before the crash (Q1, option c keeps this row durable) |
| 322, 323 | `can_change_membership()` (public twin of `:1132`) | known |
| 329 | `removal()` | known |
| 398 | `closed_state()` guard `applied_ != durable_.commit_index` | durable, and the guard adds `hard_ == durable_`: a lagging commit is not closable, so "the close flushes first" is a guard, not a new write (model M3) |
| 400 | `ClosedState{durable_, ...}` (main `core_lifecycle.h:99`) | durable: equal to known under `:398`'s guard |
| 408 | `reopen` compares the record with `durable_` | durable: recovery (`:411`'s `defers_noop` reads the record's commit, also durable) |
| 640 | `wire_limits()` cache key at the committed configuration | known, with `:312` |
| 720 | `leader_at_rest()` `durable_.commit_index != last_index()` | durable: a lagging commit is not at rest, so the Tick flush runs before the group rests |
| 724 | `leader_at_rest()` `peer.told != durable_.commit_index` | known: what `:2028` tells; equal to durable at rest (`:720`) |
| 848 | `take_staged` adds `hard_` when it differs | moves into `persist()`: every batch carries `hard_` when it differs (the NoOp's `:1954` carries none today, install `:964`, follower `:1497`), because `Pending{id, hard_}` (`:827`) marks it durable at `:918` whether or not the batch wrote it |
| 912 | install publish `hard_ = durable_ = operation.hard` | unchanged: `operation.hard` is `:959`'s, based on known |
| 918 | `durable_ = completed.hard` | unchanged; correct only with `:848`'s move |
| 942 | install refused as caught up at `durable_.commit_index` | known: a replica that knows an index committed holds it |
| 959 | install `next_hard = durable_` | `hard_`: else `:962` and `:985` set the known commit back |
| 964 | `hard_ != durable_` before the caught-up persist | unchanged (the `:848` rule) |
| 970 | install commit `max(durable_.commit_index, boundary)` | known (from `:959`) |
| 1021 | `SnapshotSourceReady` key term | term |
| 1035 | checkpoint guard `applied_ > durable_.commit_index` (main `core_snapshot.h:193`) | known, with `:1050` and `:1059` |
| 1050 | checkpoint `RecoveredState{configuration_, durable_, ...}` | `hard_`: the published checkpoint's commit covers its base, or `metadata_valid` refuses it at the next open (`retained_state.h:100`, F4) |
| 1059 | checkpoint `Pending{id, durable_, ...}` | `hard_`: the checkpoint's persistence makes the known commit durable |
| 1076 | `Repair` boundary at most `durable_.commit_index` | known: a committed boundary |
| 1117 | `Applied` fences above `durable_.commit_index` | known: delivery follows the known commit, so durable fences the leader every round |
| 1132, 1133 | D3 membership guard | known |
| 1167 | promoted learner matched the commit | known |
| 1253 | uncommitted-entries limit | known |
| 1271 | local read index (main `core_reads.h:32`) | known (model I3, mutant M2) |
| 1293 | `reads_at_commit()` | known |
| 1312 | the leader's own lease anchor `{now_, durable_.commit_index}` | known: a lease index below a receipted write lets a follower answer without it (Detent `service_runtime.cc:630`, `:639`; voter-read-freshness Guarantee 2) |
| 1397 | `durable_last()` | D1's self-match mechanism (no `durable_` read) |
| 1405 | `lease_append` durable term | term |
| 1422 | a follower's answer `min(verified, durable_last())` | unchanged (caller of `:1397`) |
| 1489 | lease step in a durable term | term |
| 1497 | a follower's batch carries `hard_` when it differs | unchanged (the `:848` rule) |
| 1620 | forwarded read index | known |
| 1826 | `SnapshotResponse` key term | term |
| 1943 | election `defers_noop(durable_.commit_index, last_index())` | durable: condition (1) rests on what the lone voter holds durably committed; a lagging commit takes the non-lazy path |
| 1987 | keepalive flight's commit (credited as the anchor `:1337`) | known |
| 2003 | `SnapshotKey` term | term |
| 2025 | append flight's commit (anchor `:1337`, served at `:351`) | known |
| 2028 | AppendRequest's commit (`peer.told` `:1781`) | known: a follower learns commit `n` with request `n+1`, not `n+2` |
| 2055 | `advance_commit` compares with `durable_.commit_index` | known: else every ack re-raises the commit |
| 2060, 2062 | `deliver` | known, not held while a batch persists |
| 2092 | declaration `HardState hard_, durable_` | none |

Outside `core.h`:

| Site | Reads | Verdict under D2 |
|---|---|---|
| `worker.h:288` `committed_membership()`, `:290` `committed()` | Core | known (as `:312`, `:181`) |
| `worker.h:856` closed hard `durable_hard_state()`; `storage.h:243` merges it at open | Core's durable | durable: recovery, equal to known under `:398` |
| `driver.h:316` `GroupState{committed, committed_membership}` | Worker | known: the pair stays one commit (`driver.h:187`) |
| `driver.h:1175` the `committed` waiter | Worker | known: the entry is durable on a quorum |
| Detent `node.cc:690` checkpoint threshold | `worker().committed()` | known (bounded by `:1035`) |
| Detent `service_runtime.cc:630`, `:639` `lease_until` | the lease (`:1312`, `:1987`, `:2025`) | known |
| Detent `service_runtime.cc:892` status, `:1093` applied behind committed, `:1170` trace Commit | `worker().committed()` | known: the trace's Commit event fires at the ack |

An AppendRequest and a flight carry the known commit (`:2028`, `:2025`, `:1987`). The Tick flush
is due a heartbeat after the commit rises while `hard_ != durable_` and nothing persists or is
staged: `next_deadline()` (`core.h:433-436`) reports it, or an idle leader never flushes; the
delay lets the next proposal's batch carry the commit instead of queuing E(n+1) behind a barrier
of its own.

Detent's history is already safe ahead of the replayed state: a table past the state's seal is
adopted and replay re-applies those seals (`history.cc:440-458`, D6 "Recovery").

Alternatives:
- Keep the record before delivery, folded into the next E: delays every round's delivery to the
  next proposal, longer than the barrier it saves.
- Drop the commit record entirely (Raft keeps `commitIndex` volatile): a clean reopen then resumes
  with commit 0 and replays nothing until the leader answers, and checkpoints lose their durable
  ceiling; lagging persistence keeps both at the cost of no barrier.

Bound: `to_commit`'s leader storage less the listings that move, 33.0 to 35.2 ms a round (19 to 21%).

### D3: both changes live in consensus; Detent bumps the pin

Neither change needs Detent code beyond the pin bump: the round is Core's. Detent's consumers of
`committed()` keep their calls (D2's table). Detent's follower-side hard-state appends (the
followers write 0.5 Write primitives a round more than one append per round explains; a commit
learned from an empty AppendRequest persists alone) are off the leader's path and out of scope.

## Repositories and contracts

| Repository | Change | Contract change |
|---|---|---|
| consensus | D1: early replication, durable self-match at every site, successes of the term stepped while a leader batch persists, a resumed leader's first log batch sent late | ARCHITECTURE.md's "Stage changes internally, but never release dependent protocol replies ... before the matching completion" narrows: an AppendRequest is not a dependent reply; the leader's self-acknowledgement is. `docs/mechanisms/quiescence.md:185-186`'s premise ("a leader sends an entry only once it is durable") becomes "a leader's term holds every entry it sent, or it never leads that term again", kept by the resumed leader's late first batch. `ProposalPlaced` unchanged |
| consensus | D2: delivery at the known commit, lagging commit record, the sweep above | Two stated contracts change: ARCHITECTURE.md:23's "Commit-index advances are persisted before application delivery" is removed, and `docs/DRIVER.md:200-202`'s "the commit index is the durable one" becomes "the known one; a restart shows the durable one, which may be older" (Q1). `committed()` means the known commit; `durable_committed()` is new; `closed_state()` refuses while the commit lags |
| Detent | pin bump; the trace's Commit event moves with `committed()` | none outward |
| Xapiand | consumes consensus (`--consumes consensus`): its cluster reads `committed()` and relies on delivery order | the lead tells Xapiand's lead before the consensus quests start |

No wire or storage format changes: AppendRequest and the journal's batches keep their bytes; only
the order of sends and barriers changes.

## Expected gain

| Change | Removes at most (ms a round, r1 to r3) | Source |
|---|---|---|
| D1 | 28.5 to 30.9 (the follower branch, overlapped with E) | `to_follower` + `follower_write` + reaping and ack |
| D2 | 33.0 to 35.2 (the commit record: `to_commit`'s leader storage, 37.3 to 39.5, less the reclamation listings, 2.5% of a round or about 4.3 ms, which move and are not removed) | leader storage inside `to_commit` |
| Both | at most 61.4 to 65.0: the attributed 65.7 to 69.3 less the listings (the sum of the rows, 61.5 to 66.1, passes it at the top because D1's term is the follower branch, not leader storage) | D287 |

A round of 170 to 171 ms would fall to at least about 105 to 110 ms, four producers at most
about 33 to 36 receipts/s instead of 21.4 to 22.5. The resumed leader's late first batch costs one
round per leader reopen, nothing in a seed's steady state. A Tick flush that fires before the
next proposal puts its barrier (about 24 ms of sync wait) ahead of E(n+1); the heartbeat delay
(D2) keeps it off a closed loop's rounds, and S3 counts the flushes a seed issues. These are bounds, not predictions: the three voters share
one device, so E and F now run their `F_FULLFSYNC` at the same time and may each take longer; the
reclamation listings may land elsewhere on the path; and the 20 to 22 ms unnamed wait between
commit and reply is untouched. The gain is what S4 measures.

## Checks

| Criterion | Rerunnable check |
|---|---|
| A1 | this file: the order by file:line, per-step crash table (D1, D2), repositories, bounds |
| A2 | `python3 -I tests/detent_authority/model_leader_journal_path.py`: D0 and D1+D2 pass every crash case; M1 to M5 each caught; the fails-without jobs run it where D1+D2 counts the leader's pending entries (M1) and where it lacks the resumed leader's rule (F1) |
| A3 | the lead's PLAN.md row from the quest list below |

The model: 3 voters, two closed-loop client commands, terms, and up to two run-continuing
restarts of the leader: it closes and reopens (the host keeps the record), or it crashes with its
outstanding batch lost or kept, and restarts, resuming its term when the record matches and
otherwise electing a later term's leader (any voter the logs allow, which appends its NoOp). Every
reachable state (203,001 today, 37,175 of them with a resumed leader; 399,287 proposed, 39,964)
is also crashed in the 7 nonempty voter sets,
with every election the recovered logs allow. It checks I1 (receipts in the live and the elected
leader's log, by value), I2 (recovered and delivered prefixes of the elected log, by value), I3
(live and resumed reads cover every receipt), I4 (one value per index and term across every log,
durable log and request in flight), and liveness (the leader commits and delivers its whole log;
both commands receipted in a run without restarts).

What it does not cover, and the code test that owns each:

| Not modeled | Owner |
|---|---|
| Membership changes, learners, witnesses (`data_matched()`, `:1721`) | S2: `simulation_test` witness-bound case |
| A follower's crash that continues the run; a step-down with a leader batch outstanding; an ack of an older leadership | S2: `simulation_test.cc:25` keeps or loses the outstanding batch at random, across terms |
| Read leases (`:1293`, `:1312`, `:1987`, `:2025`) and forwarded reads | S3: a leased follower read whose anchor records the durable commit |
| Checkpoints and installs (`:959`, `:1035`, `:1050`, `:1059`) | S3: F4's recover-after-checkpoint mutant |
| Pipelined flights, merged appends, truncation across terms of the leader's own log | S2: lead, truncate, lead-again |

At `377e9658` (probe 270102-060516-47450f): D0 and D1+D2 pass every case (1,421,007 and 2,795,009
crash cases), with 0 values in conflict (I4). Caught: M1 in 1,993,219 cases (I1), M2 in 18,339
(I3), M3, the close guard at the known commit, in 2,976 (I3), M4, a resumed leader's first batch
sent early, in 26,272 (I4 first: index 1 of term 1 holds `v1` and `v2`, the review's case; then I1,
I2), M5, a resumed leader delivering an unpersisted commit, in 432 (I3).

M1 carries over to S2 as a Core test, M2 and M3 to S3 (M3 as `:398`'s guard), M4 and M5 to S2's
close and restart arm.

## Open questions

- Q1 (owner): D2 changes two stated consensus contracts (ARCHITECTURE.md:23, `docs/DRIVER.md:200-202`,
  "Repositories and contracts"). Options: (a) change both, after a check that strata recovers
  with its bundle and durable head above the recovered commit (Xapiand reaches consensus through
  strata; its own reads of `GroupState.committed`, `shard_group.cc:1287`, `membership_root.cc:741`,
  `:1159`, `:1186`, only tighten, a survey by the review, not a run); (b) D1 only now, D2 later;
  (c) D2 with `committed_membership()` kept durable (`:312`, `:640`, `driver.h:316`), so
  DRIVER.md:200-202 holds as written, at the cost of two commits in `GroupState`. Recommendation
  (a): nothing acknowledged depends on either contract, the model shows the sites that did (reads,
  close), and D2 is the larger half of the bound. S3 waits on the strata check in every option but (b).
- Q2 (lead): tell Xapiand's lead before S2 starts (the quest's contract rule).

## Quests and first steps

| Step | Quest | Repository | Risk | Needs | Attributed cost |
|---|---|---|---|---|---|
| S1 | `leader-job-tags`: tag each leader storage job in the round trace with what it serves (entry, commit record, listing, checkpoint) and confirm the two barriers a round | Detent (`service_runtime.cc`, harness) | low | | measures 65.7 to 69.3 ms |
| S2 | `consensus-early-append`: D1 with simulation and Worker tests, mutants counting `last_index()` at each self-match site; `simulation_test`'s close and restart arm (`simulation_test.cc:129`, `:345`, `:645-657`) with a resumed leader crashing before its first batch lands (M4), a witness-bound case (`:2037`) and a lead, truncate, lead-again case (`durable_last()` falls with the log) | consensus | high | S1 | 28.5 to 30.9 ms |
| S3 | `consensus-lagging-commit`: D2 and its site sweep, one value-checking test per changed row, mutants M2 and M3 as Core tests (M3 as `:398`'s guard without `hard_ == durable_`), a leased follower read whose anchor records the durable commit, and F4's mutant "the checkpoint's capture persists `durable_`" caught by a recover-after-checkpoint test (`retained_state.h:100`) | consensus | high | S2 (same files), Q1 | 33.0 to 35.2 ms |
| S4 | `leader-path-adoption`: pin bump, three strict 500k seeds against D287's rounds | Detent | medium | S2, S3 | measures both |

S1 is buildable now and decides nothing irreversible; S2 and S3 each take a durability review.

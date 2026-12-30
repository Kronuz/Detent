# rc4-restore-design review: architecture

Commit: Detent:4c79c64d (quest/detent/rc4-restore-design, design revision 4)
Verdict: Revert D8 to round 3's reset by the new group's answer and complete that answer (a voter
or rc4 relay answers another cluster's cursor of a name it lacks with a full copy of the empty
namespace, which every agent and reader handle since v1.0.0 applies in place); replace Q6's
mirror-table cluster with a stamp beside the mirror; continue now.
Date: 2026-12-30

Read: the quest file and its converge ruling (`.campaign/detent/quests/rc4-restore-design.md:32`),
the design review's four rounds (Detent:faf542c1, Detent:053d3798, Detent:2076f9e7 and the file
at HEAD), the journal, `docs/design/restore.md` and `restore-model.py` at Detent:4c79c64d, and the
reader, local store, delivery, relay and export code they cite. `git diff --stat v1.0.0
4c79c64d` (v1.0.0 is Detent:67ca497f) is empty for `src/detent_reader`, `src/detent_local`,
`src/detent_delivery`, `src/detent_relay`, `src/detent_distribution` and their headers, and
`src/detent_agent` differs by 16 lines of start-phase logging (`managed_host.cc`), so a probe at
this head is a probe of v1.0.0's clients.

## 1. The blocking rows

| Round | Introduced by the previous fix | Same class, new site | New | Proof gap | Already on main |
|---|---|---|---|---|---|
| 1 (Detent:0b7a18a0) | 0 | 0 | 3: F1, F2, F3 | 1: F4 | 0 |
| 2 (Detent:b50fc58e) | 0 | 1: F8 (F2's floor misses a name first written later) | 1: F7 | 1: F9 | 0 |
| 3 (Detent:3c6510a6) | 0 | 2: F17 (the directory cursor), F18 (a name the new group lacks) | 0 | 0 | 0 (F21, F22 non-blocking) |
| 4 (Detent:4c79c64d) | 1: F26 (the formats D8 and F24's fix add) | 2: F25 (an open reader handle), F27 (clients at v1.0.0) | 0 | 1: F28 | 0 (F32 non-blocking) |

The class, the ruling's: state a client holds across a restore that the new group renumbers or
never names. Its producer half (F2, F8) ended in round 3 and stayed ended: F is a server-side floor
and needs nothing of any client. Its agent and relay half went through two shapes. Round 3 reset
clients by the new group's answer, a full copy for another cluster's cursor (D8 at
Detent:3c6510a6, `restore.md:136-141`), and that answer has no case for a name the new group lacks
(F18); its relay label went into the mirror table. Round 4, by the converge ruling, moved the reset
into a rule each client runs at load, which reaches neither an open handle (F25) nor a client at
v1.0.0 (F27), and found the table label to be a wire change (F26 (1)). F17 was D9's missing row
for the directory, which the answer already restarts at 0 for another cluster.

## 2. The invariant the current shape cannot hold

Every holder of the old group's state, a reader handle open in an application and a client at
v1.0.0 included, converges through a transition it already applies; round 4 converges them
through a load rule, which no v1.0.0 client runs and whose publish is a drop, the one transition a
handle does not follow.

- A handle follows a publish only for a listed entry. A listed name's new generation is attached
  (`src/detent_reader/core.cc:597-599`), whatever its identity: the regression check refuses only a
  lower position of the same identity (`core.cc:540`). A name no longer listed keeps its last
  generation (`core.cc:591-596`; `docs/design/client-local-source.md:117`). D8 item 1 publishes
  the table without the entry, so every handle attached to it keeps the old group's value with
  `ok`, and a handle opened after answers the default: two answers for one name (F25).
- An agent publishes a new generation of an entry it holds in that entry's own slot
  (`src/detent_local/agent_store.cc:507-514`), and builds a full copy of another identity fresh.
  That is the one transition every agent and reader version applies, and today it is reached only
  by an answer from the source.
- The new group gives no such answer for a name it lacks: no frame for an absent name
  (`src/detent_authority/frames_export.cc:41-42`), `Dropped` for a dropped one (`:46-47`), and a
  relay skips a name its table lacks (`src/detent_relay/namespace_relay.cc:389`). The agent
  drops an entry only on `Dropped` or when it stops following it
  (`src/detent_delivery/coordinator.cc:725-734`). So with no rule the agent keeps the name (F18,
  F21), and with D8 the handle keeps it (F25).
- A rule in the client needs a client that runs it: v1.0.0's agent, relay and reader code is this
  head's, so a v1.0.0 agent reconfigured to the new cluster keeps every lacked name (F27, probe
  4b6bd2), and the relay rule needed the cluster inside the table that `/history/layouts` also
  encodes (`src/detent_relay/layout.cc:122-200`), a wire change v1.0.0 relays refuse (F26 (1)).
- The next client rule, readers comparing the cluster (F25 (i)), reaches rc4 readers only; readers
  ship inside applications the operator does not rebuild. The model below fails it at every
  combination.

Strictly, round 4's I1 ("no reset agent serves anything the old group issued") cannot hold for a
v1.0.0 agent that keeps its store: nothing but the new group's answer, or removing the store,
changes what it serves, and removing it strands every open handle (probe P4 below). So no shape
holds that I1 for every holder without a constraint; the shape below holds it as convergence at
the first answered exchange, and owner decision O1 names the constraints that would buy the rest.

## 3. The design that ends it

### Deletion first

1. Round 4's load rule: D8 items 1 and 2, and the "rule" handler of S1-S4, S6 and S7. No client
   compares a cluster at load; D8 returns to round 3's reset, the `cluster` and `ca` change, with
   the new group's answer doing the rest. D8 item 3 is release 1's behaviour
   (`src/detent_agent/producer.cc:156,500`) and stays as a fact, not a rule.
2. Q6 (a)'s cluster in the mirror table: F26 (1)'s wire change goes with it.
3. Q4 (a)'s discard gap and Limits 3 ("a discarded namespace is unserved"): nothing is discarded.
4. T0's agent item ("D8 on main", F21): F21 is fixed at the server instead.

The cost: none of the deleted code would run in a v1.0.0 client, so nothing that holds today
depends on it.

### What replaces it: the new group answers another cluster's cursor in full

For a followed name whose cursor names another cluster, a voter answers as it would answer a
fresh client, plus the one replacement a fresh client does not need:

1. The new group holds the name live: a full copy, as today
   (`src/detent_distribution/session_frames.cc:39-40`).
2. It lacks the name, or holds it dropped: a full copy of the empty namespace, a history with no
   records whose head is {its cluster, a placeholder incarnation, position 0}. Today this case
   sends nothing or `Dropped` (`frames_export.cc:41-47`).

An rc4 relay does the same for a configured name its table lacks, once ready: it syncs every
configured name in one attempt (`src/detent_relay/mirror_service.cc:301-306`), so after its first
sync a configured name absent from the table is one its upstream lacked; before it, sessions get
`source_behind` as today (`mirror_service.cc:223-224`). A cursor of the same cluster keeps today's
answers: there "absent" can be a voter that has not applied a creation, and no frame is right. For
another cluster's cursor the same lag costs one exchange: a name created after the restore and not
yet sealed at the answering voter gets the empty copy, then its full copy, of another incarnation,
at the next exchange; a new handle gets the same answer meanwhile.

Every agent since v1.0.0 builds that copy fresh and publishes it in the entry's slot; every reader
since v1.0.0 attaches it, and an empty namespace answers `missing`, so the caller's default (P1
and P2 below). An `all` agent asks for every name it stores (`coordinator.cc:611-616`), and its
directory already restarts at 0 for another cluster (`frames_export.cc:53`). No agent, reader or
producer code changes, and F21 on main is fixed by the same change.

Two contract points the first T-step proves before anything else, because they decide the
placeholder's form, not the shape:

- Position 0. Positions continue across incarnations, so a store above the head is `Ahead`
  (`session_frames.cc:35-38`); a placeholder at 0 is never above a creation's position, so a later
  creation reaches the agent as a full copy of another incarnation. `check_shape` reads as
  accepting an empty history at 0 (`session_frames.cc:15-29`: cut 0, ring 0, no spans); no test
  covers it, and the agent's publish of it is untested. Position 1 also never exceeds a creation's
  first position, the fallback if 0 is refused.
- The placeholder incarnation is a domain-separated digest of (cluster, name), distinct from any
  `derive_incarnation` result (`src/detent_authority/state.cc:132`), and computable by a relay,
  which knows its cluster (`namespace_relay.cc:318`) but not the group's context.

### The relay's cluster stamp

A relay's mirror is private to the relay, unlike the agent's store, which reader processes map.
An rc4 relay keeps a one-file stamp naming the cluster its mirror came from, beside the table and
outside the codec `/history/layouts` shares. At start, a stamp naming another cluster than the
configured one makes it discard the mirror, then write the stamp; a crash between discards again.
An unstamped mirror, release 1's, is adopted with the configured cluster: the upgrade path, which
is why the procedure removes the mirror of a relay that ran release 1 before its reset (O2). On a
rollback, release 1 removes the stamp as a leftover (`src/detent_relay/mirror.cc:152-157`), which is
harmless. Not a per-cluster subdirectory: release 1's start removes every leftover name in the
mirror directory as a file, so a subdirectory there puts rollback at risk.

### Unchanged

F (W3-W6 and the standing floor), the producer's file per cluster (S8), the new CA (Q5 (a)), Q5
(d) for F22's first path, and F26 (2)-(3): the enabling entry and the image carry F and the restore
producer, in a restored group only (O3).

### Invariants and model

The quest's model replaces I1 and I8 for clients with:

- I1 fence: after its reset, no client accepts anything the old group issues (the frame check,
  `coordinator.cc:455-456`, and the CA).
- I8 converge: once a client's first exchange with the new group is answered, every holder (the
  agent's store, the relay's mirror, the producer's file, and each reader handle open on the store,
  at v1.0.0 and rc4) answers the new group's state.
- I9 one answer: at every publish, a handle open before the reset answers what a new handle
  answers.

`restore-model.py` gains reader handles at v1.0.0 and rc4 with D7's rows, a version for the agent
and for the relay before and after the reset, the three topologies (listed direct, listed through
a relay, `all` direct), the total answer at voters and relays, the stamp, and a crash before each
agent and relay primitive. D9 gains W10 (a reader handle open on the store) and W11 (a client's
version), and, as the ruling requires, the model's holders are generated from D9's rows.

The probe model `.scratch/detent/architecture-rc4-restore-design/probe_shapes.py` is that model's
client half, run as job 261230-014604-8f2066 at Detent:4c79c64d (exit 0, `RESULT pass`, every
prediction matched). Each shape runs 18 combinations (agent v1.0.0 or rc4; relay v1.0.0 to v1.0.0,
v1.0.0 to rc4, rc4 to rc4 across the reset; three topologies) and a crash before each primitive:

| Shape | Combinations failing, of 18 | What fails |
|---|---|---|
| Round 4: D8 discard, cluster in the mirror table | 18 | I8, I9: handles keep what the agent drops; v1.0.0 agents keep lacked names; I6 v1.0.0 relays |
| Round 4 and readers comparing the cluster (F25 (i)) | 18 | I8, I9 at v1.0.0 handles |
| New deployment: store removed, applications kept | 18 | I6: handles open on the removed store never see the new group |
| New deployment and every application restarted | 0 | none; handles answer the default until the copy lands |
| `Dropped` for another cluster's lacked names | 18 | I8, I9: the agent drops, handles keep |
| Total answer (recommended) | 2 | I8 for any agent behind a relay still at v1.0.0 after the reset (O2) |
| Total answer and rc4 agents replacing at load (O1 (b)) | 1 | I8 for a v1.0.0 agent behind a v1.0.0 relay |
| Ablation: a relay that ran release 1 keeps its mirror | 12 | I6, I8 at that relay and behind it |
| Ablation: the stamp written before the discard | 8 | I8 after a crash between the two |

What an open handle answers for a name the new group holds before the copy lands, from the same
runs: old values then new under the total answer for both agent versions; the default then new
for an rc4 agent that replaces at load; old values only, forever, after a store removal.

The end-to-end probe, job 261230-021133-bf77b6 at Detent:4c79c64d (exit 0, `differs=0`;
`.scratch/detent/architecture-rc4-restore-design/probe_move.sh`), runs this head's authority,
agent, `detent` and shared reader, with two handles held open by a C holder: one that only looks
up, one that also calls `detent_refresh` each second. Every prediction held:

- P1: the agent moved in place to cluster 64, its store kept, takes cluster 64's full copy of `ns`,
  and both open handles answer `ns ok 100` within 1.6 s.
- P2: cluster 64's live empty namespace `empty` reaches both open handles as `missing` with the
  default, and a new handle answers the same: the transition the total answer relies on, on
  v1.0.0's code.
- P3: `gone`, which cluster 64 lacks, stays `ok 5` in both handles and in a new one: today's gap,
  which the total answer closes.
- P4: with the store removed and a fresh agent on cluster 64, both handles still answer
  `ns ok 100` after cluster 64 writes 200; the refreshing handle's `detent_refresh` turns
  `unavailable` while its lookups stay `ok`.
- P5: a handle opened after the removal answers `ns ok 200`.

An earlier submission, 261230-020549-65fef8, failed its setup on the probe's own status spelling
(`OK` for `ok`) and decided nothing.

### Tests (T0, on main)

1. A `test_namespace_coordinator` case: a full copy of an empty namespace at position 0 from
   another cluster replaces a held entry in its slot, and an open handle answers `missing`.
2. W7's test (`tests/detent_delivery/test_managed_process.sh:184-206`) gains a name the new
   cluster lacks, one it holds empty and a handle open across the reset: the probe's P1-P3, with
   P3 turned to `missing`. It fails without the total answer (P3 is today's answer).
3. A relay reconfigured to another cluster discards its stamped mirror, again after a crash
   between the discard and the stamp; an unstamped mirror is adopted; a ready relay answers
   another cluster's cursor of a lacked configured name with the empty copy, and a relay that is
   not ready answers `source_behind`.
4. Each gets a `--fails-without` at the mutant that reverts its change.

### Rejected shapes

| Shape | Requires | v1.0.0 and rollback | Gap, one relay and one agent | Why rejected |
|---|---|---|---|---|
| Round 4 (D8, Q6 (a)) | rc4 agents and relays; a layouts wire change | v1.0.0 agents keep lacked names; v1.0.0 relays refuse the layouts answer | 15.2 s at 100K, 754 s at 5M: new handles get the default, attached ones old values | fails I8 and I9 everywhere |
| Readers compare the cluster | rc4 readers in every application | v1.0.0 readers keep dropped names for the handle's life | as round 4 | reaches rc4 readers only |
| New deployment, store removed | an operator step | every open handle is stranded (P4) | unbounded for open handles | fails I6 everywhere |
| New deployment, applications restarted | a restart of every application | holds | 15.2 s, 754 s of the default, plus the restarts | holds only by restarting every application; costs more than the recommended shape and gains nothing |
| `Dropped` answer | voters and relays | as today's server drop | old values for the handle's life | the drop is the transition handles ignore |
| Total answer and replace at load | rc4 agents for the second behaviour | v1.0.0 agents serve last values | rc4: the default for 15.2 s, 754 s | two behaviours in one fleet until every agent runs rc4 (O1 (b)) |

Gap figures: `docs/perf/cold-bootstrap-5m.md:18-20`, one run each, the 5M run on binaries of
2026-10-25; a fleet rebuilding at once is unmeasured. Every shape that keeps the store pays the
same time, because each name comes back as a full copy; they differ in what a handle answers
meanwhile.

### Owner decisions

- O1 (replaces Q4): what a reset agent serves until the new group's first answer, for up to
  15.2 s at 100K records and 754 s at 5M per relay and agent pair.
  (a) Its last values, as through the outage: no client change, one behaviour at every version;
  it is the owner's choice for a failed attach (D155, `.campaign/detent/PLAN.md:426`: the last
  good generation with `ok`).
  (b) The caller's default: rc4 agents replace every entry of another cluster with an empty one at
  load, a client-version floor for that behaviour; v1.0.0 agents still serve last values.
  (c) Restart every application on a new store.
  Recommend (a).
- O2: relays run rc4 when they are reset, and the procedure removes the mirror of a relay that ran
  release 1 before its reset.
  (a) Accept: relays are servers the operator runs, and every relay already needs a fresh mirror
  (round 2 F9; its seal is a log index, `namespace_relay.cc:263-264`).
  (b) Point agents at voters for the restore: the fleet's load lands on three voters.
  Recommend (a).
- O3: a restored group never runs release 1. F refuses W3-W6, and release 1 has no F.
  (a) Accept: X1's rollback stays for every group never restored, provided F = 0 is written as
  release 1's enabling entry and image, with no field.
  (b) Drop F so a restored group can roll back: stale preconditions match again (round 1 F2's lost
  update).
  Recommend (a).
- Q1 stays (a), a new `cluster`: the total answer keys on another cluster, which (b) removes.

O2 and O3 break post-release-compat's rc4 assumption ("Either way release 1 works unchanged",
`docs/design/post-release-compat.md:158`; "Replicated command. None.", `:142`), which reopens that
row by its own rule (`:27-28`): its revision names relays' second step and the restored-group
rollback limit. Agents, readers and producers keep "nothing new" (`:165`).

## 4. What lands now and what splits

Now, in this quest: design revision 5. `restore.md` returns D8 to the reset by answer, with the
total answer and the stamp; rederives D9 with W10 and W11; rewrites Q4 as O1, Q6 without the table
cluster, and Limits 3; and makes T0 the total answer and the stamp on main, which fixes F21 and
F22's second path with no client change. `restore-model.py` takes §3's holders, invariants and
ablations; post-release-compat's rc4 row follows O2 and O3. The design-lens review then reads one
mechanism, not a rule per holder. The procedure keeps each agent's namespace list and its
credential's grants across the reset: a narrower list leaves F32's names, and a narrower grant
refuses every session (`src/detent_authority/service.cc:488-493`).

Splits, each a hunt row outside this quest:

- F32 (open): its fix must empty an unfollowed entry in its slot before removing it, or it
  reopens F25's site for that name.
- The reader's `Dropped` row (`client-local-source.md:117`, the legacy-h F4 follow-up): an rc4
  agent that removes an entry first publishes an empty generation in its slot, which every reader
  version follows. Pre-existing for any server drop; the restore no longer depends on it.

Continue now: every constraint the shape needs is on servers the restore procedure already
upgrades and resets (voters and relays at rc4); agents, readers and producers run any version
since v1.0.0. No later release has to carry a client constraint.

## 5. Process causes

| Cause | Change that stops it |
|---|---|
| The converge ruling fixed the mechanism (a client rule) before it listed the holders, and listed only stored formats | A class ruling lists every holder first: stored, in another process's memory, and at each supported version |
| D9 was derived from stored formats, so W9 ("one process's memory: none") hid the reader handle in another process | D9 rows go by holder, not by file, and a holder in another process is a row |
| The model held one client version and no reader handle, so I8 held by omission in round 4, as I1 did in round 2 (F9) | The model holds every holder at every supported version, with one ablation per holder |
| Each fix went into the component the finding named, never asking which transition every version already applies; F, the one server-side fix, is the one that stayed fixed | For a cross-version class, the fix goes where the change ships, and names the client transition it relies on with a probe on the oldest supported client |
| post-release-compat's rc4 row was written before the design, and no round checked the design against it until round 4 (F26) | Each design round checks the compat row's assumption as a criterion |

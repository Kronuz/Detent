# Post-release compatibility of the unspecified stages

> Status: answers D210 (3). Not a design of the stages: for each later stage D209's audit could
> not classify, whether release 1's producers, agents and relays keep working unchanged, and what
> release 1 must reserve or ship before the tag.

- Base: `Detent:4ee78678` (main) and `consensus:1c52e44` (Detent's pin,
  `cmake/dependencies.json:185`). Line citations without a repository are Detent's at that commit.
- Rules applied: rc5's D3 (frozen surfaces) and D5 (order, two steps, refusals) in
  `docs/design/release-candidate.md` on `quest/detent/rc5-release-candidate` (`Detent:67552dbb`),
  D204 (nothing unstable), and D210 (1)'s configuration rule (X1): a key added in K+1 is optional,
  its absence keeps K's behavior, and a rollback restores K's configuration file.
- Classes: **None** (no frozen surface changes); **Minor** (D5's two steps, named); **Before-tag**
  (release 1 must ship or reserve a piece, else the stage is Major).

## Summary

| Stage | Class | Before-tag piece |
| --- | --- | --- |
| S9: `detent-image` seeding | None | None. The trigger at layout 4 is "no `owner.lock`", which release 1 already refuses unchanged |
| S10: the group count | Minor | None. One rule for S10's quest: a namespace leaves its group only after every producer writing it runs S10's release |
| rc4: restore under a new epoch | Minor | None. `epoch` already means the restore epoch; rc4 picks whether a restore keeps `cluster` (below) |
| Voter replacement | Minor | None. The pin already writes and applies membership changes |
| Ingestion tier and policy identity | None (tier), Minor (identity) | None. Optional: raise the 128-byte token cap now |
| Two relay tiers | None | None. Relays already chain |

No stage needs a before-tag piece. Each Minor holds under one assumption about the stage, named in
its section. If the stage's design breaks that assumption, its quest reopens this question.

## namespace-s9-s10

### S9: seeding from an image

**Surfaces.** The agent store opens only a directory holding `owner.lock`, or an empty one with
`--initialize-managed`: `src/detent_local/disk_store.cc:474-478`,
`src/detent_local/agent_store.cc:207-209`, `src/detent_agent/main.cc:121-122`. The table layout
check is at `src/detent_local/store_table.cc:267-278`. `agent_store_layout` is 3 on main
(`include/detent_local/derived_ids.hh:13`) and 4 at the tag (rc5 D6). The table already carries
each entry's build ordinal (`store_table.cc:88`). An entry verifies only with its `.lease`
present (`agent_store.cc:159-183`).

**Answer.** `storage.meta` does not exist at layout 4. `owner.lock` plays its role: a store exists
exactly when `owner.lock` does. S9's adoption trigger is re-specified as "a valid table and
`change`, and no `owner.lock`". `detent-image` ships no `owner.lock` and no `.lease`, as
namespace-delivery D9 and T6 already say.

- **Release 1 on a seeded directory.** It refuses in both modes and changes nothing: without the
  initialize flag, "managed store is missing" (`disk_store.cc:477-478`); with it, "fresh storage
  directory contains existing entries" (`:475-476`).
- **Release 1 after a rollback from an adopting release.** A finished adoption is an ordinary store
  (`owner.lock`, leases, the table), which release 1 opens. If adoption crashed after taking
  `owner.lock` but before every `.lease` was written, release 1 marks those entries failed and
  refetches them (`agent_store.cc:182`). That is D5's agent-store refusal, and no data is lost.
- **Producers and relays.** S9 touches neither.

**Class: None.** No layout change, as long as `detent-image` writes the release's own layout. The
new health reason `seed_owner_mismatch` appears only under S9's new condition.

**Before-tag piece: none.** S9's quest text replaces "no `storage.meta`" with "no `owner.lock`".

### S10: the group count, and per-group producer sessions

**Surfaces.**

- **Producer requests.** Every request carries `cluster`, `group` and `epoch`. The authority
  requires each to equal its own and refuses any unknown field (`src/detent_authority/service.cc:271-285`).
  A mismatch answers 400 `invalid_request` (`:766-771`).
- **Responses and sessions.** Every response is enveloped with the same three
  (`service.cc:645-649`). Sessions, contiguous sequences and the result window live in one group's
  replicated state (`src/detent_authority/state.hh:44`; W4, `namespace-delivery.md:344`).
- **Agents and relays are group-agnostic.** Their configuration names `cluster` and namespaces,
  never `group` or `epoch` (`src/detent_delivery/configuration.cc:72-104`,
  `src/detent_relay/configuration.cc:92-97`). The session body sends `cluster` and namespace
  cursors (`src/detent_delivery/namespace_session.cc:50-70`).
- **Stored cursors.** The agent store holds one `DirectoryCursor {cluster, position}`
  (`include/detent_local/store_table.hh:56-60`, `store_table.cc:198-199,282-283`).
- **Incarnations.** A namespace's incarnation digests the context, group included
  (`src/detent_authority/state.cc:131-143`).

**Answer: yes, a release-1 producer works against a multi-group authority, on one condition.** Its
one session, one sequence and one result read run against the group it is configured with. The
wire already names that group in every request, so per-group sessions are N copies of release 1's
protocol, one per `group`. A release-1 producer is simply one that holds only one of them. What it
cannot do is follow a namespace that leaves its group: the old group answers with the existing
refusal (400, "foreign" or unauthorized), so it fails closed, never writes the wrong group, and
never diverges.

**Assumptions.**

1. The original group keeps its identity, listener and session state. New groups take new
   namespaces, or namespaces moved under the rule in step 2 below.
2. Groups share the voters (T8 measures "per voter, at 4,096 groups"), so agents and relays reach
   every group through the endpoints they already have.
3. The namespace directory stays one stream at one position, so the stored `DirectoryCursor` keeps
   its shape. If S10 gives each group its own directory stream instead, the `all` cursor changes in
   the agent store and the W5 body. That is two more D5 steps (the SDK and server read both
   shapes, then agents write the new one), still Minor.

**Class: Minor.** The two steps:

1. **Release K (S10).** Voters run several groups on the host layout. This is the voter-storage
   transition D210 (2) already lands as detent-on-drivers' two steps; S10 adds no storage step of
   its own. Producers of release K learn each namespace's group (by configuration, as
   `SCALE_TARGETS.md:74` says, or a new route) and hold a session per group. Release-1 producers
   keep working on the original group.
2. **After every producer runs K.** Producers upgrade last (D5's order). Only then may an operator
   move an existing namespace to another group. A move changes that namespace's incarnation, so
   every agent takes one full copy of it (W7). S10's design decides whether that cost is
   acceptable or the incarnation survives a move. Either way, agents and relays keep working.

**Before-tag piece: none.** Rejected: release 1 routing one session across groups. One
contiguous sequence and one result window spanning groups need a cross-group sequencer that S10
does not otherwise need. Rejected: an explicit-group session API, because `group` is already in
every request.

## rc4-restoration

**Surfaces.**

- **Configuration.** `epoch` is configured with `cluster` and `group`
  (`src/detent_authority/service_options.cc:84,245-246`).
- **Producer fence.** Every producer request is fenced on it (`service.cc:273-276`), and the
  architecture already defines it so: "changing restore identity fences older requests"
  (`docs/AUTHORITY_ARCHITECTURE.md:88`).
- **Cursors.** The v1 cursor's field is `restore_epoch`. A namespace incarnation digests cluster,
  group, epoch and scope, so a restore is a new incarnation (`include/detent/cursor.hh:8-35`,
  `state.cc:131-143`).
- **Agents.** An agent refuses a frame of another cluster
  (`src/detent_delivery/coordinator.cc:455-456`). It takes a full copy for a new incarnation
  (`:461-462`, W7).
- **Credentials.** Listed in the secrets file; unknown credential fields are refused
  (`service_options.cc:340-360`).
- **Result statuses.** `result_unavailable` is in the frozen set
  (`src/detent_authority/service_runtime.cc:255-258`).

**Answer, against the four questions in the audit.**

- **Fields.** None for producers, agents or relays. A producer is reconfigured with the new
  `epoch`. That is the fence working, not a code change.
- **Stored export.** The backup envelope (`docs/RESTORE_ARCHITECTURE.md`, "Recovery and backup")
  is new. Release 1 neither reads nor writes it, so it freezes when rc4 ships, not now.
- **Replicated command.** None. Bootstrap uses ordinary transactions ("Bounded bootstrap").
- **Credential kind.** The restore credential and the `RestorePolicy` stanza are new
  configuration: additive keys under X1 on the voters only. The restore-only barrier is a new
  route that no release-1 client calls.
- **`epoch`'s meaning** does not change: it is already the restore epoch.

**Assumption, and the one choice rc4 must make.** Agents and relays know only `cluster`.

- If a restore keeps `cluster`, release-1 agents and relays reset to the restored group's new
  incarnations as soon as their endpoints point at it. Re-pointing them is then the authorization,
  and the blueprint's "changing endpoints does not authorize a reset"
  (`RESTORE_ARCHITECTURE.md:36`) must go.
- If a restore takes a new `cluster`, release-1 agents refuse until their `cluster` key changes.
  That key is the separate authorization the blueprint asks for (its `reset_from` no longer
  exists).

Either way release-1 agents and producers work unchanged; a relay runs rc4 at its reset (O2 in
`docs/design/restore.md`). I recommend the new `cluster`: it needs no new key, and it keeps the
blueprint's rule. The choice is the owner's (restore.md, Q1).

**Class: Minor.** The two steps:

1. **Release K (rc4).** Voters accept the restore stanza, the restore credential and the barrier
   route.
2. **Clients.** Producers and agents send nothing new, so they have no second step. A relay runs
   release K before it resets to a restored group (O2).

A quarantined group is not rolled back. Release K-1 refuses its stanza as an unknown key, and X1's
rollback restores K-1's configuration only for an activated group, one with its receipt. A
restored group never runs release 1 again (O3).

**Before-tag piece: none.**

## SCALE_TARGETS' uncovered stages

### Voter replacement (`SCALE_TARGETS.md:34,72`)

**Surfaces.**

- **Configuration.** `voters` is both the founding membership and the peer address book: id,
  host, port and `spki_sha256` (`service_options.cc:266-300`). It sets the consensus
  configuration (`:247-250`) and the history peers (`service_runtime.cc:964-969`).
- **Checkpoints.** Every checkpoint embeds that fixed configuration. Recovery refuses any other:
  "checkpoint fixed configuration mismatch" (consensus `include/consensus/checkpoint.h:85-87`,
  `storage.h:63-75`).
- **The pin already has membership changes.** The consensus pin writes and applies `Configuration`
  log entries (`types.h:69`, `core.h:310-320,1112-1121`). It supports joiners, nodes configured
  with no voters (`worker.h:145-158,846-853`), and members carry an incarnation apart from their
  node id (`worker.h:152`).

**Answer.** The replicated and stored half of replacement is already in release 1's formats, so no
voter format changes. What changes is Detent's configuration:

- a joining voter needs a configuration with no founding `voters`, which release 1 cannot express
  (`:266`, `:271-274`);
- surviving voters need the new voter's address and fingerprint without changing their founding
  `voters`, or their checkpoints stop matching.

Both are additive keys, for example `join` and an address book. Producers, agents and relays are
untouched: they name `cluster` (and producers `group`), never voters.

**Assumption.** Replacement uses the pin's single-step membership change with a joiner. It does not
reuse a dead voter's id with a fresh directory, which Raft forbids without a new incarnation.

**Class: Minor.** The two steps:

1. **Release K.** Voters accept the new keys and a joiner's directory, and never propose a change.
2. **Release K+1.** Voters run the replacement.

A rollback to K then works. A rollback to release 1 after a replacement is not clean:

- the joiner's directory is refused at its founding record, a refusal, not divergence;
- survivors lack the joiner's address, so the group runs one voter short.

D5's one-release window already excludes that rollback.

**Before-tag piece: none.**

### Ingestion tier and policy identity (`SCALE_TARGETS.md:24,69,114-115`)

**Surfaces.**

- **Credentials.** The secrets file lists credentials, refuses unknown fields, and caps a token at
  128 bytes (`service_options.cc:340-360`, cap at `:349`). Agents and relays have the same cap
  (`src/detent_delivery/configuration.cc:119-121`, `src/detent_relay/configuration.cc:192,209`).
  Agents present no client certificate: their configuration has `ca` only.
- **Producer identity** comes from the credential (`service.cc:286-289`).
- **Producer state.** The result window is a replicated limit (`state.hh:44`). A result past it
  answers `result_unavailable`.

**Answer.**

- **The tier: None.** Assume a gateway serves the authority's producer routes and bodies to
  publishers, passing `cluster`/`group`/`epoch` through. It writes to the authority as an ordinary
  producer: one credential, one session, its own sequence. Release-1 producers then point at a
  gateway unchanged, and the authority sees gateway sessions with no new request. A later batched
  request carrying several publishers' transactions would be additive (server first, gateways
  second): Minor.
- **Policy identity: Minor.** Signed tokens stay `Authorization: Bearer`. mTLS is an addition on
  the server side. The issuer keys and the policy are new secrets-file keys under X1. The 256-result
  window changes through S5.2's replicated "set limits" entry, and a smaller window answers with
  the frozen `result_unavailable`, so no response changes. The steps:
  1. **Release K.** The authority accepts listed and policy credentials. Agents and relays accept
     tokens longer than 128 bytes.
  2. **Once every agent and relay runs K** (they upgrade before voters). The operator may drop the
     listed credentials, which SCALE_TARGETS' "drops its hand-listed credentials" asks for.
     Release-1 clients keep working until then, because listed credentials stay.

**Before-tag piece: none required.** Optional: raise the 128-byte token cap to a few KiB on all
three readers now, so a signed token fits release-1 agents and relays and step 2 needs no upgrade.
It costs one bound per reader. I recommend leaving it to the two steps.

### Two relay tiers (`SCALE_TARGETS.md:70,129-131`)

**Surfaces.**

- **Chaining.** A relay's `upstreams` are "the authority's voters or another relay"
  (`docs/RELAY.md:3,64,72`; `src/detent_relay/configuration.cc:114-120`). It serves downstream
  relays the same W5 session and history routes (`src/detent_relay/service.cc:34`). Two tests run
  the chain: `test_relay_chain` (`tests/detent_relay/CMakeLists.txt:59-66`) and
  `test_http_upstream.cc:10`.
- **Storm control.** Its pieces exist as configuration or frozen answers: `reconnect_maximum_ms`,
  `sessions` and `answer_bytes` (`src/detent_relay/configuration.cc:107-111`), and
  503 `source_behind` (`src/detent_relay/mirror_service.cc:225`,
  `src/detent_delivery/client.cc:66`).

**Answer.** Release 1 already runs authority, then regional relays, then edge relays, then agents.
The stage is capacity work: measurement, jitter, admission and snapshot sharing behind existing
routes. Agents and relays keep working unchanged.

**Assumption.** No tier needs a new route or a mirror layout change. If snapshot sharing wants a
new route, it is additive: upstream relays serve it in K, downstream relays call it in K+1, which
makes it Minor.

**Class: None. Before-tag piece: none.**

## For the lead (A2)

1. **No before-tag piece is required.** The stages' quests carry four rules instead:
   1. S9 triggers on "no `owner.lock`".
   2. S10 moves a namespace only after every producer writing it runs S10's release.
   3. rc4 decides whether a restore keeps `cluster`.
   4. Voter replacement and policy identity take two releases each.
2. **One optional piece:** raise the 128-byte token cap before the tag.

# rc4-restore-design review: design

Commit: 0b7a18a05b6413c3eb6f36cc24438e6e14fc97bf
Verdict: CHANGES
Date: 2026-12-29

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

The shape is right: a fresh triple, replay as ordinary transactions, quarantine bound to the store,
per-voter offline proof and one receipt as the commit point. The Q1 evidence holds on today's code
(`session_frames.cc:35-38` answers `Ahead` on cluster and position alone, whatever the incarnation;
`namespace_relay.cc:263-264` refuses a lower seal). What blocks: one primitive the design needs has
no command or build step, and its trust choice is also the only fence for a reset relay (F1). Two
user-visible choices are made without being flagged (F1, F2). The commit point is not atomic as
written (F3). The A3 and A4 gate rows cannot be run as written (F4).

## Evidence I relied on

- 261229-192855-b42e5c (model, done, exit 0): 2,637 runs at `none` with no failure, and each of the
  13 ablations fails, as the doc says. I did not rerun it.
- 261229-192854-bd66f3 (doc): `test -s` only, so it shows the file exists and nothing else. A1 and
  A2 are [artifact] criteria, and I read the document against the code myself.

## What I checked myself

- I checked every citation in D1-D8, the What-changed table and the gate rows against the worktree
  at `66a0f143` and completion `c4d6fabd`. All resolve except `network.py:103`, where `PeerMesh` is
  at `:120` (F6).
- I traced the fences for producers (`service.cc:302-308`), peers (`peers.hh:10-18`), agents
  (`coordinator.cc:455-456`, `state.cc:152-156`, `session_frames.cc:35-38`) and relays
  (`http_upstream.cc:241-256`, `namespace_relay.cc:225-235,257-301`).
- Probe 261229-195247-1a4bc5, from
  `.scratch/detent/review-rc4-restore-design/probe_model.py`, runs against the model at this commit:
  1. Nine one-choice mutants: no checkpoint; old-group peers unfenced; D5's "another store" row
     dropped; the receipt's job check dropped; distinct stores dropped; no store binding; no floor;
     start before install.
  2. An extra invariant: no voter takes the restore credential once the receipt exists.
  3. Schedules the model does not run: a second crash inside the resumed procedure, liveness of the
     documented resume after a crash past the receipt, and states where one voter is active while a
     quarantined majority remains.
  It was cancelled before it ran (see Not run). Rerun it with
  `/usr/local/bin/python3 -I probe_model.py docs/design/restore-model.py` at the fixed commit.
- What I could establish by reading, without the run:
  1. `v.checkpoint` is written at `restore-model.py:323` and read nowhere, so the checkpoint is not
     modeled (F5).
  2. `probe()` (`restore-model.py:200-237`) checks voters and the agent's configured cluster, but
     never the relay against old-identity data (F1).
  3. `recover()` sets `crash_at = None` (`:406`), so the model never crashes twice.
  4. I6 is checked only on runs that never crash (`:444-450`). Liveness after a crash and resume is
     never asserted.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | gap | this branch | Nothing builds "found roots" (diagram, `restore.md:47`): the fresh triple, three voter configurations with the stanza, and the TLS CA and node certificates that name the new cluster. Today's founding founds one voter for the `detent` host (`founding.cc:306-331`); three-voter certificates come from openssl (`tests/detent_authority/tls_certificates.cmake`); a new cluster needs new node certificates, because peer admission checks `spiffe://<cluster>/detent/node/` (consensus `transport/founding.h:41`, `admission.h:49-58`). No T step and no Q3 command covers it. The CA choice is also a fence the design never names. A relay's `/history/layouts` and `/history/file` carry no identity (`http_upstream.cc:241-256`). `attempt()` adopts the upstream's layouts and packs (`namespace_relay.cc:280`) before any cluster check, and the only check is on entries frames (`:231`). So a reset relay (new `cluster`, fresh mirror) that still lists one surviving old voter, which Limits 2 allows, takes the old group's layouts and packs unless TLS refuses that voter. Its mirror seal then sits above the new group's, and it refuses the new group for good (`:263-264`). I1 as the model states it ("no reset relay accepts anything of the old identity") is never checked for the relay (`restore-model.py:200-237`). The trust choice is also user-visible: a new CA changes every producer's, agent's and relay's `ca`. | file:line as cited | Add a build step and a command that found the three roots. Make the trust choice an owner question with options: (a) a new CA per restore, which fences relays and agents at TLS but means every client gets a new `ca`; (b) the old CA with reissued node certificates, where nothing fences a reset relay from an old voter; (c) relays check `cluster` on layouts, a wire change. Add I1 to the model for a reset relay that is offered an old voter's layouts, failing under (b). Add a `run_restore.py` negative: a reset relay that lists an old voter refuses it. | client fence on old identity | |
| F2 | yes | gap | this branch | D4 renumbers revisions and positions without flagging it (`restore.md:86-87`). Producers send `expected_revision` and `expected_namespace` preconditions (`service.cc:333,339-342`). The triple fences the request but not a revision the application read from the old group. After restore, key revisions restart at the bootstrap transactions' revisions, so a stale expected revision or namespace position can equal a new one, and the compare-and-set succeeds against another value: a silent lost update. That is user-visible, and Q1-Q4 do not raise it. | file:line as cited | Add an owner question with options: (a) document that cached revisions and positions die with the `cluster` change, and that clients must reread before any compare-and-set; (b) start the new group's revision and position counters above the artifact header's `revision`, so a stale precondition fails closed (needs a floor entry, beyond ordinary transactions); (c) preserve revisions. Add a `run_restore.py` negative: a compare-and-set with an old-group revision does not succeed. | restore-visible semantics | |
| F3 | yes | gap | this branch | The commit point is not atomic as written. D7 writes the receipt with `create_exclusive`, write and sync (`restore.md:125-127`). A crash after the create leaves a torn receipt. Activation is then not rerunnable ("while no receipt exists"), and `install` copies torn bytes. The atomicity of the install copies and attestations is not stated. The model makes `receipt` and `install i` single atomic primitives (`restore-model.py:332-358`), so it does not crash at the file primitives D3 and D7 name. | file:line as cited | Specify write to a temporary name, sync, rename, then `sync_directory` (or a checksummed receipt with a torn-file rule) for the receipt, each install copy and each attestation. Model a torn receipt and a torn install copy (the voter stays quarantined; activation stays rerunnable). Name the T4 power-cut test. | activation commit point | |
| F4 | yes | gap | this branch | The A3 and A4 gate rows cannot be run as written. A3: `run_pressure.py --kind` has no procedure for any of its seven kinds (how pressure is applied, which limit is hit, what refusal or selection is expected). "Selection", the first word of rc4-restoration A3, has no check. "Returns to the recorded baseline (`run_writers.drained`)" reads the authority's own `/health` counters and requires zero (`run_writers.py:58-94`): self-reported, not an independent census. Agent heap, mappings, descriptors and sessions have no independent measurement at all. The namespace census through `all:0` against producer receipts is independent and sound. A4: the power-cut test "at every restore file write" is not named, and "no open release-blocking row" names no check. | `restore.md:200-201`; `run_writers.py:58-94` | For each pressure kind, give the stimulus, the bound reached, the expected refusal or selection and the pass rule. Measure resource return outside the process under test (RSS, map count and descriptor count from `ps`/`lsof` or `/proc`, a directory walk) against a baseline taken before the stimulus. Name the A4 power-cut test and its job. | gate executability | |
| F5 | no (pending probe) | gap | this branch | The per-voter checkpoint, which the quest outcome and D6 name, is not in the model: `v.checkpoint` is set at `restore-model.py:323` and never read. Reordering activation and checkpoint therefore cannot fail the model. Probe 261229-195247-1a4bc5's `no-checkpoint` mutant shows whether that holds; if it SURVIVES, this is blocking. | `restore-model.py:323`; probe | Either state what the checkpoint guarantees (for example that D5's floor reads the checkpoint index, not a log replay) and have the model read it, or drop it from D6. | activation proof | |
| F6 | no | nit | this branch | A2 row: "leader death during bootstrap" names no job. `network.py:103` cites `PeerMesh`, which is at `:120`. | `restore.md:199` | Name the job; fix the citation. | gate executability | |

Non-blocking notes:

1. D2 does not say how to choose the source voter. The header records the applied index, so
   recommend exporting from the most advanced survivor, and have `restore` show it.
2. The model's agent I1 check compares configuration (`restore-model.py:236`), not the coordinator's
   frame check. That is acceptable as an abstraction, but it is tautological.
3. A restore-credential request to a quarantined voter in a group where another voter is already
   active can reach a quorum after a partial install and a restart. D5 and I3 bound the credential
   per voter, not per group. The probe's `restore-after-receipt` and `mixed-group` lines show
   whether such a state is reachable. If it is, say who still holds the credential after
   activation, and whether `install` must remove it first.
4. The document is about 2,700 words, over the design-doc ceiling. The contributor's ruling (the
   tables are required) is reasonable.
5. The quest file's A4 names `.campaign/detent/reviews/rc4-restoration-design.md`; this review is at
   `rc4-restore-design-design.md`, as the lead directed.
6. This review ran as a subagent, not as a session titled `detent · reviewer rc4-restore-design
   design`.

## Not run

- Probe 261229-195247-1a4bc5 was cancelled before it ran: its state is `cancelled` and it left no
  log. Someone other than me cancelled it. Resubmit the same script. Its results settle F5 and
  note 3, and show whether the double-crash and resume-liveness schedules hold. Each line that
  reads SURVIVES, and each failure in `double-crash` or `rerun-liveness`, is a required probe for
  the next round.
- No product code exists, so nothing was run against a voter, agent or relay. F1's relay path is
  read from code, not exercised.

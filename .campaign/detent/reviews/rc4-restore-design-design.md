# rc4-restore-design review: design

Round 1 (CHANGES at `0b7a18a05b64`, F1-F6) is in git at Detent:faf542c1 and Detent:ad600c53.

## Round 2

Commit: b50fc58eac10a2e733febde01988996747a388ac
Verdict: CHANGES
Date: 2026-12-29

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

Round 1's F1-F6 are closed by both the design and the model, not relabelled (table below). The
shape still holds. Three things block, and each needs about a paragraph and one model case:

1. F7: D5's start-up table refuses every ordinary voter's first start. Making that row match today
   reopens the stanza bypass that D5 says it closes.
2. F8: the Q6 floor covers bootstrapped namespaces only. A namespace first written after the restore
   starts again at position 1, so a stale `expected_namespace` can still match. This is a site of
   round 1's F2 class.
3. F9: the model's evidence against keeping `cluster` (Q1 b) contradicts the model's own Q5 (a) and
   Q6 (a), and Q1 is the decision this quest exists to make.

### Round-1 closure

| ID | Closed? | How |
|---|---|---|
| F1 | yes | D1 and T1 build `restore found`: the triple, a CA per cluster, three `spiffe://<cluster>/detent/node/` certificates (`founding.cc:310-314`), the configurations and the restore credential. Q3 names the command. `reset_clients` (`restore-model.py:523-539`) offers the reset relay an old voter's layouts first. The `old-ca` ablation fails I1 and I6 (261229-204204-2d309b). Q5's three options are honest; F14 adds a fourth. |
| F2 | yes, except one site (F8) | The floor entry is sound for keys and for restored namespaces. A key's revision is the group revision (`state.cc:380-382`). A namespace position never exceeds the group revision, so one era of R bounds both, and every stale `expected_revision`, `expected_namespace` and `absent_namespace_revision` (`state.cc:313-319`) fails closed. The format change (a new entry kind and an image field under `service_runtime.cc:96-98`) is stated. The `revisions-restart` ablation fails I1. |
| F3 | yes | D3 and D7 write a temporary name, sync it, link or rename it, then sync the directory, and a torn temporary is never read. The model makes each write four primitives, and `drop` loses names that were never synced (`restore-model.py:357-392`). It crashes between the receipt and each install, and between each install and each start. `receipt-in-place` and `install-in-place` fail I6 (2d309b). The marker site is F11. |
| F4 | yes | Each of the seven kinds now has a bound, a stimulus and a pass rule. Selection, the census and the resource return are each defined and measured outside the process under test. `test_restore_power_cut` runs on `tests/support/power_cut.hh`, which is faultfs, so a missing directory sync shows up. F15 is a nit. |
| F5 | yes | `receipt_valid` reads `v.checkpoint` (`restore-model.py:146-162`), and D6 states what the checkpoint guarantees. The `no-checkpoint` and `checkpoint-after-receipt` ablations fail (2d309b). I judge the two surviving mutants in F10 and F12. |
| F6 | yes | `network.py:120` resolves, and the A2 row names `test_system_restore_leader_death`. |

### Evidence I relied on

- 261229-204204-2d309b (model, done, exit 0, at `39efd0fa`, whose model and doc are identical to
  this head's; only the journal differs): 55,337 runs at `none` with no failure, 53 primitives,
  and each of the 21 ablations fails with the invariant the doc's table names. I read its log
  whole.
- 261229-204204-bd91b2 (doc): `test -s` only. I read the document against the code myself.
- 261229-204143-f790da, the contributor's probe at `ad470181` (model identical to this head's): it
  detects `no-checkpoint`, `peer-unfenced`, `no-distinct-stores`, `no-store-binding`, `no-floor`,
  `start-before-install` and `restore-after-receipt`. The `restore-after-receipt` case is a voter
  rolled back past the seal that still admits the restore credential. It cannot commit, because its
  peers hold the seal and the state refuses a reopen (D4). That answers round 1's note 3 as the
  journal says. `checkpoint-after-attest` and `no-store-mismatch` survive (55,337 runs each); I
  judge them in F10 and F12.

### What I checked myself

- I checked each new citation against the worktree and the pins: consensus `checkpoint.h:103`,
  `admission.h:49-58`, completion `io.h:259-261`, and every gate-row reference. All resolve.
- Probe 261229-205008-cb820e
  (`.scratch/detent/review-rc4-restore-design-r2/probe_r2.py docs/design/restore-model.py`, done)
  makes eleven source edits to the model and runs `none` on each. The baseline holds (55,337
  runs).
  1. F7: `row2-as-today` fails I2 (480 failures, from `no-stanza` after a crash before a first
     start). `row2-as-today+marker-at-root` holds (53,993 runs).
  2. F11: `marker-unsynced` fails I2 (432 failures, from `restart` after a crash that dropped the
     marker's name).
  3. F12: `i7-running`, which applies I7 to quarantined voters as well as active ones, fails 1,680
     times, all from `clone`. Adding the swap recovery fails 1,712 times: the clones, plus a swap
     in the window where the marker holds only the job (crash 11). Without the "another store"
     row it fails 3,432 times, a swap at any point. With I7 on active voters only, the swap and
     the missing row hold, which is why the contributor's mutant survives.
  4. F10: `activate-from-attestations` holds (51,617 runs). Adding `checkpoint-after-attest` fails
     I6 2,272 times, with a voter stranded quarantined. `checkpoint-after-attest` under the model's
     own resume holds, as the journal says.
- Probe 261229-205138-26b86b (`probe_q1.py`, done) runs `keep-cluster`, `old-ca` and
  `relay-mirror` twice. As committed, all three fail. With the agent's I1 check gated on the CA
  and its `Ahead` check gated on the floor, `keep-cluster` holds: 55,336 runs, 0 failures. Both
  `old-ca` (I1 and I6 at the relay) and `relay-mirror` (I6) still fail (F9).
- By reading, for F8: with positions enabled, an unseen name starts at position 1
  (`state.cc:169`, from `Namespace{}`), and `expected_namespace` compares the number alone
  (`state.cc:313`).

### Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F7 | yes | defect | this branch | D5's row "absent / absent: with the stanza, marker, store, quarantined; without it, refused" (`restore.md:97`) refuses every ordinary first start. Founding stages configuration only (`founding.cc:306-331`) and requires an empty store (`:150-162`); the voter creates its store at first start (`service_runtime.cc:1007-1019`). The same row refuses a new member that later joins the restored group. If the row is made "as today" instead, a restore target first started without its stanza creates an empty store and serves ordinary credentials, which is the stanza bypass D5 says it closes. The model hides this: its voters are all restore targets, so the refusal at `restore-model.py:175-177` never meets an ordinary voter. | cb820e: `row2-as-today` fails I2 (480); with `marker-at-root` it holds; file:line as cited | `restore found` writes the job-only marker into each root's history directory, so no restore target exists without a marker. Row 2 becomes today's first start, and the "job only / absent" row refuses a target without its stanza. In the model, `found` writes the marker, and `start`'s no-marker, no-store, no-stanza branch creates an ordinary active store. `row2-as-today` without `marker-at-root` is the fails-without. Once the marker comes from `found`, say whether Q2's stanza still carries anything the marker does not. | start-up table covers every voter | |
| F8 | yes | gap | this branch | Q6 (a) sets "every namespace's first position" in the first bootstrap entry (`restore.md:263-265`, D4 `:86`). A namespace first written after the restore, such as one deleted before the cut (tombstones are not restored, D4) or one created after it (Limits 1), starts at position 1 (`state.cc:169-175`). `expected_namespace` and `absent_namespace_revision` compare the number alone (`state.cc:313-319`). So a client holding an old position for that name matches once the new group reaches it, which is the lost update F2 names. `stale_match` (`restore-model.py:235-239`) checks bootstrap entries' group revisions only. | file:line as cited | Make the floor a standing rule in the state: every first position, and every position after a drop, is at least the floor. Record it in the image field Q6 already adds. Model a namespace first created after activation and offer it an old-group position. A floor applied to bootstrapped namespaces only is the fails-without. | restore-visible semantics (round 1 F2's class) | |
| F9 | yes | gap | this branch | The evidence against Q1 (b) contradicts the model's own Q1 (a), Q5 (a) and Q6 (a). Under Q6 (a), every new position is at or above the floor, which is above the old head, so `select_answer` cannot answer `Ahead` (`session_frames.cc:35-38`). New incarnations digest the new context (`state.cc:131-147`), so the agent gets a full copy. Under Q5 (a), the agent reaches an old voter only through TLS with its `ca` (`detent_delivery/configuration.cc:74,144`), and TLS refuses the old CA. The model ignores both. Its agent I1 check (`restore-model.py:295`) ignores the CA, and its `Ahead` (`:310-313`) ignores the floor. So the ablation row "keep `cluster` (Q1 b): I1; I1 and I6 (agent `Ahead`)" (`restore.md:158`) is an artifact. Relays need a fresh mirror under both options, because their seal is a log index (`service_runtime.cc:1455`, `namespace_relay.cc:263-264`). The abstract's "fails on today's code" is true only for code that Q6 (a) changes. | 26b86b: `keep-cluster` holds (55,336 runs, 0 failures) once the agent checks match the code; file:line as cited | Rewrite Q1 (b). With Q5 (a) and Q6 (a), keeping `cluster` costs agents and relays what (a) costs, less one configuration field. What (a) adds is a second fence (the frame check, against a CA bundle or reuse of the old CA) and an explicit reset. Recommending (a) can stand on that. Make the model's agent checks follow the CA and the floor, as `probe_q1.py` does, and report what `keep-cluster` then breaks, if anything. | owner-option evidence | |
| F10 | no | nit | this branch | The `checkpoint-after-attest` survivor is harmless only under the model's resume, which always reruns the whole verification (`restore-model.py:577-581`). Rerunning `restore activate` alone on the attestations already on disk, which D7's "verification and activation rerun" allows, makes the order load-bearing: an attestation whose checkpoint is missing yields a receipt that strands its voter. D6 already states the order, so the design is right. | cb820e: `activate-from-attestations+checkpoint-after-attest` fails I6 (2,272); each alone holds | Have the model's resume try `activate` on the attestations on disk before reverifying. That kills the mutant. | activation proof | |
| F11 | no | nit | this branch | D5 says the marker is written "by an atomic replace" (`restore.md:91-92`). The marker must be durably named before the store exists. If a crash keeps the store but loses the marker's name, the voter reads row 1, starts as an ordinary voter and serves unproven. The model writes the marker atomically and never drops it. | cb820e: `marker-unsynced` fails I2 (432) | Say that the marker is written as the format stamp is (`service_runtime.cc:250-265`: temporary, sync, rename, directory sync) before the store is created. A4's power-cut row covers it on faultfs. | activation commit point | |
| F12 | no | gap | this branch (row); main (clone) | The journal's argument for the `no-store-mismatch` survivor holds for activation only: the receipt's store binding refuses activation. A quarantined voter is a consensus member, though. A voter whose journal was replaced, for example restored from another voter's backup, while its history and marker were kept, would vote from another member's term and `voted_for`. D5's "another store" row is what refuses that, and the model's I7 checks active voters only (`restore-model.py:288-290`). A whole-directory clone, marker included, runs two members on one store under the design too, because nothing binds a directory to its voter id. So does a journal swapped in while the marker holds only the job, because the "job only / present" row adopts whatever store it finds. Ordinary voters on main have no marker at all, so the design narrows this hazard rather than adding it. | cb820e: `i7-running` fails 1,680 times (clone); `+swap` 1,712; `+swap-no-mismatch` 3,432; I7 on active voters only holds; file:line as cited | Keep the row. Extend I7 to every running voter, add the swap recovery, and record the voter id in the marker, so the row is tested and a clone is refused. The clone hazard on main is a hunt candidate. | start-up table covers every voter | |
| F13 | no | gap | this branch | Q6 (a) does not say who proposes the floor entry or where R comes from. The quarantine route set (`restore.md:103-104`) has no route for it, Q2's stanza has only `job` and `artifact_sha256`, and both are frozen contracts. D4's refusal to reopen also needs the replicated state to know which producer is the restore principal, and the credential kind exists only in configuration. | `restore.md:86,103-104,241-243,263-266` | State both: for example, the stanza carries the header's `revision` and the leader proposes the floor before the restore `/open`, and the floor entry names the restore producer. Note the bound: a group never issues 2^48 revisions. | restore-visible semantics | |
| F14 | no | nit | main | Q5 lacks a fourth option: the relay checks the upstream certificate's SPIFFE URI against its own configured `cluster`. The relay already has that field (`detent_relay/configuration.cc:85`), and node certificates carry the cluster (`founding.cc:313-314`). That needs no wire change, works with the old CA, and closes the identity-free layouts path (`http_upstream.cc:241-256`, `namespace_relay.cc:280`) for every relay, not only reset ones. That path is a main gap and a hunt candidate. | file:line as cited | Add it as Q5 (d). It is the owner's call. | client fence on old identity | |
| F15 | no | nit | this branch | Three gate details. A3's `pressure-*` jobs are "strict, 30 min each", the strict cap, where the command is stopped (exit 124): budget 25 minutes or split them. A4's "every RC-4 row reads landed" names no check: RELEASE_MAP marks rows ✔, ◐, ○ or ✘, and `campaign verify` does not read it. RC-4 row 7 (membership change by export/import) is outside this design, so A4 depends on another quest. | `restore.md:189-190`; `.campaign/detent/RELEASE_MAP.md:137-148` | Name the check, and the quest that closes row 7. | gate executability | |
| F16 | no | nit | this branch | `catch_up` (`restore-model.py:509-521`) has no crash point and no probe, so "the resume is crashed again at each of its primitives" excludes the quarantined restart. The status line narrates history ("folding in the design review's F1-F6"). D4's "a new attempt founds fresh roots" should also say that the attempt needs new voter directories, because the old ones refuse under D5's row 5. | `restore.md:3-4,87,148-150` | One crash point per catch-up start; plain present-tense status; one clause in D4. | activation proof | |

Non-blocking notes:

1. Length: the doc is 3,050 words, over the 2,000 ceiling. Cutting it to about 2,500 needs no lost
   content:
   1. The Model section's prose (`restore.md:146-154`) restates the model's docstring: keep two
      sentences and the ablation table.
   2. Drop "What changed" rows that restate a D-section (`keep or change cluster`,
      `one completion receipt`, `normal credentials`).
   3. Say once, in Q5, that the CA is the relay's only fence (also in D8 and the Abstract).
   4. Drop "What review should check", which is stale after this round.
   5. Drop the status line's history.
   The gate, pressure and ablation tables earn the rest.
2. F8's class is round 1 F2's, so the tool opens a converge item. The fix is one rule and one
   model case.
3. This review ran as a subagent, not as a session titled `detent · reviewer rc4-restore-design
   design`.

### Not run

- F8 has no model probe: the model has no namespace created after activation. It rests on the
  file:line cited, and its fix's model case is its test.
- No product code exists, so nothing ran against a voter, agent or relay.

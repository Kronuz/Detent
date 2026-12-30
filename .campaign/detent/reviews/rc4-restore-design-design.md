# rc4-restore-design review: design

Rounds 1 and 2 (CHANGES at `0b7a18a05b64`, F1-F6, and at `b50fc58e`, F7-F16) are in git at
Detent:faf542c1, Detent:ad600c53 and Detent:053d3798.

## Round 3

Commit: 3c6510a6e757a0b916e62bad8a6848052ba0f4ac
Verdict: CHANGES
Date: 2026-12-29

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

Round 2's F7-F16 are closed or carried into this round's rows (table below). D9's rows refuse as
stated, though three name an ablation that does not test them (F19, F20). I swept what a client,
agent, relay or producer holds across a restore from the stored and wire formats, not from D9, and
found two rows missing. Both block, as missing rows:

1. F17: an `all` agent's directory position. It restarts with the new group, and a voter answers
   from a stale position whose cluster matches its own. Q1 (a) refuses it through R1. Under (b) the
   floor misses it, so Q1 (b)'s "the model passes" holds only because the model has no directory
   cursor. This is the third site of round 1 F2's class.
2. F18: an agent's entries for namespaces the new group never answers, lost after the cut or
   dropped before it. No frame ever names them, so a reset agent serves the old group's data
   indefinitely, under (a) and (b). Today's binaries do it (4b6bd2), and the model fails I1 in
   57,968 of 61,369 runs once its agent holds such a namespace (de4a72 V2).

The design's shape is right, and so is the quest. Each fix is one D9 row, one rule and one model
case, and D1-D7 do not change. The method is what failed: D9 was written from the model, and the
model holds only what D9 names. Deriving D9 from the formats a client stores
(`include/detent/cursor.hh`, `include/detent_local/store_table.hh:24-60`, the mirror table at
`src/detent_relay/layout.cc:122-200`, the producer state at `src/detent_agent/producer.cc:156`), and
the model's held client state from D9, closes the class rather than this round's two sites.

Task 4: the relay gap is on main too, without a restore, by two paths (F22, a hunt candidate). The
agent has the same gap on main when it is reconfigured to another cluster (F21).

### Round-2 closure

| ID | Closed? | How |
|---|---|---|
| F7 | yes | `found` writes the marker into each root (`restore.md:91-98`). The row "absent / any" is an ordinary voter as today, both founding's voters and members added later (`:103`). The model's markerless start is today's first start (`restore-model.py:219-228`), and `marker-at-start` fails I2 (fb531d). With no stanza there is no stanza bypass; Limits 4 names removing the marker as a privileged bypass. |
| F8 | yes, with a missed site (F17) | F is a standing rule (`restore.md:165-167`), so R4 and R5 refuse; `floor-bootstrap-only` and `absent-zero` fail I1 (fb531d). The rule covers positions, the group revision and generations. It does not cover the directory position. |
| F9 | partly (F17, F23) | Q1 (b)'s points 2 and 3 (`restore.md:271-273`) hold. Under (b) the CA is an agent's only fence: its frame check compares a cluster that (b) keeps (`coordinator.cc:455-456`), and Q5 (d) reads that same cluster. The per-cluster producer file is reused, and F refuses its old generation (`session_fenced`, `producer.cc:304`). Point 1 omits a discard that needs no wire change (F23). The list omits F17 and F18. Its opening claim, that the model passes with (b) once relays take fresh directories, holds only without a directory cursor (de4a72 V4). |
| F10 | yes | The resume runs `restore activate` on the attestations already on disk first (`restore-model.py:677`), and `checkpoint-after-attest` fails I6 (fb531d). |
| F11 | yes | The marker is published whole, as the format stamp is (`restore.md:94-98`, `service_runtime.cc:250-265`), and `marker-unsynced` fails I2 (fb531d). |
| F12 | yes | `found` draws the voter id and the storage identity into the marker (`restore.md:94`). `store-unnamed`, `no-voter-id` and `no-store-mismatch` fail I7 (a swap, a clone, a swap), and `create-missing` fails I7 (a wipe) (fb531d). |
| F13 | yes (F24 is a nit) | The quarantined leader proposes the floor entry before it admits `/open`, with R from the marker, and the entry names the restore producer (`restore.md:77-81`). The 2^48 bound is stated (`:166-167`). |
| F14 | yes | Q5 (d) (`restore.md:298-301`). F22 answers its main half. |
| F15 | yes | The pressure jobs run 25 minutes, A4 checks RC-4 row 5 by `grep`, and row 7 is left to its own quest (`restore.md:215-216`; `.campaign/detent/RELEASE_MAP.md:143,145`). |
| F16 | yes | Catch-up starts are crash points (`restore-model.py:593-606`), the status line is in the present tense (`restore.md:3-5`), and D4 requires new voter directories (`:89-90`). |

### Evidence I relied on

- 261229-213637-fb531d (model, done, exit 0, at `35838e0e`; its model and document equal this
  head's, and only the journal differs): 54 primitives, 61,369 runs at `none` with no failure, and
  each of the 29 ablations fails with the invariant D9 and the Model table name. I read its log
  whole. Three of those failures are not for the stated reason (F19, F20).
- 261229-213638-7d27cf, the contributor's Q1 probe (`.scratch/rc4/probe_q1_r3.py` in the
  worktree): with every relay on a fresh directory, `none`, `keep-cluster` and `mirror-unlabelled`
  hold (61,368 runs), and `old-ca` fails I1 and I6. I accept it for the model as committed. F17
  shows that the model lacks the state that makes `keep-cluster` fail.
- 261229-213636-486e59 (doc): `test -s` only. I read the document against the code myself.

### What I checked myself

The sweep (task 1): every value a client, agent, relay or producer holds across a restore, read
from the formats, against D9.

| Held across a restore | Holder | Where | D9 |
|---|---|---|---|
| `cluster`, `group`, `epoch` | producer bodies, peers, the producer state file's name, agent and relay configuration | `service.cc:302-308`, `producer.cc:156`, `coordinator.cc:455-456` | R1 |
| CA, node certificates, pins | every client, peers | `http_upstream.cc:85-140` (chain and hostname), `founding.cc:310-314` | R2 |
| `expected_revision`, `expected_namespace`, `absent_namespace_revision` | SDK, producers | `service.cc:326-343`, `state.cc:313-319` | R3, R4, R5 |
| group revision in results | SDK callers | `state.cc:380-382` | R6 |
| generation, sequence, open nonce, the request in flight | the producer state file | `producer.cc:156,283-307` | R7 |
| `NamespaceCursor` cluster, incarnation and position | agent store entries, relay rings | `cursor.hh:19`, `store_table.hh:24`, `namespace_relay.cc:189` | R8; the position through F (`session_frames.cc:36-37`) |
| `DirectoryCursor` cluster and position | an `all` agent's store table | `cursor.hh:27-31`, `store_table.hh:58`, `namespace_session.cc:88-90` | none: F17 |
| entries of a namespace the new group lacks | agent store | `frames_export.cc:42`, `coordinator.cc:612-616,725-741` | none: F18 |
| mirror table (seal, layouts, files), rings, Next's seal stamp | relays | `layout.cc:122-200`, `namespace_relay.cc:146-151`, `namespace_session.hh:31-33` | R9, R10 |
| term, index, votes, voter id | old voters | `peers.hh:10-18`; D5's voter id | R11 |
| session ids, leases, agent-local generation ids | one process; the agent store (the ids digest cluster and incarnation, `derived_ids.cc:47-48`) | `namespace_sessions.cc:24-45`, `agent_store.cc:580-611` | R12 |
| store sequence, slot, ordinal, root | agent store | `store_table.hh:24-60` | none needed: never compared with a voter's value |
| rollout buckets | readers | `include/detent/hashing.hh`: a digest of the name and key, with no group identity | none needed: stable across a restore, as intended |

D9 row by row (task 2):

| Row | What refuses it | Does its ablation fail for the stated reason? |
|---|---|---|
| R1 | `service.cc:302-308`, `peers.hh:10-18`, `coordinator.cc:455-456` | yes: `no-fence`, I1 (81) |
| R2 | TLS against the configured `ca` | yes: `old-ca`, I1 and I6 at the relay (2) |
| R3 | F (`restore-model.py:277-285`) | yes: `revisions-restart`, I1, "an old position matches" |
| R4 | F as a standing rule | yes: `floor-bootstrap-only`, I1 after a late write (6) |
| R5 | an unseen name answers F | yes: `absent-zero`, I1 (6) |
| R6 | nothing needs to: no request takes it (`service.cc:326-343`) | no: the model never checks it (`restore-model.py:274-299`), and `revisions-restart` fails on R3 and R5 (F20) |
| R7 | F on generations; under (a) the file is per cluster | yes: `generations-restart`, I1 (12) |
| R8 | R1 under (a) (`state.cc:155`); F under both, which puts every old position below the new cut (`session_frames.cc:36-48`) | no: the check flags the old incarnation whatever a voter answers (`restore-model.py:296-298`). Conditioned on the floor, it holds (de4a72 V1) (F19) |
| R9 | the mirror's recorded cluster (Q6 a) | yes: `mirror-unlabelled`, I1 and I6 (2). In the code a kept mirror's sessions answer 503 (`mirror_service.cc:223,306`; its sync is refused at `namespace_relay.cc:263-264`), while `/history/layouts` and `/history/file` serve it, ungated, to downstream relays (`mirror_service.cc:238-284`), so the model's I1 and I6 both hold |
| R10 | nothing needs to: names carry the incarnation (`history_format.cc:199-204`), so they never repeat, and a changed file is refused (`mirror.cc:221`) | not its own: it shares R9's ablation (F20) |
| R11 | R1 and R2 | yes: `no-fence` |
| R12 | nothing is held | yes: none |

Probes. The scripts are under `.scratch/detent/review-rc4-restore-design-r3/` in the home checkout.

1. 261229-220455-4b6bd2 (`probe_agent_reset_job.sh build`, then `run`). Its state reads "failed"
   with exit 1, which is the probe finding gaps; exit 2 would be a setup failure. It builds
   today's `detent-authority`, `detent-agent` and `detent` at this head and runs
   `probe_agent_reset.sh`. I read the log whole.
   1. Phase A: cluster 63 writes `ns:feature=42` and `gone:key=5`, and an `all` agent serves both.
   2. Phase K: a fresh authority keeps cluster 63 with a new group and epoch (Q1 b) and writes
      `ns:feature=84` and `fresh:key=9`. The agent takes `ns`'s full copy, but `fresh` is still
      absent after 10 s (F17), and it still serves `gone:key=5` (F18).
   3. Phase N: cluster 64 (Q1 a), with the agent reconfigured, writes `ns:feature=100`. The agent
      takes it and still serves `gone:key=5` (F18, F21). `--status` lists `gone` as durable in
      every phase.
   One CA serves every phase. Each old authority stops before the next one starts, so the CA does
   not change what the agent keeps.
2. 261229-221356-de4a72 (`probe_d9.py docs/design/restore-model.py`, done, exit 0) edits the model
   source and runs it:
   1. V0: `incarnation-kept` as committed fails I1 (12).
   2. V1: R8's check conditioned on the same cluster, the old incarnation and no floor. `none` and
      `incarnation-kept` hold (61,369 runs each), and `revisions-restart` still fails I1 (30).
   3. V2: the reset agent holds an old directory cursor and a namespace the new group never
      writes. The design as written fails I1 in 57,968 of 61,369 runs.
   4. V3: V2, plus an agent that drops entries of another cluster, with every relay on a fresh
      directory. `none` holds (61,369 runs). `keep-cluster` fails I1, since an agent cannot tell an
      old entry under a kept cluster, and I6 on the directory.
   5. V4: F18 set aside, with fresh relays as in 7d27cf and the directory cursor modelled.
      `keep-cluster` fails I6: "agent never learns the namespaces the restore created".
   6. V5: V4 with the directory head starting at F. `keep-cluster` holds (61,369 runs).

The branch changes nothing under `src/`, `include/` or `tests/` (`git diff main...3c6510a6`), and
main's copies of the cited files equal the branch's. Both probes and every citation therefore hold
for main.

### Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F17 | yes | gap | this branch | D9 has no row for the directory position: the `DirectoryCursor {cluster, position}` that an `all` agent stores (`cursor.hh:27-31`, `store_table.hh:58`) and sends as `all` (`namespace_session.cc:88-90`). The new group's directory starts again at 1 (`state.cc:172`, `state_administrative.cc:160,175`), and a voter announces only the entries above a stored position whose cluster is its own (`frames_export.cc:53-55`). Under Q1 (a), R1 refuses it: the cluster differs, so the voter answers from 0. Under (b), F misses it (`restore.md:165-167` floors positions, the group revision and generations): no namespace whose new directory position is at or below the stale one is ever announced, so the agent silently never learns it. Q1 (b)'s "the model passes with (b) once every relay takes a fresh directory" (`restore.md:265-266`) and 7d27cf both rest on a model with no directory cursor. | 4b6bd2 phase K: `fresh:key` is still absent after 10 s, and `--status` lists only `gone` and `ns`. de4a72 V4: `keep-cluster` with fresh relays fails I6. V5, with the directory head at F, holds (61,369 runs). | Add the row. R1 refuses it under (a) (`frames_export.cc:53`); under (b), the directory head also starts at F. Model an `all` agent's directory cursor (V4 is the fails-without) and add an ablation that restarts it. In Q1 (b), drop "the model passes" or add the directory floor to (b)'s cost. | restore-visible semantics (round 1 F2's class, third site) | F9's fix (the Q1 b claim); the row was never there |
| F18 | yes | defect | this branch | D9 has no row for what an agent holds of a namespace the new group lacks, whether lost after the cut (Limits 1) or dropped before it (D4 restores no tombstones). A voter sends no frame for a name it never created (`frames_export.cc:42`; `State::answer` is `Absent`, `state.cc:153-154`). The agent follows every name it stores (`coordinator.cc:612-616`). It drops one only on a `Dropped` frame or once it stops following the name (`coordinator.cc:725-734`), and nothing compares an entry's cluster with the configured one. So a reset agent serves the old group's value indefinitely, under (a) and (b). D8's "the authority answers a full copy" (`restore.md:138-141`) holds only for names the new group holds. This is R9's agent twin, and R9's discard has no agent counterpart. | 4b6bd2 phases K and N: `gone:key=5` is still served after both resets, and `gone` is durable in `--status`. de4a72 V2: I1 fails in 57,968 of 61,369 runs. | The missing row blocks. Which refusal fills it is the owner's call, in Q4: (i) the agent stops serving an entry whose cursor names another cluster than its configured one, either at once or once a complete directory from that cluster omits the name. This works under Q1 (a) only: V3 holds under `none` and fails under `keep-cluster`. (ii) A voter answers `Dropped` for a followed name it lacks when the cursor names another cluster or a position below F. This works under both. It rides in the same response as the directory update, which the agent applies with it (`coordinator.cc:725-741`); after that response the agent no longer sends such cursors (`namespace_session.cc:79`). (iii) Keep the behavior and state it in Limits, with an operator step: delete the agent's store at reset. Whichever is chosen, add the model case (V2 is the fails-without) and a `run_restore.py` negative with a namespace the new group lacks. | held state the new group never answers (new; R9 is its other site) | |
| F19 | no | nit | this branch | R8's ablation fails only because of its own premise. The check flags any cursor of the old incarnation (`restore-model.py:296-298`), whatever a voter would answer. In the code a delta needs the same cluster, the same incarnation and a position at or above the new history's cut (`session_frames.cc:36-48`). F puts every old position below the cut, so with the floor in place a kept incarnation still gets a full copy. R8's real refusals are R1 under (a) (`state.cc:155`) and F under both, as the row's `Ahead` clause already says. | de4a72 V0: the committed check fails I1 (12). V1: conditioned on the floor, `none` and `incarnation-kept` hold (61,369 runs), and `revisions-restart` still fails I1. | Name R1 and F as R8's refusal. Then either make the check conditional (V1) or drop `incarnation-kept` from the failing ablations (29 becomes 28). | model evidence matches the code | F8's fix (D9) |
| F20 | no | nit | this branch | Two more rows name an ablation that does not test them. R6: no request takes the group revision (`service.cc:326-343` parses only `expected_namespace`, `expected_revision` and `absent_namespace_revision`), and the model never checks it, so `revisions-restart` fails on R3 and R5 instead. R10: history file names carry the incarnation and positions (`history_format.cc:199-204`, `layout_export.cc:9-14`), so they never repeat across a restore, and a changed file under one name is refused (`mirror.cc:221`). | file:line as cited; fb531d's `revisions-restart` failures read "an old position matches" and "an old absence revision matches" | Mark R6 and R10 "none: nothing to refuse", as R12 is, or fold both into R12's line. | model evidence matches the code | F8's fix (D9) |
| F21 | no | defect | main | An agent reconfigured to another cluster, which is today's reset (W7), keeps serving the old cluster's namespaces that the new cluster lacks, by F18's mechanism (`frames_export.cc:42`, `coordinator.cc:612-616,725-734`). The W7 test (`tests/detent_delivery/test_managed_process.sh:184-206`) checks only `ns`, which the new cluster writes. | 4b6bd2 phase N, on main's code | Land F18's refusal where W7 lives, and give the W7 test a namespace the new cluster lacks. Hunt candidate. | held state the new group never answers | |
| F22 | no | defect | main | Task 4: yes, the relay gap exists on main without a restore, by two paths. Path 1: a relay whose credential and TLS trust admit a voter of another cluster (a shared credentials file, and a shared or bundled `ca`) reads that voter's layouts. Founding gives every cluster's nodes `localhost`, `127.0.0.1` and `::1` (`founding.cc:313-314`), so a local hostname check passes. The layouts carry no cluster (`http_upstream.cc:241-256`, `layout.cc:122-200`), and their routes take no triple (`service.cc:373-397`). The relay adopts the files (`namespace_relay.cc:280`), drops its own names that a higher-sealed foreign answer lacks (`:265-270`), and resets its rings to foreign incarnations (`:283-297`). All of that comes before the only cluster check, on frames (`:231`). That check fails the sync, but a failed sync never clears readiness (`mirror_service.cc:289-292,306,329-333`). So a relay that was ready serves the foreign layouts under its own cluster (`namespace_relay.cc:189`) to agents, whose only check is that label (`coordinator.cc:455-456`), and serves them ungated to downstream relays (`mirror_service.cc:238-284`). Path 2: a relay reconfigured to another cluster keeps its mirror. The table records no cluster, start-up loads any table (`mirror.cc:119-160`), the rings are rebuilt from it (`namespace_relay.cc:146-151`), and the layouts and file routes keep serving it while every sync fails on the lower seal (`:263-264`). | file:line as cited; not run | Q5 (d), checking the upstream certificate's SPIFFE URI against the relay's `cluster` (`src/detent_relay/configuration.cc:85`), closes path 1 with no wire change. Q6 (a)'s mirror cluster closes path 2. Clearing readiness when a sync fails after adopting, or checking the frame cluster before adopting, stops the serving on both paths. Hunt candidate. | client fence on old identity (round 2 F14) | |
| F23 | no | nit | this branch | Q1 (b)'s point 1 (`restore.md:268-270`) offers only an unenforced fresh directory or a wire change. A third option needs no wire change: the mirror table also records the digest of the relay's configured `ca`, which Q5 (a) changes at every restore, and a relay discards a mirror recorded under another `ca`. Its cost is that a CA rotation without a restore also discards the mirror. This weakens point 1, but F17 and F18 strengthen the case for (a) more, so the recommendation stands. | `layout.cc:122-200` (the table's fields); `restore.md:292-293` (Q5 a) | Name the option in point 1, or say why not. The owner's call. | owner-option evidence (round 2 F9) | F9's fix |
| F24 | no | nit | this branch | D4 has the quarantined leader propose the floor entry "as a leader proposes the enabling entry today" (`restore.md:77-79`), but it does not say in which order the two land. An empty group's leader proposes the enabling entry too (`service_runtime.cc:1438-1452`). Before enabling, a write's position is the group revision plus one (`state.cc:165-166`). Enabling keeps each stored revision as the starting position, sets seal 0 and draws the incarnation seed (`state_administrative.cc:112-118`). Positions stay above F in either order once the floor sets the group revision, but under (b) F17's directory floor must land before the first directory entry. | file:line as cited | One sentence: the enabling entry, then the floor, then `/open`. Or carry F in the restored group's enabling entry, which removes one entry kind. | restore-visible semantics | F13's fix |

Non-blocking notes:

1. Length: 3,813 words by `wc`, against the 2,000-word ceiling. These cuts lose no content:
   1. The gate rows, the pressure table and the build steps (`restore.md:209-250`, 735 words) are
      rc4-restoration's plan. Move them to a linked sibling, such as `docs/design/restore-gates.md`,
      and keep one line per gate row, saving about 630 words. Whether a linked file satisfies A2
      is the lead's call.
   2. "What changed since the blueprint and STAGE6" (`:197-207`, 135 words) is history. The journal
      and the commit carry it, and the status line already names what the design supersedes.
   3. The Model table (`:184-195`) repeats each D-section's ablation. Name each ablation beside
      its rule, as D9 does, and keep the run command and the counts, saving about 150 words.
   4. Q2-Q6 (`:277-309`, 394 words) restate their D-sections. Make them one table (question,
      options, recommendation) and keep Q1's paragraph, saving about 200 words.
   5. D8 (`:136-145`) restates R1, R2 and R9 with their citations. Two sentences are enough,
      saving about 60 words.
   With F17's and F18's rows added, these reach about 2,600 words. What stays over the ceiling is
   D5's and D9's tables, which the design-doc skill counts as dense.
2. F17's class is round 1 F2's (its third site), so the converge item opens.
3. `campaign status` lists 4b6bd2 as failed at this head. That failure is F17 and F18, the
   probe's intended exit 1, not a setup or tool failure.
4. This review ran as a subagent, not as a session titled `detent · reviewer rc4-restore-design
   design`.

### Not run

- F22 rests on file:line only. Nothing ran with two clusters sharing a CA and credentials, or with
  a relay reconfigured over its old mirror. The hunt's first job is that run.
- F18's option (ii) is argued from `coordinator.cc:725-741` and `namespace_session.cc:62-90`. It is
  not modelled, and nothing ran against it.
- No product code for D1-D7 exists. The probes ran today's binaries and the model.
- I did not rerun fb531d, 7d27cf or 486e59, as the lead asked.

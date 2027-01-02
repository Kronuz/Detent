# rc4-restore-design review: design

Rounds 1 to 4 (CHANGES at `0b7a18a05b64`, `b50fc58e`, `3c6510a6` and `4c79c64d`, F1-F32) are in git
at Detent:faf542c1, Detent:ad600c53, Detent:053d3798, Detent:2076f9e7 and Detent:7a0c1310.

## Round 5

Commit: 282ab6ddab34302db4ef2806407c51170100e2ba
Verdict: CHANGES
Date: 2027-01-01

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

The shape holds. The reset is the new group's answer, applied through a publish every release
already makes, and no finding of rounds 1 to 4 survives as it was filed but the compat half of
F26 (3). Two statements the revision rests on are not what the code does, and each fails a run:

1. F33: the total answer keys on each cursor's cluster, and a session request carries one cluster.
   An entry whose cursor the request does not carry is never answered in two cases, and is answered
   in full on every `next` in a third. A voter answers whole, so the voters are safe but for a
   failed entry. A relay answers name by name, so a store behind one holds two clusters as a matter
   of course.
2. F34: D6 waits for a seal entry after the close. The leader proposes one only while changes are
   unsealed, and a close is not a change. When a seal already covers the last transaction, which a
   timer that fires about every second of a bootstrap can do, the restore never activates.

F35 is text: the compat row still contradicts the revision in three sentences. F33 is in the class
the converge item ruled on, so the item opens again. The fix I would try first, F33 (a), states
the rule on what the wire carries and stays inside the architect's shape, with no client code.

The lead's four risks:

1. Class closure: not yet. One rule covers every holder whose cursor reaches the source. That is
   every entry on the voters but a failed one. Behind a relay it is every entry answered at the
   agent's first response, and later only one whose name the relay still holds. F33 lists the
   rest. Hunt row 141 closes under T0 on the same terms, and row 142 by the stamp, Q5 (d) and the
   gate.
2. Past O1's bound: F33 (1) and (2) are holders with no end. The not-ready relay stays closed (D8
   item 2; `layouts-ungated` fails I10), at a cost on a two-tier chain that is the owner's (F36).
   The checkpoint's seal stays closed for safety, since a voter sealed below the close attests
   unequal, and it opens a liveness hole (F34).
3. Crash and fence model: it crashes after each of its 64 primitives and each of the 41 ablations
   fails at its row's key (bc8c20). Three of its rules are not the code's: the seal after the close
   is a step and not D136's rule (P2), a resume that cannot finish is not an I6 failure (P1), and
   the exchange reads each name's own cluster and publishes a name at a time (P3). The text matches
   the model on the first and the third, so both are wrong together.
4. Compatibility: O1 to O3 read as accepted. Release-1 agents and producers need no code under
   F33 (a). Relays at rc4 (O2) are in Limits 5, and a restored group never on release 1 (O3) is in
   Contracts. The compat row lags (F35). One more user-visible change is in no question: the gate
   on a relay's layouts and files (F36). Q1 to Q6 stay the owner's; F33 (b) or (c) would add one.

### Round-4 closure

| ID | Closed? | How |
|---|---|---|
| F25 | yes, for an entry the answer reaches (F33) | W10 (`restore.md:203`); D8 publishes in the entry's slot (`:126-130`). Handles at both releases stay open in all 32 combinations, and `answer-today`, `answer-dropped`, `drop-at-load` and `store-removed` fail at `reader.attached` (bc8c20) |
| F26 (1) | yes | The stamp is a file beside the table, outside the codec `/history/layouts` shares (`:146-152`); no wire change |
| F26 (2) | yes | D4: the image names the restore producer (`:70-72`), under a magic release 1 refuses (`:213-216`) |
| F26 (3) | in `restore.md`, not in the compat row (F35) | Contracts and O3 (`:213-220`) |
| F27 | yes for relays; for agents on the same terms as rc4 (F33) | O2 and `relay-release1` (I8); W11 (`:204`). v1.0.0's request encoder is this head's, so F33 is release 1's too |
| F28 | yes | D8 gives 15.2 s at 100K and 754 s at 5M (`:162-165`); O1 is accepted (D283) |
| F29 | yes | The parse fails on a refusal whose mechanism does not own the row's ablation, and on an ablation that does not break its invariants at the row's key (`:176-177`; bc8c20) |
| F30 | yes | D8 cites `agent_store.cc:507-514`, the publish in the entry's slot |
| F31 | yes | I8 reads "answers" (`restore-model.py:68-70`); D8 item 4 says the old file stays, unused |
| F32 | yes, on main | Detent:aaa5f066. v1.0.0 lacks it (F38) |
| N1, a relay not ready serves layouts | yes | D8 item 2; F36 for its cost |
| N2, the checkpoint's seal | for safety only | F34 |
| N3, a layout a relay cannot serve | stated | It is one more way to a store of two clusters (F33) |
| N4, the empty entry of a lacked name | yes | Limits 3 |

### Evidence I relied on

- 270101-170610-bc8c20 (model, done, exit 0, at `be5f4bb7`). Its model and document equal this
  head's: `git diff --stat be5f4bb7 282ab6dd` shows the journal and `post-release-compat.md` only.
  I read its log whole: D9 has 20 rows and 20 keys, with 40 removals each caught; 32 combinations;
  64 primitives; 89,170 runs at `none` with no failure; each of the 41 ablations fails with its
  named invariants at its row's key; RESULT pass.
- 270101-170609-4d1dde (doc, exit 0): presence only. I read the document against the code myself.
- CI at the head: one workflow, "Unprefixed API", success (run 53215653592). The head changes
  documents only.
- The architect's probes at `4c79c64d`, 261230-014604-8f2066 (the shapes, 18 combinations each)
  and 261230-021133-bf77b6 (today's binaries: an agent moved in place takes the new cluster's full
  copy, an empty namespace reaches open handles as `missing`, and `gone` stays). dd2d46 repeats
  the first and the last at this head: "a fresh handle answers gone:key=5, ns:feature=100".

### What I checked myself

The sweep, by holder, from `src/` and `include/` at this head. Round 4's table stands for the
relay mirror, the producer file, memory, applications and trust. What changed is the agent's
entry, which the rule now reaches through a request. This is every state of one held entry after
the reset, against what the source holds, with T0 as designed:

| Entry after the reset | Voter (answers whole) | Relay (answers name by name) |
|---|---|---|
| old cluster's cursor, and the request names the old cluster | live: full copy; lacked or dropped: the empty copy. One response converts every entry | built: full copy; build in flight or layout failed: no frame, the entry stays; no layout: the empty copy |
| old cluster's cursor, and the request names the new cluster, so it is sent as the bare name | cannot occur | built: full copy; in flight: no frame; no layout, lacked or dropped since: nothing, for good (F33 (1)) |
| failed at startup, so no cursor | live: full copy; lacked or dropped: nothing, for good (F33 (2)) | the same |
| converted, and the request names the new cluster | today's answers | today's answers; a later drop sends no frame (`namespace_relay.cc:389`), as on main |
| converted, and the request names the old cluster | cannot occur | a full copy on each `next` (F33 (3)) |
| an `all` agent's directory cursor | restarts at 0 (`frames_export.cc:53`); the request names its cluster first (`namespace_session.cc:63-64`) | refused: a relay takes no `all` session (`mirror_service.cc:99-101`) |

The relay's lifecycle and activation, every state:

| State | What the revision does | Evidence |
|---|---|---|
| relay starts with a stamp of another cluster | discards durably, then stamps; a crash between discards again | `stamp-first` fails I8 (bc8c20) |
| relay starts with an unstamped mirror | adopts it as the configured cluster's; O2's procedure removes it first | `mirror-kept` fails I6 and I8; silent if skipped (note 3) |
| relay not ready | sessions get `source_behind`, as today; layouts and files are refused, which is new | `layouts-ungated` fails I10; F36 |
| relay ready, no layout, a cursor of another cluster | the empty copy | `answer-today` fails I8 |
| relay ready, layout held, build in flight or failed | no frame | not in the model (F33) |
| relay left on release 1 | keeps its mirror (Limits 5) | `relay-release1` fails I8 |
| the close, with changes unsealed | the leader seals after `seal_after` | S3 |
| the close, with the last transaction sealed | nothing follows | F34 (S2, P2) |
| a crash after the close, before the seal | the code's restarted leader seals if changes are unsealed; the model abandons the job, unchecked | P1 |
| a voter sealed below the close | attests unequal | `seal-uncovered` fails I10 |

Checks that hold:

- A voter's answer is the whole plan or an error (`frames_export.cc:30-70`; `service_runtime.cc:1289-1314`),
  and the agent applies a response in one cycle or not at all (`coordinator.cc:687-762`). So a
  listed or `all` agent on the voters converts every entry at once.
- The placeholder cursor at position 0 is never `Ahead`, and a later creation is another
  incarnation (`session_frames.cc:37-40`).
- D139's floor compares within one cluster (`coordinator.cc:699-705`), so it never holds back
  another cluster's copy. A failed recover, unlike a startup failure, asks with the entry's cursor
  (`:380-385`).
- Release 1 removes the stamp as a leftover (`mirror.cc:151-157`), and the stamp is outside the
  table's codec (`layout.cc:122-130`, `include/detent_relay/layout.hh:42-50`).
- A checkpoint captures the newest durable seal's state (`node.cc:122-128`), so a seal below the
  close would checkpoint an open restore session. D6's "unequal" is the right answer there.
- The Detent citations of D4 to D9, Contracts and Limits that I opened match at this head; the
  four I did not open are under Not run. The compat document's are at its own base,
  `Detent:4ee78678`, and match there.

Probes. The scripts are under `.scratch/detent/review-rc4-restore-design-r5/` in the home
checkout. Each states its prediction before it runs. I read every log whole.

1. 270101-182717-3d549b (`probe_model.py .`, done, exit 0, every prediction held). It loads the
   model unchanged and drives subclasses of its `Run`.
   - P1: of 2,528 resumes of the first combination, 1,992 have a quorum holding the close. 32 of
     those return False with no failure recorded, each after `close`, with no voter sealed at its
     log's end. I6 is checked only for a resume that finishes (`restore-model.py:1512`).
   - P2: as written the run finishes. With a seal on the last transaction and the code's rule for
     the next, no seal follows the close: seal 3 of log 4 on every voter, no receipt. With the
     close counted as a change, it finishes.
   - P3a: the wire's one cluster per request and one publish per response, in the model's own
     exploration: 7,048 runs, nothing fails. Whole answers make the wire's rule harmless.
   - P3b: a relay's build in flight and the ordinary writes between the agent's first answer and
     its next, with the model's per-name clusters: 16 runs, nothing fails.
   - P3c: P3b with the wire's rule. All 4 one-relay combinations end with
     `again=new, dropme=old@cluster0, gone=empty, late=new, ns=new` and I8 at `agent.dropped`,
     `agent.derived` and both handles. The 8 on the voters hold. The 4 through two relays hold
     too, because the model syncs the downstream relay first and the agent takes the new group's
     `dropme` before the drop reaches its relay.
   - P3d: P3c with the chain synced upstream first: 8 of 8 relay combinations keep the old
     group's `dropme`.
   - P4: the agent's entry of `gone` fails verification at the reset restart. In 32 of 32
     combinations the agent and both handles keep the old group's `gone` (I8 at `agent.lacked`,
     `agent.derived`, `reader.attached`). The control, with the entry verified, is clean.
2. 270101-185722-dd2d46 (`probe_binaries_job.sh`, done, exit 0, every prediction held), on this
   head's authority, agent and `detent`. 270101-181501-afcb86 is the same script before S4 and S5,
   and held too.
   - `test_delivery_namespace_session` passes. Its `request_bodies` case follows `a` of one
     cluster and `c` of another and encodes `c` as `["c"]`.
   - S1: a transaction left alone is sealed by one entry; `/health` `applied` reads 3, 4, 5.
   - S2: the close after that seal is applied at 6, and `applied` is still 6 after 5 s.
   - S3, control: a close straight after an unsealed transaction is followed by one entry, 9
     then 10.
   - S4: the timer does not wait for the writes to stop. A stream of 50 transactions over 11.7 s
     is interleaved with 9 seal entries (`applied` 11 to 70).
   - S5: so a transaction is sealed by the timer an earlier one started: the seal shows 821 ms
     after the last write. The close sent then is applied at 75, and `applied` is still 75 after
     5 s.
   - M1, control: an agent on cluster 63 alone draws 0 frames answers in 4 s.
   - M2: moved in place to cluster 64, which lacks `gone`, it holds `gone` of 63 and `ns` of 64.
     The voter gives 5,352 frames answers in 4 s and no idle answer, and the agent spends 2.2 s
     of CPU in those 4 s. Each answer is a full copy of `ns`, asked without a cursor. The two
     earlier runs gave 4,181 and 4,378.
   - M3, control: once cluster 64 holds `gone`, 0 answers.
3. Three earlier runs failed on the probes, not on the design:
   - 270101-180907-44666e: my switch was named `pending`, which `Run.__init__` overwrites
     (`restore-model.py:904`). No build was in flight, so P3c found nothing.
   - 270101-181355-750713: P3c predicted all 8 relay combinations, and the 4 through two relays
     hold for the reason above. 3d549b splits the prediction and P3d confirms the cause.
   - 270101-180909-19c084: S1 and S2 read `applied` before the entry just acknowledged was
     reported (3, 3, 5 and 5, then 6). afcb86 and dd2d46 read it once it advances. M1 to M3
     matched in all three runs.

### Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F33 | yes | defect | this branch | D8's total answer is for "a followed name whose cursor names another cluster" (`restore.md:132-137`), and a request does not carry that for every held entry. A session request names one cluster, the directory cursor's or else the first followed name's that holds a cursor, and sends a cursor of any other cluster as the bare name (`src/detent_delivery/namespace_session.cc:62-67,79`; pinned by `tests/detent_delivery/test_namespace_session.cc:362-385`; parsed with that one cluster, `src/detent_distribution_http/session_request.cc:138,158-162`; v1.0.0's encoder is the same). An entry that failed startup verification sends no cursor (`coordinator.cc:1053-1054,179-187,646-648`; `src/detent_local/disk_store.cc:508-511`). A voter answers whole, so a store on the voters never holds two clusters. A relay answers name by name: no frame while a page build is in flight (`namespace_relay.cc:421-422`) or for a layout it cannot serve (`:389`), and the agent publishes each response in one cycle (`coordinator.cc:687-762`). Behind a relay a store of two clusters is therefore ordinary, and three things follow. (1) A name with no frame at the agent's first response, then dropped in the new group before its build lands, is never answered: an earlier-sorted name has converted, its cursor is no longer sent, and the relay holds no layout. The agent and every open handle answer the old group's value for good. This is S9's own row. (2) A failed entry of a name the new group lacks is never answered, on a voter or a relay. (3) While the first-sorted cursor is the old cluster's, every converted live name is asked without a cursor and answered in full on each `next`, with no pause (`coordinator.cc:742-743,1098-1111`; a relay keeps no memory of a session's cursors, `mirror_service.cc:176-186`). One builder thread in arrival order makes that reachable with two agents of different lists. A relay upgraded after its agents took a release-1 answer heals an agent only when its first-sorted name is one the new group lacks (Limits 5). The model shows none of this: its source reads each name's own cluster, its agent publishes a name at a time (`restore-model.py:1225-1252`), no build is in flight and no entry fails. The abstract's "every agent and every open reader handle since v1.0.0 converges" and D8's "no agent, reader or producer code changes" rest on it | 3d549b: P3a and P3b hold, P3c 4 of 4 through one relay, P3d 8 of 8, P4 32 of 32. dd2d46: the pinned test passes; M2, 5,352 answers in 4 s, each a full copy, against 0 in M1 and M3. Reach: (1) needs a drop, and no route proposes one today (`state.hh:116`; tests only; T5 waits on operator-input-doors); (2) needs a damaged entry; (3) needs two agents of different lists behind one relay | State the rule on what the wire carries, and keep a store to one cluster. Options: (a) a source answers a request that names another cluster whole: every followed name in it, cursor or not, gets a full copy or the empty copy, and a relay answers `source_behind` until it can. Servers only, no wire or client change; an agent's first answer then waits for its slowest build. (b) rc4 agents send each cursor's cluster: a wire change that release-1 agents lack, so an O2 for agents, the owner's. (c) Keep name-by-name answers and state (1) to (3) in Limits as silent, the owner's. With any of them: the model's exchange takes one cluster per request and one publish per response, lets a build be in flight and an entry fail (the probe's `WireRun` has each switch), with an ablation per rule; T0 gains a test behind a relay with a build held; Limits names the store whose request names no cluster, every entry failed, which reads as a fresh agent | a held entry the new group's answer never names (the converge item's class) | round 4 (the total answer, R1) |
| F34 | yes | defect | this branch | D6 waits for "the seal entry the leader proposes after the close" and verifies "at the newest seal, which must be the log's end" (`restore.md:104-109`). The leader proposes a seal entry only while positioned changes are unsealed (`service_runtime.cc:1456-1470`), and a close counts none (`state.cc:179-184,290-295`). When a seal already covers the last transaction, nothing follows the close. Seals land all through a bootstrap: the policy cuts one at the entry that crosses a threshold (`state.cc:194-217`; 2,048 changes, 8 MiB, an eighth of the log's limits, `state.hh:29,34`), and the timer proposes one 1 s after the first unsealed change, with writes still arriving. So the last transaction is sealed before its close when a threshold falls on it, when the timer fires between the two, or when a leader dies around the close (A2's `test_system_restore_leader_death`). Every voter is then "sealed below the close", attests unequal and is "verified again" with nothing to change the outcome: the restore never activates, and a new attempt founds new roots and replays the whole artifact (D4). How often is arithmetic, not a run: for the timer, the gap between the last transaction and its close over `seal_after`, about 1% at 10 ms; for the byte threshold, up to one restore in 32 when 256 KiB batches outrun the timer. Four smaller faults in the same paragraph: a seal cut at the close itself is not "after" it; `/health` carries `applied` and `committed` and no seal index (`service_runtime.cc:843-849`), so the wait has no observable; "the log's end" is stricter than the journal's rule, "at or above the session's close", and false once a new leader's NoOp follows the seal (consensus `core_election.h:157-169`; not run); T2's row says "D6's seal in the authority" and not what changes. The model seals after the close as a step (`restore-model.py:1017-1022`) and checks I6 only when a resume finishes (`:1512`) | dd2d46: S2, the close is applied at 6 and `applied` is still 6 after 5 s; S1 and S3 are its controls; S4, 9 seal entries among a stream of 50 transactions over 11.7 s; S5, a transaction sealed 821 ms after it was written, by an earlier one's timer, and nothing after its close for 5 s. 3d549b: P2, under the code's rule the model never activates, and it finishes when the close counts; P1, 32 of 1,992 resumes with a closed quorum return False unchecked | Make the seal a rule, and wait on a state. Either the quarantined leader proposes a seal entry after the restore producer's close whether or not changes are unsealed (runtime only), or that close counts as a change. The second is a replicated rule, and every voter must count alike, so it holds only in a restored group, which release 1 never applies (O3). The host waits for a seal at or above the close, through a field `/health` gains, and D6 compares at the newest such seal. The model derives the seal from the rule (the probe's `SealRun`), adds its ablation, and counts a resume that cannot finish with a quorum closed as I6. T2 gains the test: a close after a sealed transaction is followed by a seal, with its fails-without | activation waits only on what the code guarantees | round 4 (revision 5's seal in D6, N2) |
| F35 | yes | gap | this branch | The compat row that Contracts rests on (`restore.md:218-220`) still contradicts revision 5 after Detent:282ab6dd. (1) `post-release-compat.md:142` reads "Replicated command. None.", while F and the restore producer ride the enabling entry and the image of a restored group under magics release 1 refuses (`restore.md:213-216`, Q6 (a)). (2) `:143-145,164-165,169` keep the `RestorePolicy` stanza and the barrier route, which revision 5 removed (`restore.md:7-8`). (3) `:169-171` lets X1's rollback restore K-1 "for an activated group, one with its receipt", one sentence before "A restored group never runs release 1 again (O3)". (4) `restore.md:218` cites `:158,167-168` as assuming "release 1 unchanged", which they no longer say. The journal's Blocked-on item asked for (1) and (3). Round 4's F26 (3) is closed in `restore.md` and open in the document of record | file:line. `git show 282ab6dd` changes `:158-160,166-167,170-171` only | Three sentences in the row, the lead's: the replicated formats of a restored group, a marker and no barrier route, and X1's rollback for a group never restored. Then `restore.md:218` cites the row as it reads. Class Minor and "Before-tag piece: none" stand: release 1 already refuses both magics | format changes against release 1's frozen surfaces (round 4, F26) | round 4 (F26 (3)'s fix, half made) |
| F36 | no | gap | this branch | D8 item 2 makes an rc4 relay serve `/history/layouts` and files "only once ready" (`restore.md:141-143`). Ready is a process's first sync (`mirror_service.cc:223-224`; the model's `relay_load` clears it). So a relay restarted while its upstream is down stops serving the mirror it holds to the relays below it, which today it serves (`mirror_service.cc:238-285`). Agents already wait for ready today, so this narrows a two-tier chain only. The hole the gate closes is smaller: a relay with no table of its cluster answering with an empty one. The change is user-visible and is in no question or Limit | file:line; not run | The owner's, never blocking. Options: (a) keep the gate as written and state it in Limits; (b) gate on a table adopted under the relay's stamp, which a restart keeps; (c) serve as today and order the resets in the procedure | a user-visible change outside O1 to O3 and Q1 to Q6 | round 4 (revision 5's gate, N1) |
| F37 | no | defect | main | An agent whose store holds entries of two clusters asks the names of the cluster its request does not name without a cursor, is answered a full copy of each on every `next`, builds it unchanged, and asks again with no pause (`namespace_session.cc:62-67,79`; `coordinator.cc:742-743,1098-1111`). On main that is the state hunt row 141 leaves whenever the first-sorted held name is the lacked one. A failed entry of a dropped name also stays failed on main, since `Dropped` needs a cursor (`frames_export.cc:46`; file:line, not run) | dd2d46 M1 to M3: 5,352 answers and 2.2 s of agent CPU in 4 s for a one-record namespace | A hunt row for the lead. T0's total answer ends it on the voters, and F33 behind a relay; a pause after a response that publishes nothing would bound it on its own | the cost of a store holding two clusters | |
| F38 | no | nit | this branch | W11 says a client's "code since v1.0.0 is this head's" (`restore.md:204`). `git diff --stat v1.0.0 282ab6dd` over the client sources shows 8 files and 432 insertions, and v1.0.0's `coordinator.cc` has no `unfollowed()`: Detent:aaa5f066 came later. So Limits 4's "A narrower list drops the name" holds from this head, and a release-1 agent keeps the name (round 4, F32). The paths D8 uses are unchanged: `agent_store.cc`, `src/detent_reader/core.cc`, `session_frames.cc` and the request encoder | `git diff --stat`; `git show v1.0.0:src/detent_delivery/coordinator.cc` | W11 names the unchanged paths. Limits 4 says a release-1 agent keeps a name its list drops | a claim about release 1's code | round 4 (W11 predates the merge of Detent:aaa5f066) |

Non-blocking notes:

1. D8's "every handle, attached or new, answers the new group's value" (`restore.md:165-166`) holds
   once the attach succeeds. A handle whose attach fails keeps its last generation with OK (D155).
2. A reset agent answers `missing` for a lacked name and a fresh agent `unavailable`. Those are two
   answers in one fleet, which Q4 holds against (c) only.
3. Limits 5 marks nothing silent. A relay reset with its release-1 mirror kept serves the old
   group's layouts under the new cluster with no refusal (`mirror-kept`).
4. Limits 4 names the agent's list and grants, not the relay's list. A relay refuses the whole
   session for a name it does not mirror (`mirror_service.cc:103-107`).
5. The model has `sessions-quarantine` and no ablation for a quarantined voter serving
   `/history/*` (D5).
6. D8 and Limits name no serving certificate for a relay. A reset agent trusts only the new CA
   (Q5 (a)), so a relay needs a certificate under it (`src/detent_relay/configuration.cc:152-153`)
   before its agents get a session.
7. Length: 3,827 words by `wc`, 2,460 outside tables; round 4 had 2,756 and 1,606. D9's table is
   525 words and the ruling requires it. A3's census and pressure table (181 words) still belong to
   rc4-restoration's quest file (round 4, note 1).
8. F33's class is the converge item's, so the item opens again (`references/review.md:83-87`).
   The shape stands. What is missing is the rule in the wire's terms, and F33 (a) adds no holder.
9. The three failed probe jobs are the probes' own, each root-caused above.
10. This review ran as a subagent, not as a session titled `detent · reviewer rc4-restore-design
    design`.

### Not run

These are the next round's required probes:

- F33 behind a relay, on binaries. No `detent-relay` ran and T0 is not built, so no binary sends
  the empty copy. (1) rests on the model under the code's rules (3d549b), and (3) on file:line
  and on M2's loop against a voter. After T0: an agent behind a relay with one build held, and a
  drop in between.
- F33 (3)'s size behind a relay. M2 is a voter and one record; the bytes a relay sends per `next`
  at 100K records are not measured.
- F34's frequency is arithmetic on `state.hh:29,34` and `seal_after`. S5 places the close by hand
  after the timer's seal: no run races a bootstrap's own close against the timer, and none reaches
  the policy's seal. The NoOp after the seal did not run.
- F36 rests on file:line.
- No v1.0.0 binary ran. The request encoder's identity rests on
  `git show v1.0.0:src/detent_delivery/namespace_session.cc` and the diff since v1.0.0.
- D1 to D5 and D7 keep rounds 2 and 3's text. I read them again and did not probe them again. Not
  read again: consensus `checkpoint.h:103` and `admission.h:49-58`, completion `io.h:259-261`,
  `offline_runtime.hh:8-64`.
- No product code for D1 to D8 exists, so the probes run today's binaries and the model.
- I did not rerun bc8c20 or 4d1dde, as the lead asked.

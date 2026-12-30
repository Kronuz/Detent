# rc4-restore-design review: design

Rounds 1 to 3 (CHANGES at `0b7a18a05b64`, `b50fc58e` and `3c6510a6`, F1-F24) are in git at
Detent:faf542c1, Detent:ad600c53, Detent:053d3798 and Detent:2076f9e7.

## Round 4

Commit: 4c79c64d7c736a27688b1404b98f0dc05d82a333
Verdict: CHANGES
Date: 2026-12-30

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

The rule closes round 3's sites at the agent, the relay and the producer, but it does not end the
class by construction. It reaches only a holder that loads at reconfiguration and runs T0's code,
and two holders do neither:

1. F25: an application's reader handle. A namespace that leaves the agent's table keeps answering
   from its last generation with `ok` for the handle's life, by the reader's own design. D8's
   publish never reaches the handle, and D9 has no row for it.
2. F27: release-1 agents and relays. Their code is this head's and never runs the rule.

Both are blocking and in the class the converge item ruled on, so the item opens again.

The lead's other questions:

1. The D9 parse catches drift between the document and the model, not a state missing from both.
   - In 741ca9, each of three single-side edits fails the run, naming `agent.lost` or the refusal:
     dropping S3's row, dropping its key, or changing its refusal in the document alone.
   - Removing S3 from both files passes every check, so D9 is as complete as the sweep behind it.
     F25 is a row the sweep finds missing.
   - Relabelling S3's refusal in both files also passes, because the label drives no mechanism.
   - Attribution is loose (F29). `cursor-kept` holds without S1, so it tests S1, and
     `cluster-blind` fails because no client compares. `dropped-only`, S3's ablation, takes its
     first I1 from `ns` (S2) and its I8 from S4's files: with S4 gutted it breaks only I1.
2. Q4 states the new clause's cost in neither direction. Attached handles see no gap; they see old
   values (F25). New handles see the caller's default for a whole cold bootstrap, relay tier
   included, and Q4 gives no size: 15.2 s at 100K records and 754 s at 5M, for one relay and one
   agent (F28).
3. Q1 (b)'s four items are right, but the list lacks the reader (F25) and release-1 clients (F27).
   Q6's "two format changes" are three, and one is a wire change, because the mirror table is the
   `/history/layouts` codec. Q1 (b) item 3's `ca` digest shares that codec (F26).
4. The new class is format changes checked against release 1's frozen surfaces (F26). My reader
   probe also found a defect on main, F32: a narrowed namespace list never drops a stored name. On
   length, the 2,756 words are 1,606 of prose and 1,150 of tables; the cuts are in note 1.

### Round-3 closure

| ID | Closed? | How |
|---|---|---|
| F17 | yes | S1 (`restore.md:147`); D8 resets the directory cursor (`:120-121`); Q1 (b) item 1 names the directory floor (`:237`). The model holds `agent.directory`, and `cursor-kept` fails I6 and I8 (3a5791) and holds without S1 (741ca9) |
| F18 | at the agent only (F25, F27) | S3 (`:149`) and D8 item 1. The model seeds `gone`, and `none` holds with it (3a5791). Its ablation is not S3's alone (F29) |
| F19 | yes | `incarnation-kept` is gone from the model and the document; S2 names the rule, with F ruling out `Ahead` (`:148`) |
| F20 | yes | W7 reads "none: no request takes it" (`:161`); R10's history files are in S7 (`:153`) |
| F21, F22 | yes | `.campaign/detent/hunt.md:140-141`; T0 (`restore.md:134-138,212`) |
| F23 | yes, but its "no wire change" premise falls with F26 (1) | Q1 (b) item 3 (`:239`) |
| F24 | yes | F rides the enabling entry (`:65-67`). That makes the entry a replicated-command change (F26) |

### Evidence I relied on

- 261229-230033-3a5791 (model, done, exit 0, at `a020040b`). Its model and document equal this
  head's: `git diff --stat a020040b 4c79c64d` shows the journal only. I read its log whole: D9 has
  17 rows and 17 keys, with 34 removals caught; 58 primitives; 70,233 runs at `none` with no failure;
  each of the 31 ablations fails with the invariants the document names; RESULT pass.
- 261229-230033-fc43bb (doc): `test -s` only. I read the document against the code myself.
- 261229-205010-51b449 (namespace-s9-image-writer suite at `a3b4883a`, done, exit 0):
  `test_reader_core` passed (test #242). Its `per_namespace` case asserts that "A namespace that
  left the table keeps answering from its last generation; a new handle has none"
  (`tests/detent_reader/test_reader_core.cc:392-395`). `src/detent_reader`, that test and
  `docs/mechanisms/reader-core.md` are byte-identical at `a3b4883a` and `4c79c64d`.
- 261229-220455-4b6bd2 (round 3's probe at `3c6510a6`, exit 1 by design, "PROBE DONE gaps=3"). Log
  line 797 reads "GAP M2 (agent store, new cluster): gone:key=5: the reset agent serves the old
  cluster's namespace the new cluster does not hold". `3c6510a6` and this head have the same
  `src/` and `include/`. Since v1.0.0 the delivery, store, relay and reader sources are unchanged,
  and the agent's `managed_host.cc` gained start-phase logging only.

### What I checked myself

The sweep. I read every state that a client, agent, relay or producer holds across a restore from
`src/` and `include/`, not from D9. Main's copies equal the branch's: `git diff --stat 26dd8df5
main -- src include` is empty, and the branch changes neither.

| Held across a restore | Holder | Where | D9 | Does the rule reach it? |
|---|---|---|---|---|
| directory cursor | agent store | `store_table.hh:58` | S1 | yes |
| entry cursor; slot, generation, root, digests, files | agent store | `store_table.hh:24-31`, `derived_ids.cc:41-52` | S2-S4 | yes |
| table sequence, profile, `change` words | agent store | `store_table.hh:57,59`, `change_file.hh:10-11` | S5 | not needed: never compared with a voter's value |
| mirror table, files, rings | relay | `layout.hh:44-50`, `mirror.cc:119-160`, `namespace_relay.cc:146-151` | S6, S7 | yes, once Q6 records the cluster |
| `S/producer/<cluster>` | producer (`detent set`) | `producer.cc:156,500` | S8 | yes, by name; the old file stays on disk (F31) |
| sessions, followed set, rings, readiness, seal stamp | agent and relay memory | `namespace_session.hh:31-33` | W9 | yes. Each process loads its options once (`managed_host.cc:328`; relay `main.cc:73-74`), so reconfiguration is a restart |
| attached generations and their `.lease` locks | every reader handle: `detent_open`, `detent::Reader`, `detent get`, the Python and Rust bindings | `client-local-source.md:117`, `src/detent_reader/core.cc:566,591-596`, `agent_store.cc:588-611` | none; W9 calls leases "one process's memory" | no (F25) |
| all of the above | v1.0.0 agents and relays | unchanged code; 4b6bd2; e1c58a | none | no (F27) |
| revisions, positions, generations an application holds | applications | `state.cc:274,313-319,367` | W3-W6 | F |
| trust | every client | `http_upstream.cc:129` | W2 | the CA. No client stores a pin or a TLS session: a search of the delivery, relay, agent and HTTP sources finds none |

Q6's formats (F26), from the code:

- One codec serves two surfaces. `encode_mirror_table` and `decode_mirror_table`
  (`src/detent_relay/layout.cc:122-200`) write and read the relay's stored `mirror`
  (`mirror.cc:108,135`). They also carry the authority's `/history/layouts` answer
  (`src/detent_authority/service.cc:573`), a relay's answer to downstream relays
  (`mirror_service.cc:249`) and the relay's read of its upstream (`http_upstream.cc:253`).
- A producer row in the image holds the generation, the previous generation, the high-water mark,
  the active flag, the nonce and the receipts (`state_image.cc:84-96`). No field names a restore
  producer.
- Release 1 checks both replicated formats' magic exactly. An administrative entry must be
  `DTAADM01` and decode to its end (`state_administrative.cc:63,75`), and an image must be
  `DTAIMG04` (`state_image.cc:176`).

Probes. The scripts are under `.scratch/detent/review-rc4-restore-design-r4/` in the home
checkout. I read both logs whole.

1. 261230-000123-741ca9 (`probe_d9_parse.py .`, done, exit 0) ran 11 variants on edited copies of
   the document and the model. Ten matched their predictions:
   - `drop-row-S3`, `drop-key-S3` and `refusal-doc-only` fail with a D9 CHECK: "the model holds
     `agent.lost`, which no row names", "`agent.lost` names a field the model lacks", and "refused
     by F, modelled as rule".
   - `refusal-both-relabelled`, `S3-removed-consistently` and `S2-state-gutted` pass every check.
   - In `S1-removed-consistently`, `cursor-kept` holds without S1.
   - `discard-held-only`, a new ablation, fails I1 on `gone` and I8 on its files.
   - In `reader-as-main`, `none` fails I1 at the attached reader, with 415,800 failures over 70,233
     runs: "an attached reader serves gone, the old group's, after its entry left the table".
   - In `reader-compares-cluster`, `none` holds.

   The eleventh, `S4-S7-S8-state-gutted`, I predicted would pass. It fails because `dropped-only`
   then breaks only I1 ("the document names ['I1', 'I8'], it breaks ['I1']"). Its I8 rests on S4's
   files, which root-causes to F29, not to the design.
2. 261230-000124-e1c58a (`probe_reader_hold_job.sh`) failed with exit 2 after the build, a setup
   failure.
   - Phase A attached both names: `holder: ns ok 42 gone ok 5`.
   - Phase D configured the agent to cluster 64 with `["other"]`. It served `other:key=1` and
     still selected `gone`, `ns` and `other` (log lines 759-762). Fresh reads answered cluster
     63's `ns:feature=42` and `gone:key=5`, while cluster 64 held `ns:feature=100` (line 763).

   The probe stood in for D8's publish with a narrower list, and today's agent never drops a
   narrowed name. That root-causes to F32. The probe never reached the state F25 needs (Not run).

### Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F25 | yes | gap | this branch | The rule cannot reach a reader handle, and D9 has no row for it. A namespace that leaves the agent's table answers "its last generation with OK, held for the handle's life" (`docs/design/client-local-source.md:117`; `reader-core.md:40`; `src/detent_reader/core.cc:566,591-596`). The handle keeps that generation's `.lease`, so collection keeps its files (`agent_store.cc:588-611`); W9 cites the same lines as "one process's memory". A handle reads no cluster, none is configured for it, and an agent's restart does not reopen it. After D8's publish, then, every open handle answers the old group's values with `ok`. It does so until the full copy lands for a name the new group holds, and for the handle's life for one it lacks (S3, F18's site). Only new handles get the default. Four statements are false at the point of service: D8's "nothing of the old group survives" (`restore.md:127-129`), Limits 2's "until its load" (`:223-224`, the agent's load), Limits 3's "unserved" (`:225`) and I1. Q1 (b)'s list lacks the reader too. The behavior is main's by design; the claims that contradict it are this branch's | 51b449: `per_namespace` passes at identical reader code, asserting `test_reader_core.cc:392-395`. 741ca9: with main's reader in the model, `none` fails I1 (`reader-as-main`), and with a cluster check it holds (`reader-compares-cluster`) | Blocking for the design's statements and D9's row. Whether readers change is the owner's call in Q4, and keeping today's rule is one option. Add `reader.attached` to D9 and the model, seeded from the agent's entries; `reader-as-main` must fail `none`. Then one of two. (i) A handle drops an attachment whose cursor's cluster differs from the cluster the table records; D8's publish sets the directory cursor's. This changes D7's Dropped row and works under Q1 (a) only. Its test is a `test_reader_core` case that answers `unavailable`, with `reader-compares-cluster` holding. (ii) Keep the row and state it in D8 and Limits, and make restarting every reader process a reset step. Either way, A1's `run_restore.py` holds a handle open across the reset, in e1c58a's shape | state a client holds across a restore that the new group never names (round 1 F2, round 2 F8, round 3 F17, F18) | |
| F26 | yes | gap | this branch | Q6 (a)'s two format changes are three, and one is on the wire. (1) A layouts answer "is the same table" (`layout.hh:42-43`), so one codec serves the stored mirror and `/history/layouts` (Q6's formats, above). A cluster in `MirrorTable` changes the layouts answer, and a relay takes another layout's answer as a sync error (`layout.cc:160-162`, `layout.hh:55-56`). So v1.0.0 relays stop syncing from upgraded voters. That is Q5 (c), "a wire change", and Q1 (b) item 3's `ca` digest, round 3 F23's "no wire change", shares it. The other way is a stored-only layout: two codecs for one table. (2) D4's second-open refusal needs the restore producer in the image. No producer field holds it (`state_image.cc:84-96`), and Q6 (a) puts only F there. D6 checkpoints the voters while they are stopped. A voter that starts again without its receipt copy is quarantined and takes the restore credential (D5), on state loaded from that checkpoint. (3) F and the producer change a replicated command, the `EnablePositions` entry (`service_runtime.cc:1444`), and F changes the image. Release 1 refuses both (Q6's formats, above). post-release-compat's rc4 row reads "Replicated command. None." (`docs/design/post-release-compat.md:142`), and X1 rolls an activated group back to K-1 (`:167-168`), which an activated restored group then cannot do. Contracts' "none read by release 1" (`restore.md:171-173`) fails for (1) with one codec and for (3) on rollback | file:line as cited | Q6 (a) lists the three changes and says which codec carries the cluster. Contracts and post-release-compat's rc4 row follow, with the rollback limit. The owner chooses between a wire change (Q5 (c), a two-step rollout) and a split codec. No model change | format changes against release 1's frozen surfaces (new) | round 3's fixes: all three parts are new in revision 4 (Detent:55562a24), (3) as F24's fix |
| F27 | yes | gap | this branch | Release-1 clients never run the rule, and the design names T0 for main only. v1.0.0's client code is this head's (Evidence, 4b6bd2). Reconfigured to the new cluster, a v1.0.0 agent keeps serving the names the new group lacks (round 3 F21). Narrowing its namespace list does not clear them either (F32). A v1.0.0 relay keeps its mirror: its sync fails as behind (`namespace_relay.cc:263-264`), and its layouts and files stay served downstream (round 3 F22 path 2). post-release-compat's rc4 row assumes "Either way release 1 works unchanged" (`post-release-compat.md:158`) | 4b6bd2 log line 797; e1c58a log lines 759-763: today's agent, reconfigured to cluster 64 with a narrower list, answered cluster 63's `ns:feature=42` while cluster 64 held 100 | State it in Limits and in the procedure: each agent and relay runs T0's release before its reset, or its store is removed at the reset. post-release-compat's rc4 row follows. One of A1's negatives resets a release-1 agent and shows the stale name the procedure warns of | state a client holds across a restore that the new group never names | |
| F28 | yes | gap | this branch | Q4 (a)'s gap has no size, though the numbers exist. Under Q1 (a), D8 discards every mirror and every agent entry of a reconfigured fleet. A namespace then returns only after a cold bootstrap through a rebuilding relay. For one relay and one agent that took 15.2 s at 100K records and 754 s at 5M (`docs/perf/cold-bootstrap-5m.md:18-20`; one run each, the 5M one on binaries of 2026-10-25). A fleet rebuilding at once is unmeasured. Until then every new handle answers `unavailable`, and so the caller's default (`test_reader_core.cc:394-395`); `detent get` opens a new handle each call (`src/detent_agent/main.cc:557`). Unless F25's (i) lands, attached handles get old values under (a) too, which is (c)'s cost. Q4 contrasts "a gap" with "old values served", and (a) has both | file:line as cited | One sentence each in Q4 (a) and Limits 3, saying how long the gap lasts, who gets the default and who gets old values. No model change | owner-option evidence (round 3 F23) | round 3's fix: Limits 3 is new in revision 4 |
| F29 | no | nit | this branch | D9's parse checks presence, not mechanism. "A refusal modelled otherwise" compares the row's label with a label in `HANDLERS` (`restore-model.py:261-279`) that no model code reads. An ablation passes the check when it breaks the invariants the document names for it anywhere (`named_invariants`, `:342-348`), whichever state breaks them. Nothing ties a failure to its row's key. `dropped-only`, S3's ablation, takes its first I1 from `ns` and its I8 from S4's files. `cluster-blind`, S2's ablation, still breaks I1 and I8 with S2's state gutted. `cursor-kept` and `mirror-unlabelled` do test S1 and S6. A state removed from both files passes, so D9's intro claims agreement, not completeness | 741ca9: `refusal-both-relabelled`, `S3-removed-consistently` and `S2-state-gutted` pass; with S4 gutted, `dropped-only` breaks only I1; `discard-held-only` fails I1 on `gone` | Give S3 an ablation that fails only through S3, such as `discard-held-only`, in which the load discards only the names the new group holds. Say "labelled" for the refusal check, and let D9's intro say that the sweep, not the parse, makes the list complete | model evidence matches the code (round 3 F19, F20) | round 3's fix: the D9 parse is new in revision 4 |
| F30 | no | nit | this branch | D8 item 1 cites `agent_store.cc:332,465-466`, but 465-466 unlink an orphan. The publish sets the directory at `:496` and drops entries at `:501`. D8's "before it ... answers a reader" (`restore.md:115-116`) is also wrong, because readers read the agent's files without it (F25) | file:line | Fix the citation and drop "answers a reader" | | |
| F31 | no | nit | this branch | I8 says that a reset client "stores nothing the old group issued" (`restore-model.py:55`). The producer keeps `S/producer/<old cluster>`: D8 item 3 opens another file and discards none (`producer.cc:500`). The agent keeps every generation a reader leases (F25). The model's I8 checks only the state each client loads (`restore-model.py:515-526`) | file:line | Say "uses" in I8, or have each client remove another cluster's files once no reader holds them | model evidence matches the code | round 3's fix: I8 is new in revision 4 |
| F32 | no | defect | main | An agent whose namespace list narrows never drops the names it stops following. `note_published()` writes `followed[entry.name]` for every selected name (`src/detent_delivery/coordinator.cc:174-181`, `operator[]` at 176), and `following()` calls it (`:612-618`). So the `!options.all` drop of an unfollowed name (`:730-734`) never fires for a stored name, and the agent serves that name's last generation with no end. The drop is older (Detent:6906fb4a) than `note_published`, which came with D139 (Detent:11c155ce). No test narrows a list: the restart at `tests/detent_delivery/test_namespace_coordinator.cc:160-165` follows a server drop. This is e1c58a's setup failure, and it is why narrowing the list cannot work around F27 | e1c58a log lines 759-763 | A hunt row, outside this quest. Note `published` without inserting into `followed`, or test the configured names in the drop. The fix's test is a `test_namespace_coordinator` case that restarts with a narrower list and sees the name leave `selected`; e1c58a's phase D fails without the fix | the agent's selection follows its configuration (new) | |

Non-blocking notes:

1. Length: 2,756 words by `wc`, of which 1,150 are in tables and 1,606 are prose. The design-doc
   skill's budget bites prose, and these cuts remove repetition, about 220 words:
   1. D8's ablation sentence (`restore.md:129-132`, 31 words) repeats S1-S3's Ablation column. The
      model describes each ablation.
   2. D8's prerequisites paragraph (`:134-138`, 61 words) restates T0's row (`:212`). Move the hunt
      and probe references into the row, for about 50 net.
   3. D9's model sentence (`:140-142`, 29 words) restates the Model section, and so does the
      header's model line (`:10`, 7 words). Keep one, in the Model section, for about 30 net.
   4. A3's per-kind pressure table (`:196-204`, 130 words) can move to rc4-restoration's quest
      file, where its criteria run. A2 needs only the row and the census, which stay. About 110 net.

   F25-F28 add about 130 words, so the document lands near 2,670. The rest of the excess is D9's
   382-word table, which the ruling requires. The 2,500 total holds only if the owner waives it for
   that table.
2. F25 and F27 are blocking, and their class is the one round 1 F2 through round 3 F18 had. The
   converge item therefore opens again, and `references/review.md:84-86` sends a reopened item to
   an architecture review before the next round.
3. F32 is main's, so it blocks nothing. It goes to the hunt list.
4. This review ran as a subagent, not as a session titled `detent · reviewer rc4-restore-design
   design`.

### Not run

These are the next round's required probes:

- F25's restore-shaped run. e1c58a stopped at phase D on F32, before any table dropped the names. A
  rerun needs another stand-in for D8's publish, such as a testing-writer publish into the agent's
  store. The reader's half is 51b449's `per_namespace`, and the model's half is 741ca9's
  `reader-as-main`.
- F26 (1) needs a v1.0.0 relay syncing from a voter whose layouts carry the cluster, and F26 (3)
  needs a rollback of an activated restored group to release 1. Neither ran; both rest on file:line.
- F27 rests on 4b6bd2, e1c58a and the diff since v1.0.0. No v1.0.0 binary ran.
- F32 has no same-cluster run. Its cause is file:line, and e1c58a changed the cluster in the same
  step.
- No product code for D1-D8 exists, so the probes run today's binaries and the model.
- I did not rerun 3a5791 or fc43bb, as the lead asked.

# cli-set review: correctness

Commit: 7f12ad14
Verdict: CHANGES
Date: 2026-12-23

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

This re-review covers fix rounds 5 and 6, Detent:749e7580..Detent:7f12ad14 (D256, D257 and D258),
for F5 of the review at Detent:749e7580. The commits after Detent:13c22f00 change the journal only.
The range reaches into the authority, so I reviewed the request lifecycle as one mechanism, the
authority's side included: the state file's four states, each answer, `/result` and its digest, the
forget, `/open`, and every place the authority keeps or reads a receipt. F5 is closed in every shape
I built. Exactly once holds at every crash point and in every storm, but not across the remedy: F6,
the design review's F1 at this commit, which D262 rules. F7 is new: main's log is refused, but its
checkpoint image is read, and its receipts' digests mean another thing at the head.

## Evidence I relied on

I read every log whole and grepped its FAIL lines. Every job below ran at Detent:13c22f00 or
Detent:8068e547, whose code is Detent:7f12ad14's, unless it says otherwise.

- The suite, 261223-133756-d79d1c, passed 267 of 267: test_set in 109.4 s, and
  test_relay_read_lease (N10).
- test_set 261223-133405-0c8561, test_authority_state 6b6e58 and test_authority_service fd8953
  passed unmutated.
- Each of these fails-without jobs was killed (exit 1, "MUTANT KILLED"):
  - lookup_unbound: by test_authority_state (45c98f, `request_identities`, `test_state.cc:671`), by
    test_set's `diverged_receipt` (bd97a7: the 413 and the 400 set one behind print
    `applied revision=2`) and by `kept_carried` (a6177c: `/result` for the kept body answers
    `applied`);
  - apply_unbound 4c38a7, application_unbound 886e26, codec_digest_dropped 61fe0c and
    image_digest_zeroed 140093, by test_authority_state;
  - body_digest_zero 88976c and runtime_digest_dropped 7ee31c, by test_authority_service;
  - producer_digest_wrong 8e6ef9 (2 FAIL) and the regenerated resend_reencoded 45e47f (4 FAIL), by
    `refusals`;
  - diverged_kept 12a5c9, by `remedy` (3 FAIL).
- One did not fail: apply_unbound survives `same_bytes` (c2a222, "MUTANT SURVIVED"). That is the
  pairing's, not the test's (N14).
- The release goldens, 261223-133752-885638, passed 15 of 15 under GNU bash 3.2.57;
  test_release_operator took 53.6 s. The door census, 261223-133754-9e49b4, passed: every differing
  file is this quest's.
- result_retry_kept ca06ed and transport_cleared 7e6cf8 ran at Detent:749e7580 and still hold: both
  patches apply at Detent:7f12ad14 (a dry run), the lines they change are unchanged, and the rows that
  killed them are in the head's test_set.
- CI run 51421021851 at Detent:7f12ad14: linux-x86_64-gcc, linux-x86_64-clang, linux-arm64-gcc and
  linux-asan-ubsan pass 267 of 267, linux-tsan 265 of 265, and macos-x86_64 268 of 268 (test_set
  65.1 s). macos-arm64 was cancelled with no runner. bindings-macos-15 and bindings-ubuntu-24.04
  pass, and the workflow skips FreeBSD and headers. RPM run 51421021152 failed only its
  opensuse-tumbleweed install, on the mirror's 403 and 404 answers ("FAIL rpm smoke: install of
  systemd"); its rocky-8 Producer command job passed. Docs run 51421021136 passed.

## What I checked myself

The scripts are under `.scratch/detent/review-cli-set-correctness-5/` in the home checkout.
`run.sh build`, then `run.sh probe [CASE...]`, runs probe.py with round 4's interposer powerloss.c;
`old.sh build` adds main's authority from `JOB_REF_MAIN`, and `old.sh probe [CASE...]` runs old.py.
Round 4's scripts, `review-cli-set-correctness-4/run.sh probe head [CASE...]`, ran again at the head.
Every probe ran on macOS x86_64 at http:a0f833a.

1. Probe 261223-135859-8eefa3: 273 PASS and 2 FAIL.
   - `f5_shapes` (21 PASS): F5's three sets (one over `request_bytes`, one in an ungranted
     namespace, one granted) from a state one and two sets behind, and from a state three behind an
     authority that keeps 2 results. Each exits 1 naming identity_conflict (result_unavailable when
     pruned) and the remedy; nothing applies, and the file forgets its session. The copy's next set
     meets session_fenced, and the original's next set publishes exactly the next revision (3, 4 or
     5). These are the previous review's two Not run items for F5.
   - Power loss: each run crashed before one durability or network event, had its state file put
     back to what the last directory sync made durable, and was rerun. All 239 crash points pass:
     - `pl_diverged`, F5's three sets from a state one behind (36, 37 and 37 points). The points
       include the one between the 4xx and `/result`, and the save after the diverged answer, the
       window between a diverged status and the forget. Every rerun diverges with nothing applied
       and the session forgotten, and the original then publishes revision 3.
     - `pl_carried` (41 and 41): a copy carrying a kept request whose sequence the original took,
       granted and with the grants narrowed (a 400, then `/result`). The kept request never
       applies, and the original publishes the next revision.
     - `pl_inflight_remedy` (47): a request in flight under a freshly renamed producer:
       unknown_session, the forget, the open and the set in one run. Exactly one application is
       reported across each crashed run and its rerun, and the planted request never applies.
   - `rename_aba`: F6. Its first FAIL is item 6's.
2. Probe 261223-141026-1dd229, `rename_aba_read`: F6 with each step read by `POST /read`. `svc:a`
   is 2 at revision 2 after A's set, 3 at revision 3 after B's set under the new name, and 2 at
   revision 4 after A's next set resends its kept request.
3. Kill storms of 200 sets each, every set SIGKILLed at a random point: seed 11 in
   261223-135902-8d1161 (29 PASS, 0 FAIL) and seed 3 in 261223-144242-b305aa. `killstorm` killed
   168 and 163 sets, `storm_lowered` 95 and 88. In every storm no key reported applied is absent,
   none reported refused is present, nothing diverged, and the present keys count the revisions
   (87, 93, 101 and 110), so no transaction applied twice.
4. Round 4's other cases at the head. b305aa: 199 PASS, 0 FAIL. `diverged_receipt`, f4ab8c's F5,
   exits 1 with identity_conflict for both the 413 and the 400 set and applies neither, and the
   copy's next set meets session_fenced. `lowered` clears all 25 sets over `request_bytes` 4096
   through `/result`. `pl_ungranted` and `pl_narrowed`, round 3's two 400 cases, pass at all 37
   and 41 crash points. 261223-144244-22d590: 333 PASS, 0 FAIL. `pl_lowered` (37 points each for a
   100 KB and a 250 KB set over `request_bytes` 4096), `pl_lowered_kept` (41) and `pl_open` (46, a
   fresh authority per point) pass at every point.
5. Old formats (D43). In 261223-135903-9ffeba, main's authority (Detent:1abaca5a) founds, opens a
   session, applies three transactions and stops; the head's authority refuses the store:
   `--daemonize` exits 1 with "authority recovery application fenced: unsupported authority
   command", and a planted resend exits 75. In 261223-143952-ac96b0, main applies 160 transactions
   of about 195 KB, past `log_bytes` / 2, and publishes a checkpoint at index 206 of 208; the head
   refuses the store the same way, at the two command entries after the image. 261223-145656-336057
   and 261223-151523-cf3f4b end alike, the image at 188 of 190 and at 125 of 168. In all three the
   head decodes main's image: `Node::recover` (`node.cc:177-205`, called at
   `service_runtime.cc:1017`) raises nothing, where a refused image throws "foreign application
   image" (`state_image.cc:174`), and the refusal comes later, from replaying the command entries
   after the image (`service_runtime.cc:1063`). No run had an image covering main's last command
   entry (F7).
6. rename_aba's first FAIL, `detent get` not reading B's `svc:a 3` within 20 s of the rename, is
   the probe's. `Case.restart` (`tests/detent_agent/test_set.py:123-146`) stops every `*.pid` in
   the runtime directory, the agent's `agent.pid` with the authority's, and `detent get` then reads
   the last durable generation (`src/detent_agent/main.cc:543`). In 261223-142120-10fa7a, after a
   plain restart, `get` answers 1 for 120 s while `/read` gives 2. In 261223-143727-b1e036 the
   agent's pid is gone after `Case.restart`; with the authority alone restarted and the agent
   kept, `get` reads the set applied after the restart within 0.5 s.
7. The regenerated result_order, 261223-144239-3fa7bc, by test_set's `answers`: killed, 15 FAIL,
   among them every "then /result's out_of_order" row ("exit 1, the request cleared" and "refused,
   its answer printed") and the lingering close's. The round had no job for the new patch; d65318
   ran the old one at Detent:749e7580. In 261223-145118-73b751, application_unbound by `same_bytes`
   is killed, where the round's apply_unbound survives (N14).
8. By reading:
   1. Every receipt looked up by sequence compares the request's digest: `State::apply`'s resend
      (`state.cc:298`), the bounded application's duplicate phase, which the service runs
      (`state_application.cc:218`), and `State::lookup` (`state.cc:425-428`). `/result` passes its
      `digest` (`service.cc:372`, `service_runtime.cc:1190`), and `/transactions` the body's
      (`service.cc:331`). Nothing else in `src` looks a receipt up.
   2. The command tag DTACMD02 (`state_codec.cc:114`, `:142`, `:292`) refuses main's DTACMD01
      entries at recovery. The batch tag DTABAT02 is unchanged, which is enough, because the
      command inside is refused.
   3. The image tag DTAIMG03 (`state_image.cc:36`, `:174`) and its receipt layout (`:93`, `:307`)
      are main's byte for byte, while a receipt's digest now means the body's SHA-256 instead of the
      canonical command digest.
   4. The remedy text predates the range (`producer.cc:427-431` at Detent:749e7580).

The lead's five questions:

1. F5 is closed in every shape: a 413, a 400 and a granted set, one, two and three sets behind,
   pruned, from both states' sides, and at every crash point. Round 4's two probes pass at the head:
   f4ab8c's `diverged_receipt` in b305aa, and ac6be2's cases in b305aa and 22d590.
2. Exactly once holds at the 239 new crash points, at round 4's 239, and in the four storms,
   including the three windows named: between the 4xx and `/result`, between `/result`'s answer and
   the save, and between a diverged status and the forget. It fails across the remedy (F6).
3. Every receipt read compares the digest, and each site's mutant is killed. main's log is refused,
   with "unsupported authority command". main's checkpoint image is not: the head decodes it and
   would keep its receipts, whose digests are main's canonical ones (F7).
4. Each row of the class table has a value test, and each mutant named for a row is killed, the
   regenerated resend_reencoded (45e47f) and result_order (3fa7bc) included, but one: apply_unbound
   cannot fail `same_bytes`, because the service never runs the code it mutates (N14). The table's
   first row, an open meeting a diverged status, has no mutant (N12). F6 is a site the table lacks:
   a body resent into another name's session.
5. F1 to F4, N7 to N9 and the design review's earlier F1 (the APPLE two-outcome branch; `APPLE` is
   used only at `test_set.py:74`, `:256` and `:800`) stay closed.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no | defect | this branch | Closed. The range does not touch `src/detent` or `src/detent_cli`. | name_first 261223-092124-40c03c; suite d79d1c | none | CLI argument order | |
| F2 | no | defect | this branch | Closed: `detent` links no TLS; the producer and OpenSSL link only into detent-agent (`src/CMakeLists.txt:100-106`). | test_set_linkage in suite d79d1c and on CI's six jobs that ran | none | get's startup cost | |
| F3 | no | gap | this branch | Closed. A5 is green on every platform that ran at Detent:7f12ad14: five Linux jobs and macOS x86_64. macos-arm64 was cancelled with no runner, and the workflow skips FreeBSD and headers. RPM's one failure is a package mirror's; Docs is green. | CI 51421021851, 51421021152, 51421021136 | none | CI green (A5) | |
| F4 | no | defect | this branch | Closed. `lowered` passes in the suite and on CI's six jobs that ran, the probe's `lowered` clears its 25 sets through `/result`, and `pl_lowered` and `pl_lowered_kept` pass at every crash point. | suite d79d1c; CI 51421021851; b305aa; 22d590 | none | a request cleared or kept from an HTTP code (D255) | |
| F5 | no | defect | this branch | Closed. `/result` answers for the request: the producer sends the body's SHA-256 (`producer.cc:507-513`), the receipt keeps it, and a digest that is not the receipt's is identity_conflict. Each of F5's sets, from one, two or three sets behind, diverges with nothing applied and the session forgotten, and the original state publishes the next revision. | 8eefa3 `f5_shapes` and `pl_diverged`; bd97a7 | none | a receipt reported as the request's own | fix round 3 (D255, Detent:f71b3772) |
| F6 | yes | defect | this branch | A set applies twice after the remedy. The remedy every diverged status names gives the credential a new producer name and keeps its token. The authority numbers the new name's sessions from generation 1 (`state.cc:272`, `state_application.cc:169`), and a body names neither producer nor session (`producer.cc:473-486`; the producer is the token's, `service.cc:312`). So any other state of the credential addresses the new name's session. In `rename_aba`, A's `svc:a 2` applies at revision 2 and A is killed before it saves the answer. B, a copy one set behind, diverges and forgets. After the rename, B opens generation 1 of `cli2` and publishes `svc:a 3` at revision 3. A's next set resends its kept request at (1, 2), the next sequence of B's session, and it applies again: "the request left in flight (sequence 2): applied revision=4", and `svc:a` is 2 at revision 4, over B's later 3. This is the design review's F1 at this commit. | 8eefa3 `rename_aba`; 1dd229 `rename_aba_read` (`/read` at each step); the design review's probe 261223-140202-a86488 | D262: a session's generation is unique across every producer of the cluster. Fails-without: test_set `renamed` (D262), which this probe's two cases also are: after the remedy, A's kept request gets a diverged status, nothing applies, and `/read` gives `svc:a` 3 at revision 3. Read it by `/read`, not `detent get` (N13). The fix changes `/open`'s rule, so its class sweep covers every place a generation is issued or compared: the open's replay and fence on both application paths (`state.cc:253-278`, `state_application.cc:154-177`), the transaction's fence (`state.cc:283`, `state_application.cc:184`), and what the rule reads surviving an image (`state_image.cc`), each with a test. `pl_open`, `pl_inflight_remedy` and `f5_shapes` rerun at the fixed head. | exactly once across a producer rename: a body applies only in the session it was made for | "" (the remedy text predates the range; D258's forget makes it reachable from a live copy) |
| F7 | yes | defect | this branch | A store main wrote is refused only for its log, not for its checkpoint image. D256 changes what a receipt's digest is, from the canonical command digest (`state.cc:241`, `:388` at Detent:1abaca5a) to the body's SHA-256 (`state.cc:388`), and the command tag moves to DTACMD02 for it, so main's command entries are refused. The image tag stays DTAIMG03 and the image code is main's byte for byte (`state_image.cc:36`, `:93`, `:174`, `:307`; no diff from Detent:1abaca5a), so the head decodes main's image and restores receipts that hold canonical digests. In three runs the head decodes main's image (`Node::recover`, `node.cc:177-205`) and refuses the store only at the command entries after it. A store whose image covers its last command, as an authority idle after a checkpoint has, is then opened, and `State::lookup` (`state.cc:425-428`) and `/transactions`' duplicate (`state_application.cc:218`) compare main's canonical digests with body digests: a kept request resent with its own bytes, or asked by `/result`, answers identity_conflict, and its producer diverges. D43: a store not in the current format is refused, whatever its version. | 9ffeba (the log refused); ac96b0, 336057 and cf3f4b (the image decoded, the entries after it refused); `git diff Detent:1abaca5a Detent:7f12ad14 -- src/detent_authority/state_image.cc` empty | Move the image tag to DTAIMG04 at `state_image.cc:36` and `:174`. Fails-without: a test that decodes an image tagged DTAIMG03 and expects "foreign application image". If D262 adds state to the image, the same tag covers it. | a store not in the current format is refused (D43) | fix round 5 (D256, Detent:da951c87) |
| N6 | no | gap | this branch | Settled by the owner: D260 rules `producer_path`'s three sources, and the quest producer-sources carries it. | PLAN.md D260 | none | credential sources | |
| N7 | no | nit | this branch | Closed. producer-state.md now says a diverged status forgets the session (`docs/mechanisms/producer-state.md:104-109`), in place of the sentence about a mark at or past the request's. | Read | none | terminal-outcome classification | |
| N8 | no | nit | this branch | Closed. The reset with no answer runs through `detent`: exit 75, `/result` not asked. | suite d79d1c; transport_cleared 7e6cf8 | none | exec lifecycle | |
| N9 | no | nit | this branch | Closed: `publish`'s branches keep their mutants. The regenerated result_order is killed by 15 rows, and result_retry_kept still holds. | result_retry_kept ca06ed; result_order 3fa7bc | none | a request cleared or kept from an HTTP code | |
| N10 | no | gap | main | test_relay_read_lease passed in the suite and on CI's six jobs this time. It stays a hunt candidate for the lead from Detent:749e7580's suite 7aa720. | suite d79d1c; CI 51421021851 | none | relay lease at startup | |
| N11 | no | gap | this branch | Unchanged: the range does not touch the http pin (`cmake/dependencies.json`), and still no Linux run without the pin's fix fails `lowered`. | the review at Detent:749e7580 | As there | a request cleared or kept from an HTTP code (D255) | |
| N12 | no | gap | this branch | The class table's first row, a fresh state's open meeting a diverged status (`open` cleared, exit 1 naming the remedy), has value tests (`kill_retry`, `remedy`) but no mutant. | journal, class table | Optional: a mutant that keeps `open` on a diverged answer, killed by `remedy` | the remedy works from every state | |
| N13 | no | nit | this branch | `Case.restart` (`test_set.py:123-146`), which `grant` and `restore` call, stops the agent with the authority, because it stops every `*.pid` in the runtime directory. `detent get` then reads the last durable generation (`detent_agent/main.cc:543`), so a test that reads through `get` after `grant` reads the value from before the restart. No test does today, but D262's `renamed` checks `svc:a` after the rename. With the agent kept, `get` reads a set applied after the authority's restart within 0.5 s, so this is the harness's, not the product's. | 10fa7a; b1e036 | Read with `POST /read` after `grant` (probe.py's `strong_read`), or stop only the authority's pid file | test strength | |
| N14 | no | gap | this branch | The round pairs apply_unbound with `same_bytes` (c2a222), and the mutant survives, because the service never runs `State::apply`. The node applies each command through `BatchApplication::start` and `step` (`node.cc:549`, `:565`), that is through `CommandApplication`; `BatchApplication::advance`, `State::apply`'s one caller in `src` (`state_application.cc:478`), has no caller. So `state.cc:298` is reached only from test_authority_state, which kills its mutant (4c38a7), and `same_bytes`' other-bytes row rests on `state_application.cc:218`: application_unbound by `same_bytes` is killed, by "its next set, other bytes at a taken sequence: identity_conflict, the session forgotten". | c2a222; 261223-145118-73b751 | Pair `same_bytes` with application_unbound in the class table | test strength | fix round 6 |

Blocking: yes or no. Kind: defect (wrong behavior), gap (unproven claim or missing test), nit. A
failing probe is blocking until root-caused to a finding whose fix has a fails-without test. A
finding that would remove or narrow user-visible behavior offers options, including keeping it,
and is never blocking. Introduced: `this branch` or `main`, required on a blocking row; a `main` row
blocks nothing and is listed as a hunt candidate, a hunt row for the lead. Class: the invariant the
finding belongs to, in a few words; a blocking finding whose Class an earlier round on this lens had
opens the converge item at once. Regression: the round whose fix introduced it, "" when it was always
there.

F6 and F7 are the blocking rows. Both classes are new on this lens. F6's fix, D262, moves `/open`'s
rule, so its re-review covers every place a generation is issued or compared as one mechanism: both
application paths, the transaction's fence, `/result`, and what an image keeps. F7's fix is one tag
and its refusal test.

## Not run

- Power loss on Linux: the interposer is macOS-only.
- A multi-voter authority behind `/result` with a digest that is not the receipt's. The multivoter
  harness sends matching digests only.
- FreeBSD, which the workflow skips, and macos-arm64, which got no runner at this head.
- D262's fix, which does not exist yet. Its review needs `rename_aba`, `rename_aba_read`, `pl_open`,
  `pl_inflight_remedy` and `f5_shapes` at the fixed head, and the open's replay at every crash
  point under a renamed producer.
- I am a subagent, not a session of my own, so the session-title rule does not apply.

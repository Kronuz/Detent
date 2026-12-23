# cli-set review: correctness

Commit: 97f11b5a
Verdict: CHANGES
Date: 2026-12-23

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

This re-review covers fix round 7, Detent:7f12ad14..Detent:97f11b5a (D262 and the image tag), for F6
and F7 of the review at Detent:7f12ad14. Its code is Detent:d1594829's; the two later commits change
the journal only. D262 changes how an open issues a generation, so I reviewed the session lifecycle as
one mechanism, the authority's side included: an open's replay, fence, capacity, exhaustion and issue
on both application paths, the fences of a transaction, a close and `/result`, the counter through
every copy of the state, an image, a snapshot install and recovery, and the producer's state file in
each of its four states. F6 and F7 are closed, by reading and by CI, whose seven platforms pass every
test the class tables name. CI is red all the same, on four system tests, from one harness change of
the round (F8). The cause is the tests' writers, not a product path. The round's own jobs were
withdrawn for F8's fix, so this review reruns them in its own jobs. Two have ended, the unit probes of
the counter and a kill storm, and both pass every check of the product; nine were queued when I wrote
this.

## Evidence I relied on

I read the CI logs whole and grepped every failure.

- CI run 51449058411 at Detent:97f11b5a. On linux-x86_64-gcc, linux-x86_64-clang, linux-arm64-gcc,
  linux-asan-ubsan, linux-tsan, macos-x86_64 and macos-arm64, every test passes but the same four:
  test_system_runner_runtime, test_system_relay_pages, test_system_agent_build_sites and
  test_system_agent_sigterm (F8). Passing on all seven: test_set (50.9 s to 71.2 s),
  test_set_linkage, test_authority_state, test_authority_service, test_authority_cluster,
  test_authority_daemon, test_relay_read_lease, the release tests, test_system_authority_writers
  (16 producers, each refusing a generation another holds) and test_system_authority_writer_failover
  (the same 16 keeping their sessions while the leader is killed). bindings-macos-15,
  bindings-ubuntu-24.04, source-checks and pin-check pass, and the workflow skips FreeBSD and
  headers. Docs run 51449058430 passed; RPM did not run at this head.
- Of the round's jobs, two ran at Detent:129753a8 (code Detent:d1594829) before the rest were
  withdrawn: test_set unmutated, 261223-160307-f1dcfc, passed in 168.1 s, and the A2 wall time,
  261223-160427-1cbe53, read `get` at a median 9185 us against main's 8741 us (+5.1%, A/A +2.9%).
  The contributor's 261223-154057-18bd76 passed test_authority_state, test_authority_cluster,
  test_authority_service and test_set unmutated; its exit 1 is test_authority_daemon having no build
  target. The other 21 never ran.

## What I checked myself

The scripts are under `.scratch/detent/review-cli-set-correctness-6/` in the home checkout, and
`submit.sh [COMMIT] [system|unit|round|harness]` submits each group. `run.sh probe` runs probe.py,
which reads every value by `POST /read` (test_set's `strong_read`, N13), with review 4's interposer
powerloss.c; `old.sh probe` runs old.py against main's store; `unit.sh` runs the C++ probes
(unit_state.inc inserted into test_state.cc, and review6_cluster.cc), the extra mutants under
`mutants/`, the round's own mutants (`round`) and F8's attribution (`harness`). Every job runs at
Detent:97f11b5a on macOS x86_64, and each passes by exiting 0. Two ended (items 3 and 5); the other
nine were queued when I wrote this, behind other campaigns' strict and exclusive runs.

1. 261223-162416-0057b5, F6 at the head (probe.py's docstring states each case's expectations):
   - `rename_aba`, review 5's 8eefa3 and 1dd229 in one: after the remedy, A's kept request meets
     session_fenced, then its open; nothing applies, and `svc:a` stays 3 at revision 3.
   - `rename_back`: the name back to `cli` after the remedy. B's state (cli2's session) is fenced, and
     A's kept request gets its own receipt (revision 2), never a second application.
   - `backup_restored`: a backup holding no request, a request never sent, or a request applied with
     its answer lost, put back after the live file was removed and the remedy applied. The removed
     file's open meets session_fenced; the backup's request or set meets session_fenced and applies
     nothing; the new name's state publishes on.
   - `pl_inflight_remedy` and `pl_kept_renamed`, power loss before each event under a fresh name
     each: exactly one application reported, the planted or kept request never applied, and the saved
     generation the counter's next, so an open replayed across a crash issues nothing.
   - `pl_fenced`, `copy_joins`' shape with and without a kept request: a crash before each event, the
     window between the fenced answer and the forget included; each rerun meets session_fenced,
     applies nothing and forgets.
   - `storm_renamed`: 160 sets of one key, each SIGKILLed at a random point, with a backup put back
     and a rename in every 40; the key's value and revision never go back.
2. 261223-162417-d7d392: review 5's `f5_shapes`, `pl_diverged` and `pl_carried`, unchanged. Its
   `pl_inflight_remedy` expects generation 1 after a rename, which D262 changes, so item 1 reruns it.
3. 261223-162418-d00fc8 and 261223-162419-456f5c: review 4's kill storms (`killstorm`,
   `storm_lowered`) at seeds 3 and 11, and `pl_open`, a fresh authority per crash point, the window
   between the authority's counter advance and the producer's save included. 456f5c (seed 11)
   passed, 29 PASS and 0 FAIL: `killstorm` killed 131 of its 200 sets, and the 103 keys present
   count the revisions to 112; `storm_lowered` killed 114, and the 86 small keys present count to 92;
   nothing diverged. d00fc8 is queued.
4. Main's store (the authority of Detent:fadcd9eb, unchanged since Detent:1abaca5a) opened by the
   head, F7: 261223-162420-4f60cb, a DTACMD01 log and a DTAIMG03 image (cf3f4b's shape), and
   261223-162421-37c16b and 261223-162422-c02d95 (ac96b0's and 336057's). Each store must be refused,
   the image ones naming "foreign application image".
5. 261223-162917-832f18, the counter:
   - `review6_state`, on both application paths: each command's result, image bytes and counter
     agree; a replay, a fence and a capacity answer leave the counter; a reopen keeps `previous`
     through a transaction and an image; one group of opens issues 1, 2, a replay, then 3; at the
     maximum less one an open issues the maximum, the next is exhausted, the maximum's replay still
     answers it and its reopen is exhausted; an image row the counter cannot have issued is refused;
     4000 random commands over seven names (capacity six) keep the paths equal, the counter equal to
     the opens issued, and the generations distinct.
   - `review6_cluster`, three voters: an open at each leader through leader changes, a snapshot
     install to a cut-off voter, each voter's restart, and each voter's offline recovery and
     checkpoint. Every voter must hold the same counter and sessions (generation, previous, active).
   - The job failed on one line, the probe's own: `review6_state` passed, 59 PASS and 0 FAIL (the
     4000 commands issued 286 opens, with 195 replays and 1990 fenced answers), and
     `review6_cluster` gave 47 PASS and 1 FAIL, "setup: voters 1 and 2 have each led". The harness
     gives voter 2 the longest election delay (`cluster_harness.hh:204`), so six leader changes
     alternate voters 0 and 1; the same run shows voter 2 leading after the restarts, its open
     issuing 13, the counter's next. Every check of the counter passes: after voter 1's snapshot
     install (base index 13) it holds counter 6, and after each of six leader changes and three
     restarts every voter holds the same counter and sessions in byte-equal images; each voter's
     offline checkpoint restores them.
6. Mutants, each to be killed (tests/ctest_mutant.sh's exit 1):
   - 261223-164903-8327da, the round's: the class table's nine by test_authority_state
     (application_generation_per_name, apply_generation_per_name, exhausted_by_expected,
     founding_counter_one, image_counter_dropped, image_previous_dropped, image_tag_kept,
     open_replay_successor, open_replay_unfenced), F5's five by it (apply_unbound,
     application_unbound, codec_digest_dropped, image_digest_zeroed, lookup_unbound),
     application_generation_per_name by test_set's `renamed`, `lost_reopens` and `copy_joins`,
     open_diverged_kept by `remedy` (N12), application_unbound by `same_bytes` (N14), and
     result_order by `answers`. Every patch applies at the head (`git apply --check`).
   - 261223-162918-ca177b, the sites with no mutant of their own (N15): apply_exhausted_by_expected,
     application_previous_dropped, image_previous_unread and image_generation_unchecked.
7. 261223-164903-c51ee6, F8's attribution: test_system_relay_pages, test_system_agent_build_sites and
   test_system_agent_sigterm at the head, which must fail with "invalid transaction identity" as on
   CI, then with `seed` recording the generation its open issued (one line added to
   run_relay_pages.py), which must pass.
8. By reading:
   1. An open replays only for the active session's nonce and the generation that open fenced
      (`state.cc:257`, `state_application.cc:157-158`), is fenced unless it names the current
      generation (`state.cc:261`, `state_application.cc:163`), issues the counter's next
      (`state.cc:274`, `state_application.cc:171`), and is exhausted at the maximum (`state.cc:269`,
      `state_application.cc:167`). A transaction, a close and `/result` compare the producer's own
      generation (`state.cc:286`, `:418`, `state_application.cc:187`). A body names a generation and
      a sequence and no producer, so a state file's body lands only in the session its own open was
      issued, whatever the producer's name.
   2. The counter is a member of State (`state.hh:320`), so every copy carries it: `State::apply`'s
      `next` (`state.cc:244`), the bounded application's source and candidate
      (`state_application.cc:53`), and a group's candidate (`:466`), which each command of the group
      starts from. The node applies through that group (`node.cc:544-565`). The log holds an open's
      expected generation and nonce, never the issued one, so every voter computes the same counter
      from the same log. A snapshot install (`node.cc:762`) and recovery (`node.cc:183`) decode it
      from the image (`state_image.cc:282`), which writes it before the producer count (`:80`) and
      refuses a row the counter cannot have issued (`:303-304`).
   3. The producer saves an open's nonce before sending it (`producer.cc:548-551`), so a kill after
      the authority's counter advance resends the same open, which replays and issues nothing. A
      diverged answer forgets the session only once saved (`producer.cc:526-531`); a kill before the
      save leaves a state that meets the same fence again.
   4. Persisted encodings: the command tag DTACMD02 (`state_codec.cc:114`, `:142`, `:292`) and the
      image tag DTAIMG04 (`state_image.cc:36`, `:176`) both differ from main's. The group tag
      DTABAT02 (`state_codec.cc:595`, `:622`) is main's, and its commands are refused inside it.
      DTAADM01 and the history tags (DTABLK01, DTABAS01, DTALAY01) are untouched by the quest
      (`git diff --stat Detent:1abaca5a Detent:d1594829 -- src/` lists neither) and hold no producer,
      receipt or session. The producer's state file is new in this quest.
   5. F8's mechanism, below, at Detent:97f11b5a's lines.

The lead's five questions:

1. F6 is closed, by reading (item 8.1) and by test_set's `renamed`, `lost_reopens`, `copy_joins` and
   `remedy` passing on CI's seven platforms. 0057b5 reruns review 5's shapes and adds the backup, the
   removed file and the name back. Exhaustion is `state.cc:269` and `state_application.cc:167`;
   `unique_generations` exhausts the counter on both paths (`test_state.cc:1187-1191`), and 832f18's
   `review6_state` passes the boundary on both.
2. F7 is closed: a DTAIMG03 image is refused with "foreign application image"
   (`test_state.cc:1192-1194`, on CI's seven platforms), and every other encoding whose meaning
   changed has its own tag (item 8.4). 4f60cb, 37c16b and c02d95 rerun ac96b0's, 336057's and
   cf3f4b's shapes.
3. Exactly once holds by reading at both windows named (item 8.3), and in 456f5c's two storms;
   0057b5 and d00fc8 rerun the power-loss model and the other storms.
4. The counter is the same on every voter by construction (item 8.2), and test_authority_cluster
   and test_system_authority_writer_failover pass on CI's seven platforms. 832f18's
   `review6_cluster` shows it through six leader changes, a snapshot install, three restarts and
   three offline checkpoints (item 5).
5. Every class-table site has a value test, passing on CI, and the round's mutants rerun in 8327da.
   Four sites have no mutant of their own (N15, ca177b). F1, F2, F4 and F5, N7 to N9 and N11 stay
   closed or as they were; N12 to N14 are answered. The design review's F1 at Detent:7f12ad14 is F6,
   closed. Its earlier F1 stays closed: `APPLE` decides only paths and one macOS-only size
   (`test_set.py:33`, `:74`, `:256`, `:820`).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no | defect | this branch | Closed. The range does not touch `src/detent`, `src/detent_cli` or `src/detent_agent`. | CI 51449058411 (test_set on seven platforms) | none | CLI argument order | |
| F2 | no | defect | this branch | Closed: test_set_linkage passes on CI's seven platforms, and the range does not touch `src/CMakeLists.txt`. At Detent:129753a8 `get`'s median is +5.1% over main's, against an A/A spread of +2.9%. | CI 51449058411; 1cbe53 | none | get's startup cost | |
| F3 | no | gap | this branch | Open at this head, by F8 alone: CI 51449058411 fails the same four tests on all seven platforms and passes every other. It closes when CI is green at F8's fix. | CI 51449058411 | F8's | CI green (A5) | |
| F4 | no | defect | this branch | Closed. `lowered` passes in test_set on CI's seven platforms, and the range does not touch the producer. | CI 51449058411 | none | a request cleared or kept from an HTTP code (D255) | |
| F5 | no | defect | this branch | Closed. The range changes no receipt digest and no site that compares one (`state.cc:301`, `:428`, `state_application.cc:221`; the diff there is the size estimate `producer_bytes`, which adds `previous`'s 8 bytes). `request_identities`, `diverged_receipt`, `kept_carried` and `same_bytes` pass on CI's seven platforms. | CI 51449058411; F5's mutants rerun in 8327da | none | a receipt reported as the request's own | fix round 3 (D255, Detent:f71b3772) |
| F6 | no | defect | this branch | Closed. An open issues the generation after every one issued to any producer (D262; `state.cc:274`, `state_application.cc:171`), and a body outside its producer's own session is fenced (`state.cc:286`, `state_application.cc:187`), so no state file of the credential addresses a session it did not open: after the remedy, a kept request meets session_fenced and never applies again. Its fails-without test, test_set's `renamed`, passes on CI's seven platforms with `lost_reopens`, `copy_joins` and `remedy` (generation 2); `unique_generations` checks both paths, the replay by `previous`, exhaustion and the image. | CI 51449058411; 832f18 (both paths, the boundary, 4000 random commands, three voters); 0057b5 and 8327da rerun the shapes and the fails-without | none | exactly once across a producer rename: a body applies only in the session it was made for | "" |
| F7 | no | defect | this branch | Closed. The image tag is DTAIMG04 (`state_image.cc:36`, `:176`), and the image carries the counter and each row's `previous`; a DTAIMG03 image is refused with "foreign application image" (`test_state.cc:1192-1194`, passing on CI's seven platforms). Every other encoding whose meaning changed has its own tag (DTACMD02), and those whose meaning did not are main's (item 8.4). | CI 51449058411; 4f60cb, 37c16b and c02d95 (main's three stores) and 8327da (`image_tag_kept`) rerun it | none | a store not in the current format is refused (D43) | fix round 5 (D256, Detent:da951c87) |
| F8 | yes | defect | this branch | CI fails four tests on all seven platforms, from the round's harness change, not a product path. `Writers.transaction` sends `self.generations[producer]` (`tests/detent_system/writers.py:58`, `:125`), which only `Writers.prepare` sets (`:156-169`). `run_relay_pages.seed` (`run_relay_pages.py:133-139`), which relay_pages, agent_build_sites (`run_agent_build_sites.py:178`) and agent_sigterm (`run_agent_sigterm.py:38`) call, opens the session itself and then calls `writers.transaction(0, ...)`, so its transactions carry generation 0. The authority refuses those with 400 "invalid transaction identity" (`state_codec.cc:90-91`, the same rule as main's, Detent:1abaca5a `state_codec.cc:89-90`). test_system_runner_runtime's six errors are the unit fakes': test_mixed's fake answers every open with generation 1 (`test_mixed.py:52-53`), which MixedWriters now refuses as a generation another producer holds (`mixed.py:223-225`, four cases), and two test_writers cases call `transaction` with no open (`test_writers.py:81-97`, `:122`), so the receipt's generation 1 is not the writer's 0 (`writers.py:139`). test_restart_capacity.py opens itself the same way (`:86-91`, then `transaction` at `:61` and `:133`); it is not in ctest, so CI does not show it. | CI 51449058411 (the four tests, the 400's detail, the six tracebacks); c51ee6 (the three system tests at the head, then with `seed` recording its open's generation) | Every caller that opens a session itself records the generation its open issued, or opens through `Writers`: `run_relay_pages.seed` and test_restart_capacity.py; the fakes issue a generation per producer and answer receipts in it. Fails-without: the four CI tests, which fail at Detent:97f11b5a. | a test writer sends the generation its open issued (D262) | fix round 7 (Detent:05d8ada9) |
| N6 | no | gap | this branch | Settled by the owner: D260 rules `producer_path`'s three sources, and the quest producer-sources carries it. | PLAN.md D260 | none | credential sources | |
| N7 | no | nit | this branch | Closed. producer-state.md still says a diverged status forgets the session (`docs/mechanisms/producer-state.md:109`), and its new sentences state D262 (`:114`). | Read | none | terminal-outcome classification | |
| N8 | no | nit | this branch | Closed. The reset with no answer still exits 75 without asking `/result`, in test_set on CI's seven platforms. | CI 51449058411 | none | exec lifecycle | |
| N9 | no | nit | this branch | Closed; `publish`'s branches keep their mutants. result_order by `answers` reruns in 8327da. | 8327da | none | a request cleared or kept from an HTTP code | |
| N10 | no | gap | main | test_relay_read_lease passes on CI's seven platforms at this head. It stays a hunt candidate from Detent:749e7580's suite 7aa720. | CI 51449058411 | none | relay lease at startup | |
| N11 | no | gap | this branch | Unchanged: the range does not touch the http pin (`cmake/dependencies.json`). | the review at Detent:749e7580 | As there | a request cleared or kept from an HTTP code (D255) | |
| N12 | no | gap | this branch | Answered by the round: the class table pairs open_diverged_kept with `remedy`. It reruns in 8327da. | journal; 8327da | none | the remedy works from every state | |
| N13 | no | nit | this branch | Answered for the round's cases: `renamed`, `lost_reopens` and `copy_joins` read by `strong_read` (`POST /read`, `test_set.py:651`). `Case.restart` still stops the agent with the authority. | `test_set.py:1026-1116` | none | test strength | |
| N14 | no | gap | this branch | Answered by the round: the class table pairs `same_bytes` with application_unbound. It reruns in 8327da. | journal; 8327da | none | test strength | |
| N15 | no | gap | this branch | Four sites of the class table's rows have no mutant of their own: `State::apply`'s exhaustion (`state.cc:269`; exhausted_by_expected mutates `state_application.cc:167` only), the bounded copy of `previous` (`state_application.cc:90`), and the image decoder's read of `previous` and its bounds (`state_image.cc:298`, `:303-304`; the table's image mutants change the encoder's `previous` and the decoder's counter). | ca177b runs one mutant for each | Add the four to the class table once ca177b kills them; one that survives is a site with no test | exactly once across a producer rename: a body applies only in the session it was made for | |
| N16 | no | nit | this branch | A DTACMD02 log written at Detent:7f12ad14 replays at the head under the same tag with D262's numbering, so an open in it would issue another generation than it did. Only this branch ever wrote DTACMD02 (main writes DTACMD01) and Detent is greenfield, so no store is affected (the contributor's ruling 36). | `state_codec.cc:114`; `git diff Detent:7f12ad14 Detent:d1594829 -- src/detent_authority/state_codec.cc` empty | none | a store not in the current format is refused (D43) | fix round 7 (D262, Detent:c5cb3fa7) |
| N17 | no | gap | main | `registry_and_generation_limits`, which main and the branch define and never call (`test_state.cc:923`), now also encodes the replaced rule: it patches a producer's generation to the maximum over a counter of 1, which the image refuses (`state_image.cc:303`), so calling it as is fails. Main's hunt row (Detent:fadcd9eb) covers the uncalled test. | `test_state.cc:923-950`; `.campaign/detent/hunt.md` | Rewrite it for D262 when the hunt row calls it | test strength | |

Blocking: yes or no. Kind: defect (wrong behavior), gap (unproven claim or missing test), nit. A
failing probe is blocking until root-caused to a finding whose fix has a fails-without test. A
finding that would remove or narrow user-visible behavior offers options, including keeping it,
and is never blocking. Introduced: `this branch` or `main`, required on a blocking row; a `main` row
blocks nothing and is listed as a hunt candidate, a hunt row for the lead. Class: the invariant the
finding belongs to, in a few words; a blocking finding whose Class an earlier round on this lens had
opens the converge item at once. Regression: the round whose fix introduced it, "" when it was always
there.

F8 is the one blocking row, and its class is new on this lens. Its fix belongs in the tests: if it
leaves `src/` alone, this review's jobs at Detent:97f11b5a hold for the product code at the fixed
head, and the next review reads them with the fixed head's CI.

## Not run

- The nine jobs still queued when I wrote this: 0057b5, d7d392, d00fc8, 4f60cb, 37c16b, c02d95,
  ca177b, 8327da and c51ee6 are the next review's required reads; any FAIL among them is blocking
  until root-caused.
- Power loss on Linux: the interposer is macOS-only.
- A multi-voter authority behind `/result` with a digest that is not the receipt's. The multivoter
  harness sends matching digests only.
- FreeBSD and headers, which the workflow skips.
- I am a subagent, not a session of my own, so the session-title rule does not apply.

# cli-set review: design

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

This reviews D262 as built at Detent:97f11b5a, the code at Detent:d1594829, as one mechanism: one
generation counter on both application paths, the open's replay by nonce and `Producer::previous`
(ruling 35), DTAIMG04 carrying both, DTACMD02 unchanged (ruling 36), and test_set's `renamed`,
`lost_reopens` and `copy_joins`. It replaces the review at Detent:7f12ad14 (CHANGES, F1) and keeps
F1's id.

F1 is closed in the code for every way the lead named: a rename, a backup, a removed file, a
re-founded authority, a lagging voter or an older image, and exhaustion. One counter numbers every
producer's sessions, every application path carries it, the image keeps it, and `previous` is the
one replay rule. The mechanism has no blocking finding. Three probes on the sites the round's jobs
do not cover are queued (cf0b09, be1e1b, a5eb14); the round's other 21 jobs were cancelled at
16:47, to be resubmitted at F2's fixed head. One finding blocks, and it is not on a product path:
the round's system-harness change fails four tests on every CI platform (F2).

## Evidence I relied on

- test_set 261223-160307-f1dcfc at Detent:129753a8 (code d1594829), passed. The slot's
  `Testing/Temporary/LastTest.log` of that run (16:04 to 16:07) holds 217 PASS and 0 FAIL, with
  `renamed`, `lost_reopens` and `copy_joins` among them.
- The contributor's probe 261223-154057-18bd76 at Detent:d1594829: test_authority_state,
  test_authority_cluster, test_authority_service and test_set passed. It exited 1 only because
  test_authority_daemon has no build target ("NO VERDICT").
- A2's 261223-160427-1cbe53 (exclusive) passed; it is not this lens's.
- Cancelled at 16:47 before they ran, every fails-without among them: e569ec, 2eeb4d, f504ed,
  6e8571, ef373d, 2158e1, 060a06, 0f2850, eeb958, 8f1556, fb5560, 1de10a, a8a1cd, 20c62f, deb7a5,
  9c3ad9, 7322f3, 53ede9, 64265e, 0de284 and bf6eab. The lead says they will be resubmitted at F2's
  fixed head.
- CI 51449058411 at Detent:97f11b5a: the Test step failed on linux-x86_64-clang (job 158986640145),
  linux-x86_64-gcc, linux-arm64-gcc, linux-tsan, linux-asan-ubsan and macos-arm64, each with the
  same four tests ("4 tests failed out of 267", F2). macos-x86_64 was still running. The benchmarks,
  read-counters, both bindings jobs, source-checks and pin-check passed, and so did Docs
  51449058430. There is no RPM run at this head.

## What I checked myself

The scripts are in `.scratch/detent/review-cli-set-design-5/` in the home checkout. Each prediction
was written before the job was submitted. All three run at Detent:97f11b5a on macOS x86_64, and all
three are queued.

| Job | Script | What it runs | Predicted |
|---|---|---|---|
| 261223-162332-cf0b09 | `rename.sh` | Builds test_set, detent-reader, detent-authority and detent-agent (Release). Runs the predecessor's `rename.py` unchanged (for the record: its generation-1 literals are D258's numbering), then this directory's `rename.py` on test_set.py's fixture: `forgotten_reopens`, `lost_reopens`, `copy_joins`, `kept_after_rename`, `renamed_back` (cli to cli2 and back) and `backup_after_reopen`, each key read through the authority's strong `/read` | every property holds; exit 0 |
| 261223-162333-be1e1b | `state.sh` | test_authority_state with `probe_batches.patch`: three producers' opens in one entry issue 1, 2 and 3 through `apply_batch`, `BatchApplication::advance` and start/step, with equal images; a later entry replays the second open to 2 and issues 4 to a fourth; it prints whether the image decoder takes two producers at one generation. Then `mutant_apply_exhausted_by_expected.patch` (`state.cc:269` checks `c.generation == maximum`) must fail test_authority_state | exit 0: the probe passes and the mutant is killed |
| 261223-164120-a5eb14 | `nonce.sh` | `mutant_nonce_constant.patch` makes every open nonce `6e`...`6e` (`producer.cc:269`). test_set's `remedy` and `lost_reopens` must fail: the forgotten or removed file's open then replays into the live session instead of meeting session_fenced | exit 0: killed |

I read the following at Detent:97f11b5a:

- `state.cc` (the open, transaction, close and lookup paths and `apply_batch`).
- `state_application.cc` (`Phase::Session`, `copy_producer`, the candidate, `BatchApplication`).
- `state_administrative.cc`'s candidate, `state.hh`'s `Producer` and counter, `state_internal.hh:17`.
- `state_image.cc` (the encoder's stage 4 and producer rows, the decoder), `state_codec.cc`'s
  validation.
- `producer.cc` (the statuses, `settle`, the open path, the nonce, the path, the body).
- `service.cc:300-372`, `founding.cc:140-175` and `:306-325`, `node.cc:505-600`.
- From test_state.cc: `unique_generations`, `bounded_applications`, `incremental_batches` and
  `registry_and_generation_limits`.
- From test_set.py: `remedy`, `reopened`, `renamed`, `lost_reopens` and `copy_joins`.
- The round's ten mutant patches.
- producer-state.md whole, `AUTHORITY_ARCHITECTURE.md:16`, the site's `authority.md:40-120`,
  format-refusal.md, `SCALE_TARGETS.md:48-56` and `PRODUCTION_CONTRACT.md:61`.
- Every harness that opens a session in tests/ and bench/, `tests/release/compat/transcript.py` and
  the release-1 fixture: voter.tar holds DTACMD02, DTABAT02 and DTAADM01 entries and no image, and
  the transcript's only producer is `writer`.
- `git apply --check` of all 37 test_set and test_state mutant patches at the head: every one
  applies.
- CI job 158986640145's log, and the harness lines F2 names.

## Answers

1. **F1 is closed for every way the lead named.** A body names (generation, sequence) and no
   producer, and the producer is the credential's. One counter, `last_generation_`, issues every
   session's generation on both paths (`state.cc:274`, `state_application.cc:171`). So a body
   matches only the session whose open issued its generation. Every other state file of the
   credential meets a diverged status and forgets its session (D258).

   | Way | At this head | Evidence |
   |---|---|---|
   | A rename | The old name's state meets `unknown_session` while the new name has no session (`state.cc:283`) and `session_fenced` once it has one (`:287`). Its kept request never applies again | `renamed` (f1dcfc); cf0b09's `forgotten_reopens` and `kept_after_rename` |
   | A rename back | The old session's kept request gets its own receipt; the new name's state is fenced under the old name | cf0b09's `renamed_back` |
   | A backup | Of an old session, a rename's case. Within its own session, identity_conflict in other bytes and the earlier receipt in the same bytes (D257, D259) | `remedy` and `same_bytes` (f1dcfc); cf0b09's `backup_after_reopen` |
   | A removed file | Its open at expected generation 0 meets `session_fenced` while the authority knows the name (`state.cc:261-263`). After the rename it opens a generation no file held | `lost_reopens` (f1dcfc); cf0b09's `lost_reopens` |
   | A copy that never diverged | `session_fenced` once the new name's session exists; it forgets, and that session keeps publishing | `copy_joins` (f1dcfc); cf0b09's `copy_joins` |
   | A re-founded authority | Founding mints a fresh cluster, group and epoch (`founding.cc:310`). The state file is `S/producer/<cluster>` (`producer.cc:500`), and the service refuses a body whose cluster, group or epoch is not its own (`service.cc:303-305`) | Read; test_daemon.sh's epoch fencing and test_set's open resent with the epoch wrong (`test_set.py:787-799`) |
   | A lagging voter, an older image | The counter is part of `State`: `next = *this`, the candidate, AdministrativeApplication's `candidate_` and `BatchApplication`'s chain all carry it. The image writes it before the producer count (`state_image.cc:80`), reads it back (`:282`) and refuses a producer above it (`:303-305`). Every voter applies the same committed entries (`node.cc:505-600`), so every voter issues the same generations | `unique_generations` (byte-equal images on both paths; a restored counter 3, then a new open 4); `test_cluster.cc:105` (a voter group issues 2 after writer's 1); be1e1b (three opens in one entry) |
   | Exhaustion | Checked before an open issues, on both paths (`state.cc:269`, `state_application.cc:167`). The counter never wraps, so no generation is issued twice | `unique_generations` (a counter at the maximum answers `exhausted` on both paths); 8f1556 (cancelled, to be resubmitted); be1e1b's `state.cc` mutant |

   The counter is persisted and applied identically on every voter. A restore that keeps the
   cluster would roll it back under the same state file; no restore tool exists yet (Not run).
2. **Rulings 35 and 36 hold.**
   - Ruling 35. One replay rule on both paths: the session is active, the nonce matches and
     `previous == c.generation` (`state.cc:257`, `state_application.cc:157-159`). `previous` is set
     where the open issues (`state.cc:275`, `state_application.cc:172`) and copied with the producer
     (`state_application.cc:90`). The image writes it, reads it and checks it below the generation
     (`state_image.cc:88`, `:298`, `:303`).
   - Under per-name numbering `previous` was always generation − 1, so this is the old rule made
     exact, not a second rule. Nothing in `src` derives an open's generation from its expected one.
     The one remnant is main's release-compat harness (N13).
   - The rule's other half, the producer's fresh nonce, has no class row (N14).
   - Ruling 36. Main writes DTACMD01 and DTAIMG03, and DTACMD02 exists only on this branch. The
     open's bytes (expected generation, nonce) did not change. The generation an open gets is a
     result of applying the log, and DTAIMG04 carries it.
   - A log written by this branch's earlier rounds would replay to other generations. Such logs exist
     only in this branch's test runs, and D43 needs none of them read. The release-1 fixture's log
     has one producer, so it replays to the same generations.
   - The storage stamp stays 2 (`service_runtime.cc:99`): format 2 is release 1's, not yet released
     (format-refusal.md).
3. **The class tables cover the authority's sites; three producer-side rows and two fails-without
   are missing.**
   - Class 1: every listed row has a value test and a mutant; their jobs were cancelled at this head,
     to be resubmitted.
   - Missing rows: the producer's nonce (`producer.cc:266-271`), the state file keyed by the
     credential's cluster (`producer.cc:500`) and the service's identity check
     (`service.cc:303-305`) (N14).
   - Two listed sites have no fails-without (N15): State::apply's exhaustion check and the
     counter's carry between the commands of one entry. Probes a5eb14 and be1e1b run them.
   - Class 2 is complete. The command (DTACMD02: main's log refused, ac96b0), the image (DTAIMG04,
     `image_tag_kept`, 20c62f cancelled) and the unchanged batch. DTAADM01 carries no producer and is
     unchanged, and the stamp is answer 2's. The table could name both, with their reasons.
   - F2 is a class of its own: the harness's openers.
4. **producer-state.md describes one mechanism, with two inexact passages.**
   - The D262 sentence (`:92-95`) matches `state.cc:274` and the lookups (`:283-287`, `:413-419`).
   - `:112-115` assume the remedied file runs first under the new name (N11).
   - The nonce paragraph (`:117-118`) matches `state.cc:257`.
   - The Checks section omits the round's three cases and their mutants (N12).
   - Outside it, SCALE_TARGETS.md's per-producer bytes are main's (N16). `AUTHORITY_ARCHITECTURE.md:16`
     and the site's `authority.md:52-55` state D262 exactly.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no | defect | this branch | Closed. A set applied twice after the remedy's rename, because each name's sessions were numbered from 1. D262 numbers every session from one counter (`state.cc:274`, `state_application.cc:171`) that the image keeps (`state_image.cc:80`, `:282`). So a body addresses one session, and every other state of the credential meets unknown_session or session_fenced and forgets its session (answer 1). | f1dcfc: `renamed`, `lost_reopens` and `copy_joins` pass; cf0b09 (queued) | None | exactly once across a producer rename: a body applies only in the session it was made for | test_set `renamed`, `lost_reopens`, `copy_joins`; fails-without f504ed, 6e8571, ef373d (cancelled at this head, to be resubmitted) |
| F2 | yes | defect | this branch (d1594829) | The round's system-harness change fails four tests on every CI platform. `Writers` now keeps each producer's issued generation (`writers.py:58`, `:125`, `:169`), but only `prepare` records it. `run_relay_pages.py:133-139` opens producer 0 itself, so its transactions carry generation 0. The authority refuses them with 400 "invalid transaction identity" (`state_codec.cc:90-91`). test_system_relay_pages, agent_build_sites and agent_sigterm all seed through it. In test_system_runner_runtime, the model authority answers every open with generation 1 (`test_mixed.py:52-53`), so `mixed.py:219-224` rejects the second producer. `test_writers.py:81-97` and `:122-132` call `transaction` with no open against stubs answering generation 1, so `writers.py:135-138` rejects the receipt. `test_restart_capacity.py:86-91`, not a ctest, opens as run_relay_pages does. This is not a product path: the producer sends a transaction only once it holds a generation (`producer.cc:548-566`), and the 400 is the authority refusing generation 0 as it should. | CI 51449058411 at Detent:97f11b5a: the Test step of linux-x86_64-clang (job 158986640145), linux-x86_64-gcc, linux-arm64-gcc, linux-tsan, linux-asan-ubsan and macos-arm64 | One opener that records the issued generation, used by both `prepare`s, `run_relay_pages.seed` and test_restart_capacity (for example `Writers.open`). The model authority issues from a counter, and test_writers' cases open first or set the generation | every opener in the system harness records the generation the authority issued (D262) | test_system_runner_runtime, test_system_relay_pages, test_system_agent_build_sites and test_system_agent_sigterm, each failing at d1594829 |
| N3 | no | gap | this branch | Carried. Ruling 32's "the new session publishes the set without a second run" has no test_set case: an in-flight request's diverged answer, then the open and the set, in one run. | cf0b09's `kept_after_rename` (queued) predicts it at this head: unknown_session, `applied revision=3`, exit 0 | Optional: a test_set row | the remedy works from every state | |
| N4 | no | gap | this branch | Carried, now a job: `result_order` by `answers`, 7322f3, cancelled at this head before it ran. | `campaign job list` | Read its resubmission when it ends | test strength | fix round 6 (13c22f00) |
| N6 | no | nit | this branch | Carried, and not moot under D262. The diverged message names "another state publishes with this credential", with a new producer name as the remedy (`producer.cc:441-444`). A rename moves every state of the credential. With two live states, the first to run takes the new session and the other is fenced (`copy_joins`: A meets session_fenced and forgets). Its next open is fenced too and names the same rename, which moves both again. Two credentials of one cluster on one host share `S/producer/<cluster>` (`producer.cc:500`), so each switch between them also ends in a diverged status. D262 keeps every case exactly once. | `copy_joins` (f1dcfc); read | The message could tell one state to take its own credential, or the file could be keyed by more than the cluster. The lead's or the owner's call | the remedy works from every state | |
| N11 | no | nit | this branch | producer-state.md:112-115 has "after which that open succeeds" and "every other state of the credential ... meets `session_fenced`". Both hold only when the remedied file runs first under the new name. A state that still holds a session and runs first meets `unknown_session` (`state.cc:283`) and forgets. Its open then takes the new name's session, in the same run when its request was in flight. The remedied file's open meets `session_fenced` (`state.cc:261-263`) and names the rename again. Exactly once holds either way. | `state.cc:261-263`, `:283`; cf0b09's `kept_after_rename` (queued) | "the first state of the credential to run under the new name takes its session; every other one meets `unknown_session` or `session_fenced` and forgets its session" | doc exactness | |
| N12 | no | nit | this branch | producer-state.md's Checks (`:133-165`) lists test_set's cases and mutants but omits `renamed`, `lost_reopens` and `copy_joins`. It also omits `open_diverged_kept` (by `remedy`) and test_state's `application_generation_per_name`, which each of the three fails. | Read | Add them | doc exactness | |
| N13 | no | nit | main | The one remnant of "generation − 1". `tests/release/compat/transcript.py:327-342` says "its previous is G - 1", sends `expected_generation` G − 1 and requires the answer G. That matches D262 only while the fixture's writer is its authority's only producer, as it is for both callers (`fixture_roundtrip.sh:74`, `check_fixtures.sh:64`, `--generation 2`). | grep of src, tests, bench and docs | Pass the expected generation and take the answer's, or say the fixture has one producer | one replay rule | |
| N14 | no | gap | this branch | Class 1 has no rows for three producer-side sites of its invariant. The first is the replay rule's other half, the nonce: fresh per open (`producer.cc:266-271`) and saved before it is sent (`:548-551`). A file that never sent the live session's open cannot join that session only because it lacks the nonce. The other two keep a re-founded authority's sessions apart: the file keyed by the credential's cluster (`producer.cc:500`) and the service's identity check (`service.cc:303-305`). The second has value tests (answer 1); I found no mutant of either. | a5eb14 (queued): a constant nonce against `remedy` and `lost_reopens`. If it survives, the nonce is a blocking gap | Add the three rows, each with its value test and a mutant | no state file can address a session it did not open | |
| N15 | no | gap | this branch | Two listed class-1 sites have no fails-without at this head. State::apply's exhaustion check (`state.cc:269`) has none, because `exhausted_by_expected` patches only `state_application.cc:167`. The counter's carry between the commands of one entry has none, because no test opens two producers in one batch (`incremental_batches` opens one per batch). | be1e1b (queued) | Fold the probe's case into `unique_generations`; add the `state.cc` mutant | no state file can address a session it did not open | |
| N16 | no | nit | this branch | `docs/SCALE_TARGETS.md:52` budgets producers × (177 + results × 80) bytes, main's figure (main's `state.cc:32`). The bound is now 136 + `producer_bytes` = 185 (`state.cc:30-33`, `state_internal.hh:17`); `previous` adds 8. | Read | 185 | doc exactness | |
| N17 | no | nit | this branch | The image decoder checks each producer's generation against the counter and `previous` (`state_image.cc:303-305`), but not against the other producers'. So an image with two producers at one generation decodes. Images come only from the authority's own checkpoints. | Read; be1e1b prints whether such an image decodes | Optional hardening, the lead's call: it costs a set of generations in a bounded decoder | no state file can address a session it did not open | |

Carried unchanged from the review at Detent:749e7580, as the review at Detent:7f12ad14 listed them:

- Its N2, the dead `case Outcome::ask:` (`producer.cc:430`).
- Its N6: `/result` is asked with `saved.generation` (`producer.cc:511`).
- Its N7 (producer-state.md:61-62), N8, N9 and N10.

Closed since the review at Detent:7f12ad14:

- Its N1 and N2: producer-state.md:110-111 and `:105` now say what the code does.
- Its N5: test_daemon.sh's foreign-epoch `/result` carries a digest.

## Not run

- My three probes, cf0b09, be1e1b and a5eb14, are queued at Detent:97f11b5a. F2's fix touches the
  harness only, so they stand for the fixed head if its `src` is unchanged. A failure in any of them
  is a blocking finding until root-caused.
- The round's 21 jobs cancelled at this head, and CI's macos-x86_64 there.
- Linux or FreeBSD runs of the probes. Every run here is macOS x86_64.
- An authority restore. No restore tool exists (`PRODUCTION_CONTRACT.md:61`, a Stage 6 gate). A
  restore that keeps the cluster would roll the counter back under the same `S/producer/<cluster>`.
  Kept bodies carry the old epoch and are refused (`service.cc:303-305`), but a new state could
  address a re-issued generation. That is for the restore quest.
- A multi-voter authority behind `/result`, unchanged since the last review.

I am a subagent, not a session of my own, so the session-title rule does not apply.

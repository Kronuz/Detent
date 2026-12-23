# cli-set: journal

State: working (fix round 8, F2: probe 261223-165654-bcdd32 at cli-set:ab0b8d57)

Lead, round 7 (reviews at 7f12ad14, design F1 = correctness F6, correctness F7): D262, a session's
generation unique across every producer; F7, the image tag DTAIMG04 and a DTAIMG03 refusal test;
test_set adds `renamed`, `lost_reopens` and `copy_joins`, read by POST /read (N13), a mutant each;
fold N12 and N14; list design N1-N6 unless each is a one-line edit.

Quest: .campaign/detent/quests/cli-set.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

- Fix round 8 (design F2 at 97f11b5a; CI 51449058411 failed 4 tests on all 7 jobs). Cause, verified
  in the log and the code: the harness, not a product path. Round 7's `Writers` sent the generation
  only `prepare` recorded; run_relay_pages' seed (relay_pages, agent_build_sites, agent_sigterm) and
  test_restart_capacity opened through `successful` and sent generation 0, which the authority
  refuses (400 invalid transaction identity, state_codec.cc:90); runner_runtime's model authority
  answered generation 1 to every producer. The producer takes the open's answer (producer.cc:561).
  Fix cli-set:1090d663, sweep cli-set:1a95aedb, N14/N15 cli-set:ab0b8d57.

## Next

1. Probe bcdd32 passes: commit State ready, submit round 8's evidence (round 7's 21 resubmitted, the
   new mutants, the suite), push, read CI whole.
2. Then the lead's design and correctness re-reviews (correctness asks for its rename_aba,
   rename_aba_read, pl_open, pl_inflight_remedy and f5_shapes at the fixed head).

## Blocked on

- Nothing blocks.
- For the lead (design review at 97f11b5a): N6 (the diverged message's remedy with two live states
  or two credentials of a cluster) and N17 (the image decoder accepts two producers at one
  generation) are the lead's calls; N16 is outside the set (msg-1507); N11, N12, N13 folded.
- For the lead (design review at 7f12ad14): N1, N2 folded (producer-state.md, one line each); N5
  folded (test_daemon.sh's foreign-epoch /result carries a digest and checks the detail); N4 is a
  job this round; N3 (an in-flight diverged answer, then open and publish in one run) is a test row,
  not folded; N6 is moot under D262 (the other copy meets session_fenced, the rename separates).
- Pre-existing, not this round's: test_state.cc's `concurrent_cas` and
  `registry_and_generation_limits` are defined and never called (on main too, a hunt candidate);
  `test_multi_voter_idle_mutant_{no_wake,retained_poll}.patch` and
  `mutants/n6-rename-before-fsync.patch` do not apply on main, and `mutants/d3-reads-foreign-state.patch`
  stopped applying on this branch before round 7 (src/detent_agent/main.cc).

## Messages

- None open (msg-1488 to msg-1502 answered at cli-set:4e36cdd9).
- Sent msg-1507: the class's sites outside the set (bench/idle-wakeups/pair.py and its three relay
  callers, test_relay_follower_trailing.cc, test_managed_process.sh, test_relay_chain.cc to check,
  N16's SCALE_TARGETS.md).

## Evidence

Round 6: cli-set:7f12ad14's journal. Round 7, code at cli-set:d1594829. All ids 261223-:

- Probe 154057-18bd76 (no --for): test_authority_state, test_authority_cluster,
  test_authority_service passed; test_set passed, 217 PASS 0 FAIL (slot LastTest.log), renamed,
  lost_reopens and copy_joins included; test_authority_daemon had no build target (the suite runs it).
- Submitted at cli-set:129753a8 (the ready State; code d1594829). Rounds 1-6's 33 fails-without jobs
  still hold (rerun: the code each reverts is unchanged).

| Criterion | Evidence |
|---|---|
| A1 | unmutated: test_set 160307-f1dcfc, test_authority_state 160310-e569ec, test_authority_service 160314-2eeb4d; fails-without, application_generation_per_name by renamed 160318-f504ed, by lost_reopens 160321-6e8571, by copy_joins 160324-ef373d, by test_authority_state 160326-2158e1; by test_authority_state: apply_generation_per_name 160329-060a06, open_replay_unfenced 160332-0f2850, open_replay_successor 160335-eeb958, exhausted_by_expected 160338-8f1556, founding_counter_one 160341-fb5560, image_counter_dropped 160345-1de10a, image_previous_dropped 160348-a8a1cd, image_tag_kept 160351-20c62f; open_diverged_kept by remedy 160353-deb7a5 (N12); application_unbound by same_bytes 160356-9c3ad9 (N14); result_order by answers 160359-7322f3 (N4); rounds 1-6's 33 as listed in brief |
| A2 | get's wall time 160427-1cbe53 (exclusive; its twin 27bda6 cancelled, one run); linkage 160428-53ede9 |
| A3 | suite 160441-bf6eab |
| A4 | release goldens under /bin/bash 3.2 160429-64265e; door census 160429-0de284 |
| A5 | CI at the head (pushed at this State) |

## Class sweeps

Rounds 1-6: in git (cli-set:7f12ad14's journal holds round 6's table).

Fix round 7, class 1 (design F1, correctness F6): exactly once across a producer rename.
Invariant: no state file can address a session it did not open. A body names (generation,
sequence) and no producer, so it holds only if no two producers' sessions share a generation (D262):
an open issues the generation after every one issued to any producer, and the counter persists.

| Site | Before | Now | Value test | Mutant |
|---|---|---|---|---|
| Numbering, `State::apply` (state.cc) | `c.generation + 1`, per name | `last_generation_ + 1`, the counter advanced | test_state `unique_generations` (writer 1, renamed 2, reopened 3; the old session's body fenced under the new name) | `apply_generation_per_name` |
| Numbering, `CommandApplication` (state_application.cc, the service's path) | `c.generation + 1` | `source.last_generation_ + 1` into the candidate | `unique_generations` (both paths, byte-equal images); test_set `renamed`, `lost_reopens`, `copy_joins`; `remedy` (generation 2 after the rename) | `application_generation_per_name` by test_authority_state and by each test_set case |
| Open replay, both paths | nonce and `c.generation == generation - 1` | nonce and `previous == c.generation`, the generation the open fenced, kept per producer | `unique_generations`: the renamed producer's open replays to 2; the same nonce at another expected generation is session_fenced | `open_replay_unfenced` (state.cc), `open_replay_successor` (state_application.cc) |
| Exhaustion, both paths | `c.generation == maximum` | `last_generation_ == maximum` | `unique_generations`: an image whose counter is the maximum answers a new producer's open `exhausted` | `exhausted_by_expected` |
| Founding (a fresh State) | first open 1 | counter 0, first open 1 | `unique_generations`: first open 1, `last_generation()` 1; test_set's founded first set saves generation 1 | `founding_counter_one` |
| Image codec (state_image.cc) | no counter | the counter before the producer count, `previous` after each generation; decode refuses a producer above the counter or `previous` not below its generation | `unique_generations`: restored counter 3, a new open 4; the restored replay by `previous`; a counter below a producer's generation refused | `image_counter_dropped`, `image_previous_dropped` |
| Log codec (state_codec.cc) | an open carries its expected generation | unchanged: the log carries commands, the counter is their result | the replay of every log entry on both paths (`unique_generations`, `bounded_applications`) | none: no encoding changed (ruling 36) |

Class 2 (correctness F7): every persisted encoding whose meaning changed carries a new tag.

| Encoding | Meaning changed | Tag | Value test | Mutant |
|---|---|---|---|---|
| Command (state_codec.cc) | receipt digest is the body's (D256, round 5) | DTACMD02 | round 5's: main's log refused (ac96b0) | (round 5) |
| Image (state_image.cc) | the receipt digest (D256), the counter and `previous` (D262) | DTAIMG04 | `unique_generations`: a DTAIMG03 image is refused, "foreign application image" | `image_tag_kept` |
| Batch (DTABAT02) | none: it wraps commands, which carry their own tag | unchanged | round 5's | none |

Fix round 8, class 3 (design F2): every client sends the generation its open answered (D262).
Invariant: no client derives, assumes or defaults a session generation; it keeps the open's answer.

| Site | Before | Now | Value test | Mutant |
|---|---|---|---|---|
| `Writers` (writers.py), both `prepare`s | only `prepare` recorded it | `Writers.open`, the one opener, records it and refuses one another producer holds | test_writers `test_each_producer_sends_the_generation_its_open_answered` (answers 7 and 9); test_system_authority_writers (16 producers, generations 1-16) | `writers-generation-derived` (generation 1) by runner_runtime and by authority_writers |
| run_relay_pages `seed` | own open, then generation 0 | `writers.open(0)` | test_system_relay_pages, agent_build_sites, agent_sigterm | `relay-pages-seed-unrecorded` by relay_pages |
| test_restart_capacity (no ctest) | own open; retry sent 1 | `writers.open(0)`; retry `writers.generations[0]` | read: not a ctest | none (no ctest) |
| Model authorities (test_mixed, test_writers) | generation 1 to every open | a counter from 5, a request naming another session raises | runner_runtime's mixed cases (2 producers) | as above |
| Authority Python tests: multivoter, multi_voter_idle, descriptor_budget, frames_next_slot | sent 1 | the open's answer | each its ctest (one producer: no mutant tells them apart) | none |
| test_daemon.sh | sent 1 | `sed` of open.json; its grep of 1 stays, the founding row | test_authority_daemon | none |
| test_relay_service.Run (and test_relay_hung, read_lease, read_lease_measure through it) | churn sent 1 | `write("/open")` records it | test_relay_service | none |
| Release: services/lib.sh `open_session`/`publish`, operator.sh, peers.sh | grep 1, sent 1 | the answer saved in CONFIG/generation, or read | release goldens job | none |
| transcript.py record and publish (N13) | 1; publish `--generation G` sent G - 1, required G | the open's answer; publish `--expected-generation E` takes the answered one | release goldens, fixture round trip | none |
| C++ service tests: restart_wake, distribution_service, multi_voter_persist, frames_service, history_ranges, idle_wake | sent 1 | parsed from the open's body | each its ctest | none |
| test_service.cc, test_service_wire.cc fixed bodies | sent 1 | kept: fixed strings and digests name the founded first session, and each asserts the open answered 1 | test_authority_service, service_wire | none |
| Product: producer.cc open | the answer (`saved.generation = answer.generation`) | unchanged | test_set | (rounds 1-7) |
| Outside the set | sent 1 | msg-1507 | | |

Class 1 rows added (design N14, N15): the nonce, fresh per open, so a file that never sent the live
open cannot replay it (`lost_reopens` now checks the removed file's open is session_fenced; mutant
`nonce_constant` by remedy and lost_reopens); the file keyed by the cluster (mutant `state_unkeyed`
by planted_state); the service's identity check (test_service: another cluster, group or epoch on
/open, /transactions, /result is 400 `foreign request authority`; mutant `identity_unchecked`);
State::apply's exhaustion (mutant `apply_exhausted_by_expected` by test_authority_state); the
counter's carry within one entry (`unique_generations`: two opens in one entry on apply_batch,
advance and step paths answer 1 and 2).

Folded: N12 (`open_diverged_kept`: a diverged open keeps `open`, killed by `remedy`), N14
(`same_bytes` paired with `application_unbound`, which it kills: 73b751).

## Result

<pending>

## Rulings I made

Rulings 1-34: journal/cli-set-history.md and cli-set:7f12ad14's journal.

35. D262's replay names the generation the open fenced exactly: the producer keeps `previous` (8 bytes
    in memory and the image), so a replay is the same open (nonce and expected generation), as a
    transaction's resend is the same bytes. The image row bounds read one constant pair
    (`producer_bytes`, `receipt_bytes` in state_internal.hh).
36. The command encoding keeps DTACMD02: what a log entry holds is unchanged (an open carries its
    expected generation); the counter is the entries' result, which the image carries under DTAIMG04.
    DTACMD02 is not on main, so no store outside this branch holds it.
38. The C++ fixed bodies in test_service.cc and test_service_wire.cc keep generation 1: their
    transactions and digests are file-level constants naming the founded authority's first session
    (D262's founding row), and each asserts its open answered 1, so the assumption is checked.
39. transcript.py's publish takes `--expected-generation E` (the session it fences) and keeps the
    nonce `E + 1`, so the recorded request bytes are unchanged.
37. The fails-without jobs prove A1, as in rounds 1-6 (the quest's A1 asks for them); A2 is get's
    wall time, rerun at the head.
</content>
</invoke>

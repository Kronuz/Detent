# follower-read-availability: journal history

Doing entries trimmed from the journal, oldest first.

- 2026-12-25 session 1: reproduced at consensus:9093b49 (local, scratch build
  .scratch/detent/follower-read-availability/build, harness with a local latency print, patch
  harness-latency.patch there, not committed): 300 600 reads 4 of 7 ready (p50 1680 ms), 100 200
  reads 6 of 52, 300 600 checkpoint reads 2 of 138 (Busy 64, NotLeader 72), 100 200 checkpoint
  reads 5 of 159. Ready reads took 1.5-2.9 s; a busy follower never expires its read (2413 ms >
  election_max). Fix v1 (probe on keepalives, ack at the lease step, ack covers earlier probes,
  completion while persisting) under measurement.


- Fix v1 measured locally (same harness): every taken read ready in all four arms: 300 600
  9/9 (p50 72, p95 1389 ms), 100 200 47/47 (p95 509), 300 600 checkpoint 126/126 (p95 1150),
  100 200 checkpoint 165/165 (p95 573). Within l_L 976 ms: 6/9, 47/47, 107/126, 165/165.

- Ablations (each reverts one row of v1; scratch ablate.sh, ablate.out), checkpoint arms
  300 600 / 100 200, ready of taken: ack at the full step 84/161, 98/183; keepalive without
  probe 81/160, 162/181; ready_reads busy-gated 77/154, 177/177 (p95 2334); exact probe 122/170,
  108/158. Each row is needed.

- Fix v2 adds the deadline site (lease_tick expires reads; next_deadline reports it busy).
  Tests: read_lease_test read-answers, read-follower, read-overlap; mutants in read_lease_mutants.py.

- 2026-12-26 session 2: harness consensus:62dd5a6 (a2-harness.patch: delay print, seed:N, the
  95%-within-election_max check, the l_L share); local build, four arms at seed 20261213 all pass,
  numbers as fix v2. Docs consensus:5aeff6f (follower-read.md, read-lease.md). Fix-reverted
  mutant consensus:3d5b37b (5aeff6f's parent 62dd5a6 with core.h at main, ref
  refs/mutants/a2-fix-reverted). Cancelled round-1 a82cef, 8064f0, d0de6b, 5b195b (superseded);
  mutant fails-without jobs kept (code they revert unchanged).

- 2026-12-26 session 3: suite 9a52ce at 5aeff6f failed 2 of 248 (log
  ~/.scratch/campaign/jobs/261226-021501-9a52ce/a1/log): (1) consensus_consensus, 14 x "source
  and transfer delays keep periodic contact even when replies are dropped" (consensus_test.cc:1638,
  snapshot_sender_keepalive_pacing; also CI asan-ubsan and tsan, run 51909967456); (2)
  consensus_transport_peers late-append "5 ms hog: commits FAILED, slowest 2006 ms" (peers_test.cc:1355;
  passes on CI's Linux runs). (1)'s cause: the check asserts `!keepalive->read_probe` on a snapshot
  peer's keepalives with 10 reads pending; the fix's Probe-send row gives every keepalive
  needed_probe, so the check pins main's design, not a safety property (a same-term answer from
  any voter confirms leadership; etcd counts heartbeat acks from snapshot-state peers the same way).
  (2) is a 2 s timing bound under a 5 ms executor hog; the change touches no path without reads.
  Attribution jobs: consensus_consensus_test at main 6cfe69; late-append x10 at main 37f4b0, at
  5aeff6f 44ee72. Drafted the strengthened check (uncommitted, consensus_test.cc is outside the file
  set, Blocked on 1), probe c38688 (unversioned, not evidence).

- msg (lead, Blocked on 1 ruled A plus a non-voter check, Detent:c9659695): consensus:ded49bf
  replaces the check with values: the same newest probe on each keepalive; a learner's answer
  echoing it readies no read (D4; the fixture takes an optional learner 4); one voter answer
  readies all 10. Mutant read-counts-non-voters (read_lease_mutants.py; acknowledged() counts
  every ack) at consensus:6b26bc2, ref refs/mutants/read-counts-non-voters.

- 2026-12-26 session 4: suite f65deb at ded49bf failed to compile (consensus_test.cc:1720, :1738
  call `SnapshotSenderFixture::state()`, which lost its no-argument form). consensus:612b25f gives
  `learner` the default false (the constructor's). Mutant read-counts-non-voters rebuilt on it:
  consensus:643feab (ref moved). The new head's submit cancelled d55f05 fd374b and the four A2
  arms; fbe073 (old mutant) cancelled by hand. Late-append: main 37f4b0 0 of 10 failed (slowest
  194-287 ms), ded49bf e886a7 0 of 10 failed (slowest 194-227 ms); 612b25f changes only
  consensus_test.cc, outside consensus_transport_peers_test, so e886a7 is the head's twin (ruling 5).

- 2026-12-26 session 5 (fix round 1, correctness review CHANGES at 612b25f): consensus:db609b5.
  F1: `credit_answer` acks a probe on one rule, `response.start == start_` (success or refusal;
  the term is the callers'). Test `follower_read_test reopen` (the reviewer's cross-start probe in
  the suite: Host gained checkpoint + reopen), read-answers "a success echoing another start
  confirms nothing (F1)". Local: all pass; mutant success-any-start (c69d200, restores
  `response.success ||`) fails reopen "an answer to probe 86 of the previous start confirms no
  read of the reopened start: ready at 3, below W at 5" and read-answers. consensus_test's
  compacted_replication pinned "a compacted refusal contributes no read quorum"; under the one
  rule it confirms (ruling 6), check rewritten by value. N1 stale-term check added; N2 prints
  reads asked; N3 mutants lease-step-unready, busy-deadline-unarmed; four mutants whose search
  text no longer matched rebuilt (busy-no-deadline had been broken since 1ec1bb3). All eight
  mutants fail their case locally (.scratch/follower-read-availability/mutants.sh, not evidence).


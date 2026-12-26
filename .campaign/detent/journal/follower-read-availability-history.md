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


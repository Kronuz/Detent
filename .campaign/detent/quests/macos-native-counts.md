# macos-native-counts: Detent's authority tests count macOS file primitives where the queue counts none native

Risk: low. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status macos-native-counts`.

## Outcome

Detent main's macOS CI is green again after the pin bump to completion 9289796 (Detent:7532da52).
completion:342e103 runs every macOS primitive on the queue's worker, so the queue counts nothing
native there. test_authority_service (test_service.cc:381) and
test_authority_transport_peers_completion (test_transport_peers.cc:246) asserted native counts
above zero. On macOS they now count the file primitives the queue accepted (Read, Write, Sync,
SyncData) as native work and require that nothing ran natively, exactly as journal:811d0ce did
for completion_test. Linux and FreeBSD keep the queue's own counts. No check is loosened (D152):
each still requires the same work to have run.

## Acceptance criteria

- A1 Both tests pass on macOS at the landed code, and the native suite passes: the native check job.
- A2 Each check still fails when its work does not run: a fails-without job per test at a mutant
  that skips the storage I/O the check counts.
- A3 [ci] Detent CI is green on macos-arm64 and macos-x86_64 at the landed commit.

## Contracts

None.

## Decisions

Lead (2026-12-08): the fix follows journal:811d0ce's shape; the counts come from
`CompletionStats::native_by_primitive`/`fallback_by_primitive` (and the extensions).

## May land early

None.

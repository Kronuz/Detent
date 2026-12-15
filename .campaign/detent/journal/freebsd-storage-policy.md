# freebsd-storage-policy: journal

State: working
Quest: .campaign/detent/quests/freebsd-storage-policy.md (the lead's; never edit it)

## Doing

A5: measure the restart race (probe job 261215-072402-58f703 builds the slot; then
`.scratch/freebsd-storage-policy/restart_race.sh` tallies the `failure` row's restart errors).

## Next

1. A5 fix and its forcing (long replay: the first start commits many transactions).
2. Mutants: A1 (runtime ignores the policy), A2 (FreeBSD stays native, a `probe/` branch so
   gh_run dispatches the suite).
3. Round: suite, pins, A1/A2/A5 jobs, push, CI.

## Blocked on

A3's pin check (`tools/check_pins.py` with completion at c4d6fab): 3 mismatches, all at
completion:9289796: consensus, faultlab and journal declare it. The chain (D186 shape):
completion:c4d6fab -> faultlab (completion) -> journal (completion; faultlab for tests) ->
consensus (completion, journal, faultlab) -> Detent (all four). journal's test/ and bench/ and
consensus's test/ still name `LinuxCompletionPolicy` (journal test/completion_test.cc:360,
test/linux_completion_test.cc, bench/completion_bench.cc:58; consensus
test/completion_asio_test.cc:284), so each bump needs that rename too. Outside this quest's
repository: the lead's to schedule. Detent builds at c4d6fab regardless (its manifest's pin wins).

Also outside the file set: site/src/content/docs/operations/authority.md:44,114 still say
`native`/`fallback` are Linux-only.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | <pending> |
| A2 | <pending> |
| A3 | <blocked: pin chain above> |
| A5 | <pending> |
| A4 | docs/LINUX_COMPLETION.md, "storage_backend" (Detent:90ad665b) |

## Result

<pending>

## Rulings I made

- R1 The restart in test_daemon_stop's `failure` row runs `"storage_backend":"fallback"` on every
  platform, not only FreeBSD: fallback is valid everywhere now, and the row tests a failure
  reaching the parent, not a backend.
- R2 Health reports `io_native_available` and `io_setup_error` on every platform (BsdCompletionQueue
  has both now); `io_ring_errors` stays Linux's.
- R3 test_transport_peers keeps RequireNative on Linux only: on FreeBSD it turns a refused AIO
  admission into an operation error, which that test does not exercise.

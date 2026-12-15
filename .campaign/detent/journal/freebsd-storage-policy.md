# freebsd-storage-policy: journal

State: ready for review
Quest: .campaign/detent/quests/freebsd-storage-policy.md (the lead's; never edit it)

## Doing

Round 1 at Detent:474b046b (pushed): jobs below; probes 261215-080846-14d2f7 (x200, 0 writes)
and 261215-080847-e7cc87 (x20, 300 writes) tally restart_race.sh at the fix. Probe
261215-075341-4001b2 (fe344d58): storage_backend on macOS "auto: false, 45, 0, 6" and
"fallback: false, 0, 0, 6", native refused; daemon_stop 20 of 20.

## A5: the cause

The append is refused every time; what varies is which check sees the fence. Probe
261215-073839-419f0f (9cc97f2d, macOS arm64, fallback, 60 restarts): 59 "authority stopped before
a leader was elected: authority worker fenced", 1 "authority committed application/profile
mismatch" (the CI flakes' exact text: jobs 152576947850 and 152450425683; the hunt row's
"became leader and listened" read the first start's log lines). Forced (the first start commits
~300 entries, so replay is long), probe 261215-073840-fd2e36: 6 of 6 "authority recovery application
fenced: storage fenced outside worker". A lone voter's election is due at once at Start
(consensus core.h:821, X5), so its append runs beside the startup's replay loop; the store fences
when the write fails, and the worker reports a reason only on its next turn (worker.h:596). The
check after replay (service_runtime.cc:1075) saw a fence landing in the replay's last yield, called
it a profile mismatch and found no reason; the running service dropped the worker's Fenced reason.
Not the limit, preallocation or the backend.

Mutants: A1 mutant/freebsd-storage-policy/a1-no-policy (Detent:e8e58af4, the runtime builds
Automatic), A5 mutant/freebsd-storage-policy/a5-no-reason (Detent:36e0f3d2), A2
probe/freebsd-storage-policy/a2-native (Detent:a809d527, FreeBSD stays Automatic; a probe/ branch
so gh_run dispatches the suite, which a mutant/ push skips).

## Next

1. restart_race.sh at the fix: 0 writes x200 and 300 writes x20, every error naming the fence.
2. Round: State ready for review; jobs A1 (unit + fails-without at e8e58af4), A2 (gh_run at the
   head + fails-without at a809d527), A5 (daemon_stop x20 + fails-without at 36e0f3d2), verify
   (suite, pins); push; CI.

## Blocked on

A3 only: the pin chain (faultlab -> journal -> consensus at completion:c4d6fab, with the
LinuxCompletionPolicy renames) is the lead's, in progress; the lead bumps Detent's pins through
`campaign pin`, then I rerun the pins job. Pins job 261215-081708-bcc948 is expected to fail
until then (consensus, faultlab, journal declare completion:9289796).

Lead's message (file set widened, chain is the lead's): done. Detent:8bff0933 fixes
site/src/content/docs/operations/authority.md (storage_backend row and paragraph) and
docs/mechanisms/server-composition.md T8, docs only.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | 261215-133337-f19b78 (macOS unit at 4ad28bf1); fails-without 261215-081442-a0571b at e8e58af4; suite 261215-133340-8f42bd; Linux and FreeBSD: CI and the A2 run |
| A2 | 261215-133338-0c9ff1 (gh_run freebsd-suite at 4ad28bf1, daemon_stop included); fails-without 261215-081452-becd3e at a809d527 |
| A3 | pins 261215-133341-9f6fed at 4ad28bf1 (completion c4d6fab through faultlab:b07c702, journal:fa01cde, consensus:047bffa; LinuxCompletionPolicy gone) |
| A5 | 261215-133338-d898b8 (daemon_stop x20 at 4ad28bf1); fails-without 261215-081447-2531f0 at 36e0f3d2; review F1: 261215-133346-34b426 (200 restarts, 1 at the post-replay check, with its reason; 0 without) |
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
- R4 (A5) The failure row checks that the parent's error names the storage fence, from either the
  replay's check or the leader wait, exactly one of two whole lines. The product cannot choose the
  phase: the lone voter's election append runs beside replay (X5), so the old check asserted an
  I/O timing. The leader wait's failure exit stays test_authority_leader_wait's (unit). The new
  check is stricter on the cause: the old one passed "authority worker fenced" with no reason.
- R5 (A5) The check after replay reuses the replay's label ("authority recovery application
  fenced"): it can only see a fence the start's turn or the replay's last yield produced, never a
  profile mismatch the replay applied (the in-loop check sees those first).

# freebsd-storage-policy review: correctness

Commit: fa24cd5bed4fa3b0f249841212c86792f4ea3788
Verdict: CHANGES
Date: 2026-12-15

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

The code is right on every risk named, by reading against consensus:70525095 and completion:c4d6fab.
The one blocking row is evidence, not code: the check after replay is the path that produced the CI
flakes, and no run yet shows it carrying the reason at the fix. It closes with a run, no code change.
(The branch moved on to 26a73534 after this commit; fa24cd5b..26a73534 changes docs and the journal
only, so this review covers the code at 26a73534 too. The docs commit 8bff0933 was not reviewed.)

## Evidence I relied on

- 261215-075341-4001b2 (fe344d58, macOS arm64, done, exit 0): test_authority_storage_backend prints
  "auto: io_native_available false, io_setup_error 45, io_native_submitted 0, io_fallback_submitted 6",
  "fallback: false, 0, 0, 6", and native refused with the exact text; test_authority_daemon_stop passes
  20 of 20 (ctest until-fail:20). fe344d58..fa24cd5b touches only the journal, so it is this code.
- 261215-073839-419f0f and 261215-073840-fd2e36 (9cc97f2d, before the reason fix): 59 of 60 restarts
  end in the leader wait ("authority worker fenced", no reason); forced with 300 writes, 6 of 6 end
  in replay's in-loop check, already with ": storage fenced outside worker". Both exit 1 only because
  restart_race.sh's tally has a syntax error (log: "line 49: unexpected EOF"); the per-run lines are
  complete.
- Not yet: every round-1 job (A1 1df40d/a0571b, A2 4b18b5/becd3e, A5 e60b21/2531f0, suite, pins) is
  queued or running. Linux and FreeBSD behavior is theirs and CI's; I rebuilt none of it.

## What I checked myself

1. Mapping (risk 1). service_runtime.cc:322-327 builds both queues (journal and history) from one
   `policy`: native -> RequireNative, fallback -> Fallback, anything else (only `auto` survives the
   parse) -> Automatic, on every platform. That is the only `NativeCompletionQueue` the authority
   builds (grep of src/ and include/; the relay's `NativeQueue` in detent_delivery/coordinator.hh:14
   is not the authority's knob). `native` is refused at parse (service_options.cc:242-244) and in
   `Service::Service` (service.cc:42-44) before the runtime exists, on every platform but Linux and
   FreeBSD, so macOS never reaches BsdCompletionQueue's `system_error(ENOTSUP)` throw. `auto` is
   Automatic everywhere, as the default constructor was on FreeBSD and macOS before (completion
   c4d6fab: `BsdCompletionQueue(CompletionPolicy policy = Automatic)`), so today's behavior holds.
   Nothing else builds Automatic regardless of the knob; startup recovery's PosixIO is synchronous by
   design (LINUX_COMPLETION.md), not a queue.
2. The A5 reason (risk 2), site by site against consensus worker.h:351-358 (`take_actions` hands out
   the terminal Fenced only once output_ is empty), :596 (a store fenced outside the worker gets its
   reason, "storage fenced outside worker", only on the next turn) and node.cc:425-475 (`drain` stops
   taking worker actions while network_ holds any, and the replay loop never empties network_):
   - replay's in-loop check (service_runtime.cc:1067-1068): the reason was already reachable (fd2e36).
   - the check after replay (:1076-1078): a fence landing in the last yield has no terminal yet;
     `fence_reason`'s new `run_one({0, 0})` (:85-86) is that next turn: with `fenced()` true and the
     worker not closing, `turn` sets the terminal and returns before reading the tick; three
     `take_actions` cover a non-empty output_ ahead of it. Correct by reading; no run yet (F1).
   - the leader wait and the running service (:1173-1174, :1270-1272): the main loop's only network
     drain captures Fenced into `worker_fence`; a fence not yet drained goes through `fence_reason`.
   R5 holds: a profile or application mismatch fences only inside `advance_application`
   (node.cc:635, `application_failed`), which runs only in `node.service`, so the in-loop check sees
   it in the same iteration; nothing applies during the final yield, and with no replay at all
   `node.start()` only drains. So the after-replay check sees only an IO fence, and the old label was
   wrong for it; the new label is the in-loop check's own and now carries the reason.
3. R4 (risk 3). The product runs Start before replay on purpose (service_runtime.cc:1052-1055, "Seed
   the first deadline before Start"), and a lone voter's election is due at once (consensus
   core.h:821, X5), so which check sees the fence is I/O timing the product does not order. The old
   check accepted any stderr containing "authority stopped before a leader was elected" (a substring,
   any cause or none); the new one requires a nonzero status and exactly one of two whole lines, both
   ending in ": storage fenced outside worker". Every output it accepts names the storage fence;
   reason-less and other-cause stops that passed before now fail. That is not D152's loosening (a
   bound widened so a failure main catches passes); it states a race and tightens the cause.
4. R1-R3 (risk 4). R1: on FreeBSD, `auto` cannot fail the row at all (AIO daemons ignore the
   process's RLIMIT_FSIZE: rc5-platforms R17, completion c4d6fab's message), so fallback is the only
   way the row tests anything there; the A2 mutant a809d527 (FreeBSD forced Automatic) is the right
   fails-without. R2: `native_available()`/`setup_error()` exist on BsdCompletionQueue at c4d6fab and
   the health block (service_runtime.cc:752 guard) covers all three platforms; no test or doc parses
   their absence. R3: on FreeBSD test_transport_peers keeps the default (Automatic), as before this
   quest; nothing there changed. None hides a FreeBSD regression; the FreeBSD suite job (4b18b5) is the
   proof and is still running.
5. A3 (risk 5). `git grep LinuxCompletionPolicy fa24cd5b` outside .campaign: none. The pinned
   journal (496f8be), consensus (70525095) and faultlab (b3f1388) headers name no
   `LinuxCompletionPolicy`, so Detent builds at c4d6fab; the pin check's chain mismatch is the lead's.
6. Probe 261215-082137-396146 (queued at fa24cd5b), script
   `.scratch/detent/review-freebsd-storage-policy-correctness/post_loop_reason.sh 200`: labels the
   after-replay site alone ("... fenced after replay"), builds detent-authority, runs the failure row
   (0 writes, fallback) 200 times, tallies each restart's parent error, and fails if any lacks
   ": storage fenced outside worker". It closes F1 when it passes with the after-replay count at
   least 1.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|
| F1 | yes | gap | The after-replay check (service_runtime.cc:1076-1078 with `fence_reason`'s turn at :85-86) is the path the CI flakes took ("authority committed application/profile mismatch", 1 in 60 at 9cc97f2d), and no run at the fix reaches it: 4001b2's 20 runs likely never do (about 1 in 60 each), and the A5 fails-without (36e0f3d2) is killed by the leader-wait site, not this one. | 419f0f (1 of 60 on this path), 4001b2 (20 runs), mutant 36e0f3d2 reverts all three sites at once | No code change: a run at the fix that reaches this site and shows the reason, my probe 396146 (PASS, after-replay count >= 1) or the contributor's 080846 (x200; read its lines, its exit is 1 from the tally bug). If neither reaches it, force it (a test hook that delays the last yield's IO) | a fenced worker's reason reaches every startup check | "" |
| N1 | no | defect | Pre-existing, outside A5: the storage-initialization loop discards network actions (service_runtime.cc:1042) before its fence check (:1043-1044), so a Fenced already drained into network_ is lost and the error has no reason. | file:line | Check the drained actions for Fenced, as the main loop now does | same | "" |
| N2 | no | nit | R1 runs the failure row on fallback on Linux too, so this row no longer exercises an io_uring write's EFBIG fence; that propagation is now the journal's and completion's tests only. | test_daemon_stop.sh:134 | Keep (R1's reason is sound), or run Linux's restart on `auto` | | "" |
| N3 | no | nit | The contributor's restart_race.sh has a quoting error at its tally (log "line 49: unexpected EOF"), so 080846/e7cc87 will exit 1 whatever happens; read their per-run lines. | 419f0f's log | Fix the script or read lines | | "" |
| N4 | no | nit | At fa24cd5b, site authority.md:44 ("native/fallback on Linux") and server-composition.md T8 were stale; 8bff0933 (later, docs only) addresses both, not reviewed here. | fa24cd5b:site/src/content/docs/operations/authority.md:44 | 8bff0933 | | "" |

## Not run

- Linux and FreeBSD: the unit and daemon_stop rows there are the suite job's, CI's and the FreeBSD
  gh_run's (4b18b5, running); I read no result of them.
- No ASan/TSan; no Debug-assert claim is made.
- The docs commit 8bff0933 and site wording.
- The init-path reason loss (N1) was not run.

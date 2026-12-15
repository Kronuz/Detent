# rc5-platforms: journal

State: waiting on jobs 261215-012407-c95735 261215-012408-347f2c 261215-012410-6c69c2 261215-012411-c94baf 261215-012412-4d6c8c 261215-012413-0058e4 261215-012414-8143b2
Quest: .campaign/detent/quests/rc5-platforms.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 6 (code head 36602b24 over ce4847f0), one commit per fix:
- C1 (review F1, blocking) Detent:154a3e97: READ_NAMED_ATTRS (0x8) moved from `reads` to `always`
  in trivial_nfs4_acl. Unit cases by value: FreeBSD's trivial ACL at 0644, 0640 and 0600 (GROUP@
  with flag 0x40; the encoder now writes the flag word, F3), and 0600 with GROUP@ read refused.
  acl_leg.sh adds a 0600 control that must reach `--status`; README states the rule. F2's three
  decoder cases (who length 6 with 2 bytes left, a middle ACE cut inside its padding, EVERYONE@
  WRITE_ATTRIBUTES) ride in the same commit.
- F4, F5 Detent:b53c8eb0 (gh_run.sh): --same-tree also reads previous_filename and refuses a
  compare at 300 files; --mutant prints only `--- leg`, `mode N`, `uid N write: succeeds` and the
  "Detent accepted" FAIL. Self-check by value as R14 (e17651d0->fdeab155 0, 4adfb6c7->e17651d0 1,
  fdeab155->e17651d0 1, same 0); the filter on a770ab's log keeps both legs' preconditions and FAILs.
- FreeBSD suite (run 49494931200, A1 1dae9e, read whole): 4 of 246 failed, one class: a test's
  storage interposition that FreeBSD's kernel AIO path bypasses (R15-R17).
  - test_authority_restart_wake, test_authority_multi_voter_persist: Detent:36602b24 (R15).
  - test_store_residency ("no VmLck"): Detent:9cb6558f (R16).
  - test_authority_daemon_stop: outside my set (R17, Blocked on).
- F6: A1 fails-without and A2's jobs rerun at this round's head on rebuilt mutants (-r6).
- Probes 261215-011405-a7672d (fix) and -011406-ffda2b (mutant): cancelled (the tool superseded
  the first; the round's evidence runs both).

## Next

1. Read the round's jobs whole (grep -a FAIL/Failed): gh_run.sh at the head (the suite's four
   rows), fails-without at each -r6 mutant, A2's test and C1 confirm, verify; then
   `campaign accept rc5-platforms correctness --confirm F1=<A2 job>` is the lead's.

## Blocked on

Lead, test_authority_daemon_stop on FreeBSD (R17; tests/detent_authority/CMakeLists.txt, src and
completion are outside my set). Its A6 row restarts the daemon under RLIMIT_FSIZE at the journal's
data file size and expects the election's append to fail EFBIG. FreeBSD runs that write as native
AIO (completion bsd_completion.h: aio_write for Write), performed by an aio daemon, a kernel process
(freebsd-src releng/14.3 sys/kern/vfs_aio.c:774-777 `td = curthread; ... uio_td = td`, :1179
kproc_create(aio_daemon)), and vn_rlimit_fsizex1 (sys/kern/vfs_vnops.c) checks
`lim_cur(td, RLIMIT_FSIZE)` of that thread, not the requester's: the write succeeds, the node
elects itself and the parent reports ready (status 0, empty restart.err in run 49494931200).
Options:
1. Recommended, one shape with Linux: completion's BsdCompletionQueue takes Linux's policy
   (Automatic, RequireNative, Fallback), and Detent's service_runtime.cc passes `storage_backend`
   on FreeBSD (today the option is accepted and silently ignored outside Linux). Then this row's
   restart sets `"storage_backend":"fallback"` on FreeBSD (the worker's pwrite runs on a process
   thread, under the limit), and restart_wake and multi_voter_persist use "fallback" as on Linux:
   R15's aio_fsync interposers are then removed. A completion change, a pin bump, then this test.
2. A test-only interposer of aio_write in the stop-hooked twin (tests/detent_authority, its
   CMakeLists): smaller, but a second mechanism beside the backend option.
Until then the row fails on FreeBSD as it is (not skipped, not loosened, D152).

Earlier, kept for the lead:
- F1 test_system_dual_stack: reactor-dual-stack's (reactor pin bump, merged at 966b868a).
- F3a, F3c: the lead's rulings (authority-spki-pins); F3b landed here (4c9b39a1).
- P1 detent-agent alone does not build: rc5-install A4. P2 libexecinfo: release-platforms.yml
  passes `-DCMAKE_CXX_STANDARD_LIBRARIES=-lexecinfo` until the test CMake links it. P3 linux-tsan
  test_reader_core fork_adoption race (CI 49388288095): a flake, main's tsan passed it.

## Follow-ups

- Review F7 (R1 accepts deny ACEs of the special principals and ignores the flags word; both
  safe): keeping it, narrowing to FreeBSD's exact equality or refusing inherit flags is the
  owner's call. Unchanged here.
- R9 docs/mechanisms/server-composition.md still says Linux reads the access attribute only
  (rc5-docs).

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | gh_run.sh at 0e388b3f 261215-012407-c95735 (pending); fails-without freebsd-acl-r6 (Detent:34e62f6c) 261215-012408-347f2c, linux-nfs4-r6 (Detent:8a56365a) 261215-012410-6c69c2; verify 261215-012414-8143b2 |
| A2 | unit test at 0e388b3f 261215-012411-c94baf (C1 confirm); fails-without nfs4-trivial-r6 (Detent:c2304fdd) 261215-012412-4d6c8c, named-attrs-r6 (Detent:daf47530, C1) 261215-012413-0058e4 |
| A3 | [manual] R6: the quest's scripts call no HTTP route (`detent-agent --status` reads the pid file) |

## Result

<pending>

## Messages

- msg-1 closed: the lead accepted the diagnosis (Homebrew builds no Intel bottles; `brew install
  llvm` in Kronuz/cpp-libraries cmake.yml:141-143 builds llvm and 10 dependencies from source; the
  step took 1-2 min up to 2026-12-09, runs 48040404312, 48222500727, 48241557516; job
  151593736567 of run 49271439807 shows it). The fix is quest cpp-libraries-intel-llvm (prebuilt
  LLVM and libc++ on the Intel leg, the leg kept); nothing changes in Detent's ci.yml.
- Lead's ask (detent-agent alone fails to build, P1): not in my file set; the lead added it to
  rc5-install as A4 (Detent:80d9522b).

- Lead's message (review F1-F7, 2026-12-15): F1 fixed in its own commit (Detent:154a3e97), its
  C1 confirm is A2's test at the head with its fails-without at mutant named-attrs-r6 (ids in
  Evidence); F2-F5 fixed (R18); F7 a follow-up; F6 the -r6 reruns at this head.

## Rulings I made

- R1 Linux rule (D208), `trivial_nfs4_acl`: trivial when every ACE is allow or deny of OWNER@,
  GROUP@ or EVERYONE@ and no GROUP@/EVERYONE@ allow grants beyond the mode's group/other bits
  (r: READ_DATA; w: WRITE_DATA, APPEND_DATA; x: EXECUTE; READ_NAMED_ATTRS (C1), READ_ATTRIBUTES,
  READ_ACL, SYNCHRONIZE always). Any other principal (named or special), ACE type or permission
  bit (WRITE_ACL, WRITE_OWNER, DELETE, ...), malformed XDR or an ACL over 1 KiB refuses. OWNER@ is
  unlimited: the reader already requires root or the effective user as owner. A subset check, not
  FreeBSD's exact equality: a trivial ACL granting less than the mode is safe and passes.
- R2 The probe logged ACL text and sizes, not bytes: the unit cases encode the probe's
  nfs4_getfacl ACEs by value and assert the probe's sizes (80 and 100 bytes) to tie them.
- R3 test_config_acl_policy now builds everywhere (was FreeBSD-only): the decoder on every
  platform, no_extended_acl through a mocked fgetxattr on Linux, the FreeBSD mocks unchanged.
- R4 FreeBSD 14.5 (14.3 is EOL and off download.freebsd.org's release tree).
- R5 release-platforms.yml also runs on push to quest/** and mutant/** when its files change:
  workflow_dispatch only works once the file is on main. mutant/** skips the suite.
- R6 A3: the quest's scripts call no HTTP route (the legs use `detent-agent --status`, which reads
  the pid file), so they carry no route constant; README says so.
- R7 "Detent refuses the file": `detent-agent --config F --status` prints the reader's refusal
  ("private configuration ownership, permissions or size"); the control reaches "not running".
- R8 ci.yml unchanged: test_config_acl_policy now runs in its whole matrix through ctest.
- R9 docs/mechanisms/server-composition.md (not in my file set) still says Linux reads the access
  attribute only; tests/release/platform/README.md states the rule. For rc5-docs or the lead.
- R10 The suite runs as an unprivileged user (`freebsd_suite.sh`): as root, the ancestry check
  refused the tree (owned by the runner's uid, synced into the guest), root read a mode-0000 file
  (test_status_unreadable says "run as another user") and setfacl had no ACL file system. Linux CI
  runs as a sudo-capable user; the guest now matches it. lsof added (test_relay_hung).
- R11 Mutant runs at 2b933b0b (run 49230478637) and 90acb4aa (run 49230479026) fail exactly their
  named check: freebsd-acl-zfs and -ufs print "FAIL freebsd-<fs>: Detent accepted a file uid 2001
  can write" (linux-nfs4 passes); linux-nfs4 prints "FAIL linux-nfs4: Detent accepted ..." (both
  FreeBSD legs pass). Run 49230588471 at 833f69cc: the three ACL legs pass, the suite fails 24 of 244.
- R14 gh_run.sh takes a branch whose head descends from the job's commit and changes only
  .campaign/ (GitHub's compare), found through the runs at the commit, and counts a run at either
  sha. Self-check `--same-tree` by value (at 1db419a7): e17651d0->fdeab155 (journal) 0,
  4adfb6c7->e17651d0 (code) 1, e17651d0->main (diverged) 1, fdeab155->e17651d0 (behind) 1, same 0;
  the lookup at e17651d0 found quest/detent/rc5-platforms, head fdeab155, run 49491719171.
- R13 gh_run.sh prints each job's log without gh's "job<TAB>step<TAB>timestamp " prefix, so a
  leg's FAIL line starts its line as the leg printed it (what fails-without looks for).
- R12 test_reader_switch counts on FreeBSD by value through sysctl: threads as KERN_PROC_PID |
  KERN_PROC_INC_THREAD (one kinfo_proc per thread), mappings as KERN_PROC_VMMAP vnode entries under
  the store. FreeBSD has no /proc/self/maps either, so its mapping count was 0 (vacuous) before.
- R15 FreeBSD's syncs (completion 9289796, journal 496f8be), every site searched: (a) PosixIO's
  SyncCalls through the seam's fsync_call: file, directory, batch staging and the device flush
  (the directory's fsync on FreeBSD), the fallback worker's syncs; (b) Detent's timed_fsync and
  slot_fsync (format stamp, parent directory, each slot) through the default seam; (c)
  BsdCompletionQueue's native Sync/SyncData, `aio_fsync(O_SYNC|O_DSYNC)` (bsd_completion.h:127),
  told only to the SyncTimer, never to the seam. No other fsync, fdatasync, msync, O_SYNC open
  or syncfs in completion, journal or src/detent_authority. (c) is what the tests missed ("jobs 42
  native, 9 fallback"). Tests per site: restart_wake's hooked pass defines aio_fsync to refuse
  with EAGAIN (the queue's documented fallback admission), so (c) runs as (a), and requires
  refusals > 0 and none run; its default pass runs aio_fsync natively and requires some ran (bounds
  and cap, as Linux's io_uring pass); (a) and (b) are the hooked checks themselves. multi_voter_
  persist refuses throughout and requires a refusal besides its held-sync check.
- R16 test_store_residency on FreeBSD reads locked bytes as the sum of KERN_PROC_VMMAP entries
  flagged KVME_FLAG_USER_WIRED (mlock clips an entry to its range): the same value Linux's VmLck
  gives for the checks (granted equals the wanted pages, refused 0, partial the limit).
- R17 test_authority_daemon_stop: same class (RLIMIT_FSIZE does not reach FreeBSD's aio daemon);
  no in-set fix, Blocked on.
- R18 Review F2-F5 fixed (F2 cases, F3 flag word, F4 rename and cap, F5 mutant filter); F7 a
  follow-up for the owner.

# rc5-platforms: journal

State: waiting on jobs 261215-001137-1dae9e 261215-001139-6a2501 261215-001141-522523
Quest: .campaign/detent/quests/rc5-platforms.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round at 5106a16e (merge of main f42dea0a; F3b 4c9b39a1; F3a, F3c from authority-spki-pins and
authority-stop-tests). Run 3 (49388285304 at 7ba968f1): the three ACL legs passed; freebsd-suite
failed building test_store_residency.cc:100 (mincore char vector), fixed on main (d036a4f1), merged.
Fails-without 261214-233749-1a012a (freebsd-acl-r4, run 49489606419): both FreeBSD legs printed
"FAIL freebsd-<fs>: Detent accepted a file uid 2001 can write", but the tool saw no failed test:
gh's log prefix (job, step, timestamp) kept FAIL off the line start. 9b502f57 strips it in
gh_run.sh (R13); the r4 jobs cancelled. Mutants rebuilt on 9b502f57 as
mutant/rc5-platforms-<name>-r5 (config_trust_internal.hh unchanged since their base 2e24bf40):
freebsd-acl Detent:3d803617, linux-nfs4 Detent:87e4202b, nfs4-trivial Detent:a19af2ac.
Round at e17651d0 (msg from the lead, answered here):
- A1 261214-235114-599ba7 failed in 4 s: "no branch of Kronuz/Detent has e17651d0 at its head"
  (the journal commit fdeab155 moved the head). Fixed in 1db419a7 (R14).
- Fails-without a770ab (freebsd-acl-r5, run 49491719882) and f9e186 (linux-nfs4-r5, run
  49491719868), read whole: each failed for its mutant, not the head check (mutant branches have
  their commit at the head). a770ab: "FAIL freebsd-zfs: Detent accepted a file uid 2001 can write"
  (log line 725) and "FAIL freebsd-ufs: ..." (1490), no other FAIL; f9e186: "FAIL linux-nfs4:
  Detent accepted ..." (755), no other. Their scoring is unchanged by 1db419a7: not resubmitted.
- A2 40f0e3 passed; fails-without 312c54 (nfs4-trivial-r5) failed as it must.
- Verify b86337 failed only test_authority_frames_service (frames-service-race's flake).
- Run 49491719171 at e17651d0 (suite with F3a-c): the three legs passed; suite still running.
Jobs at 93636383: A1 gh_run.sh on push run 49494931200 261215-001137-1dae9e, verify
261215-001141-522523, probe 261215-001139-6a2501 (R14's --same-tree self-check as a job). Kept:
A1 fails-without a770ab, f9e186; A2 40f0e3, fails-without 312c54.

## Next

1. Read the round's jobs whole (grep -a FAIL/Failed): gh_run.sh at the head (freebsd-suite with
   F3a-c, the three legs), verify, A2's test, fails-without at each mutant; fix what is mine.

## Blocked on

Lead, for a green FreeBSD suite (run 49230588471; code outside my file set; each reproduced there):
- F1 test_system_dual_stack (IPv4 refused on a `[::]` listener; FreeBSD's v6only defaults to 1):
  the lead's ruling, fixed in Kronuz/reactor by quest reactor-dual-stack, then a reactor pin bump;
  rc5-platforms lands after it. Until then its failure on FreeBSD is reactor-dual-stack's; it stays
  as it is (not skipped, not loosened).
- F2 test_reader_switch (`/proc/self/task`, Linux only): file set widened by the lead; fixed in
  this quest (R12), checked by the suite's next run.
- F3 decided from run 2 (49327337465 at b1219dfe): 8 of 244 fail (24 in run 1). Besides F1
  (dual_stack, fixed on main by the reactor pin, merged at 966b868a) and F2 (reader_switch, R12):
  - F3a test_agent_/test_authority_/test_relay_private_config and test_private_config_reader:
    "<file> without the ACL: refused". FreeBSD `setfacl -b` keeps a recalculated mask entry
    (bin/setfacl/remove.c: `acl_strip_np(acl, !n_flag)`; acl_strip.c adds the mask back when
    recalculating), so 4 entries remain and `acl_is_trivial_np` (POSIX: trivial only at 3) says
    non-trivial: Detent's refusal is right, the test's removal is incomplete. Fix: `setfacl -bn`
    on FreeBSD in tests/detent_authority/test_private_config.hh `acl()`. Needs that file in my
    set (one line); recommend widening.
  - F3b test_local_trusted_paths: "cannot inspect publisher directory component". A product bug:
    FreeBSD's open(2) with O_NOFOLLOW on a symlink fails EMLINK, not ELOOP (sys/kern/vfs_vnops.c
    vn_open_vnode: `if (vp->v_type == VLNK) ... return (EMLINK)`), and
    src/detent_local/generation_file_access.hh:137 treats only ENOTDIR/ELOOP as an alias, so every
    root-owned symlink component is refused on FreeBSD (its default /home -> /usr/home included).
    Fix: accept EMLINK there (the only ELOOP site in src/include). Owner: the lead's call
    (detent_local); the test already covers it by value.
  - F3c test_authority_restart_wake (both runs): "default round 3 synced 0 ms of history before
    its stop: the test did not exercise history". The test's own coverage guard: on FreeBSD no
    history sync lands before round 3's stop. Not environmental (same in both runs); needs the
    restart-wake test's owner to see why history's syncs miss that window on FreeBSD. Not
    investigated further (outside my set).
- Lead's rulings: F3a and F3c go to authority-spki-pins (its msg-2; tests/detent_authority/**);
  F3b is mine once last-mile-reads lands and the lead widens my set to
  generation_file_access.hh. rc5-platforms lands after authority-spki-pins and last-mile-reads.
  F3b's fix is prepared, not committed: .scratch/detent/rc5-platforms/f3b-emlink.patch in the
  home (accept EMLINK beside ELOOP). Its by-value test exists: test_local_trusted_paths accepts
  root-owned aliases (absolute, relative, combined, a 40-link chain) and fails without the fix on
  FreeBSD (runs 2 and 3); the fails-without job runs there at a mutant without the patch.
- Run 3 (after this push): checks F1 and F2 on FreeBSD; F3a-c stay until their fixes land.

For the lead (pre-existing, outside my file set):
- P3 CI 49388288095 at 0dbd8c66: linux-tsan failed test_reader_core, a race report in
  fork_adoption's forked child (detent_close at test_reader_core.cc:1279 against the parent's
  reader thread's VerifiedPages::test load, a thread that does not exist in the child). Not my
  files; main's tsan at caa9e058 (run 49454499735) did not fail it: a flake of that test.
- P1 detent-agent alone (authority, relay and managed delivery off) does not build: `task` is
  fetched only when one is on (CMakeLists.txt:93), and daemon.hh includes process.hh. Job
  261213-225137-f194be at main b0fb7fbc. The legs build the agent with managed delivery on.
- P2 On FreeBSD the tests that include tests/detent_local/dense_fixture.hh fail to link:
  backtrace(3) is in libexecinfo (run 49224846250, job freebsd-suite: test_delta_transfer;
  those directories equal main's). release-platforms.yml passes
  `-DCMAKE_CXX_STANDARD_LIBRARIES=-lexecinfo` until the test CMake links it.

## Evidence

| Criterion | Evidence |
|---|---|
| A1 | <pending> |
| A2 | <pending> |
| A3 | <pending> |

Probe 261213-220315-f7f41b (macOS, test_config_acl_policy at Detent:ca483e93): passed.
Run 49224846250 (ceb65390): every job failed building (P1 legs, P2 suite at 490/582 after 10 min);
the Linux leg's export step worked (aclmode passthrough, nfsd up, /detent-zfs exported).
Mutant branches pushed at 2e24bf40: mutant/rc5-platforms-freebsd-acl (Detent:2b933b0b),
mutant/rc5-platforms-linux-nfs4 (Detent:90acb4aa); local only: mutant/rc5-platforms-nfs4-trivial
(Detent:23882e45).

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

## Rulings I made

- R1 Linux rule (D208), `trivial_nfs4_acl`: trivial when every ACE is allow or deny of OWNER@,
  GROUP@ or EVERYONE@ and no GROUP@/EVERYONE@ allow grants beyond the mode's group/other bits
  (r: READ_DATA, READ_NAMED_ATTRS; w: WRITE_DATA, APPEND_DATA; x: EXECUTE; READ_ATTRIBUTES,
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

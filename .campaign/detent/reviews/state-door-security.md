# state-door review: security

Commit: 1fe0aea7b778bfb6ec2dc388fca0dd1f065c3390
Verdict: APPROVE
Date: 2026-12-22

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

This re-review covers the fix round. The code is Detent:04a507dd; the three commits after it
change only the journal. The earlier review was CHANGES at b91a7000, with F1 blocking.

## Evidence I relied on

I read each log whole at `/Users/kronuz/.scratch/campaign/jobs/<id>/a1/log`.

- Suite 261222-145605-d84dbf and plain test 261222-145609-514b07, at the head's code: passed.
- no_acl, 261222-145613-375162: `MUTANT KILLED`. It fails acl A (provisioning, then read, start
  and provisioning of the S it created), acl B, inherit-only, owner and system, each wanting
  `an access control list grants beyond its mode`.
- umask_open, 261222-145617-7eb2ec: `MUTANT KILLED`. It fails umask 0477 and 0777 with
  `open managed directory component: Permission denied`, and leaves `a` at 0300 or 0000 with the
  rest absent. That is the old F2 behavior.
- no_fstat, 261222-145621-a20401, regenerated: `MUTANT KILLED` on the owner, mode, system and ACL
  cases.
- Census 261222-145656-c4e411 and release build 261222-145701-03518d: passed.
- RPM run 51167948502 at 1fe0aea7, job `State door (rocky-8, root and a second user)`
  158036633968: success, with 43 PASS lines and no FAIL. The log is kept at
  `.scratch/detent/review-state-door-security/ci-state-door-1fe0aea7.log`. The new sections pass:
  1. `R2 by POSIX ACL`: alice's named rwx entry reads 0770 and is refused. Under a mask without
     write, alice cannot write. Below alice's default entry, bob's S comes out 0700 with an empty
     mask, and alice cannot write in it.
  2. `umask 0777`: each new component is 700.
- CI run 51167949110 at 1fe0aea7: every Linux leg (gcc, clang, arm64, asan-ubsan) passed. The
  macOS legs and tsan were cancelled, and freebsd-x86_64 was skipped (ci.yml `freebsd: false`).
  That is the lead's A4 question, not this lens's.

## What I checked myself

1. F1, macOS. `not_own` (config.cc:108) calls `acceptable_acl(descriptor, DenialsAllowed)` on
   the opened descriptor, after the owner and mode checks. Both read and provisioning go through
   it, and so does `--system`'s `open_directory`. The check is made on the descriptor, so there
   is no TOCTOU.
   - On macOS (config_trust_internal.hh:25-45), `acl_get_fd_np(fd, ACL_TYPE_EXTENDED)` returns
     no ACL with ENOENT, which is accepted. Any other error is refused, and so is any entry whose
     tag is not `ACL_EXTENDED_DENY`. The tag is the same for inherited, explicit and inherit-only
     entries, so cases A and B and inherit-only are all refused. The no_acl job shows each one.
     Deny entries pass, and the `acl deny` case reads `own`.
   - An iteration error other than the end-of-list EINVAL, or a failing `acl_free`, is refused.
     So F1 fails closed when the ACL cannot be read.
2. F1, FreeBSD (:46-57). It reads the NFSv4 ACL, else POSIX.1e, and accepts only a trivial ACL.
   No ACL is accepted only when it reports EOPNOTSUPP and `fpathconf` says neither kind is
   supported, so it fails closed. An unknown platform's branch returns false (:63-66): it fails
   closed, and every S is foreign. macOS and FreeBSD use `<sys/acl.h>`, which ships with the
   system, so there is no build-time fallback that opens.
3. F1, Linux (:58-62). It returns true. That is sound for POSIX ACLs: with named entries, the
   group bits are the mask, and the mode check (config.cc:103) refuses any mask with write. The
   container cases show this as a second user, beside the unit test's setfacl cases. For Linux
   NFSv4, see F4.
4. Mutant coverage by platform:
   1. macOS: killed by local jobs (no_acl, no_fstat).
   2. Linux: the ACL call is a no-op there. The mode check's mutants (round 1's no_mode and
      no_fstat) are macOS jobs. The Linux behavior is proven by CI legs: rpm.yml's rocky-8
      container job and ci.yml's Linux suites.
   3. FreeBSD: no test of the door runs. It is proven only by composition: the call site is live
      (killed on macOS), and the shared predicate's FreeBSD answers are proven by
      release-platforms.yml's `freebsd-acl-ufs` and `freebsd-acl-zfs` legs. Both are green in
      runs 49962253830 and 49706687884 for the store. Those runs do not trigger on this branch,
      because config_trust_internal.hh is unchanged.
5. F2 (directory.cc:89-98). The retry runs only on a component this call created
   (`created && errno == EACCES`). It sets `mode` with `fchmodat(..., AT_SYMLINK_NOFOLLOW)`,
   reopens with the same flags, and `fchmod`s again on the descriptor.
   - `mode` is validated on entry (directory.cc:67-69: no 022 bits, owner rwx). With the door's
     argument of 0700, no ancestor gets more than 0700, which is within D243: no ancestor rule,
     and S has no group or other write. A pre-existing component is never touched.
   - The unit test runs each umask from 0022 to 0777, checking every created component at 0700
     and a read after. The container passes umask 0777 on rocky-8.
   - Journal ruling 14 expects rocky 8's glibc 2.28 to answer ENOTSUP. The CI run shows rocky:8
     succeeding, so its glibc evidently has the no-follow `fchmodat` (my inference). A libc
     without it still fails closed and leaves the old residue (F2's note).
6. F3. config.cc:114-116 now says that the `lstat` decides absent against foreign, and that a
   swap changes only the refusal. That is true. `entry_reason` is reached only after a failed
   open (config.cc:146, on ELOOP, EMLINK or ENOTDIR) or a provisioning exception (config.cc:164),
   and neither path uses a descriptor. The docs (state-door.md) say the same.
7. New holes in 04a507dd:
   - The added `fchmodat` never follows a link.
   - A hostile parent owner who swaps in another directory between `mkdirat` and the reopen
     gets EPERM on a directory that is not the caller's. A swap to a directory of the caller's
     is the window that existed before (mkdirat to openat), and it is still caught by the
     identity check at directory.cc:131-134 and by R2 on S.
   - R1 is unchanged: root is refused before any creation. The retry cannot fire for root,
     whose open does not fail with EACCES.
   - The ACL check only adds refusals.
   - No new path-based decision.

No new probe was needed: the passing jobs and CI legs above answer each named risk.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | no (closed) | defect | this branch | Closed. R2 refuses an S with any extended allow entry on macOS: inherited, explicit, inherit-only, or the owner's. On FreeBSD it refuses any non-trivial ACL. Linux POSIX entries are bounded by the mode check through the mask. The check is made on the descriptor and fails closed on a read error or an unknown platform. | no_acl 261222-145613-375162 (killed, cases A, B, inherit-only, owner, system); suite 261222-145605-d84dbf; RPM 51167948502 `R2 by POSIX ACL` | (landed in 04a507dd) | R2: S writable only by its owner | "" |
| F2 | no (closed where `fchmodat` no-follow exists) | defect | main | Fixed. Provisioning under umask 0477 or 0777 now creates every component at 0700 and leaves no residue, on macOS and on rocky-8. A libc whose `fchmodat` lacks AT_SYMLINK_NOFOLLOW still fails closed with the old 0300/0000 residue. No ancestor widens beyond `mode` (0700). | umask_open 261222-145617-7eb2ec (killed); RPM 51167948502 `umask 0777` | Optional: remove the created component (`unlinkat(..., AT_REMOVEDIR)`) when the `fchmodat` fails, so no libc leaves a residue | provisioning modes independent of umask | "" |
| F3 | no (closed) | nit | this branch | Closed. The comment now states what the `lstat` decides (absent against foreign, the refusal only). | config.cc:114-116 | (landed) | R2 decided on the descriptor | "" |
| F4 | no | gap | main | `acceptable_acl` on Linux does not read `system.nfs4_acl` for directories (config_trust_internal.hh:58-62), unlike `no_extended_acl` for files (:124-132, D208). On an NFSv4-mounted home whose server keeps native ACLs, a named allow-write entry need not appear in the mode bits, so S could read `own`. knfsd maps NFSv4 ACLs to POSIX ones, whose mask the mode check reads. Not run: there is no native-ACL NFS server here. The predicate is shared with the store's directories, so it is a hunt candidate for the one predicate, not this quest's. | config_trust_internal.hh:58-62 beside :124-132 | In the Linux branch, refuse a non-trivial `system.nfs4_acl` via `trivial_nfs4_acl`, the way files do; the `linux-nfs4` leg proves it | R2: S writable only by its owner | "" |

Non-blocking notes:

- Journal ruling 14 says rocky 8's glibc answers ENOTSUP, but the rocky:8 container passes umask
  0777. The ruling's text is stale, not the code.
- FreeBSD's R2-by-ACL for the door has no door test. It rests on the shared predicate's
  `freebsd-acl-*` legs (green for the store) and the macOS kill of the call site.
- The hunt row on `provision_directory`'s unchecked ancestor walk stays C5's (unchanged).

## Not run

- FreeBSD: no host, the CI leg is skipped, and release-platforms.yml does not trigger on this
  branch.
- Linux NFSv4 against a server with native ACLs (F4).
- A libc without no-follow `fchmodat` (the F2 fallback path).

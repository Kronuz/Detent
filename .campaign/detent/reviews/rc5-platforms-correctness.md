# rc5-platforms review: correctness

Commit: ce4847f0435cf50b06e561b3171d62495a74de03
Verdict: CHANGES
Date: 2026-12-15

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Code reviewed at Detent:1db419a7 (ce4847f0 adds only the journal). Not a session of its own: a
subagent of the lead's session.

## Evidence I relied on

- Fails-without 261214-235116-a770ab (freebsd-acl-r5, Detent:3d803617, run 49491719882) and
  261214-235118-f9e186 (linux-nfs4-r5, Detent:87e4202b, run 49491719868), read whole: each FAIL is
  the leg's "Detent accepted a file uid 2001 can write", and each mutant log also shows the
  precondition holding (`mode 644`, `uid 2001 write: succeeds`, control `not running`). So the
  mutant runs fail at Detent's check, not at setup. `campaign status` counts both as stale because
  gh_run.sh changed (F6).
- Fails-without 261214-235122-312c54 (nfs4-trivial-r5): 10+ by-value FAIL lines.
- Self-check probe 261215-001139-6a2501 (R14 `--same-tree`): `PASS same-tree self-check`.
- Release platforms run 49494931200 at Detent:93636383: freebsd-acl-zfs, freebsd-acl-ufs and
  linux-nfs4 succeeded. Their logs (job API) show the precondition, then "Detent refuses the file"
  and PASS. freebsd-suite was still running at review time.
- CI run 49388288095 at Detent:0dbd8c66 (config_trust_internal.hh and the test are unchanged
  since): ci / linux-x86_64-gcc ran `test_config_acl_policy ... Passed`, so linux_cases ran on Linux.

## What I checked myself

Scripts are in `.scratch/detent/review-rc5-platforms-correctness/`.

- 261215-001658-a6afe4 (`run.sh`, at ce4847f0) ran three checks:
  1. An independent oracle of R1's rule against `trivial_nfs4_acl` under ASan and UBSan: 400,000
     random structured ACLs and random bytes (truncated, extended, recounted, huge counts, odd
     flags and padding). Result: 0 mismatches, no sanitizer report.
  2. The unit test at the head under ASan and UBSan: PASS.
  3. 15 single-condition decoder mutants against the unit test: 11 killed, 4 survived (F1, F2).
- 261215-001945-f2f5a9 (`freebsd_trivial.sh`): the trivial ACL a FreeBSD server sends at 0644,
  0640, 0600, 0400 and 0444. It FAILs at 0640, 0600 and 0400 (F1).
- Read `open_publisher_directory` for the EMLINK change (risk 2). The errno only lets the
  component reach `fstatat(AT_SYMLINK_NOFOLLOW)`, and classification runs on that result:
  - A directory is reopened through the full trust check. A component that keeps failing is
    bounded by the 256-component cap.
  - A symlink must be root-owned in a root-owned parent and stable across `readlinkat`.
  - Anything else is refused with "untrusted ancestry".

  So an EMLINK from another cause cannot be accepted as an alias. FreeBSD's open(2) returns
  EMLINK only for O_NOFOLLOW on a symlink. Linux and macOS never return it from open. Correct.
- gh_run.sh (risk 4), read whole:
  - `same_tree` requires compare status `ahead` and only `.campaign/` filenames.
  - The lookup fails closed when no branch or run matches, or when a dispatch is impossible.
  - In head mode a pass needs every named job's GitHub conclusion to be `success`, so a missing,
    skipped or in-progress job exits 1.
  - `cut -f3-` keeps tabs inside a log line.

  Gaps are F4 and F5.
- release-platforms.yml and acl_leg.sh (risk 3):
  - Each leg checks its precondition before Detent runs: mode without group or other write, the
    uid 2001 append grows the file, the mode is unchanged, and uid 2001 cannot write the control.
    It then needs the control accepted and the subject refused with the same bytes.
  - The three mutants each disable exactly the check their leg exercises.
- ci.yml (risk 5): not in the diff. `test_config_acl_policy` is added to every platform's ctest;
  nothing is removed or skipped.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | Linux refuses the trivial ACL a FreeBSD NFSv4 server sends for any file whose group or other read bit is clear, which includes the secrets file's 0600. `reads = 0x1 \| 0x8` makes READ_NAMED_ATTRS need the r bit. FreeBSD always grants READ_NAMED_ATTRS to group@ and everyone@ (UFS and OpenZFS), as it does READ_ACL, READ_ATTRIBUTES and SYNCHRONIZE. A2 ("accepts a trivial one") fails for FreeBSD and OpenZFS servers (FreeBSD, TrueNAS); the Linux leg's own server is one. The legs miss it because the only control is 0644. | Job 261215-001945-f2f5a9: `FAIL refused FreeBSD trivial ACL at 600`, also 640 and 400. include/detent/config_trust_internal.hh:91. freebsd-src releng/14.3 sys/kern/subr_acl_nfs4.c:1135-1136 (`user_allow = group_allow = everyone_allow = ACL_READ_ACL \| ACL_READ_ATTRIBUTES \| ACL_READ_NAMED_ATTRS \| ACL_SYNCHRONIZE`). openzfs zfs-2.2-release module/os/freebsd/spl/acl_common.c `acl_trivial_access_masks`: group and everyone start with READ_NAMED_ATTRS. Linux leg log (job 152370443259): `A:g:GROUP@:rtncy`, `A::EVERYONE@:rtncy`. Mutant `named-attrs-not-read` survives the unit test (a6afe4). | Move 0x8 from `reads` to `always`. Add unit cases by value for the FreeBSD trivial ACL at 0600 and 0640, with GROUP@ carrying flag 0x40 (fails without). Add a 0600 control to acl_leg.sh so the Linux leg accepts real FreeBSD bytes at the secrets mode. |
| F2 | no | gap | Three decoder conditions have no unit case that fails without them: the who-length bound (line 101), the pad bound (line 106), and GROUP@/EVERYONE@ WRITE_ATTRIBUTES being refused. The oracle shows the head is right; the test does not pin it. | a6afe4: `no-length-bound`, `no-pad-bound` and `write-attributes-always` SURVIVED. | Add cases: a who length of 6 with 2 bytes left, a middle ACE truncated inside its padding, and `EVERYONE@` with `T`. |
| F3 | no | nit | The unit encoder always writes flag 0, but real servers send GROUP@ with ACE_IDENTIFIER_GROUP (0x40), as the Linux leg log shows. The test never exercises the flags word. | tests/detent/test_config_acl_policy.cc `encode` (`word(0)`). | Encode the flag; F1's cases cover it. |
| F4 | no | gap | `same_tree` reads only `.files[].filename`. A rename that moves a code file into `.campaign/` lists only the new name, so it passes as journal-only. GitHub's compare also caps files at 300. Not hit by any real head. | tests/release/platform/gh_run.sh:18-20 | Add `(.files[].previous_filename // empty)` to the jq. Refuse when the file count reaches 300. |
| F5 | no | nit | `--mutant` rewrites only `FAIL`. The tool's other failed-test forms (`^\s*failed: `, `Assertion failed`, ctest `***Failed`) in a leg log would still count as the mutant being caught. | gh_run.sh:76. campaign_tool/jobs.py FAILED_TEST | Keep only the "Detent accepted" line in mutant mode (for example `grep -a 'Detent accepted'` plus the job header), or rewrite every cue. |
| F6 | no | gap | Evidence at this head is incomplete; the tool enforces this at landing. | `campaign status rc5-platforms` | Resubmit or rerun: (1) `campaign status` counts fails-without a770ab and f9e186 as stale because gh_run.sh changed; (2) A2's 40f0e3 ran other code; (3) A1 1dae9e is waiting on freebsd-suite in run 49494931200; (4) verify 522523 is queued. |
| F7 | no | nit | R1 accepts deny ACEs of the three special principals and ignores the flags word. Both are safe: a deny only restricts, and special-principal names win over the group flag. This is broader than "deny ACEs, inherit flags refused" and than FreeBSD's exact-equality rule, and the journal (R1) states it. Keeping it, narrowing it to FreeBSD's equality, or refusing inherit flags is the owner's call. | include/detent/config_trust_internal.hh:96-114. Test "a deny of a special principal" | None needed. Options are listed above. |

## Not run

- The FreeBSD suite at this head (run 49494931200 is still running), and the legs with a 0600
  file on real servers.
- knfsd-served trivial ACLs at 0600. knfsd sets no READ_NAMED_ATTRS, so F1 does not affect them.
- Other Linux ACL xattrs (`system.cifs_acl`, `system.smb3_acl`), which are outside D179 and D208.
- No fuzzing of the real `fgetxattr` path on Linux. The mocked cases ran in Linux CI.

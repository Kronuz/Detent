# rc5-platforms: Release 1 platform and sanitizer matrix, FreeBSD and NFSv4 ACL legs

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status rc5-platforms`.

## Outcome

The final supported-platform and sanitizer matrix runs on the integrated source: the FreeBSD 14
suite and the ZFS and UFS NFSv4 ACL legs in `release-platforms.yml` (hosted `vmactions/freebsd-vm`),
the Linux NFSv4 leg, and Linux's refusal of a non-trivial `system.nfs4_acl` (D208), test-first.
Design: D1 row 1 and D2 of docs/design/release-candidate.md (rc5-release-candidate branch,
Detent:91ab11c0).

## Acceptance criteria

- A1 The matrix of D1's evidence table, row A1: `ci:` jobs of `ci.yml` at the head, `campaign verify rc5-platforms`, `release-platforms.yml` (FreeBSD suite, ZFS and UFS ACL legs, the Linux NFSv4 leg per D2). Each ACL leg first proves a foreign uid's write succeeds while the mode shows no group or other write, then that Detent refuses the file; each leg has its own --fails-without mutant. The FreeBSD suite excludes `test_authority_daemon_stop` alone, by name, with a comment naming freebsd-storage-policy, whose A2 removes the exclusion (R17: FreeBSD's aio daemons never see RLIMIT_FSIZE).
- A2 Linux refuses a file whose `system.nfs4_acl` is non-trivial (any ACE beyond OWNER@, GROUP@, EVERYONE@ matching the mode) and accepts a trivial one: unit cases by value from the probe's encoded ACLs (job 261209-053034-0c0cb0) in `test_config_acl_policy.cc`, failing without the check (--fails-without).
- A3 [manual] Each of the quest's scripts names the route prefix in one constant (so api-unprefixed changes one line).

## Contracts

`--version` prints one line, `<binary> <MAJOR.MINOR.PATCH> (<commit>)`, and exits 0 (rc5-install);
rc5-services and rc5-freeze assert it. Route prefixes live in one constant per script.

## Decisions

- Lead (2026-12-13): split from rc5-release-candidate's design D1 (Detent:91ab11c0), with the
  owner's answers D201-D211.
- Lead (2026-12-15): FreeBSD's daemon_stop row moves to freebsd-storage-policy (R17): it needs
  completion's CompletionPolicy (completion:c4d6fab) and files rc5-install and
  voter-read-freshness hold.

## May land early

None.

## Tasks

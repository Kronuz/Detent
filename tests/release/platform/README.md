# Release platform legs

The FreeBSD 14 suite and the NFSv4 ACL legs of `.github/workflows/release-platforms.yml`, and the
VM driver that reruns the legs on this host (design: `docs/design/release-candidate.md` D2).

## The rule the ACL legs check

A main, secrets or TLS key file passes `no_extended_acl` (`include/detent/config_trust_internal.hh`)
only when its ACL grants nothing the mode does not show.

| Platform | Inspection |
| --- | --- |
| FreeBSD | `acl_get_fd_np` (NFSv4, else access ACL) and `acl_is_trivial_np` |
| Linux | no `system.posix_acl_access`, and `system.nfs4_acl` absent or trivial (`trivial_nfs4_acl`) |
| macOS | no extended ACL entry |

`trivial_nfs4_acl` decodes the XDR `nfsace4` array. It is trivial when every ACE allows or denies
`OWNER@`, `GROUP@` or `EVERYONE@`, and no `GROUP@` or `EVERYONE@` allow grants beyond the mode's
group or other bits: read (`READ_DATA`), write (`WRITE_DATA`, `APPEND_DATA`), execute, plus
`READ_NAMED_ATTRS`, `READ_ATTRIBUTES`, `READ_ACL` and `SYNCHRONIZE`, which FreeBSD's and OpenZFS's
servers grant `GROUP@` and `EVERYONE@` whatever the mode. Any other principal, ACE type or
permission, an ACL over 1 KiB, or malformed bytes refuse. `OWNER@` is not limited: the reader
already requires the owner to be root or the effective user. Unit cases:
`tests/detent/test_config_acl_policy.cc`, the client ACLs of probe job 261209-053034-0c0cb0 by value.

## The legs

`acl_leg.sh NAME DIR AGENT` runs as root on a directory of the file system under test:

1. Writes `{}` to a subject and a control file, root-owned, mode `0644`, and a second control at
   `0600`, the secrets file's mode.
2. Adds `allow` write and append for uid 2001 to the subject (FreeBSD `setfacl`, Linux `nfs4_setfacl`).
3. Asserts the condition: the mode still shows no group or other write, and uid 2001's append
   succeeds and grows the file. Without it the leg proves nothing and fails.
4. Asserts that `detent-agent --config FILE --status` refuses the subject ("private configuration
   ownership, permissions or size") and reaches `--status` with both controls.

| Leg | Where | File system | Mutant |
| --- | --- | --- | --- |
| `freebsd-acl-zfs` | hosted `vmactions/freebsd-vm`, FreeBSD 14.5 | ZFS pool on a file, `aclmode=passthrough` | `acceptable_acl` returns `true` on FreeBSD |
| `freebsd-acl-ufs` | the same | UFS on an `md` device, `tunefs -N enable` | the same |
| `linux-nfs4` | the hosted Ubuntu runner, mounting the guest's ZFS export (NFSv4, port 2049) | NFSv4 client | the `system.nfs4_acl` check removed |

`freebsd_fs.sh {zfs|ufs|export}` prepares the guest's file systems and the export.

## The FreeBSD suite

`freebsd_suite.sh [CMAKE_ARG...]` runs the whole ctest suite in the guest as `ci.yml` runs Linux's: as
user `detent-ci` with passwordless sudo (the root-path fixtures take it; root reads a mode-0000 file),
in a copy of the checkout that user owns, on a UFS file system with POSIX.1e ACLs on an `md` device
(the private-file ACL cases must run under CI, and the guest's own file system takes no `setfacl`).
It takes about 30 minutes on a hosted runner (run 49327337465: build 10 min, ctest 16 min), inside
the job's 360, so ctest runs in one job. It leaves out `test_authority_daemon_stop`: FreeBSD runs
its RLIMIT_FSIZE append in the kernel AIO daemon, outside the limit (quest freebsd-storage-policy).

## Running them

On GitHub: a push to a `quest/**` or `mutant/**` branch that changes these files, the header or the
workflow runs it (a `mutant/**` branch skips the suite); once the workflow is on `main`,
`gh workflow run release-platforms.yml --ref BRANCH [-f suite=false]` too. From a campaign job,
`gh_run.sh [--no-suite] [--mutant] JOB...` waits for the run at the checkout's commit (the head of
a pushed branch, or of one whose head adds only `.campaign/` commits over it, whose run counts too;
it dispatches one if no push started it) and prints the named jobs' logs whole. With `--mutant`,
only the refusal check's failure keeps its `FAIL`. `gh_run.sh --same-tree COMMIT HEAD` is that
check alone.

On this host: `vm/legs.sh` runs the three legs in Detent's own VMs and stops them on exit.
`vm/vm.sh {linux|freebsd} {start|stop|status|ssh}` drives Ubuntu 24.04 and FreeBSD 14.5 cloud
images under qemu (amd64 hosts), with state in `${DETENT_VM_DIR:-$HOME/.cache/detent-vm}`, user
`detent`, and ports 18790 (Linux ssh), 18791 (FreeBSD ssh) and 18792 (FreeBSD NFS).

These scripts call no HTTP route, so they carry no route prefix constant.

# rc5-platforms: journal

State: working
Quest: .campaign/detent/quests/rc5-platforms.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

First push of the branch: release-platforms.yml runs on push (workflow_dispatch needs the file on
main). Reading the first run: the FreeBSD suite's timing (ctest split if over the limit), and
whether each ACL leg shows its condition.

## Next

1. Read the first release-platforms.yml run whole (grep FAIL); fix the legs until green.
2. Mutant branches: `mutant/rc5-platforms-freebsd-acl` (acceptable_acl true on FreeBSD),
   `mutant/rc5-platforms-linux-nfs4` (nfs4 check removed from no_extended_acl),
   `mutant/rc5-platforms-nfs4-trivial` (trivial_nfs4_acl returns true; A2's unit mutant).
3. Local run of vm/legs.sh as a probe job (the driver works).
4. State ready for review; A1/A2 jobs: verify, gh_run.sh at the head, fails-without at each mutant.

## Blocked on

Nothing. For the lead (pre-existing, outside my file set):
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

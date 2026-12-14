# rc5-platforms: journal

State: waiting on runs 49327337465 (Release platforms) and 49327339204 (CI) at b1219dfe
Quest: .campaign/detent/quests/rc5-platforms.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Run 2 of release-platforms.yml (49327337465 at b1219dfe; CI 49327339204, whose macos-x86_64 leg
will time out in the LLVM step, msg-1): the suite through `freebsd_suite.sh` (non-root user, ACL file
system). Its residual failures decide which need code outside my file set (Blocked on, F1-F3).

## Next

1. Read run 2's freebsd-suite whole (grep FAIL/Failed); fix what the environment causes.
2. Lead: F1-F3 below (code outside my file set) for a green suite; msg-1's fix is cpp-libraries'.
3. State ready for review; A1/A2 jobs: verify, gh_run.sh at the head, fails-without at each mutant
   (mutant/rc5-platforms-nfs4-trivial for A2).

## Blocked on

Lead, for a green FreeBSD suite (run 49230588471; code outside my file set; each reproduced there):
- F1 test_system_dual_stack: the authority bound to `[::]` refuses IPv4 (`ECONNREFUSED` on
  127.0.0.1): FreeBSD's `net.inet6.ip6.v6only` defaults to 1 and Detent's listener does not clear
  IPV6_V6ONLY. A product bug the test exists to catch; the fix sets IPV6_V6ONLY 0 on a `::` bind
  (the listener's quest). Recommend a small quest; not a sysctl in the guest (it would hide it).
- F2 test_reader_switch: counts threads in `/proc/self/task` (Linux only); FreeBSD aborts and the
  test times out at 900 s. Fix: `sysctl` KERN_PROC_PID|KERN_PROC_INC_THREAD on FreeBSD in
  tests/detent_reader/test_reader_switch.cc (reader tests' owner, or widen my file set).
- F3 to be confirmed by run 2: test_authority_restart_wake ("default round 3 synced 0 ms of history
  before its stop"), test_authority_daemon_stop (STARTUP, status 0), test_reader_core/_syscalls/
  _files (open refused: likely the trust failures that run 2 removes).

msg-1 (answered below) needs a cpp-libraries change. Also for the lead (pre-existing, outside my file set):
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

- msg-1 (macos-x86_64 "LLVM (macOS)" never finishes): cause found, the fix is not in Detent's
  ci.yml. Homebrew stopped building Intel bottles (the step's log, job 151593736567 of run
  49271439807: "Homebrew no longer builds bottles for this configuration"; llvm 23.1.7_1 and 10
  dependencies, cmake included, "would build from source"; cmake alone took 24 min). The step took
  1-2 min on main's pushes up to 2026-12-09 (runs 48040404312, 48222500727, 48241557516), while the
  previous llvm still had an Intel bottle. The step is `brew install llvm` in
  Kronuz/cpp-libraries .github/workflows/cmake.yml:141-143; ci.yml can only set `macos_llvm`,
  which also turns it off on arm64. LLVM publishes no macOS X64 binaries for 23.x (arm64 only), and
  the image's only Homebrew LLVM is llvm@18. Caching cannot work: the first build exceeds the job's
  60 min. Options, all in cmake.yml: (a) on Intel only, use the image's Apple toolchain (Xcode 16.4,
  libc++ 19, `-fexperimental-library` as the bindings job does on macos-15); (b) drop the
  macos-x86_64 entry from the matrix (Homebrew and GitHub both retire Intel macOS in 2027); (c)
  conda-forge clang for osx-64. Recommend (a) if Detent builds under Apple clang, else (b); either is
  a cpp-libraries change and changes D2's macOS x86_64 leg, so the lead's.
- Lead's ask (detent-agent alone fails to build, P1): CMakeLists.txt and src/CMakeLists.txt are not
  in my file set; rc5-install (planned) holds both and builds the agent as shipped: its owner.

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

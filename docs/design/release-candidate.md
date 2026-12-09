# Release candidate: the split, the freeze and the upgrade contract

Design for quest `rc5-release-candidate` (RC-5, the composed release candidate; owner approval
D203). It splits RC-5 into five landable quests and two decision rows, says what freezes when the
owner tags the first release and how each frozen piece is proven, and lists the decisions that are
the owner's. Criteria are the quest's own A1-A8; this document adds none.

Terms: a *leg* is one platform configuration of the test matrix. *Reader-before-writer* means a
component that reads a format is upgraded before any component that writes it. The *agent store* is
the directory `detent-agent` publishes generations into and applications read through
`libdetent_reader`; its format marker is `agent_store_layout` (3 on main,
`include/detent_local/derived_ids.hh:13`; 4 after R2's step 3).

## Recommendation

Run RC-5 as five quests. Three start now beside R2 (`last-mile-reads`); the format freeze and the
docs wait for R2 and `voter-read-freshness` because they record the final bytes and touch the same
files. The first release ships one new rule, written now: an agent store of *any* foreign layout,
newer included, is refused once and rebuilt from upstream. Today a newer layout fences the store
(D5). Everything else at release is a check over code that already exists.

## D1. The split

| # | Quest | Criteria | Files (globs, disjoint) | Risk | Order |
|---|---|---|---|---|---|
| 1 | `rc5-platforms` | A1 | `.github/workflows/ci.yml`, `tests/release/platform/**`, `include/detent/config_trust_internal.hh`, `tests/detent/test_config_acl_policy.cc`, `tests/detent/CMakeLists.txt` | high | now, beside R2 |
| 2 | `rc5-install` | A2 | `tests/release/install/**`, `.github/workflows/release-install.yml`, `CMakeLists.txt`, `src/detent_cli/**` (the last two only if Q5 is yes) | high | now, beside R2 |
| 3 | `rc5-services` | A3 | `packaging/**`, `tests/release/services/**`, `.github/workflows/release-services.yml`, `docs/SERVICES.md` | high | builds now; lands after R2 (D7's residency check) |
| 4 | `rc5-freeze` | A4 | `src/detent_local/store_table.cc`, `src/detent_local/disk_store.cc`, `tests/detent_local/test_foreign_layout.cc`, `tests/detent_local/CMakeLists.txt`, `tests/detent_reader/test_reader_abi.c`, `tests/detent_reader/CMakeLists.txt`, `tests/release/compat/**`, `tests/release/fixtures/**`, `tests/CMakeLists.txt` | critical | after R2 and `voter-read-freshness` land (and `api-unprefixed`, if Q2 is (a)) |
| 5 | `rc5-docs` | A5, A7 | `docs/PRODUCTION_CONTRACT.md`, `docs/USAGE.md`, `site/src/content/docs/installation.md`, `site/src/content/docs/operations/{upgrading,security}.md`, `site/src/content/docs/reference/limits.md` | normal | last: it documents 1-4 |
| - | lead row | A6 | `.campaign/detent/PLAN.md` | - | any time |
| - | owner row | A8 | the tag | - | after 1-5 land and main CI is green |

Quest 4 has to wait. R2 holds `src/detent_local/**`, `tests/detent_local/**`, `tests/detent_agent/**`,
`tests/detent_reader/test_reader_core.cc` and `src/detent_reader/core.cc` (`campaign get
last-mile-reads files`), and its step 3 changes the bytes quest 4 records. `voter-read-freshness`
holds `docs/USAGE.md` and `site/.../reference/configuration.md` and changes session answers, so quest 5
and quest 4's wire transcript wait for it, or for it to be parked.

Evidence per criterion (`--for` tags; light holds at most 4 jobs; no AWS):

| Criterion | Evidence | Level | Platforms |
|---|---|---|---|
| A1 | `ci:` jobs of `ci.yml` dispatched at the quest head; `campaign verify rc5-platforms --for A1`; `job submit --for A1 --minutes 120 -- tests/release/platform/vm_run.sh freebsd suite` (full ctest in the VM); one `acl_leg.sh {linux-nfs4,freebsd-zfs,freebsd-ufs-nfs4}` job each, with `--fails-without` at `tests/release/platform/mutants/acl-accept-all.patch` | light | 5 hosted, ASan/UBSan, TSan, FreeBSD 14 VM, Linux VM |
| A2 | `job submit --for A2 --minutes 60 -- tests/release/install/clean_install.sh {full,agent,sdk} $JOB_OUT` here and through `vm_run.sh freebsd`; `ci:install-linux-x86_64`, `ci:install-linux-arm64`; `ci:pin-check`; `--fails-without` at a mutant that drops the override check | light | macOS, Linux x86_64/arm64, FreeBSD |
| A3 | `ci:services-systemd`, `ci:services-launchd`; `job --for A3 -- vm_run.sh freebsd tests/release/services/rcd.sh`; `job --for A3 -- tests/release/services/unmanaged.sh` | light | Ubuntu 24.04, macOS 15, FreeBSD 14, this host |
| A4 | the ctest cases quest 4 adds, through `campaign verify rc5-freeze --for A4`, then in every `ci.yml` leg; `--fails-without` at a mutant that restores today's newer-layout fence | light | all `ci.yml` legs |
| A5, A7 | `[artifact]` the paths in quest 5's file set | - | - |
| A6, A8 | `[decision]` rows | - | - |

## D2. Where the legs run

There are no AWS or billable machines (D16). Detent is a public repository, so GitHub-hosted runners
cost nothing.

| Leg | Runs on | Why there |
|---|---|---|
| Linux x86_64 GCC/Clang, arm64 GCC, macOS arm64/x86_64, ASan/UBSan+LSan, TSan | hosted, `ci.yml` (exists) | already green on main |
| systemd, launchd lifecycle | hosted `ubuntu-24.04`, `macos-15` | both need root; hosted runners have passwordless sudo, and this host's agents do not |
| FreeBSD 14 suite, rc.d lifecycle, ZFS and UFS NFSv4 ACLs | local qemu FreeBSD VM | root, `zpool` on a file, `tunefs -N enable` on an `md` device; no job time limit |
| Linux NFSv4 ACL | local qemu Linux VM | needs `nfs-kernel-server` and a loopback NFSv4 mount as root |

The VM driver is committed as `tests/release/platform/vm_run.sh VM CMD`. It calls the script named by
`DETENT_VM`, which implements `start|stop|status|ssh`, the interface of the existing out-of-repo
driver `~/.scratch/vm-document-gate/vm.sh`. The job that starts a VM stops it. A hosted FreeBSD job
already exists (`Kronuz/cpp-libraries` `cmake.yml:294-309`, `vmactions/freebsd-vm`, 60-minute
limit) but Detent turns it off (`ci.yml:25`). Detent's suite has never been timed in it, so it is not
the evidence: one probe run decides whether `ci.yml` sets `freebsd: true` afterwards.

## D3. What freezes at the tag, and its proof

| Piece | Today | Proof added by quest 4 |
|---|---|---|
| Agent store: `DTTABLE1` layout 4, `DTROOT04`, `DTPAGE03`, `DTREAD02` inside `.image` (step 3), `DTLIVE01` | `tests/detent_delivery/verify_local_format.py` reads the table of the current layout | `tests/release/fixtures/` holds a small store written by the tagged tree; a ctest opens it and reads every knob by value |
| Relay mirror `DTMIRR01`; authority state `DTAIMG03`, `DTACMD01`, `DTABAT02`, `DTAADM01`; history `DTABAS01`, `DTABLK01`, `DTALAY01`; journal and consensus files at their pins | restart tests at the same build (`test_system_restart_rebind`, `test_system_agent_sigterm`, `test_authority_restart_wake`) | fixture data directories for one voter and one relay, written by the tag; a ctest starts each on them and checks the state |
| Wire: `DTDIST01` frames, sessions version 1 and 2, routes `/v1/health` and `/v2/...` (11 routes) | `test_session_frames.cc` and the captured payloads of EX-2 and EX-3 | a transcript of each route's request and response bytes from the tag. New servers answer the old requests, and new clients decode the old responses |
| C ABI `DETENT_ABI_VERSION 1` (`include/detent/reader.h:12`) | exported set equals `src/detent_reader/exports.list` (`test_reader_exports`) | `test_reader_abi.c`: `static_assert` on every public struct's `sizeof` and `offsetof`, and on each `detent_status` value |
| CLI (`detent`, `detent-agent`, `detent-authority`, `detent-relay`) | `test_agent_cli.cmake` and the site's CLI reference | unchanged: the existing tests are the contract |

Each fixture test passes at the tag by construction; every later build runs it, so "release N reads
release N-1" is a ctest. A committed script (`tests/release/compat/make_fixtures.sh`) regenerates
the fixtures from any tag.

## D4. The A1-A4 inventory

| Criterion | Exists today | Missing |
|---|---|---|
| A1 matrix | Main run [48241557516](https://github.com/Kronuz/Detent/actions/runs/48241557516) at `Detent:35c64670`: 14 jobs green (plan, 5 platforms, ASan/UBSan, TSan, bindings on Linux and macOS, read counters, benchmarks build, source checks, pin check), FreeBSD and headers skipped. No code has changed on main since. | A FreeBSD suite run on the integrated head. The ACL legs (reader-acl review condition C1, `.campaign/detent/quests/reader-acl.md` Decisions 1). On Linux the ACL predicate returns `true` (`config_trust_internal.hh:55-59`) and `no_extended_acl` reads only `system.posix_acl_access` (`:75-77`). An NFSv4 mount keeps its ACL in `system.nfs4_acl`, so a write grant that the mode bits do not show is never inspected. Expect this leg to fail first (Q3). FreeBSD refuses non-trivial NFSv4 and POSIX ACLs (`:43-54`), but that branch has never run on ZFS or on UFS with NFSv4 ACLs. |
| A2 install | Every pin is a full SHA, checked at configure (`cmake/DependencyPins.cmake:13-15`). `tools/check_pins.py` (CI `pin-check`). `cmake --install` of binaries, templates and `SERVICES.md` (`src/CMakeLists.txt:108-129`). The development component's consumer test (`tests/CMakeLists.txt:34-45`). Per-profile configure checks (`tests/detent_delivery/client_adoption_checks.sh profiles`, job 261208-125139-935a5d). | No check from a clean export. Nothing asserts that no `FETCHCONTENT_SOURCE_DIR_*` is set and that each `_deps/*-src` HEAD equals the manifest. No installed-tree smoke for each profile. The "legacy consumer" profile of component 5 is gone (the legacy removals), so its row is dropped. |
| A3 lifecycle | Authority `--daemonize`, ready, stop and SIGTERM (`tests/detent_authority/CMakeLists.txt:120-133`). Agent CLI and `--status` (`test_agent_cli.cmake:34-47`). Agent and relay SIGTERM restart (`tests/detent_system/CMakeLists.txt:108-116`). Templates in `packaging/{systemd,launchd,rc.d}`. | No template has ever run under its manager: `docs/SERVICES.md:56` says so. The agent unit sets no memory-lock limit (D7). |
| A4 upgrade/rollback | An older layout is refused once and the agent bootstraps (`store_table.cc:271-276`, `disk_store.cc:480-490`). Same-build restarts keep state. | A newer layout fails `refuse(layout == agent_store_layout)` (`store_table.cc:278`). The agent fences the store (`disk_store.cc:488`), and a reader reports `DETENT_SOURCE_FAILURE` (`generation.cc:127-130`, `src/detent_reader/core.cc:89-106`). Nothing checks how the authority or the relay handle state of a newer format. No fixtures from a prior release exist (D3). |

## D5. The upgrade and rollback contract

Upgrade order is reader-before-writer: applications (the SDK), then agents, then relays, then the
voters in one coordinated restart. Voters have no rolling upgrade (`docs/DEPENDENCY_UPGRADES.md:126`).
Rollback runs in the reverse order. Formats then change in two steps:

1. Release K learns to read format F' and keeps writing F.
2. Release K+1 writes F'.

Rolling back one release is therefore always safe. A skip-rollback, from K+1 to K-1, meets a format
it cannot read. For that case:

- **Agent store.** Release 1 refuses a foreign layout in either direction, once, and rebuilds it from
  upstream, as it does today for an older one. The store holds a copy of authority state, so a
  rebuild loses nothing the authority holds. Quest 4 changes `store_table.cc:278` to throw
  `LayoutRefused` for any layout other than the current one. Its test opens a synthetic layout-5 table
  and expects one refusal, then a bootstrap. The mutant restores the fence.
- **Authority and relay.** These must refuse to start and name the format, and never fence or
  overwrite. Quest 4's `newer_format.sh` raises the version digit of each magic in a fixture copy and
  checks the exit status and the message. If a check fails, the fix is quest 4's, inside its file set
  widened by the lead.
- **SDK readers.** No change. An SDK older than the store's layout reports `DETENT_SOURCE_FAILURE`
  and returns each call's fallback. The upgrade docs say to upgrade readers first.

Rejected: fencing on a newer layout (a rollback should not need an operator to repair a cache); and
dual-writing two layouts during a transition (twice the disk on every host).

## D6. R2's step 3 and rollback

Step 3 moves the store from layout 3 to 4 (`docs/design/last-mile-step3.md` decision 3) before the
tag, so layout 4 is the first released layout. No released layout 3 exists to roll back to. A
pre-release layout-3 store is refused once and rebuilt; that is step 3's existing rule. Rolling a
layout-4 agent back to a pre-step-3 build is not supported (greenfield, D43): that build's
`store_table.cc:278` fences it. D5's rule ships in release 1, so a future layout 5 rolled back onto
release 1 rebuilds instead of fencing.

Rejected: putting D5's rule into step 3. It would widen R2's reviewed scope; quest 4 makes the change
after R2 lands, in the same lines.

## D7. Templates allow R2's memory lock

R2 locks the agent's store files within `RLIMIT_MEMLOCK` on a best-effort basis (D201 (a)). The
measured cold reads are 0.4-0.6 ms at p50 with the files locked and 1.6-2.3 ms without. The agent
unit sets no `LimitMEMLOCK` (`packaging/systemd/detent-agent.service`), and neither the launchd nor
the rc.d template sets a limit. A service install could therefore silently miss R2's cold-read bar,
because a refused lock reads normally and is reported only in status (R2's
`docs/mechanisms/store-residency.md:45`). Quest 3 sets the limit in all three templates:
`LimitMEMLOCK=infinity` for systemd, the `MemoryLock` resource limit for launchd, and `limits -l
unlimited` for rc.d. Its lifecycle legs assert that the agent's status reports residency on.

Rejected: a fixed size, wrong for every larger store. The limit only permits locking; the agent
locks its own reader files and nothing else.

## D8. Release workflows stand alone

`release-install.yml` and `release-services.yml` call no reusable workflow, so a tag's evidence does
not move when `Kronuz/cpp-libraries` `cmake.yml@main` (used by `ci.yml`) does.

## Inputs weighed

| Input | Ruling | Reason |
|---|---|---|
| Xapiand #11: deb, rpm and container image with a service unit | owner's call, Q4 (recommend after release) | A new distribution channel per release, with repositories and signing to maintain. "A working install" is met by `cmake --install` plus the templates; the Homebrew tap stays per D22. |
| Xapiand #28: gVisor/seccomp, socket options | after release | Detent's production paths set `TCP_NODELAY` (`consensus/.../transport/connection.h:77`, `http/http_asio/connection.h:182`), `SO_REUSEADDR`, optional `SO_REUSEPORT` (`reactor/reactor.h:652-653`) and `IPV6_V6ONLY` (`consensus/.../transport/peers.h:124`). `SO_LINGER`, the option Xapiand saw rejected, appears only in http's tests (`http/test/readahead/support.h:92`). gVisor is not a supported platform. The systemd unit's own sandbox is exercised by A3. |
| D47 #25: no at-rest encryption statement | in, quest 5 | No page under `site/src/content/docs` mentions encryption. |
| D47 #26: voter DNS names, static pinned voter set | in, quest 5 (docs only) | Built by `dns-voters` (D60); quest 5 checks that the configuration reference and the security page state it. |
| A6: conditional extraction candidates | lead's row: keep all four local | None has a second consumer with an agreed contract (`docs/EXTRACTION_CHECKLIST.md:35-38`). |

## Questions for the owner

- **Q1. Scope.** The Release scope row (D193) narrows RC-5 to a clean install and the agent's
  lifecycle, with the matrix and upgrade/rollback after release. D203 approves RC-5's A1-A4.
  (a) Everything above. (b) Quests 2, 3 and 5 only. (c) (b) plus quest 4. **Recommend (a).** D203 is
  the later ruling. The ACL leg checks a trust claim the docs already make. D5's rule must ship in
  release 1 to have any effect. The lead then corrects the D193 row.
- **Q2. Routes at the freeze.** `api-unprefixed` (D190) is after release, but it removes the `/v2/`
  prefix that release 1 would freeze. (a) Land it before quest 4 records the transcript. (b) Freeze
  `/v2/` and serve both forms once D190 lands. **Recommend (a):** after the tag, removing the prefix
  breaks released agents and relays.
- **Q3. Linux NFSv4 ACLs**, if quest 1's leg accepts a foreign write grant. (a) Refuse a
  configuration or store file that carries `system.nfs4_acl`. This refuses every NFSv4-mounted file,
  matching FreeBSD's refusal of any non-trivial ACL. (b) Parse the ACEs and refuse a write grant to
  anyone but `OWNER@`. (c) Document NFSv4 mounts as unsupported. **Recommend (a):** one conservative
  rule.
- **Q4. Packaging (#11).** **Recommend after release**, for the reason in the inputs table.
- **Q5. `--version`.** No binary reports a version (no `--version` in `src` or `include`).
  **Recommend** adding `--version` to all four binaries, printing the project version and commit, so
  an installed build can name its tag. This changes reserved CLI behavior.
- **Q6. The upgrade contract (D5)** binds every later release: reader-before-writer, two-step format
  changes, one-release rollback. **Recommend approving it.**
- **Q7. The tag (A8).** **Recommend** `v0.1.0` on main once quests 1-5 have landed and main CI is
  green. The tap stays at `Detent:323b971` per D22 until the owner says otherwise.

## Limits

- The fixtures in D3 prove only that later builds read release 1's bytes. They do not prove that
  release 1 reads later bytes; D5's skip-rollback rule covers that.
- Every leg runs in a virtual machine: functional checks, not measurements. Independent failure
  domains, device power loss and a physical fleet stay uncertified (`docs/PRODUCTION_CONTRACT.md:37`).
- A refused memory lock is silent apart from the status line, which is why D7 asserts on it.

## First steps

1. `rc5-platforms`: `vm_run.sh` and the FreeBSD suite job; then the three ACL legs, each
   test-first, with the mutant.
2. `rc5-install`: `clean_install.sh` with its self-test, then `release-install.yml`.
3. `rc5-services`: `unmanaged.sh` here, then the systemd and launchd workflow jobs, then rc.d in the
   VM.

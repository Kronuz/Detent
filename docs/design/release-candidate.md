# Release candidate: the split, the freeze and the upgrade contract

Design for quest `rc5-release-candidate` (RC-5, the composed release candidate; owner approval
D203, answers D204-D210). It splits RC-5 into five landable quests and two decision rows, lists the
quests that land before the tag, says what freezes when the owner tags `v1.0.0` and how each frozen
piece is proven, states the upgrade and rollback contract every later release follows, and says how
release 1 is packaged. Criteria are the quest's own A1-A8; this document adds none. Review:
`reviews/rc5-release-candidate-design.md` (F1-F10, N1-N12, accepted); the owner's answers are folded
in without a second review.

Terms: a *leg* is one platform configuration of the test matrix. *Reader-before-writer* means a
component that reads a format is upgraded before any component that writes it. The *agent store* is
the directory `detent-agent` publishes generations into and applications read through
`libdetent_reader`; its format marker is `agent_store_layout` (3 on main,
`include/detent_local/derived_ids.hh:13`; 4 after R2's step 3). The *candidate commit* is the
exact commit the owner tags. *PREV* is the previous release's tag; at release 1 it is the candidate
commit itself. A *before-tag quest* is one that must land before quest 4 (the freeze) starts.

## Recommendation

Run RC-5 as five quests. Platforms and services start now beside R2 (`last-mile-reads`); install
starts when `authority-spki-pins` lands. The freeze waits for every before-tag quest (D1's list):
R2, `voter-read-freshness`, the SPKI pins, the one-barrier journal, the v1 deletion and the
unprefixed routes (D204), the library compatibility fields (D210), the residency cap (D208) and
whatever `release-compat-sketch` adds. The docs come last. Nothing is unstable in release 1 (D204):
every shipped surface is frozen and changes only under D5. Release 1 ships a Homebrew formula with
bottles and a portable RPM (D206), every binary and library names its version (D205), and the tag is
`v1.0.0` (D207), after A1-A4 rerun at the candidate commit (D10).

## D1. The split

Five quests. File sets are `campaign` globs (`fnmatch`, so `*` crosses `/`; no braces) and are
pairwise disjoint.

| # | Quest | Criteria | Files | Risk |
|---|---|---|---|---|
| 1 | `rc5-platforms` | A1 | `.github/workflows/ci.yml`, `.github/workflows/release-platforms.yml`, `tests/release/platform/**`, `include/detent/config_trust_internal.hh`, `tests/detent/test_config_acl_policy.cc`, `tests/detent/CMakeLists.txt` | high |
| 2 | `rc5-install` | A2 | `CMakeLists.txt`, `cmake/Version.cmake`, `cmake/version.h.in`, `.gitattributes`, `.git_archival.txt`, `src/CMakeLists.txt`, `src/detent_reader/CMakeLists.txt`, `src/detent_reader/exports.list`, `src/detent_reader/version.cc`, `include/detent/reader.h`, `src/detent_agent/main.cc`, `src/detent_relay/main.cc`, `src/detent_authority/main.cc`, `tests/release/install/**`, `.github/workflows/release-install.yml` | high |
| 3 | `rc5-services` | A3 | `packaging/**`, `tests/release/services/**`, `.github/workflows/release-services.yml`, `.github/workflows/bottles.yml`, `.github/workflows/rpm.yml`, `.github/actions/build-bottle/**` | high |
| 4 | `rc5-freeze` | A4 | `tests/detent_reader/test_reader_abi.c`, `tests/detent_reader/CMakeLists.txt`, `tests/release/compat/**`, `tests/release/fixtures/**`, `tests/CMakeLists.txt`, `src/detent_relay/layout.cc`, `include/detent_relay/layout.hh`, `src/detent_relay/mirror.cc`, `tests/detent_relay/test_relay_mirror.cc`, `docs/RELAY.md`, `src/detent_authority/service_runtime.cc`, `docs/mechanisms/format-refusal.md`, `tests/detent_authority/test_format_refusal.cc`, `docs/DEPENDENCY_UPGRADES.md` | critical |
| 5 | `rc5-docs` | A5, A7 | `docs/PRODUCTION_CONTRACT.md`, `docs/USAGE.md`, `docs/SERVICES.md`, `site/src/content/docs/installation.md`, `site/src/content/docs/operations/upgrading.md`, `site/src/content/docs/operations/security.md`, `site/src/content/docs/operations/services.md`, `site/src/content/docs/reference/limits.md`, `site/src/content/docs/reference/configuration.md` | normal |
| - | lead row | A6 | `.campaign/detent/PLAN.md` | - |
| - | owner row | A8 | the `v1.0.0` tag, after D10's candidate step | - |

What each builds, beyond the criterion:

1. `rc5-platforms`: the FreeBSD suite and the ACL legs (D2), and Linux's refusal of a non-trivial
   `system.nfs4_acl` (D208), test-first in `test_config_acl_policy.cc`.
2. `rc5-install`: the clean-install checks per profile and the version exports (D205, D12).
3. `rc5-services`: the service templates under their managers, the memory-lock limits (D7), the
   Homebrew formula with bottles and the portable RPM (D206, D11). It changes no CMake file: the RPM
   build passes `-DCMAKE_PROJECT_INCLUDE=packaging/rpm/cpack.cmake`.
4. `rc5-freeze`: fixtures, transcript, ABI asserts, the relay rule, the authority refusal text, the
   configuration and CLI rules (D5) and D9's cross-version job.
5. `rc5-docs`: the product contract, the usage and services pages, the install page (brew and RPM),
   the upgrading page quoting D5, the security page (D47 #25, #26), limits and configuration.

**Contracts between them.** `--version` prints one line, `<binary> <MAJOR.MINOR.PATCH> (<commit>)`,
and exits 0 (quest 2); quests 3 and 4 assert it and quest 4's CLI golden records it. Each of
quests 1-3 names the route prefix in one constant of its own scripts, so `api-unprefixed` changes
one line per quest. Quest 3's units and plists name binaries by the install prefix, which the
packages substitute.

**Order.**

```text
now:      rc5-platforms, rc5-services (lands after agent-residency-cap)
          rc5-install (after authority-spki-pins lands)
then:     namespace-s6-authority-delete (after voter-read-freshness, rc5-platforms, rc5-install)
          api-unprefixed (after s6 and rc5-platforms, rc5-install, rc5-services)
freeze:   rc5-freeze (after every before-tag quest below)
last:     rc5-docs (after rc5-freeze; its configuration page after voter-read-freshness)
tag:      D10's candidate step, then the owner tags v1.0.0
```

The order follows file sets. `rc5-platforms` touches `include/detent/` and `tests/detent/`, which
`namespace-s6-authority-delete` (`include/detent/**`) and `api-unprefixed` (`src/**`, `include/**`,
`tests/**`) hold; `rc5-install` touches `src/detent_authority/main.cc`, which `authority-spki-pins`
(in flight), s6 and `api-unprefixed` hold, and `include/detent/reader.h`, which s6 holds. Every quest
under `tests/` overlaps `api-unprefixed`, so it starts after 1-3 land. If the lead would rather not
hold `api-unprefixed` for quest 3's packaging, quest 3 pauses while it runs: both orders end in the
same tree. `rc5-install`'s version task is its
first, so s6 waits for a small change only.

**Before-tag dependencies of `rc5-freeze`.** Each lands before quest 4 starts, because quest 4
records the bytes and surfaces they settle.

| Quest | Repository | Decision | What it settles | State |
|---|---|---|---|---|
| `last-mile-reads` (R2) | Detent | D193, D208 | agent store layout 4; any foreign layout refused once and refetched | review |
| `voter-read-freshness` | Detent | finishing | voter history reads; holds `service_runtime.cc` | active |
| `consensus-peers-spki`, then `authority-spki-pins` | consensus, Detent | D208 (Q3a) | release 1 ships only `spki_sha256` | active |
| `journal-append-one-barrier`, then Detent's journal pin | journal | D208 (Q3b) | release 1's journal is already one-barrier: no rollback truncates | active |
| `namespace-s6-authority-delete` | Detent | D204 | no v1 sessions, no one-shot distribution request | blocked on voter-read-freshness |
| `api-unprefixed` | Detent | D204, D190 | routes without a version prefix; no session protocol version | blocked on s6 |
| `journal-compat` (lead opens) | journal | D210 (4) | a turn-log version field; an unknown version is refused as "unsupported", never read as a gap (Xapiand audit F2) | after journal-append-one-barrier (holds `include/journal/**`) |
| `consensus-compat` (lead opens) | consensus | D210 (4) | a hello that carries a version range, accepts a longer hello and unknown flag bits, and refuses a disjoint range naming both ranges (F6), for Peers' `DTHL0001` and the node hello `DTHL0003`; a durable group feature level, `active_level = 1`, refused by a member whose highest level is lower, naming both (F7) | after consensus-peers-spki (holds `hello.h`, `session.h`, `test/transport/**`) |
| Detent pin bump of journal and consensus | Detent | D210 (4) | release 1 builds the two quests above; voters advertise and record level 1 | after both |
| `agent-residency-cap` (lead opens) | Detent | D208 (Q7) | an agent option capping wired bytes and mappings, default under `vm.max_map_count`'s headroom (D7) | after last-mile-reads (holds `store_residency.*`) |
| `rc5-install` | Detent | D205 | `--version` output and `detent_version` (frozen in D3) | this split |
| slot: `release-compat-sketch`'s before-tag pieces | per piece | D210 (3) | what release 1 reserves for namespace-s9-s10, rc4-restoration and the uncovered later stages (`docs/design/post-release-compat.md`) | active; each piece becomes a row here |

The library quests follow Xapiand's `compat-rules` contract: one quest per repository, opened by
Detent's lead, with Xapiand's `docs/design/compatibility.md` as the mechanism once it lands (it is
not yet on `quest/xapiand/compat-rules`; the audit's F2, F6 and F7 rows state each mechanism and its
test). `consensus-compat` also carries the post-release audit's X3: Peers' refusal names the
received magic and its own. `agent-residency-cap` may instead be a criterion of `last-mile-reads`,
which holds the files; a quest of its own keeps R2's review round closed (lead's call).

Ownership (F1, F3, N1, N2). The agent-store rule and its tests are R2's
(`src/detent_local/store_table.cc`, `disk_store.cc`, `tests/detent_local/**`); quest 4 owns none of
them and tests the rule only at the candidate, through D9's job. `service_runtime.cc` and
`reference/configuration.md` are `voter-read-freshness`'s until it lands. The relay files quest 4
adds are held by no in-flight quest. `docs/SERVICES.md` moves to quest 5, since `authority-spki-pins`
holds `docs/**`; quest 3 changes no file under `docs/`.

Overlap check (`overlap.py` on these sets and 23 quests' `campaign get <quest> files`): the five
sets are pairwise disjoint. Against in-flight quests, quests 1 and 3 overlap none and quest 2
overlaps only `authority-spki-pins` (`src/detent_authority/main.cc`); quests 4 and 5 overlap
`voter-read-freshness` and `authority-spki-pins`; s6 and `api-unprefixed` overlap 1-3; all as the
Order sequences. Parked after-release quests overlap and start after the tag.

Evidence per criterion (`--for` tags; light holds at most 4 jobs; no AWS):

| Criterion | Evidence | Level | Platforms |
|---|---|---|---|
| A1 | `ci:` jobs of `ci.yml` at the quest head; `campaign verify rc5-platforms --for A1`; `release-platforms.yml` (D2): the FreeBSD suite and the ZFS and UFS ACL legs on hosted `vmactions/freebsd-vm`; the Linux NFSv4 leg per D2. Each ACL leg has its own `--fails-without` mutant (D2) | light | 5 hosted, ASan/UBSan, TSan, FreeBSD 14 (hosted VM), Linux |
| A2 | `job submit --for A2 --minutes 60 -- tests/release/install/clean_install.sh {full,agent,sdk} $JOB_OUT` here; `ci:install-linux-x86_64`, `ci:install-linux-arm64`, `ci:install-macos-arm64` (`macos-15`, N10), `ci:install-freebsd` (hosted VM); `ci:pin-check`. Each leg asserts each installed binary's `--version` and a C consumer of the installed `libdetent_reader` printing `detent_version()`, both equal to `project(VERSION)` and the source commit (D12). `--fails-without` at a mutant that drops the override check | light | macOS, Linux x86_64/arm64, FreeBSD |
| A3 | one leg per daemon and manager (N3): systemd `detent-agent`, `detent-authority`, `detent-relay`; launchd the same three plus `prepare-runtime`; rc.d the same three (hosted VM); `unmanaged.sh` here. Each asserts start, ready, `--status`, the directories, SIGTERM stop and restart; the agent's legs assert residency on within the cap (D7). Packages (D11): `bottles.yml` with `publish=false` builds and installs each bottle and runs the formula's `test do`; `rpm.yml` builds both RPMs and installs each on the nine images | light | Ubuntu 24.04, macOS 15 and 26, FreeBSD 14, this host, nine RPM images x2 |
| A4 | R2's agent-store tests and its fails-without (`test_disk_store` `other_layouts`, `test_table_pages`, mutant `mutant/lmr-layout-newer-fences`), cited, not rebuilt. Quest 4's ctests (fixtures, ABI, relay rule, authority refusal) through `campaign verify rc5-freeze --for A4`; D9's job at the quest head; `--fails-without` at a mutant that changes a frozen byte (the `DTDIST01` frame's field order, or `detent_open_options`'s field offsets) | light | all `ci.yml` legs |
| A5, A7 | `[artifact]` the paths in quest 5's file set | - | - |
| A6, A8 | `[decision]` rows; A8's row cites D10's runs | - | - |

## D2. Where the legs run (F8, F9)

There are no AWS or billable machines (D16). Detent is a public repository, so GitHub-hosted runners
cost nothing, and every leg Detent depends on is defined in this repository.

| Leg | Runs on | Why there |
|---|---|---|
| Linux x86_64 GCC/Clang, arm64 GCC, macOS arm64/x86_64, ASan/UBSan+LSan, TSan | hosted, `ci.yml` (exists) | already green on main |
| systemd, launchd lifecycle; macOS install; bottles; RPM build and install | hosted `ubuntu-24.04`, `ubuntu-24.04-arm`, `macos-15`, `macos-26`, `macos-15-intel` | root, and the package managers; hosted runners have passwordless sudo, and this host's agents do not |
| FreeBSD 14 suite, rc.d lifecycle, ZFS and UFS NFSv4 ACLs, FreeBSD install | hosted `vmactions/freebsd-vm` in `release-platforms.yml` (root in the guest) | the action `Kronuz/cpp-libraries` `cmake.yml:294-309` already uses; `zpool` on a file and `tunefs -N enable` on an `md` device need root |
| Linux NFSv4 client against an NFSv4-ACL server | see "The Linux NFSv4 leg" below | knfsd cannot show the condition |

The FreeBSD suite has never run in the hosted VM. Quest 1's first job times it; if it exceeds the
job limit, `release-platforms.yml` splits ctest by label across jobs. `ci.yml` keeps
`freebsd: false`: the release workflow carries the FreeBSD legs.

For what hosted runners cannot do, and for local reruns, quest 1 commits its own driver under
`tests/release/platform/vm/`: `vm.sh {linux,freebsd} {start,stop,status,ssh}`, `provision-linux.sh`,
`provision-freebsd.sh` and the cloud-init seed, with state under `${DETENT_VM_DIR:-$HOME/.cache/detent-vm}`,
user `detent` and ports 18790-18799. It uses no other project's VM or script. The job that starts a
VM stops it.

**ACL legs.** Every leg first writes to the file as a foreign uid and asserts that the write succeeds
while the mode shows no group or other write; then it asserts that Detent refuses the file. A leg
whose first assertion fails proves nothing and fails. Each leg has its own mutant: the FreeBSD legs
`acceptable_acl` returning `true` on FreeBSD; the Linux leg the `system.nfs4_acl` check removed.

**Linux's rule (D208).** Linux refuses a file whose `system.nfs4_acl` is non-trivial: any ACE beyond
`OWNER@`, `GROUP@` and `EVERYONE@` matching the mode, the rule FreeBSD applies
(`acl_is_trivial_np`). A trivial ACL passes, so an NFSv4 mount is not refused for being one (the
probe's case A carries an 80-byte trivial ACL). Quest 1 adds the check beside `no_extended_acl`
(`config_trust_internal.hh:75-77`), with unit cases from the probe's encoded ACLs.

**The Linux NFSv4 leg.** knfsd cannot show the condition. It stores an NFSv4 ACL as a POSIX ACL
on the exported file system, whose mask is the mode's group bits, so every effective write grant
shows in the mode. Probe job 261209-053034-0c0cb0 ("Probe") found no exception: each case where
uid 2001's write succeeded had mode 664 or 666, which the `0022` check refuses; each case at mode
644 denied the write. The leg instead mounts, from a Linux client, an export of the FreeBSD guest's
ZFS dataset (`aclmode=passthrough`, NFSv4 on port 2049), where a named-user write ACE need not change
the group bits, and records the ACL as `nfs4_getfacl` shows it on the client. It runs on the hosted
Ubuntu runner that hosts the FreeBSD guest, through the action's port forwarding; if that mount
fails, on the committed qemu pair. If ZFS also reflects every grant in the mode, the leg records it,
and the rule stays as defense with its unit cases as the evidence.

## D3. What freezes at the tag, and its proof (F6, N5, N6, N12, D204)

Release 1 marks nothing unstable (D204): every surface below is frozen, and D5 governs every change.
Headers under `include/` that are not installed are internal, not API.

| Piece | Today | Proof (quest 4 unless named) |
|---|---|---|
| Agent store: `DTTABLE1` layout 4, `DTROOT04`, `DTPAGE03`, `DTREAD02` inside `.image`, `DTLIVE01`, `DTSGOWN2` (`ownership.cc:42`); the SDK-agent files: the `change` word (`docs/mechanisms/change-file.md`) and `.lease` files (`names.hh:45-60`) | `verify_local_format.py`; R2's tests | a fixture store; the head's SDK opens it and reads every knob by value, and the head's agent adopts it or refuses it once and refetches |
| Relay mirror `DTMIRR01` layout 1, which is also the history layouts body (`docs/RELAY.md:83`) | restart tests at one build | a fixture relay directory; the head's relay starts on it and serves the same layouts |
| Authority: the stamp `detent authority storage format 2`; `DTAIMG04` (D262's generation counter, D267), `DTACMD02` (D257), `DTABAT02`, `DTAADM01`; history `DTABAS01`, `DTABLK01`, `DTALAY01`, `DTASEAL1`; journal (one-barrier, with its turn-log version) and consensus files at their pins (D5's pinned-library rule); the group's feature level 1 | `test_format_refusal`; restart tests | a fixture voter directory; the head's voter recovers the same namespaces, positions, knob values and feature level; D9's image case (`image_roundtrip.sh`): each version's voter recovers the other's checkpointed image |
| Wire: `DTDIST01` frames, the session (one version, no v1 sessions or one-shot distribution, D204), the unprefixed routes and `/health`, request bodies, and the response headers and exact bodies clients require (`http_upstream.cc:174-177,247-256`) | `test_session_frames.cc`, EX-2 and EX-3 payloads | a transcript of each route's request and response bytes and headers; D9 runs both directions |
| Voter peer protocol: Peers' hello with its version range, SPKI pins (`spki_sha256` only), the fetch lane | consensus transport tests | D9's peer case: mixed versions commit the same entries or refuse naming both ranges; never diverge |
| Knob JSON `schema_version` 1 (`json_schema.cc:255`) and evaluation semantics (the bucket is SHA-256 of name and hash value, modulo 100, `src/detent/hashing.cc:7-21`) | `bindings/tests/scenarios.json` golden cases, run by the C++ SDK and each binding | the golden cases (existing), plus a knob JSON corpus in the fixtures that the head accepts |
| Daemon configuration files of the agent, authority and relay, which refuse unknown keys (`config.cc:153`, `service_options.cc:278`) | per-daemon config tests | a configuration corpus under `tests/release/fixtures/config/`, every documented key, that the head loads; D5's configuration rule |
| C ABI `DETENT_ABI_VERSION 1`, the exported set with `detent_version` (D12), `DETENT_MINIMUM_MAPPING_BYTES`, and the rule that any status but `DETENT_OK` is an error | `test_reader_exports` | `test_reader_abi.c`: each release-1 field's `offsetof`, `sizeof` of each struct at least release 1's (so `size`-carried extension stays possible), each `detent_status` value, `detent_version()`'s form |
| Installed C++ API (`include/detent/reader.hh`, `include/detent_testing/*`, the generated `detent/version.h`) and the Python and Rust binding APIs | consumer test (`tests/CMakeLists.txt:34-45`); binding tests | the consumer test and the binding scenarios at the head against PREV's headers; `reader-s7-s9` changes implementations under them, additively |
| CLI flags, `--version`'s line, `--status`'s output and the exit codes of `detent`, `detent-agent`, `detent-authority`, `detent-relay` | `test_agent_cli` covers the first two | `tests/release/compat/cli_flags.sh`: each binary's flags from `--help` hold PREV's as a subset (D210), and its `--status` against a golden file |
| `/health` status code and JSON field names | authority and relay health checks | the transcript |

Fixtures are committed as archives (`tests/release/fixtures/*.tar`) and extracted with their modes,
because git keeps neither directory modes nor exact file modes, and the store and the mirror refuse
a group-writable directory. Authority and relay state is compared semantically, since voter
directories hold random ids. `tests/release/compat/make_fixtures.sh` regenerates them from any
commit; `compare_fixtures.py` compares two sets. A build keeps the fixtures of PREV only (D208).

## D4. The A1-A4 inventory

| Criterion | Exists today | Missing |
|---|---|---|
| A1 matrix | Main run [48241557516](https://github.com/Kronuz/Detent/actions/runs/48241557516) at `Detent:35c64670`: 14 jobs green, FreeBSD and headers skipped. | A FreeBSD suite run on the integrated head. The ACL legs (reader-acl condition C1). On Linux the ACL predicate returns `true` (`config_trust_internal.hh:55-59`) and `no_extended_acl` reads only `system.posix_acl_access` (`:75-77`); an NFSv4 client's ACL is `system.nfs4_acl`. FreeBSD refuses non-trivial NFSv4 and POSIX ACLs (`:43-54`), never run on ZFS or UFS with NFSv4 ACLs. |
| A2 install | Full-SHA pins checked at configure (`cmake/DependencyPins.cmake:13-15`); `tools/check_pins.py`; `cmake --install` (`src/CMakeLists.txt:108-129`); the consumer test (`tests/CMakeLists.txt:34-45`); profile configure checks (job 261208-125139-935a5d). | No check from a clean export; nothing asserts no `FETCHCONTENT_SOURCE_DIR_*` and each `_deps/*-src` HEAD equal to the manifest; no installed-tree smoke per profile. No version anywhere: `project(detent LANGUAGES CXX)` has none (`CMakeLists.txt:2`). |
| A3 lifecycle | Authority `--daemonize`, ready, stop (`tests/detent_authority/CMakeLists.txt:120-133`); agent CLI and `--status`; agent and relay SIGTERM restart. Templates: four launchd plists, three systemd units, three rc.d scripts; `packaging/homebrew/detent.rb` pinned to `Detent:323b971` (D22). | No template has run under its manager (`docs/SERVICES.md:56`). The agent unit sets no memory-lock limit (D7). Units name `/usr/local/bin` (`detent-agent.service`). No bottle, no RPM; the tap's `Formula/detent.rb` is stale (its caveats name `detentd`). Detent has no `HOMEBREW_TAP_TOKEN` secret (Xapiand has one). |
| A4 upgrade/rollback | Agent store: R2's rule (Detent:a9cd77ef, `store_table.cc:272-274` there): any other layout refused once, `selected` removed, leased generations kept (`disk_store.cc:479-490`), refetched. Authority: the stamp refuses any other format before the journal opens, names both and changes nothing (`service_runtime.cc:238-249`, called at `:949`; `test_format_refusal.cc:94-106`), but its message says to start from an empty directory (`:94-97`). | Relay: a foreign table is refused without naming its layout, after the digest (`layout.cc:154-158`), and the relay stops (`mirror_service.cc:442-445`, `host.cc:232-235`). No check that a refused authority directory is unchanged. Nothing runs an older release on newer bytes, or older request parsers on newer requests. No fixtures. |

## D5. The upgrade and rollback contract (F2-F5, N11, D208-D210)

**Order.** Upgrade runs SDK (applications), then agents, then relays, then the voters in one
coordinated restart (`docs/DEPENDENCY_UPGRADES.md:126`), then producers (whatever writes knob JSON
or admin commands to the authority). Rollback runs in reverse. Adjacent components are at most one
release apart; a skip upgrade goes through each release. Every release after 1 is a minor or a patch
(D209): a change that would break a frozen surface lands before the tag or not at all.

**Two steps.** Every change to a frozen format takes two releases, and *reader* means whoever parses
the bytes:

1. Release K reads F and F' and writes F.
2. Release K+1 writes F' and still reads F.

| Bytes | Reader | Writer | So |
|---|---|---|---|
| Stored formats (agent store, mirror, authority, history) | the component that opens them, and the SDK for the agent store | the component that writes them | a one-release rollback reads what K+1 wrote |
| Requests (session, transactions, knob JSON, layouts and file requests) | the server | the client or producer | K's servers accept the new field or version; K+1's clients send it. Under the order above a K+1 agent meets a K relay or voter, which accepts it |
| Responses | the client | the server | K's clients accept the new shape; K+1's servers send it |
| Replicated commands and images | every voter | the leader | "reads" means "applies identically": K applies a K+1 command to the state K+1 reaches, or the command waits for the group's feature level, which a leader raises only when every voter advertises it |
| Formats a pinned library owns (journal, consensus, strata, http) | the library at Detent's pin | the same | below |

The SDK and the agent stay within one release: release K+1's SDK reads K's layout, and the agent
changes layout in one step because the SDK upgraded first. On a rollback past the window the SDK
reports `DETENT_SOURCE_FAILURE` and serves fallbacks until the agent republishes or the SDK rolls
back.

**Configuration and CLI (D210 (1)).** Configuration files stay strict: unknown keys are refused. A
release may add keys; a key added in K+1 is optional, and its absence keeps K's behavior. A rollback
restores K's configuration file with K's binaries, and the upgrading page says to keep it. A release
may add CLI flags and never removes or renames one: PREV's flags are a subset of HEAD's, which
`cli_flags.sh` checks. Requests and knob JSON also refuse unknown fields, so an added field takes the
two steps.

**Voter peer protocol.** Voters restart together, so the protocol may change between releases if a
mixed group refuses at the hello, naming both version ranges, and never commits divergent entries.
`consensus-compat` gives release 1's hello its range; D9's peer case holds the rule.

**Pinned libraries (F4).** A pin bump that changes a stored byte or a recovery rule either follows
the two steps inside the library (the pin of release K recovers the new bytes, the pin of K+1 writes
them), or bumps `storage_format`, so the old release refuses at the stamp, which runs before the
journal opens (`service_runtime.cc:949`). The library's own version fields (`journal-compat`'s
turn-log version, `consensus-compat`'s hello range and feature level) let a newer format be refused
as unsupported, never read as damage. Named cases:

1. Journal one-barrier. Release 1's journal at the old pin replays to its manifest's frontier and
   truncates past it (journal:c0e0e75 `include/journal/journal.h:333-337`), so a one-barrier journal
   rolled back onto it would lose acknowledged batches. D208 lands `journal-append-one-barrier`
   before the tag: release 1's format is already one-barrier, and no released format precedes it.
2. `detent-on-drivers` (D210 (2)). Release 1's voters run a `Worker` over a per-group journal; the
   drivers need the host layout (`RJHL0001`, `RJGT0001`, `RFTW0002`). Release K reads both the
   per-group and the host layout and writes per-group; release K+1 migrates to the host layout. A
   rollback works at each step, and D9's forward and backward cases run at both candidates. The
   quest is amended to the two steps before it starts.

`docs/DEPENDENCY_UPGRADES.md` gains this section (quest 4), and D9's backward case fails on a
truncation.

**Refusals, by store** (a rollback past the window, or a change that skipped the two steps):

- **Agent store.** R2's rule: any foreign layout is refused once and refetched; no data is lost
  (D208).
- **Relay mirror.** The same rule, new in release 1. `decode_mirror_table` reads the layout right
  after the magic, before the digest, and throws `MirrorLayoutRefused` naming both layouts; the
  mirror's startup logs it once, removes the table, and starts empty, so the leftover sweep removes
  the files and the relay rebuilds from upstream. The relay is a cache; D5's reason for the agent
  store applies to it. A foreign layout in an upstream's answer stays a sync error that names both
  layouts and retries while the relay serves its mirror (`MirrorRefused` is a `runtime_error`,
  caught at `mirror_service.cc:325`). Test, in `test_relay_mirror.cc`: a valid table re-encoded with
  layout 2 and a recomputed digest is refused once, the relay rebuilds, and the next start adopts
  the rebuilt table.
- **Authority.** The stamp refuses any format it does not read, before the journal opens, and changes
  nothing. Under D5 release K accepts stamps F and F' and stamps F; K+1 stamps F'. The message names
  both formats and the remedy: `authority storage format error: <directory> is in storage format N;
  this build reads storage format 2; run a Detent release that reads format N (the directory is
  unchanged)`. It never suggests deleting. `format-refusal.md` and the code comment state this rule
  in place of "bump and nothing migrates" (F3). `test_format_refusal` asserts the new text and that
  the directory is byte-identical (a tree hash of the journal and history directories) after each
  refusal; its stamp-3 case is the real newer format, because the stamp is the only check that runs
  before the journal opens. The upgrading page quotes the same text (quest 5).

`newer_format.sh` is dropped: raising a magic digit under a SHA-256 or crc32c tests corruption.

Rejected: fencing a foreign layout (a rollback should not need an operator to repair a cache);
dual-writing two layouts (twice the disk on every host); a relay that stops on a foreign table (an
operator action for a cache).

## D6. R2's step 3 and rollback (F1)

Step 3 moves the store from layout 3 to 4 before the tag, so layout 4 is the first released layout.
R2 owns the rule a pre-step-3 store meets (refused once, refetched), its tests, and the newer half it
built at Detent:a9cd77ef, which D208 keeps. Quest 4 changes nothing in `src/detent_local/`.

## D7. Memory lock and the residency cap (D208)

R2 locks the agent's store files within `RLIMIT_MEMLOCK`, best effort (D201 (a)): cold reads 0.4-0.6
ms at p50 locked, 1.6-2.3 ms unlocked. No template sets a limit, so a service install could miss
R2's bar silently (a refused lock reads normally and shows only in status). Quest 3 sets
`LimitMEMLOCK=infinity` (systemd), the `MemoryLock` resource limit (launchd) and `limits -l
unlimited` (rc.d). The bound is the agent's own option (`agent-residency-cap`): wired bytes and
mappings, defaulting under `vm.max_map_count`'s headroom, since on macOS the limit is unlimited and
the agent would otherwise wire the whole store, and on Linux one mapping per file (6,003 at S1000)
approaches 65,530. Quest 3's agent legs assert residency on within the default cap, so quest 3 lands
after the cap.

## D8. Release workflows stand alone (N9)

`release-platforms.yml`, `release-install.yml`, `release-services.yml`, `bottles.yml` and `rpm.yml`
call no reusable workflow and pin actions by SHA, so a tag's evidence does not move when
`Kronuz/cpp-libraries` `cmake.yml@main` does. `ci.yml` follows `@main`, so A8's row records each
run id at the candidate commit.

## D9. The cross-version job (F4, F5, D210)

`tests/release/compat/cross_version.sh PREV HEAD` (quest 4), submitted as `campaign job submit
--for A4 --ref PREV=<tag> -- tests/release/compat/cross_version.sh $JOB_REF_PREV .`. It builds both
and runs:

1. **Forward.** HEAD's SDK, agent, relay and voter on PREV's fixtures: the same state, or (agent and
   relay only) one refusal and a rebuild. HEAD's servers answer PREV's transcript requests with the
   recorded responses. HEAD loads PREV's configuration corpus.
2. **Backward (one-release rollback).** PREV's binaries on HEAD's fixtures: the same state, or a
   refusal naming both formats with the authority directory byte-identical, or (agent, relay) a
   rebuild. A voter that recovers fewer acknowledged entries or another state fails the job.
3. **Requests, producers and configuration.** PREV's request parsers (session, transactions, knob
   JSON) on HEAD's requests and corpora: accepted with the same meaning. PREV's clients on HEAD's
   responses. PREV's configuration loader on HEAD's corpus restricted to PREV's keys (D5); PREV's
   flags a subset of HEAD's.
4. **Peers.** Two HEAD voters and one PREV voter: they commit the same entries, or the PREV voter
   refuses naming both version ranges; no fence and no divergence. A scripted `DTHL0003` dial checks
   the refusal against the host transport's hello.

At release 1 PREV is the candidate commit, so every case runs head against head and release 2's
candidate inherits a working job.

## D10. The candidate step (F10, D206, D207)

A8 has a candidate step, run at the exact commit to be tagged, after quests 1-5 and every
before-tag quest (D1) have landed:

1. Rerun A1-A3: `campaign verify` at that commit, and dispatch `ci.yml`, `release-platforms.yml`,
   `release-install.yml`, `release-services.yml`, `bottles.yml` and `rpm.yml` (both with
   `publish=false`) at that SHA, plus any qemu job.
2. Regenerate the fixtures and the transcript with `make_fixtures.sh` at that commit and compare them
   with the committed ones with `compare_fixtures.py` (state and knob values; transcript bytes apart
   from the fields it lists as volatile). A difference is fixed and committed, and the step restarts.
3. Run D9's job at that commit.
4. Owner actions before the tag: add the `HOMEBREW_TAP_TOKEN` secret to `Kronuz/Detent` (a
   fine-grained token with Contents write on `Kronuz/homebrew-tap`, as Xapiand's); confirm
   `project(VERSION)` reads `1.0.0`.

A8's row cites every run id. The owner then pushes `v1.0.0` (D207). The tag push runs `bottles.yml`
and `rpm.yml` with `publish=true`: the bottles and both RPMs attach to the release, and the tap's
`Formula/detent.rb` moves to the tag with its bottle block, which ends D22's hold at
`Detent:323b971`. A8's row records the tap commit and the release assets.

## D11. Packaging (D206)

**Homebrew.** `packaging/homebrew/detent.rb` stays the formula's source and becomes head-only, as
Xapiand's `contrib/homebrew/xapiand.rb`: the build injects `url` (the tag's archive), `sha256` and,
for a dry run, `version`. `bottles.yml` and `.github/actions/build-bottle` follow Xapiand's
(`.github/workflows/bottles.yml`, `.github/actions/build-bottle/action.yml`): required arm64 cells on
`macos-15` and `macos-26`; a best-effort `macos-15-intel` cell; a `publish` job that copies the
formula into a tapped clone, injects the tag, runs `brew bottle --merge --write` and pushes the tap
with `HOMEBREW_TAP_TOKEN`; `publish=false` builds and merges without attaching or pushing. The
formula keeps `-fexperimental-library` below Tahoe and `HOMEBREW_ALLOW_FETCHCONTENT` (FetchContent at
the manifest's pins, A2's rule). It gains a `service do` block for `detent-agent`, caveats for the
current binaries, and a `test do` that reads a knob from defaults and checks `--version`.

**RPM.** Built as EternalTerminal's (`MisterTea/EternalTerminal` `deploy_linux_rpm.yml`,
`.github/ci/rpm/build.sh`, `smoke-test.sh`): CPack inside `rockylinux:8`, whose glibc 2.28 is the
floor every newer distribution meets, with `gcc-toolset-14` linking the newer libstdc++ symbols in,
one job per architecture (`ubuntu-latest`, `ubuntu-24.04-arm`). EL8 ships OpenSSL 1.1, and Detent
needs 3.0, so `packaging/rpm/build.sh` builds OpenSSL 3, lz4 and zstd statically from pinned
sources (full SHAs and tarball hashes in `packaging/rpm/pins.json`, checked as A2 checks Detent's
manifest); the package needs only glibc, libstdc++ and libz at runtime. CPack settings live in
`packaging/rpm/cpack.cmake`, passed as `CMAKE_PROJECT_INCLUDE`: package `detent`, file
`detent-<version>-1.<arch>.rpm`, xz payload, `/usr` prefix, units in `/usr/lib/systemd/system` with
`ExecStart` at `/usr/bin`, configuration samples as `%config(noreplace)`, and scriptlets that create
the `detent` system user and run the systemd presets. `rpm.yml` installs each RPM on Rocky 8, Rocky
9, Alma 10, Fedora, Amazon Linux 2023, openSUSE Leap 15 and Tumbleweed, CBL-Mariner 2 and Azure
Linux 3, for both architectures, and checks each binary's `--version`, that `ldd` resolves every
library, `systemd-analyze verify` on each unit, and a knob read from defaults. It checks that the
file's version equals the tag before upload.

Static OpenSSL means an OpenSSL advisory needs a Detent patch release; that is the price of the EL8
floor. The alternative, an EL9 floor with the system OpenSSL 3, drops Rocky 8, Leap 15 and
Mariner 2 (contributor's ruling: EL8, as EternalTerminal).

Not in release 1: deb packages, a container image, signed repositories (Xapiand #11's rest). Each is
additive later.

## D12. Versions (D205)

`project(detent VERSION 1.0.0 LANGUAGES CXX)` is the one source. `cmake/Version.cmake` finds the
commit from git, else from `.git_archival.txt`, which `.gitattributes` marks `export-subst` so a
GitHub archive (the formula's and any tarball build) carries it, else from
`-DDETENT_SOURCE_COMMIT`, else `unknown`; it generates `detent/version.h` from `cmake/version.h.in`
with `DETENT_VERSION_MAJOR`, `_MINOR`, `_PATCH`, `DETENT_VERSION_STRING` and `DETENT_SOURCE_COMMIT`,
usable from C and C++ and installed. `libdetent_reader` exports `const char* detent_version(void)`,
returning `"<MAJOR.MINOR.PATCH>+<commit>"` (SemVer build metadata), defined in
`src/detent_reader/version.cc` and listed in `exports.list`, so the linked library names its release
whatever headers the application compiled against. `detent`, `detent-agent`, `detent-authority` and
`detent-relay` take `--version` and print `<binary> <MAJOR.MINOR.PATCH> (<commit>)`. The C++ API is
the generated header's constants: Detent's C++ libraries other than `libdetent_reader` are static,
so compile time is link time.

## Inputs weighed

| Input | Ruling | Reason |
|---|---|---|
| Xapiand #11: deb, rpm and container image with a service unit | in, D206: brew bottles and RPM (D11); deb and image later | the owner's answer |
| Xapiand #28: gVisor/seccomp, socket options | after release | Production paths set `TCP_NODELAY`, `SO_REUSEADDR`, optional `SO_REUSEPORT` and `IPV6_V6ONLY`; `SO_LINGER`, which Xapiand saw rejected, appears only in http's tests. gVisor is not a supported platform; the systemd unit's sandbox is exercised by A3. |
| D47 #25: no at-rest encryption statement | in, quest 5 | No page under `site/src/content/docs` mentions encryption. |
| D47 #26: voter DNS names, static pinned voter set | in, quest 5 (docs only) | Built by `dns-voters` (D60); the configuration reference and the security page state it. |
| A6: conditional extraction candidates | lead's row: keep all four local | None has a second consumer with an agreed contract (`docs/EXTRACTION_CHECKLIST.md:35-38`). |
| Post-release major audit (D209, `reviews/post-release-major-audit.md`) | X1 in D5 (configuration, CLI), X2 in D3 (nothing unstable), X3 in `consensus-compat` | D210 |

## Owner answers

Every question is answered; D1's order follows the answers.

| Question | Answer | Row |
|---|---|---|
| 1. Scope | (a) all five quests | D208 |
| 2. Rollback rule | (a) D5 as written; any foreign agent-store or relay layout refused once and refetched | D208 |
| 3. v1 sessions, one-shot distribution | land before the freeze; nothing unstable | D204 |
| 4. Route prefixes, session version | `api-unprefixed` lands before the freeze; release 1 ships unprefixed routes | D204 |
| 5. `certificate_sha256`, journal recovery | both before the tag: `authority-spki-pins` (with `consensus-peers-spki`) and `journal-append-one-barrier` | D208 |
| 6. `--version` | every binary, plus `detent_version` and the C++ version API (D12, quest 2) | D205 |
| 7. Residency cap | (b) an agent option capping bytes and mappings (D7) | D208 |
| 8. Packaging | brew bottles in `Kronuz/homebrew-tap` and a portable RPM; the tap moves to the tag (D11) | D206 |
| 9. Linux NFSv4 ACLs | (a) refuse a non-trivial `system.nfs4_acl` (D2) | D208 |
| 10. The tag | `v1.0.0` | D207 |
| Audit: no major after release | D5's configuration and CLI rules, `detent-on-drivers` in two steps, the library version fields before the tag, `release-compat-sketch` | D209, D210 |

## Limits

- At release 1, D9 runs head against head: the backward direction is first exercised by release 2's
  candidate. Release 1's own rollback safety rests on the stamp, R2's rule and the relay rule.
- Every leg runs in a virtual machine or container: functional checks, not measurements. Independent
  failure domains, device power loss and a physical fleet stay uncertified
  (`docs/PRODUCTION_CONTRACT.md:37`).
- Hosted macOS runners may refuse `launchctl bootstrap system`; quest 3's first job checks it.
- The RPM's systemd lifecycle runs on Ubuntu from the same unit files; the nine images check install,
  libraries and units, not a booted systemd.

## Probe

Job 261209-053034-0c0cb0 (light, at Detent:6d3fc4b0, exit 0): a throwaway Ubuntu VM (kernel
6.8.0-142, `nfs-kernel-server` 2.6.4) exports an ext4 directory over knfsd and mounts it as NFSv4.2
on loopback. Scripts: `~/.scratch/detent/rc5-release-candidate/` (`run_probe.sh`,
`guest_probe.sh`).

| Case | Client mode | `0022` check | uid 2001 write |
|---|---|---|---|
| A: 0644, no ACE | 644 | pass | denied |
| B: `A::2001:rwa` added on the client | 664 | refuse | succeeds |
| C: B, then `chmod 0644` | 644 | pass | denied (mask `r--`) |
| D: `A::EVERYONE@:rwa` added | 666 | refuse | succeeds |
| E: whole ACL, named write, `GROUP@` and `EVERYONE@` read only | 664 | refuse | succeeds |
| F: server POSIX ACL `u:2001:rw`, mask `r` | 644 | pass | denied |

On every case the client's `system.posix_acl_access` is `ENOTSUP`, so `no_extended_acl` passes,
and `system.nfs4_acl` is present (80 bytes for the trivial ACL of case A), which D208's rule passes.

## First steps

1. `rc5-platforms`: Linux's `system.nfs4_acl` rule test-first, then `release-platforms.yml` with the
   FreeBSD suite job (timed), then the ZFS and UFS ACL legs and the Linux client leg, each with its
   mutant.
2. `rc5-services`: `unmanaged.sh` here, then the systemd and launchd jobs, rc.d on hosted FreeBSD,
   then `bottles.yml` and `rpm.yml` with `publish=false`.
3. `rc5-install`, once `authority-spki-pins` lands: the version task first, then `clean_install.sh`
   with its self-test and `release-install.yml`.
4. The lead opens `journal-compat`, `consensus-compat` and `agent-residency-cap`, and amends
   `detent-on-drivers` to D5's two steps.

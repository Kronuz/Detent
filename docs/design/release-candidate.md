# Release candidate: the split, the freeze and the upgrade contract

Design for quest `rc5-release-candidate` (RC-5, the composed release candidate; owner approval
D203). It splits RC-5 into five landable quests and two decision rows, says what freezes when the
owner tags the first release and how each frozen piece is proven, states the upgrade and rollback
contract every later release follows, and lists the decisions that are the owner's. Criteria are
the quest's own A1-A8; this document adds none. Review: `reviews/rc5-release-candidate-design.md`
(F1-F10, N1-N12); each section names the findings it answers.

Terms: a *leg* is one platform configuration of the test matrix. *Reader-before-writer* means a
component that reads a format is upgraded before any component that writes it. The *agent store* is
the directory `detent-agent` publishes generations into and applications read through
`libdetent_reader`; its format marker is `agent_store_layout` (3 on main,
`include/detent_local/derived_ids.hh:13`; 4 after R2's step 3). The *candidate commit* is the
exact commit the owner tags. *PREV* is the previous release's tag; at release 1 it is the candidate
commit itself.

## Recommendation

Run RC-5 as five quests. Three start now beside R2 (`last-mile-reads`); the freeze and the docs
wait for R2 and `voter-read-freshness`, which hold files they change and move bytes they record.
The agent-store rule is R2's, built at Detent:a9cd77ef: any foreign layout, older or newer, is
refused once and refetched. Release 1 adds the same rule for the relay mirror, a refusal text for
the authority that never suggests deleting, a contract (D5) that covers pinned libraries, requests
and replicated commands, and a cross-version job (D9) that every later candidate runs. Nothing is
tagged until A1-A4 rerun at the candidate commit (D10).

## D1. The split

| # | Quest | Criteria | Files (globs, disjoint) | Risk | Order |
|---|---|---|---|---|---|
| 1 | `rc5-platforms` | A1 | `.github/workflows/ci.yml`, `.github/workflows/release-platforms.yml`, `tests/release/platform/**`, `include/detent/config_trust_internal.hh`, `tests/detent/test_config_acl_policy.cc`, `tests/detent/CMakeLists.txt` | high | now, beside R2 |
| 2 | `rc5-install` | A2 | `tests/release/install/**`, `.github/workflows/release-install.yml`, `CMakeLists.txt`, `src/CMakeLists.txt`, `src/detent_agent/main.cc`, `src/detent_authority/main.cc`, `src/detent_relay/main.cc` (the last five only if Q6 is yes) | high | now, beside R2 |
| 3 | `rc5-services` | A3 | `packaging/**`, `tests/release/services/**`, `.github/workflows/release-services.yml`, `docs/SERVICES.md` | high | builds now; lands after R2 (D7's residency check) |
| 4 | `rc5-freeze` | A4 | `tests/detent_reader/test_reader_abi.c`, `tests/detent_reader/CMakeLists.txt`, `tests/release/compat/**`, `tests/release/fixtures/**`, `tests/CMakeLists.txt`, `src/detent_relay/layout.cc`, `include/detent_relay/layout.hh`, `src/detent_relay/mirror.cc`, `tests/detent_relay/test_relay_mirror.cc`, `docs/RELAY.md`, `src/detent_authority/service_runtime.cc`, `docs/mechanisms/format-refusal.md`, `tests/detent_authority/test_format_refusal.cc`, `docs/DEPENDENCY_UPGRADES.md` | critical | after R2 and `voter-read-freshness` land, and after the quests Q3-Q5 put before the tag |
| 5 | `rc5-docs` | A5, A7 | `docs/PRODUCTION_CONTRACT.md`, `docs/USAGE.md`, `site/src/content/docs/installation.md`, `site/src/content/docs/operations/{upgrading,security,services}.md`, `site/src/content/docs/reference/{limits,configuration}.md` | normal | last: it documents 1-4 |
| - | lead row | A6 | `.campaign/detent/PLAN.md` | - | any time |
| - | owner row | A8 | the tag, after D10's candidate step | - | after 1-5 and every release-scope quest land |

Ownership (F1, F3, N1, N2). The agent-store rule and its tests are R2's
(`src/detent_local/store_table.cc`, `disk_store.cc`, `tests/detent_local/**`); quest 4 owns none of
them and tests the rule only at the candidate, through D9's job. `service_runtime.cc` and
`site/.../reference/configuration.md` are `voter-read-freshness`'s, so quest 4's refusal text and
quest 5's configuration page start after it lands. The relay files quest 4 adds are held by no
in-flight quest (`tests/detent_relay/CMakeLists.txt`, which `voter-read-freshness` holds, is not
touched: `test_relay_mirror` exists). `api-unprefixed` holds `src/**`, `tests/**` and `docs/**` and
overlaps every set, so it is either after the tag or before quest 4 starts (Q4), never beside.
Quest 2's version test lives under `tests/release/install/`, not `tests/detent_agent/` (R2's).

Evidence per criterion (`--for` tags; light holds at most 4 jobs; no AWS):

| Criterion | Evidence | Level | Platforms |
|---|---|---|---|
| A1 | `ci:` jobs of `ci.yml` at the quest head; `campaign verify rc5-platforms --for A1`; `release-platforms.yml` (D2): the FreeBSD suite and the ZFS and UFS ACL legs on hosted `vmactions/freebsd-vm`; the Linux NFSv4 leg per D2. Each ACL leg has its own `--fails-without` mutant (D2) | light | 5 hosted, ASan/UBSan, TSan, FreeBSD 14 (hosted VM), Linux |
| A2 | `job submit --for A2 --minutes 60 -- tests/release/install/clean_install.sh {full,agent,sdk} $JOB_OUT` here; `ci:install-linux-x86_64`, `ci:install-linux-arm64`, `ci:install-macos-arm64` (`macos-15`, N10), `ci:install-freebsd` (hosted VM); `ci:pin-check`; `--fails-without` at a mutant that drops the override check | light | macOS, Linux x86_64/arm64, FreeBSD |
| A3 | one leg per daemon and manager (N3): systemd `detent-agent`, `detent-authority`, `detent-relay`; launchd the same three plus `prepare-runtime`; rc.d the same three (hosted VM); `unmanaged.sh` here. Each asserts start, ready, `--status`, the directories, SIGTERM stop and restart; the agent's legs also assert residency on (D7) | light | Ubuntu 24.04, macOS 15, FreeBSD 14, this host |
| A4 | R2's agent-store tests and its fails-without (`test_disk_store` `other_layouts`, `test_table_pages`, mutant `mutant/lmr-layout-newer-fences`), cited, not rebuilt. Quest 4's ctests (fixtures, ABI, relay rule, authority refusal) through `campaign verify rc5-freeze --for A4`; D9's job at the quest head; `--fails-without` at a mutant that changes a frozen byte (the `DTDIST01` frame's field order, or `detent_open_options`'s field offsets) | light | all `ci.yml` legs |
| A5, A7 | `[artifact]` the paths in quest 5's file set | - | - |
| A6, A8 | `[decision]` rows; A8's row cites D10's runs | - | - |

## D2. Where the legs run (F8, F9)

There are no AWS or billable machines (D16). Detent is a public repository, so GitHub-hosted runners
cost nothing, and every leg Detent depends on is defined in this repository.

| Leg | Runs on | Why there |
|---|---|---|
| Linux x86_64 GCC/Clang, arm64 GCC, macOS arm64/x86_64, ASan/UBSan+LSan, TSan | hosted, `ci.yml` (exists) | already green on main |
| systemd, launchd lifecycle; macOS install | hosted `ubuntu-24.04`, `macos-15` | both need root; hosted runners have passwordless sudo, and this host's agents do not |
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
`acceptable_acl` returning `true` on FreeBSD; the Linux leg Q9's new check removed.

**The Linux NFSv4 leg.** knfsd cannot show the condition. It stores an NFSv4 ACL as a POSIX ACL
on the exported file system, whose mask is the mode's group bits, so every effective write grant
shows in the mode. Probe job 261209-053034-0c0cb0 ("Probe") found no exception: each case where
uid 2001's write succeeded had mode 664 or 666, which the `0022` check refuses; each case at mode
644 denied the write. A leg against knfsd would therefore prove the mode check, not an ACL rule, and
its first assertion fails. The leg instead mounts, from a Linux client, an export of the FreeBSD
guest's ZFS dataset (`aclmode=passthrough`, NFSv4 on port 2049), where a named-user write ACE need
not change the group bits, and records the ACL as `nfs4_getfacl` shows it on the client. It runs on
the hosted Ubuntu runner that hosts the FreeBSD guest, through the action's port forwarding; if that
mount fails, on the committed qemu pair. If ZFS also reflects every grant in the mode, the leg
records that and Q9 is moot.

## D3. What freezes at the tag, and its proof (F6, N5, N6, N12)

Frozen: release 1 commits to it, and D5 governs every change.

| Piece | Today | Proof (quest 4 unless named) |
|---|---|---|
| Agent store: `DTTABLE1` layout 4, `DTROOT04`, `DTPAGE03`, `DTREAD02` inside `.image`, `DTLIVE01`, `DTSGOWN2` (`ownership.cc:42`); the SDK-agent files: the `change` word (`docs/mechanisms/change-file.md`) and `.lease` files (`names.hh:45-60`) | `verify_local_format.py`; R2's tests | a fixture store; the head's SDK opens it and reads every knob by value, and the head's agent adopts it or refuses it once and refetches |
| Relay mirror `DTMIRR01` layout 1, which is also the `/v2/history/layouts` body (`docs/RELAY.md:83`) | restart tests at one build | a fixture relay directory; the head's relay starts on it and serves the same layouts |
| Authority: the stamp `detent authority storage format 2`; `DTAIMG03`, `DTACMD01`, `DTABAT02`, `DTAADM01`; history `DTABAS01`, `DTABLK01`, `DTALAY01`, `DTASEAL1`; journal and consensus files at their pins (D5's pinned-library rule) | `test_format_refusal`; restart tests | a fixture voter directory; the head's voter recovers the same namespaces, positions and knob values |
| Wire: `DTDIST01` frames, sessions version 1 and 2, `/v1/health` and the `/v2/` routes, request bodies, and the response headers and exact bodies clients require (`http_upstream.cc:174-177,247-256`) | `test_session_frames.cc`, EX-2 and EX-3 payloads | a transcript of each route's request and response bytes and headers; D9 runs both directions |
| Knob JSON `schema_version` 1 (`json_schema.cc:255`; the site calls it Stable, `operations/upgrading.md:15`) and evaluation semantics (the bucket is SHA-256 of name and hash value, modulo 100, `src/detent/hashing.cc:7-21`) | `bindings/tests/scenarios.json` golden cases, run by the C++ SDK and each binding | the golden cases (existing), plus a knob JSON corpus in the fixtures that the head accepts |
| Daemon configuration files of the agent, authority and relay, which refuse unknown fields (`config.cc:153`, `service_options.cc:278`) | per-daemon config tests | a configuration corpus under `tests/release/fixtures/config/`, every documented key, that the head loads |
| C ABI `DETENT_ABI_VERSION 1`, the exported set, `DETENT_MINIMUM_MAPPING_BYTES`, and the rule that any status but `DETENT_OK` is an error | `test_reader_exports` | `test_reader_abi.c`: each release-1 field's `offsetof`, `sizeof` of each struct at least release 1's (so `size`-carried extension stays possible), each `detent_status` value |
| CLI flags and exit codes of `detent`, `detent-agent`, `detent-authority`, `detent-relay` | `test_agent_cli` covers the first two | `tests/release/compat/cli_flags.sh`: each binary's `--help` against a golden file |
| `/v1/health` status code and JSON field names | authority and relay health checks | the transcript |

Not frozen in release 1, and named as unstable on the upgrading page (quest 5):

1. The C++ API (every header but `include/detent/reader.h`) and the Python and Rust binding APIs,
   which `reader-s7-s9` replaces after release. Their evaluation results are frozen (above).
2. `--status` text, which is for people; its exit code is frozen.
3. The voter peer protocol between releases. Voters restart together
   (`docs/DEPENDENCY_UPGRADES.md:126`); D9's peer case keeps the release gate "mixed versions
   refuse, never diverge" (`docs/RELEASE_PLAN.md:42`).
4. Whatever Q3-Q5 mark unstable: v1 sessions and `POST /v2/distribution`; the route prefixes, the
   session `version` field and `X-Detent-Session-Version`; `certificate_sha256`.

Fixtures are committed as archives (`tests/release/fixtures/*.tar`) and extracted with their modes,
because git keeps neither directory modes nor exact file modes, and the store and the mirror refuse
a group-writable directory. Authority and relay state is compared semantically, since voter
directories hold random ids. `tests/release/compat/make_fixtures.sh` regenerates them from any
commit; `compare_fixtures.py` compares two sets. A build keeps the fixtures of PREV only (Q2).

## D4. The A1-A4 inventory

| Criterion | Exists today | Missing |
|---|---|---|
| A1 matrix | Main run [48241557516](https://github.com/Kronuz/Detent/actions/runs/48241557516) at `Detent:35c64670`: 14 jobs green, FreeBSD and headers skipped. | A FreeBSD suite run on the integrated head. The ACL legs (reader-acl condition C1). On Linux the ACL predicate returns `true` (`config_trust_internal.hh:55-59`) and `no_extended_acl` reads only `system.posix_acl_access` (`:75-77`); an NFSv4 client's ACL is `system.nfs4_acl`. FreeBSD refuses non-trivial NFSv4 and POSIX ACLs (`:43-54`), never run on ZFS or UFS with NFSv4 ACLs. |
| A2 install | Full-SHA pins checked at configure (`cmake/DependencyPins.cmake:13-15`); `tools/check_pins.py`; `cmake --install` (`src/CMakeLists.txt:108-129`); the consumer test (`tests/CMakeLists.txt:34-45`); profile configure checks (job 261208-125139-935a5d). | No check from a clean export; nothing asserts no `FETCHCONTENT_SOURCE_DIR_*` and each `_deps/*-src` HEAD equal to the manifest; no installed-tree smoke per profile. Component 5's "legacy consumer" profile is gone with the legacy formats. |
| A3 lifecycle | Authority `--daemonize`, ready, stop (`tests/detent_authority/CMakeLists.txt:120-133`); agent CLI and `--status`; agent and relay SIGTERM restart. Templates: four launchd plists, three systemd units, three rc.d scripts. | No template has run under its manager (`docs/SERVICES.md:56`). The agent unit sets no memory-lock limit (D7). |
| A4 upgrade/rollback | Agent store: R2's rule (Detent:a9cd77ef, `store_table.cc:272-274` there): any other layout refused once, `selected` removed, leased generations kept (`disk_store.cc:479-490`), refetched. Authority: the stamp refuses any other format before the journal opens, names both and changes nothing (`service_runtime.cc:238-249`, called at `:949`; `test_format_refusal.cc:94-106`), but its message says to start from an empty directory (`:94-97`). | Relay: a foreign table is refused without naming its layout, after the digest (`layout.cc:154-158`), and the relay stops (`mirror_service.cc:442-445`, `host.cc:232-235`). No check that a refused authority directory is unchanged. Nothing runs an older release on newer bytes, or older request parsers on newer requests. No fixtures. |

## D5. The upgrade and rollback contract (F2, F3, F4, F5, N11)

**Order.** Upgrade runs SDK (applications), then agents, then relays, then the voters in one
coordinated restart (`docs/DEPENDENCY_UPGRADES.md:126`), then producers (whatever writes knob JSON
or admin commands to the authority). Rollback runs in reverse. Adjacent components are at most one
release apart; a skip upgrade goes through each release (Q2).

**Two steps.** Every change to a frozen format takes two releases, and *reader* means whoever parses
the bytes:

1. Release K reads F and F' and writes F.
2. Release K+1 writes F' and still reads F.

| Bytes | Reader | Writer | So |
|---|---|---|---|
| Stored formats (agent store, mirror, authority, history) | the component that opens them, and the SDK for the agent store | the component that writes them | a one-release rollback reads what K+1 wrote |
| Requests (session, transactions, knob JSON, layouts and file requests) | the server | the client or producer | K's servers accept the new field or version; K+1's clients send it. Under the order above a K+1 agent meets a K relay or voter, which accepts it |
| Responses | the client | the server | K's clients accept the new shape; K+1's servers send it |
| Replicated commands and images | every voter | the leader | "reads" means "applies identically": K applies a K+1 command to the state K+1 reaches, or the change bumps `storage_format` |
| Formats a pinned library owns (journal, consensus, strata, http) | the library at Detent's pin | the same | below |

The SDK and the agent stay within one release: release K+1's SDK reads K's layout, and the agent
changes layout in one step because the SDK upgraded first. On a rollback past the window the SDK
reports `DETENT_SOURCE_FAILURE` and serves fallbacks until the agent republishes or the SDK rolls
back.

**Pinned libraries (F4).** A pin bump that changes a stored byte or a recovery rule either follows
the two steps inside the library (the pin of release K recovers the new bytes, the pin of K+1 writes
them), or bumps `storage_format`, so the old release refuses at the stamp, which runs before the
journal opens (`service_runtime.cc:949`). Named case: release 1's journal replays to its manifest's
frontier and truncates every byte past it (journal:c0e0e75 `include/journal/journal.h:333-337`).
`journal-append-one-barrier` stops naming each batch in the manifest, so a release containing it,
rolled back onto release 1, would truncate acknowledged batches. That quest is re-planned under this
rule (Q5). `docs/DEPENDENCY_UPGRADES.md` gains the rule (quest 4), and D9's backward case fails on a
truncation.

**Refusals, by store** (a rollback past the window, or a change that skipped the two steps):

- **Agent store.** R2's rule: any foreign layout is refused once and refetched; no data is lost
  (Q2 confirms it).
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
R2 owns the rule a pre-step-3 store meets (refused once, refetched) and its tests, and built the
newer half at Detent:a9cd77ef. If the owner keeps fencing a newer layout (Q2 (b)), R2 reverts that
half; quest 4 changes nothing in `src/detent_local/` either way.

## D7. Templates allow R2's memory lock

R2 locks the agent's store files within `RLIMIT_MEMLOCK`, best effort (D201 (a)): cold reads 0.4-0.6
ms at p50 locked, 1.6-2.3 ms unlocked. No template sets a limit, so a service install could miss
R2's bar silently (a refused lock reads normally and shows only in status). Quest 3 sets
`LimitMEMLOCK=infinity` (systemd), the `MemoryLock` resource limit (launchd, probably a no-op since
macOS memlock is unlimited by default) and `limits -l unlimited` (rc.d); its legs assert residency
on. The size the agent may wire is Q7's.

## D8. Release workflows stand alone (N9)

`release-platforms.yml`, `release-install.yml` and `release-services.yml` call no reusable workflow
and pin actions by SHA, so a tag's evidence does not move when `Kronuz/cpp-libraries`
`cmake.yml@main` does. `ci.yml` follows `@main`, so A8's row records each run id at the candidate
commit.

## D9. The cross-version job (F5, F4)

`tests/release/compat/cross_version.sh PREV HEAD` (quest 4), submitted as `campaign job submit
--for A4 --ref PREV=<tag> -- tests/release/compat/cross_version.sh $JOB_REF_PREV .`. It builds both
and runs:

1. **Forward.** HEAD's SDK, agent, relay and voter on PREV's fixtures: the same state, or (agent and
   relay only) one refusal and a rebuild. HEAD's servers answer PREV's transcript requests with the
   recorded responses.
2. **Backward (one-release rollback).** PREV's binaries on HEAD's fixtures: the same state, or a
   refusal naming both formats with the authority directory byte-identical, or (agent, relay) a
   rebuild. A voter that recovers fewer acknowledged entries or another state fails the job.
3. **Requests and producers.** PREV's request parsers (session, transactions, knob JSON,
   configuration) on HEAD's requests and corpora: accepted with the same meaning. PREV's clients on
   HEAD's responses.
4. **Peers.** Two HEAD voters and one PREV voter: they commit the same entries, or the PREV voter
   refuses naming both versions; no fence and no divergence.

At release 1 PREV is the candidate commit, so every case runs head against head and release 2's
candidate inherits a working job.

## D10. The candidate step (F10)

A8 has a candidate step, run at the exact commit to be tagged, after quests 1-5 and every
release-scope quest (PLAN's Release scope rows) have landed:

1. Rerun A1-A3: `campaign verify` at that commit, and dispatch `ci.yml`, `release-platforms.yml`,
   `release-install.yml` and `release-services.yml` at that SHA, plus any qemu job.
2. Regenerate the fixtures and the transcript with `make_fixtures.sh` at that commit and compare them
   with the committed ones with `compare_fixtures.py` (state and knob values; transcript bytes apart
   from the fields it lists as volatile). A difference is fixed and committed, and the step restarts.
3. Run D9's job at that commit.

A8's row cites every run id. The tag waits for all of them.

## Inputs weighed

| Input | Ruling | Reason |
|---|---|---|
| Xapiand #11: deb, rpm and container image with a service unit | owner, Q8 | A new channel per release, with repositories and signing to maintain. `cmake --install` plus the templates is a working install; the tap stays per D22. |
| Xapiand #28: gVisor/seccomp, socket options | after release | Production paths set `TCP_NODELAY`, `SO_REUSEADDR`, optional `SO_REUSEPORT` and `IPV6_V6ONLY`; `SO_LINGER`, which Xapiand saw rejected, appears only in http's tests. gVisor is not a supported platform; the systemd unit's sandbox is exercised by A3. |
| D47 #25: no at-rest encryption statement | in, quest 5 | No page under `site/src/content/docs` mentions encryption. |
| D47 #26: voter DNS names, static pinned voter set | in, quest 5 (docs only) | Built by `dns-voters` (D60); the configuration reference and the security page state it. |
| A6: conditional extraction candidates | lead's row: keep all four local | None has a second consumer with an agreed contract (`docs/EXTRACTION_CHECKLIST.md:35-38`). |

## Questions for the owner

Each has options, a recommendation, and what deferring it costs. D1's order follows the answers.

1. **Scope.** D193 narrowed RC-5; D203 later approved its A1-A4. (a) All five quests. (b) Quests 2, 3
   and 5. **Recommend (a)**, as D203 reads; the lead corrects the D193 row. Deferring: none, D203
   stands.
2. **Rollback rule** (R2's F2 newer half, the old Q6, N6). (a) D5 as written: two-step formats,
   one-release skew and rollback, skip upgrades through each release (fixtures of PREV only), any
   foreign agent-store or relay layout refused once and refetched. (b) The same, but a newer agent
   store layout fences, rollback means removing the store, and R2 reverts its newer half.
   **Recommend (a)**: no operator repairs a cache. Deferring: R2 cannot land its newer half, and
   quest 4 cannot start.
3. **v1 sessions and `POST /v2/distribution`** (`namespace-s6-authority-delete`; no product client
   uses them). (a) Land the quest before the tag. (b) Two releases under D5. (c) Freeze them. (d)
   Mark them unstable in release 1; the quest deletes them after release unchanged. **Recommend
   (d)**. Deferring: quest 4's transcript cannot be recorded.
4. **Route prefixes, session `version` and `X-Detent-Session-Version`** (`api-unprefixed`, D190).
   (a) Land it before quest 4 starts (after s6's deletion; its set overlaps all five quests, so it
   runs alone). (b) Three releases under D5 (serve both, then send new, then drop old), against its
   A2 and D190. (c) Freeze `/v2/`. (d) Mark the paths unstable in release 1; release 2 drops them
   with a coordinated upgrade, during which agents serve their last store. **Recommend (d)** if
   the release should not wait, else (a). Deferring: as Q3.
5. **`certificate_sha256` and journal recovery** (`authority-spki-pins`, `journal-append-one-barrier`).
   Pins: (a) before the tag, (b) accept both keys for one release, (d) unstable, with release 2's
   refusal naming `spki_sha256`. **Recommend (d)**: voters restart together anyway. Journal: (b) two
   releases (the pin of K recovers whole unnamed batches, K+1 stops naming them) or (c) bump
   `storage_format` with it (a rollback is refused, never truncated). **Recommend (b)**; (d) is not
   offered because the failure is lost data. Deferring: neither quest can be re-planned.
6. **`--version`** (N1). No binary reports one. **Recommend** `--version` on all four binaries
   (project version and commit), with `project(VERSION)` as its source; whether the SDK exports its
   release (a new C ABI symbol) is a separate yes or no, recommended no for release 1. Deferring:
   an installed build cannot name its tag.
7. **Residency cap** (R2's review N2, this review's N4). (a) Keep `RLIMIT_MEMLOCK` as the only bound,
   templates at infinity. (b) An agent option capping wired bytes and mappings (default below
   `vm.max_map_count`'s headroom), templates at infinity. (c) A fixed value in the templates.
   **Recommend (b)**: on macOS the agent otherwise wires the whole store, and on Linux one mapping
   per file (6,003 at S1000) approaches `vm.max_map_count` (65,530). Deferring: quest 3 ships
   infinity uncapped.
8. **Packaging (#11).** **Recommend after release.** Deferring: none.
9. **Linux NFSv4 ACLs** (if quest 1's leg shows a grant Detent accepts). (a) Refuse a file whose
   `system.nfs4_acl` is non-trivial (any ACE beyond `OWNER@`, `GROUP@` and `EVERYONE@` matching the
   mode), the rule FreeBSD applies (`acl_is_trivial_np`). (b) Refuse any file carrying
   `system.nfs4_acl`, which refuses every NFSv4-mounted file (the probe's case A carries one).
   (c) Document NFSv4 mounts as unsupported. **Recommend (a)**: one rule on both systems.
   Deferring: quest 1's Linux leg stays red.
10. **The tag (A8).** (a) `v1.0.0`. (b) `v0.1.0`, with the docs stating that 0.x carries D5 for the
    frozen list. **Recommend (a)**: under SemVer 0.x promises nothing, and D5 promises a freeze.
    The install page calls the tap at `Detent:323b971` a pre-release (D22). Deferring: none until
    D10.

## Limits

- At release 1, D9 runs head against head: the backward direction is first exercised by release 2's
  candidate. Release 1's own rollback safety rests on the stamp, R2's rule and the relay rule.
- Every leg runs in a virtual machine: functional checks, not measurements. Independent failure
  domains, device power loss and a physical fleet stay uncertified (`docs/PRODUCTION_CONTRACT.md:37`).
- Hosted macOS runners may refuse `launchctl bootstrap system`; quest 3's first job checks it.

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
and `system.nfs4_acl` is present (80 bytes for the trivial ACL of case A), so Q9 (b) refuses every
NFSv4-mounted file.

## First steps

1. `rc5-platforms`: `release-platforms.yml` with the FreeBSD suite job (timed), then the ZFS and UFS
   ACL legs and the Linux client leg, each test-first with its mutant.
2. `rc5-install`: `clean_install.sh` with its self-test, then `release-install.yml`.
3. `rc5-services`: `unmanaged.sh` here, then the systemd and launchd jobs, then rc.d on hosted
   FreeBSD.

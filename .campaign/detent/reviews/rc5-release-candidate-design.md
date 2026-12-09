# rc5-release-candidate review: design

Commit: 6d3fc4b0
Verdict: CHANGES
Date: 2026-12-09

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

The shape is right: five quests, committed fixtures, ABI asserts and a two-step format rule. The
blocking findings concern what the design says exists, which quest builds what, and what the freeze
and D5 leave out. Each fix changes the design and its quest files; none re-plans the release.

## Evidence I relied on

- Main CI run 48241557516 at Detent:35c64670 (14 jobs green; FreeBSD and headers skipped) for the
  suite as it stands, `test_authority_format_refusal` (`tests/detent_authority/CMakeLists.txt:47-50`)
  and `test_reader_exports` included. Main at Detent:5fce4cc6 differs from 6d3fc4b0 only by the
  design file, so my code reads at main are this commit's code.
- R2's branch, for ownership only (I ran none of it): Detent:a9cd77ef "Refuse a table of any other
  layout once, and refetch" (`src/detent_local/store_table.cc:272-274` there), on R2's head
  Detent:e372732b with `tests/detent_local/test_disk_store.cc:304` `other_layouts` and
  `test_table_pages.cc:107`, and mutant branches `mutant/lmr-layout-older-shape` and
  `mutant/lmr-layout-newer-fences`. R2's journal "Blocked on" puts "F2's newer half on the owner".
- R2's design review (`reviews/last-mile-reads-design.md`, Commit a9f59af6): F2 (rollback, the
  owner's choice) and N2 (residency has no cap of its own).

## What I checked myself

- Probe job 261209-050138-85a07e (level none, exit 0, at Detent:6d3fc4b0). `overlap.py` reads D1's
  Files cells and a snapshot of `campaign get <quest> files` for 18 quests (`inflight-sets.tsv`,
  `active.txt`). Results:
  1. The five sets are pairwise disjoint.
  2. Quests 1-3 are disjoint from every in-flight quest.
  3. Quest 4 overlaps last-mile-reads (`store_table.cc`, `disk_store.cc`, `tests/detent_local/**`),
     and quest 5 overlaps voter-read-freshness (`docs/USAGE.md`), both as sequenced.
  4. Files this review's findings add overlap last-mile-reads (`tests/detent_agent/**`) and
     voter-read-freshness (`src/detent_authority/service_runtime.cc`, `reference/configuration.md`).
  5. `api-unprefixed`'s set (`src/**`, `include/**`, `tests/**`, `docs/**`, `site/src/**`) overlaps
     all five sets.
- Rerun after refreshing the TSV: `campaign job submit --quest rc5-release-candidate --level none --
  python3 -I <home>/.scratch/detent/review-rc5-release-candidate-design/overlap.py
  docs/design/release-candidate.md <dir>/inflight-sets.tsv <dir>/active.txt`.
- Code and docs at main, journal:c0e0e75 and consensus:1c52e44, cited per finding.

## Answers to the lead's questions

1. **The split.** The sets are disjoint as claimed (probe 85a07e). Each quest lands alone: 1-3 add
   tests, workflows and templates, and quest 1's Q3 fix narrows which files are accepted, which is
   the owner's call. The order needs three changes:
   1. Quest 4 drops the agent-store rule, which R2 owns and has built (F1).
   2. Quest 4's authority message fix waits for voter-read-freshness, which holds
      `service_runtime.cc` (F3).
   3. The fixtures, the transcript and the A1-A3 legs run again at the commit to be tagged, after
      every release-cut quest has landed (F10).
   If the owner answers F7's questions with "land it before the tag", `api-unprefixed` serializes
   against all five quests (probe 85a07e).
2. **The freeze.** D3 covers the agent store's magics, the authority, history and relay magics, the
   session wire, the C ABI and the CLI. It omits configuration files, knob JSON, evaluation
   semantics, the agent-SDK protocols, two magics, the format stamp, the layouts wire body, required
   response headers and bodies, and status output, and it rules on neither the voter peer protocol
   nor the C++ API and bindings (F6). It freezes v1 sessions, the one-shot route, the route
   prefixes and `certificate_sha256`, which after-release quests delete (F7).
3. **D5.** Reader-before-writer plus two steps is sound for formats Detent owns. As written it is
   untested in the rollback direction and wrong for requests (F5), and it has no rule for pinned
   libraries (F4). On a skip rollback, by store kind:
   1. Agent store: refused once and refetched by R2's rule. No data is lost: `selected` goes and
      leased generations stay (`src/detent_local/disk_store.cc:479-490`). Applications serve
      fallbacks until the agent republishes (N11).
   2. Relay mirror: refused (`src/detent_relay/layout.cc:158`), and the relay stops
      (`mirror_service.cc:442-445`, `host.cc:232-235`). No data is lost, since it is a cache, but an
      operator must act, which D5's own reason rejects for the agent store (F2).
   3. Authority: the format stamp refuses any other stamp before the journal opens, names both
      formats and changes nothing (`service_runtime.cc:238-249`, `:949`;
      `test_format_refusal.cc:94-106`). Its message then tells the operator to start from an empty
      directory, which deletes the only copy (F3).
   4. Journal and consensus files: no refusal at all. Release 1's journal truncates bytes past its
      manifest frontier (`journal.h:333-337`), so `journal-append-one-barrier` rolled back onto
      release 1 loses acknowledged batches unless the stamp moves (F4).
   Release 1's refusal is therefore enough for the agent store only.
4. **A1-A3 evidence.** Hosted runners on a public repository and local qemu cost nothing, and
   nothing uses AWS. The Linux NFSv4 leg probably cannot express its condition on a knfsd export,
   its mutant cannot fail it on Linux, and no leg shows the foreign write succeeding first. Its
   expected failure is stated honestly, but a green result would not prove the refusal (F8). The VM
   legs run on another project's uncommitted VMs (F9). No leg runs at the tagged commit (F10).
5. **Owner questions.**
   1. Q1 is already answered by D203 (N8).
   2. Q2 is too narrow, and each option conflicts with D190, `namespace-s6-authority-delete` or
      `api-unprefixed`'s A2 (F7).
   3. Q3(a) is stricter than FreeBSD's rule, not a match for it (F8).
   4. Q4 is sound.
   5. Q5 is needed by D5, and its file set is short (N1).
   6. Q6 is the same decision as R2's F2 newer half (F1) and must list the quests it re-plans (F7).
   7. Q7's 0.x conflicts with a binding D5 (N7).
   Missing questions: one per after-release quest that changes a frozen surface (F7), the relay
   rule (F2), skip-upgrade support (N6) and the memory-lock cap (N4).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | D5's agent-store rule is built twice. R2 already refuses any other layout, older or newer, once and refetches. Quest 4's set (`store_table.cc`, `disk_store.cc`, `test_foreign_layout.cc`, `tests/detent_local/CMakeLists.txt`) and A4's mutant ("restores today's newer-layout fence") repeat that work, and D6 rejects the placement R2 has already taken. The owner is asked the same question twice: as R2's F2 newer half and as Q6. | Detent:a9cd77ef (`store_table.cc:272-274` there); `test_disk_store.cc:304` `other_layouts`; `mutant/lmr-layout-newer-fences`; R2's journal "Blocked on"; design lines 18-20, 29, 47, 91, 105-109, 129-130. | Owner: last-mile-reads. Drop the four paths from quest 4. A4's agent-store row cites R2's test and fails-without job. Quest 4's own fails-without is a mutant that changes a frozen byte (a fixture byte, an ABI offset or a route). Rewrite the Recommendation, D4's A4 row, D5's agent-store bullet and D6. Ask Q6 and R2's F2 newer half as one owner decision; if the owner keeps the fence, R2 reverts its newer half. |
| F2 | yes | defect | D5's authority and relay plan rests on a wrong inventory. D4 says nothing checks a newer authority format, yet the stamp already refuses any other format, names both and changes nothing; D5 never mentions it. `newer_format.sh` raises a magic's digit inside bytes that a SHA-256 or crc32c covers and that is checked first, so it tests corruption, not a newer format. The relay mirror is a cache, but it refuses a foreign table without naming the layout and stops the process; D5's reason for not fencing the agent store applies to it too. "Inside its file set widened by the lead" leaves a critical quest's scope open. | `service_runtime.cc:90,238-249,949`; `test_format_refusal.cc:94-106` (CI 48241557516); `history_format.cc:134-141,420`; `history_layout.cc:63`; journal:c0e0e75 `journal.h:313-316,328`; relay `layout.cc:154-158`, `include/detent_relay/layout.hh:16`, `mirror.cc:129-133`, `mirror_service.cc:442-445`, `host.cc:232-235`; design lines 91, 110-113. | Base the authority row on the stamp: the existing test, plus an assertion that the directory is byte-identical after each refusal. Decide the relay rule now: refuse once, drop the table and rebuild like the agent store, or state why it should stop. Name its files (`layout.cc`, `mirror.cc`, `mirror_service.cc`, `host.cc`, a relay test) in quest 4's set. Drop `newer_format.sh`, or make it rewrite the stamp and the relay table's layout field with valid digests. |
| F3 | yes | defect | Release 1 would freeze a refusal text that tells the operator to delete the cluster's only copy, and the documented stamp policy contradicts D5. On a skip rollback the message says "Detent keeps no compatibility, so start from an empty directory". `format-refusal.md` says to bump the stamp with any layout change and that nothing migrates. A release 2 that follows that rule refuses release 1's directories on upgrade, with the same advice. | `service_runtime.cc:87-89` (comment), `:94-97` (message); `docs/mechanisms/format-refusal.md:29-31,48-51`. | Name both formats and tell the operator to run a release that reads the found one; never suggest deleting. Rewrite `format-refusal.md`'s rule and the code comment to D5: release K accepts stamps F and F' and keeps writing F, and K+1 stamps F'. `test_format_refusal` asserts the new text, and the upgrading page matches it. `service_runtime.cc` is voter-read-freshness's, so quest 4 does this after it lands; add the three paths to quest 4's set. |
| F4 | yes | gap | D5 has no rule for formats a pinned library owns, and that leaves a lost-data path on rollback. Release 1's journal replays up to its manifest's frontier and truncates every byte past it. `journal-append-one-barrier` (after release, "no old-format reading") stops naming each batch in the manifest, so a release containing it, rolled back onto release 1, truncates acknowledged batches. Nothing ties a journal, consensus or strata pin bump to a stamp bump. | journal:c0e0e75 `include/journal/journal.h:307-337`; `.campaign/detent/quests/journal-append-one-barrier.md:10-12,29`; `format-refusal.md:48-51`; `service_runtime.cc:949`. | Extend D5 to pinned libraries. A pin bump that changes a stored byte or a recovery rule either follows the two steps or bumps `storage_format`, so release 1 refuses before the journal opens. Enforce it with F5's cross-version job: release 1's voter on the head's voter fixture recovers the same state or refuses by stamp, and a truncation fails the job. Re-plan `journal-append-one-barrier` under D5 (F7). |
| F5 | yes | gap | D5 is untested where it matters and incomplete in four places. (a) Nothing runs an older release on a newer release's bytes: the Limits concede it, and D3's fixtures prove only the forward direction. (b) For replicated commands, "learns to read" must mean "applies identically", or a rollback replays the log into a different state. (c) Under D5's order clients upgrade before servers, so requests run writer-before-reader against a parser that refuses unknown fields and versions. D3's "new servers answer the old requests" tests a pairing the order never makes; "old servers accept new requests" is untested. (d) Producers of knob JSON (`schema_version` exactly 1) have no place in the order. | Design lines 76, 95-97, 188-189; `src/detent_distribution_http/session_request.cc:40,211`; `src/detent/json_schema.cc:255`; `state_codec.cc:33,137,614`. | Add a cross-version job to A4 and to every later release's candidate: the previous tag's binaries on the head's fixtures, the head's binaries on the previous tag's, and the previous tag's request parsers on the head's requests. At release 1 it runs head against head, so release 2 inherits a working job. State (b), the request direction and the producers' place in D5. |
| F6 | yes | gap | D3 leaves out surfaces release 1 commits to. Unnamed: daemon configuration files, which refuse unknown fields; knob JSON `schema_version` 1, which the site calls Stable; evaluation semantics (the bucket is SHA-256 of name and hash value, modulo 100); the agent-SDK `change` word and `.lease` files; `DTSGOWN2` and `DTASEAL1`; the authority format stamp; the `/v2/history/layouts` body, which is the relay table's own format; the response headers and exact bodies clients require; `/v1/health` and `--status` output. There is no in-or-out ruling for the voter peer protocol, although the repository names mixed-version refusal a release gate, nor for the C++ API and the Python and Rust bindings that the site documents (reader-s7-s9 replaces the bindings after release). | `src/detent_cli/config.cc:153`; `service_options.cc:278`; `json_schema.cc:255`; site `operations/upgrading.md:15`; `src/detent/hashing.cc:7-21`; `docs/mechanisms/change-file.md`; `names.hh:45-60`; `ownership.cc:42`; `history_format.cc:299,333`; authority `service.cc:635`; `http_upstream.cc:174-177,247-256`; `namespace_session.cc:172-176,230-232`; relay `service.cc:297`; `docs/DEPENDENCY_UPGRADES.md:126`; `docs/RELEASE_PLAN.md:42`; site `reference/cpp-api.md`, `reference/bindings.md`; Detent:5e719722. | Add each surface to D3 with its proof (a fixture, the transcript, the golden cases in `bindings/tests/scenarios.json`, a configuration corpus), or rule it out of the contract in A5's docs. For the voter peer protocol, either add a mixed-version refusal check to F5's job or record an owner decision that drops that gate. |
| F7 | yes | gap | D3 freezes surfaces that after-release quests delete or rename, and the owner questions cover only one of them. v1 sessions and the one-shot `POST /v2/distribution` have no product client (clients require version 2), and `namespace-s6-authority-delete` deletes them. `api-unprefixed` drops the prefixes, the session `version` field and `X-Detent-Session-Version`, and requires the old paths to answer 404. `authority-spki-pins` removes `certificate_sha256` from configuration. `journal-append-one-barrier` changes recovery (F4). Q2's (a) needs s6 first (D190), and `api-unprefixed`'s set overlaps all five quests, so it serializes the release. Q2's (b) contradicts `api-unprefixed`'s A2 and D190. Q6 asks for approval of D5 without listing what it re-plans. | `namespace_session.cc:230-232`; authority `service.cc:741`; `quests/namespace-s6-authority-delete.md:8,12`; `quests/api-unprefixed.md:20-21`; `PLAN.md:461` (D190); `quests/authority-spki-pins.md:8,13`; `quests/journal-append-one-barrier.md:29`; probe 85a07e. | Ask one owner question per quest. Options: land it before the tag; re-plan it over two releases under D5; keep the surface frozen as is; or leave the surface out of the freeze and document it as unsupported. Q6 lists the quests it re-plans, and D1's order follows the answers. |
| F8 | yes | gap | The Linux NFSv4 ACL leg may be unable to show its target condition, and its mutant cannot fail it. On a knfsd loopback export the server stores NFSv4 ACLs as POSIX ACLs, whose mask shows a named user's write in the group bits, which the `0022` mode check already refuses. I could not run this. `acl-accept-all.patch` changes nothing on Linux, where the predicate already returns true. No leg first asserts that the foreign uid's write succeeds, so a leg can pass because the grant was never applied. Q3(a) refuses every file on an NFSv4 mount, trivial ACLs included, so it is stricter than FreeBSD's rule, not a match for it. | `include/detent/config_trust_internal.hh:43-59` (FreeBSD; Linux returns true), `:70-71` (`0022`), `:75-81`; design lines 44, 88, 172-176. | Serve the Linux leg from a native NFSv4-ACL server (the FreeBSD VM's ZFS export, NFSv4 on port 2049) and record the ACL as the client sees it. In every leg, first write as the foreign uid and assert the write succeeds while the mode shows no write. Give each leg its own mutant (on Linux, drop Q3's new check). Reword Q3(a), and offer (b) as the rule that matches FreeBSD. |
| F9 | yes | gap | The FreeBSD and NFS legs depend on another project's VMs. The only implementation of `DETENT_VM` is strata's `~/.scratch/vm-document-gate/vm.sh`. It has no `.purpose`, so the scratch sweep may remove it. Its Linux guest user is `strata`, its ports 18782 and 18784 are shared, and its provisioning lives in uncommitted scripts. Nobody can rerun A1-A3's VM legs from the repository. | `~/.scratch/vm-document-gate/` (no `.purpose`; `prov-freebsd.sh`, `build-freebsd.sh`); design lines 60-65. | Commit the driver and the provisioning under `tests/release/platform/vm/`, with Detent's own directory and ports, in quest 1's set. Alternatively, run the FreeBSD suite and the ACL and rc.d legs on hosted `vmactions/freebsd-vm` (root, no cost) and keep qemu for what hosted runners cannot do. |
| F10 | yes | gap | Nothing proves A1-A4 at the commit that gets tagged. Quest 1's legs run before R2 lands, and A2 and A3 run at their own heads. A8's gate, main CI, has `freebsd: false` and no ACL, install or service legs. The fixtures and the transcript are written at quest 4's head, but D3 says "written by the tagged tree", and release-cut quests that move the journal, consensus, strata and HTTP pins need not have landed by then. | `.github/workflows/ci.yml:17,25`; design lines 29-32, 74-76; `PLAN.md` release-scope rows (strata-close-flush-both-devices, journal-recovery-sync, journal-running-cut, journal-record-order, consensus-journal-pin, http-client-adoption, voter-read-freshness). | Add a candidate step to A8. At the exact commit to be tagged, rerun A1-A3's jobs and workflows, and regenerate the fixtures and the transcript and compare them semantically with the committed ones. The tag waits for all of it. |
| N1 | no | gap | Q5 is needed, because D5's upgrade order requires each component to name its release. Its set misses the three mains (`src/detent_agent/main.cc` builds both `detent` and `detent-agent`), `src/CMakeLists.txt` and a version source, since `project()` has no `VERSION`. A CLI test in `tests/detent_agent/` would collide with R2 (probe 85a07e). | `CMakeLists.txt:2`; `src/CMakeLists.txt:90,106,114-116,126`; agent `main.cc:370,388`; authority `main.cc:241`; relay `main.cc:74`. | Add those paths, and put the test under `tests/release/install/`. Report the version in `--status` and `/v1/health` too. Whether the SDK reports its release, which would be a new C ABI export, is the owner's call. |
| N2 | no | gap | Quest 5's set misses `site/src/content/docs/reference/configuration.md` (needed for D47 #26's statement and held by voter-read-freshness) and `site/src/content/docs/operations/services.md`. | Design line 158; `site/src/content/docs/operations/`. | Add both. `configuration.md` waits for voter-read-freshness, as `docs/USAGE.md` already does. |
| N3 | no | gap | A3's legs name managers, not daemons. The templates are four launchd plists (agent, authority, relay, prepare-runtime), three systemd units and three rc.d scripts. | `packaging/launchd/`, `packaging/systemd/`, `packaging/rc.d/`; design line 46. | List each daemon-and-manager leg and what it asserts. |
| N4 | no | gap | `LimitMEMLOCK=infinity` with no residency cap (R2's review N2) lets the agent wire every store file it maps, which is a host-memory decision for the owner. On macOS the launchd key probably changes nothing, since memlock is unlimited by default (R2's `docs/mechanisms/store-residency.md:45`). | Design lines 132-144; `reviews/last-mile-reads-design.md` N2. | Ask together with R2's N2. Options: keep infinity, cap it in the agent, or set a value in the template. |
| N5 | no | defect | A `static_assert` on `sizeof` equality forbids the extension that `detent_open_options` carries `size` for. | `include/detent/reader.h:15-22,24,32`; design line 77. | Assert each release-1 field's `offsetof` and that `sizeof` is at least release 1's. Also freeze `DETENT_MINIMUM_MAPPING_BYTES` and the rule that any status other than `DETENT_OK` is an error. |
| N6 | no | gap | Fixtures committed as git files lose their modes (git keeps 644 and 755 and no directory modes), while the store and the mirror refuse a group-writable directory. Voter directories hold random ids. "Every later build runs it" supports skip upgrades forever, which D5 never states. By R2's rule the agent refuses an older layout that the SDK must still read. | `agent_store.cc:205`; `mirror.cc:122`; design lines 74, 80-82. | Commit fixtures as archives and extract them with their modes. Compare authority and relay state semantically. State the skip-upgrade policy and keep fixtures for that window. Name which component opens each fixture and what it expects. |
| N7 | no | gap | Q7: under SemVer, major version 0 means anything may change, which contradicts a binding D5. The tap at Detent:323b971 installs a pre-release build outside the contract. | Design lines 183-184; quest A8 (D22). | The owner picks 1.0.0, or the docs state that 0.x carries D5. The install page says the tap is a pre-release. |
| N8 | no | nit | Q1 is already answered: D203 approves RC-5's A1-A4. | `PLAN.md:474` (D203); design lines 163-167. | The lead corrects the D193 row citing D203; drop Q1. |
| N9 | no | gap | D8 holds only for the two new workflows. `ci.yml` follows `cmake.yml@main` and actions pinned by tag, so main CI's evidence can move. | `ci.yml:17`. | Record each evidence run's id at the tagged commit (F10), or pin by SHA. |
| N10 | no | gap | A2's "here" runs on a developer host, which is not a clean machine, and the hosted install legs are Linux only. | Design line 45. | Add a hosted `macos-15` arm64 leg (no cost). |
| N11 | no | gap | D5 does not state the supported skew. Under its order the SDK upgrades first and must read the previous layout; R2's reader refuses any other layout, which is right for release 1 and must widen in release 2. On a skip rollback, applications serve fallbacks until the agent republishes or the SDK rolls back. | Design lines 95-118; `generation.cc:127-130`; `src/detent_reader/core.cc:89-106`. | State that the SDK and the agent stay within one release, that release K+1's SDK reads K's layout, and what a skip rollback does to availability, on the upgrading page. |
| N12 | no | gap | D3's CLI row says "the existing tests are the contract", but `test_agent_cli` covers only `detent` and `detent-agent`. The authority's and the relay's flags are exercised only by lifecycle scripts. | `tests/detent_agent/CMakeLists.txt:1-2`; `tests/detent_authority/CMakeLists.txt:120-133`. | Name which test freezes which binary's flags, and add the missing ones or rule them out. |

Blocking: yes or no. Kind: defect (wrong behavior), gap (unproven claim or missing test), nit. A
failing probe is blocking until root-caused to a finding whose fix has a fails-without test. A
finding that would remove or narrow user-visible behavior offers options, including keeping it,
and is never blocking.

## Not run

- No build, ctest, VM or hosted workflow. F8's knfsd behavior follows from how the kernel maps
  NFSv4 ACLs and is unverified; I did not use strata's VMs.
- No relay start against a foreign table. F2's relay path is from code (`mirror.cc:129-133`, then
  `mirror_service.cc:442-445`, then `host.cc:232-235`).
- No rerun of `test_format_refusal`, which CI 48241557516 covers.
- No run of F4's truncation. It follows from `journal.h:307-337` at the pin and the quest's text,
  and `journal-append-one-barrier` has no code yet.
- R2's code beyond `store_table.cc:268-274` and its test names at Detent:a9cd77ef and
  Detent:e372732b.
- Detent's suite on hosted FreeBSD, and whether hosted macOS runners allow
  `launchctl bootstrap system`.

## Notes

- I ran as a subagent of the lead, not as a session titled `detent · reviewer rc5-release-candidate
  design`.
- The probe's scripts stay under `.scratch/detent/review-rc5-release-candidate-design/` for a rerun
  on the revised design.

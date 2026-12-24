# rc5-release-candidate review: correctness

Commit: d232bf65
Verdict: CHANGES
Date: 2026-12-24

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

The quest's own code is right. D266's comparator maps a /result digest through the hash of the same
run's /transactions body. A wrong, swapped or stale digest still fails, nothing else is loosened,
and comparators_check.sh kills result_digest_literal.patch (my probe). The candidate does not
qualify. Release-platforms' FreeBSD suite fails 4 of 269 tests at d232bf65, so A1 is unmet, although
`campaign status` reads it met (F1). USAGE.md, A7's artifact, documents a managed.json that the agent
refuses and a PATH fallback that the code does not have (F2, F3). D3's freeze names DTAIMG03 and
DTACMD01, which the candidate no longer writes (F4). The four FreeBSD failures, the tag-time RPM
upload and the image-less voter fixture all come from main. They are hunt rows, and they hold the tag
through F1, not this branch's landing.

## Evidence I relied on

- Contributor jobs at d232bf65. I read each log whole.
  - 261224-065850-a44b2f (suite): 268 of 269 passed and 1 was skipped (77, test_local_trusted_paths).
  - 261224-065852-db8415 (D9 `cross_version.sh`, PREV=HEAD): every case PASS. Case 0 covers every
    exchange and all 6 state sections. Storage stamps are 2 and 2.
  - 261224-065908-f1ee73 (D266 fails-without): exit 1. Both new `sets` cases fail at the mutant.
  - 261224-065900-6b0115 (clean_install): the prefix lists match, and every binary prints
    `1.0.0 (d232bf65…)`.
  - 261224-065903-8ea836 (pins).
  - 261224-065906-33d53e (A2 fails-without at Detent:9a55f4a5): exit 1, for the right reason.
- GitHub runs at d232bf65: the completed jobs' logs, read and saved under the probe directory's
  `logs/`.
  - CI push 51589602015 and dispatch 51589638918:
    - asan-ubsan 269/269 and tsan 267/267.
    - arm64-gcc, x86_64-clang and x86_64-gcc 269/269.
    - macos-x86_64 (push) 270, bindings-ubuntu 6/6 and read-counters 3/3.
    - pin-check, source-checks, benchmarks and plan.
  - release-platforms 51589642914: freebsd-acl-ufs, freebsd-acl-zfs and linux-nfs4 PASS (each
    refuses the foreign ACL). **freebsd-suite fails** (F1).
  - release-install 51589647423: linux-arm64, linux-x86_64 and freebsd, with 0 FAIL lines.
  - release-services 51589651721: Build ubuntu and macos-26, the systemd agent, authority and relay
    legs, and the rc.d agent, authority and relay legs. 0 FAIL lines, and every binary prints
    `1.0.0 (d232bf65…)`.
  - rpm 51589659615 (publish=false, tag v1.0.0), with 0 FAIL lines:
    - Pins, and Build RPM, which gives `detent-1.0.0-1.{x86_64,aarch64}.rpm`.
    - Agent default source, Founding and Producer command.
    - Install: x86_64 alma-10; aarch64 tumbleweed, leap-15, rocky-9 and azure-linux-3.
- A1's landed fails-without jobs 261215-012408-347f2c and 261215-012410-6c69c2 still apply. The
  trust code and `test_config_acl_policy.cc` have not changed since Detent:978513c7. The platform
  scripts changed only `grep -q` and dropped the daemon_stop exclusion.

## What I checked myself

Scripts are in `.scratch/detent/review-rc5-release-candidate-correctness/`. Rerun each on a fix.

1. **261224-071143-c16a2a** (none, no `--quest`; `comparator_probe.sh` with `adversarial_sets.py`).
   - comparators_check.sh gives 11 PASS lines and exits 0.
   - Eight adversarial sets: committed, fresh identities, wrong digest, swapped digests, digest looked
     up by (generation, sequence), zero, uppercase and changed body. The fresh-identity set passes,
     and the six bad sets fail, each naming the exchange.
   - At result_digest_literal.patch: exit 1, with both `sets` FAIL lines, and every fresh-identity
     digest fails.
   - Since rc5-freeze (Detent:4fb67e1f), compare_fixtures.py changed only by `learn_digest`, and
     VOLATILE is unchanged, so nothing else is loosened (D152).
2. **261224-072914-509dcc** (none; `freeze_facts.sh`).
   - The magic strings in src/ and include/ against D3's list (F4).
   - The contents of voter.tar: no DTAIMG (F10).
   - The 9 /transactions body hashes appear only in /result requests (transcript rows 27-29), so the
     digest map rewrites nothing else.
3. **261224-072329-4728a7** (light; `usage_managed_probe.sh`). USAGE.md's managed.json example exits 1
   with `managed configuration: unknown field "group"`. The same file with only loader fields starts
   (F2). On the fix, the example must start.
4. **261224-072701-f6e0a7** (light; `tests/release/services/unmanaged.sh` at the candidate). D4's "A3
   `unmanaged.sh` here" leg gives 31 PASS lines, 0 FAIL lines, and every binary prints
   `1.0.0 (d232bf65…)` (N3).
5. `transcript_shape.py`. The transcripts at 4fb67e1f and d232bf65 differ only by /result's `digest`
   and its two new rows (D256, D257). The routes are unchanged. The fixture, configuration and CLI
   diffs since rc5-freeze only add. The reader ABI files are unchanged.
6. Reads.
   - `CMakeLists.txt:3` gives 1.0.0.
   - Publishing is gated to a tag push or publish=true (bottles.yml:60, rpm.yml:56).
   - The formula is head-only and its url is injected. `.git_archival.txt` export-subst gives the tag
     archive its commit.
   - USAGE.md:112 matches the founded default (main.cc:267).
   - PRODUCTION_CONTRACT.md holds: voters are odd and at least 3 (service_options.cc:264-266),
     results 256, SOVERSION 1, and 976/988 ms.
   - USAGE.md's defaults match config-effective.txt:556-585.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | gap | this branch (the A1 claim; the failing tests are F5-F8, from main) | A1 reads met: `campaign status`, and the journal at 285ed1b4:54 cites `ci:freebsd-suite`. But the FreeBSD suite fails 4 of 269 at d232bf65: test_set, test_agent_default_source, test_authority_init_fence and test_ctest_mutant. D4 requires "a FreeBSD suite run on the integrated head" (release-candidate.md:207). No release-platforms run has passed since 49656462647 at Detent:4ad28bf1 (2026-12-15); 49689732949, 49706687884 and 49962253830 (rc5-freeze's head) all failed. | run 51589642914, job 159451565986 (`logs/freebsd-suite.clean.txt:2105-2114`) | Fix F5-F8: hunts, or widen this set. Then D10 restarts at the fixed candidate, with release-platforms green. | a criterion is met on the candidate's own runs | |
| F2 | yes | defect | this branch (A7's pass, quests/rc5-release-candidate.md:19,22; the lines predate it) | USAGE.md:170-181 lists `group`, `epoch` and `principal` (:175-177) among managed.json's "required fields". The strict loader refuses all three (configuration.cc:66-89; principal and epoch left it in Detent:db87768a and Detent:c0cd4c4e). :184's claim that principal and epoch bind sessions is stale too. `namespaces` is optional and defaults to all (config-effective.txt:559). | probe 261224-072329-4728a7 | Show the corpus's minimal managed.json (cluster, token, ca), with namespaces as optional. Drop :184's principal and epoch sentence. Rerun the probe. | docs state what the code does (A7) | |
| F3 | yes | defect | this branch (A7's pass; the line is Detent:4f49f4b8) | USAGE.md:160: the reader "finds it on `PATH` when invoked by name". D261 and main.cc:539-541 start only the detent-agent beside the executable, "never found through argv[0] or PATH". test_release_operator's path-no-sibling case pins this (passed in 261224-065850-a44b2f). | main.cc:539-541; PLAN.md D261 | Say that `detent get` starts the detent-agent installed beside it. | docs state what the code does (A7) | |
| F4 | yes | defect | this branch (D3 is this branch's, 91ab11c0) | D3's authority row (release-candidate.md:187) freezes DTAIMG03 and DTACMD01. The candidate writes and reads only DTAIMG04 (state_image.cc:36,176; Detent:c5cb3fa7 refuses DTAIMG03) and DTACMD02 (state_codec.cc:114,142; D257). No Decisions row names the image change: D262 says "No wire member changes" (PLAN.md:533). | probe 261224-072914-509dcc: "in the code, not in D3: DTACMD02 DTAIMG04" | Make D3 name DTAIMG04 and DTACMD02. The lead adds the image to D262, or gives it a row of its own. | the freeze record names what release 1 writes | |
| F5 | no | defect | main (Detent:5dcee0be) | On FreeBSD, the remedy printed by `detent set --system` is `sudo -u _detent …`, because main.cc:172-176 picks `_detent` on every host but Linux. FreeBSD's services run as `detent` (packaging/rc.d/detent_agent:12, detent_authority:11, detent_relay:11), and config.cc:14-18 picks `detent` on every host but Apple, so the command names an account FreeBSD lacks. test_set.py:259 fails on it. | job 159451565986 (`freebsd-suite.clean.txt:1540`) | Use one constant, `_detent` only on Apple, as config.cc does. | one system account per platform | |
| F6 | no | defect | main (Detent:355dc03d) | test_agent_default_source.sh:44-50 calls GNU `stat -c` on every host but Darwin. FreeBSD's stat refuses it ("illegal option -- c"), which fails "neither named" and "D4, S absent". This is in the test only. Its `find -printf` snapshot (:50) has the same GNU-only shape and should be checked for a vacuous PASS. | job 159451565986 (`freebsd-suite.clean.txt:1390-1397`) | Pick the stat form by testing the flag, not by `uname`. | tests run on every supported platform | |
| F7 | no | defect | main (Detent:51f34ab5, Detent:6c0f1717) | test_init_fence.cc:30-55 injects EFBIG with RLIMIT_FSIZE 64 and 100, but leaves `storage_backend` at `auto` (service.hh:45). On FreeBSD that backend appends through the AIO daemons, which the limit never binds (test_daemon_stop.sh:116,134 runs `fallback` for this reason), so the service starts under both limits. The defect is in the test; storage is unaffected. | job 159451565986 (`freebsd-suite.clean.txt:1455-1459`); test_daemon_stop.sh:116 | Set `o.storage_backend = "fallback"` in options(). | fault injection reaches every backend | |
| F8 | no | defect | main (first seen at rc5-freeze's head, Detent:b4cca6fc) | ctest_mutant_check.sh:64's "survived" case fails on FreeBSD: t_runs "kills" the harmless patch. Run 49962253830 fails the same way. The root cause is not proven. The cases share one build directory (`CTEST_MUTANT_BUILD=$root/build`) after the killing build, under the default generator, so a missed rebuild under whole-second mtimes would keep RESULT 1. The file is in this quest's set. | job 159451565986 (`freebsd-suite.clean.txt:1358-1365`); job 154000117236 | Give each case its own build directory, then confirm on FreeBSD. | the mutant harness's verdicts are platform-independent | |
| F9 | no | defect | main (Detent:3fbc9450) | On the tag push, rpm.yml:298 runs `gh release upload "${TAG}"`, which needs an existing release. Only build-bottle's softprops step creates one (action.yml:81-86), on a macOS cell. The upload job needs only Linux jobs (rpm.yml:273). At 13:35Z the bottles' macOS cells were still queued, so a tag pushed during this starvation likely uploads before any release exists and fails, leaving the release without RPMs until a rerun. I argued this from the code and from today's timings; I did not run it. | rpm.yml:273,298; action.yml:83; runs 51589655701 and 51589659615 | Before uploading, create the release if it is missing (`gh release view \|\| gh release create --verify-tag`), or the owner creates it with the tag. | the tag publishes every asset | |
| F10 | no | gap | main (rc5-freeze's fixture, re-recorded at Detent:1e371ebe) | voter.tar holds no authority image, so D3's cross-version check ("a fixture voter directory", release-candidate.md:187) never reads DTAIMG04. After the tag, release 2's D9 inherits this fixture as PREV's. | probe 261224-072914-509dcc: "an image (DTAIMG) inside: 0" | Before the tag, record a voter fixture that has checkpointed past an image, or add a D9 case in which PREV writes one. | every frozen format has a cross-version check | |
| F11 | no | defect | main (Detent:672b1b05) | site installation.md:32 says that the RPM installs "/etc/detent with the agent's configuration". It ships only the authority's and the relay's samples (packaging/rpm/cpack.cmake:25-26,52-55). | rpm job 159464388996: "PASS configuration files: /etc/detent/detent-authority.json.sample /etc/detent/detent-relay.json.sample" | Drop "the agent's configuration". | docs state what the package installs | |
| F12 | no | nit | main | The same stale facts sit outside this set. README.md:326 has F3's PATH sentence. docs/mechanisms/authority-capacity-raise.md:7 and docs/ONLINE_CAPACITY_ARCHITECTURE.md:13 name DTAIMG03. | the file:lines | Fix them with F3 and F4. | docs state what the code does | |
| N1 | no | nit | this branch (D266 is the lead's text) | D266 (PLAN.md:537) says the digest is that of the body "at that generation and sequence". The code maps per exchange (Ruling 14), and it must: a lookup by (generation, sequence) misjudges "result 1, another request's digest". | probe 261224-071143-c16a2a, the by-sequence case | Say instead "the body of the exchange whose recorded digest it is". | the decision states the mechanism | |
| N2 | no | nit | main (A7's file) | USAGE.md:212 says "a member answers a version 2 Open or Next", but sessions have one version and carry no version member (D204). site guides/managed-delivery.md:159 says the same. | the file:lines | Say "an Open or Next". | docs state what the code does | |
| N3 | no | gap | this branch | A3's candidate row (journal at 285ed1b4:56) omits D4's "`unmanaged.sh` here" leg (release-candidate.md:129). | 261224-072701-f6e0a7 passes it at d232bf65 | Cite that job in A3's row. | a criterion is met on the candidate's own runs | |
| N4 | no | gap | this branch | A6 has no Decisions row (the journal at 285ed1b4:59 says "not written yet", and PLAN.md has no keep-local row), yet status reads A6 met. The row is the lead's. | PLAN.md; status at 13:37Z | The lead writes the keep-local row for EXTRACTION_CHECKLIST's items 1-3. | a decision criterion has its row | |
| N5 | no | nit | main | Nobody reran the tap dry run at the candidate: bottles 51589655701's "Tap push dry run" was skipped. The last one, run 49933203855 at Detent:14c8f986 (2026-12-16), passed with "HOMEBREW_TAP_TOKEN expires: never". | job 153902104847 | Dispatch tap_dry_run=true at the candidate (the lead's step). | the tag publishes every asset | |
| N6 | no | nit | main | bindings/rust/Cargo.toml:3 gives version 0.1.0 under release 1.0.0. Nothing publishes the crate. | the file:line | Set 1.0.0, or call the crate unversioned. | one release version | |

Tool, for the lead to send to campaign-v3: at 13:37:17Z, `campaign status rc5-release-candidate` read
A1 met. Its CI line listed only the running workflows and omitted Release platforms, whose
freebsd-suite had concluded failure at 13:27:44Z. It also reads A6 met from a row that says "not
written yet".

## Not run

- These were still queued or unstarted at 13:35Z, with macOS starved:
  - CI dispatch 51589638918: macos-arm64, macos-x86_64 (in progress), bindings-macos-15,
    source-checks, pin-check and linux-benchmarks.
  - CI push 51589602015: macos-arm64 and bindings-macos-15.
  - release-install: install-macos-arm64.
  - release-services: Build (macos-15), and the 8 launchd legs, which are not created until it ends.
  - bottles 51589655701: all three cells. Intel was in progress.
  - rpm: State door, Package e2e, 12 Install cells and its release job.
  - Headers and ci / freebsd-x86_64 are skipped on both CI runs. FreeBSD runs only in
    release-platforms.
- No FreeBSD probe of my own: driving the hosted VM would need a pushed branch. F7's cause is read
  from the code and test_daemon_stop.sh. F8's cause is a hypothesis.
- The tag push itself, and the tap dry run at the candidate. F9 is argued, not run.

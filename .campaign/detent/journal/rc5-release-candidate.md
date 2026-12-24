# rc5-release-candidate: journal

State: blocked on lead: release-services 51617583487's Build (macos-15) found no runner after 2 reruns; the rest of D10 passed at the candidate Detent:9fa19485
Quest: .campaign/detent/quests/rc5-release-candidate.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 4 (D267): the correctness review (CHANGES at d232bf65, Detent:0ccebc87) split; this quest keeps
F1 (A1 reruns once the FreeBSD suite is green), F2, F3, F4, F8, F10 and lands after
release-blockers-main (F5-F7, F9, F11, F12). Fixes at Detent:782ff85d and Detent:273403af (an image named by all its bytes, not its 64-byte header):

| Finding | Fix | Test |
|---|---|---|
| F2 | docs/USAGE.md's managed.json example is the corpus minimal (cluster, token, ca); `namespaces` optional, default every granted one (configuration.cc:101-114); the principal/epoch sentence dropped | docs check: the example as written starts detent-agent (no refusal in 15 s) |
| F3 | USAGE.md:160: `detent get` and `detent set` start only the sibling detent-agent, never argv[0] or PATH (D261, main.cc:539-541) | docs check greps the sentence and the absence of the PATH claim |
| F4 | D3's authority row names `DTAIMG04` (D262, D267) and `DTACMD02` (D257) | docs check: D3's magics hold every `"DT......"` in src/ and include/ |
| F8 | ctest_mutant_check.sh: each case its own build directory (`build-N`) | release-platforms freebsd-suite dispatched on the branch: 51599817870 (test_ctest_mutant must pass) |
| F10 | D9 case 3b, `image_roundtrip.sh`: PREV's voter at `consensus_limits.log_entries` 64 applies 40 transactions (`transcript.py churn`) until an image (`DTAIMG..`) is in its directory; HEAD recovers it, writes 40 more and its own image; PREV recovers that. Each `/read` compared (`transcript.py reads`). A missing image fails the wait | mutant `mutants/image_magic_refused.patch` (HEAD's decoder wants DTAIMG05): D9 must fail at it |
| N2 | USAGE.md:212 "an Open or Next" (no version 2) | read |

Class for F2/F3 ("the docs state what the code does at the candidate"), sites checked in docs/USAGE.md
and docs/PRODUCTION_CONTRACT.md: USAGE.md:100-112 (`--managed managed.json`, founded default; matches
main.cc), :124-133 (`detent-agent.json` keys `managed_path`, `generation_dir`), :160 (F3, fixed),
:168-184 (F2, fixed; `address`/`port`/`hostname` defaults and IP-literal rule match
configuration.cc:119-121), :194 (`managed_path`, `generation_dir`), :196 (auto-start; `--system`),
:198 (managed bounds and fields: match configuration.cc:66-89 and config-effective.txt:559-585),
:212 (N2, fixed), :226-245 (reader image bytes: reader settings, not the authority image tag);
PRODUCTION_CONTRACT.md: no managed.json key, agent lookup or image/command tag claim (:47 and :69
are the reader's 500,000-key image size, not DTAIMG). Outside the set (release-blockers-main's F12 or
the lead's): README.md:326 (PATH), docs/mechanisms/authority-capacity-raise.md:7 and
docs/ONLINE_CAPACITY_ARCHITECTURE.md:13 (DTAIMG03), site guides/managed-delivery.md:159 (N2's
"version 2").

## Next

1. Candidate: Detent:9fa19485 (code Detent:4cd68c07 = rc5 round 4 + main at Detent:92363f66; the
   later commits are journal only). D10 there: verify jobs and D9 passed; ci 51617560753 (attempt 3),
   release-platforms 51617566745, release-install 51617575905, bottles 51617588255 (attempt 2) and rpm
   51617592765 passed. release-services 51617583487: every Linux, FreeBSD and macOS-26 build passed;
   Build (macos-15) cancelled with no runner in attempts 1-3 (2 reruns spent), attempt 3's macOS
   launchd legs queued at 19:05Z. The lead reruns it when macOS runners return (`gh run rerun
   51617583487 --failed`), then `ci:systemd`/launchd rows read green.
2. The lead: `campaign accept rc5-release-candidate correctness --confirm` with the table below;
   hunt.md rows for F5-F11 (Introduced main); the tap dry run (`tap_dry_run=true`) and A6's row.
3. The owner: A8, the v1.0.0 tag (never here).

F8 confirmed on FreeBSD before the merge: release-platforms 51599817870 at Detent:782ff85d,
freebsd-suite job 159485564861: `test_ctest_mutant ... Passed 2.87 sec`; failing 3 of 269 were
test_agent_default_source, test_authority_init_fence and test_set (F5-F7, fixed on main). Without the
fix: run 51599457017, job 159484336602 (release-blockers-main) failed test_ctest_mutant.

## Blocked on

The lead: release-services 51617583487's macOS-15 legs (no runner after two reruns), above.

## Messages

- msg-1 (lead, split written; this quest waits on rc5-freeze and rc5-docs; HOMEBREW_TAP_TOKEN an
  owner action): read; superseded by msg-2 (everything landed, the secret is on Kronuz/Detent).
- msg-2 (lead, this round): main merged (Detent:afa7878a), docs fixes at Detent:7fa7d913, the
  candidate step submitted and dispatched there.
- msg-1527 (mine to the lead): answered by D266; the fix is Detent:d232bf65 (above).
- msg-3 (lead: msg-1527 answered by D266; fix compare_fixtures.py, merge main, restart D10): done at
  Detent:d232bf65 (main merged at Detent:285377aa; D10 attempt 2 there). Attempt 2 is superseded by
  D267: its six runs cancelled (Ruling 18); D10 restarts after release-blockers-main lands.

## Evidence

D10 attempt 3 at the candidate Detent:9fa19485 (code as Detent:4cd68c07, main merged; attempts 1-2 at
Detent:7fa7d913 and Detent:d232bf65 superseded, Rulings 18 and D267). Dispatches at 9fa19485:
ci.yml 51617560753 (push run 51617525603 kept beside it), release-platforms.yml 51617566745 (suite=true),
release-install.yml 51617575905 (push duplicate 51617524909 cancelled), release-services.yml
51617583487, bottles.yml publish=false tag=v1.0.0 ref=9fa19485 51617588255, rpm.yml publish=false
tag=v1.0.0 51617592765. release-platforms 51617566745 passed (freebsd-suite green: F1, F8),
release-install 51617575905 passed; release-services' Build (macos-26) job 159545094429 cancelled with
no runner after 42 min queued, Build (macos-15) too (rerun 1 of 2 once the run ends); rpm 51617592765
passed. ci 51617560753: `ci / macos-x86_64` job 159551537743 failed test_authority_restart_wake
(test_restart_wake.cc:560, "default round 0 published 143 ms of storage for 198 ms of syncs in its
stop": 5 ms past its 50 ms tolerance on the hosted Intel runner). Not this branch's: the test and the
code it drives are main's, unchanged here (the diff from main is docs and tests/release); it passed
in d232bf65's CI. A timing flake for the lead: rerun once when the run ends. The push CI 51617525603
at 9fa19485 was cancelled (macOS legs), so the dispatch is the cited run.
Attempt 1 ended 17:30Z: bottles' three Bottle cells passed, its macOS merge job cancelled (no runner);
release-services' Build (macos-15, macos-26) cancelled with no runner, so its launchd legs failed
downloading binaries never built; ci's macos-arm64 and bindings-macos-15 cancelled (no runner).
Rerun 1 of 2 (`gh run rerun --failed`) of 51617560753, 51617583487 and 51617588255 at 17:31Z.
Attempt 2: bottles 51617588255 passed (merge job green); ci's macos-x86_64 passed (the restart_wake
miss was a flake) and macos-arm64 passed, bindings-macos-15 cancelled again (no runner): rerun 2 of 2
at 18:05Z; attempt 3 passed: ci 51617560753 green. release-services attempt 2: Build (macos-26),
ubuntu, rc.d (FreeBSD 14), the three systemd legs and launchd authority and relay (macos-26) passed;
Build (macos-15) cancelled again (no runner), so its launchd legs failed on the missing binaries, and
launchd agent and prepare-runtime (macos-26) cancelled (no runner). Rerun 2 of 2 at ~18:35Z; past it,
the leg is the lead's.

Local results at 9fa19485: suite 245507 passed 269/269; clean_install d80d5c and pins d6c560 passed;
D9 7b5fee passed, 0 FAIL lines (case 0: the regenerated set equals release-1; image case: PREV's and
HEAD's DTAIMG04 images each recovered by the other); comparators 7e706c passed; F10 fails-without
9a0a89 failed as it must ("bin-head's authority recovers its image: foreign application image");
docs check at d232bf65 502a0a failed all 5 checks (the example exits 1, refused).

Findings' confirming jobs (for `campaign accept rc5-release-candidate correctness --confirm`):

| Finding | Passes at the candidate | Fails without the fix |
|---|---|---|
| F1 | suite 261224-094312-245507; `ci:freebsd-suite` in 51617566745 | FreeBSD suite 4 of 269 at d232bf65 (run 51589642914) |
| F2, F3, F4 | docs check 261224-081816-f8911a (reused: same docs and script at the candidate) | docs check at d232bf65 261224-094353-502a0a (must FAIL) |
| F8 | `ci:freebsd-suite` in 51617566745; before the merge 51599817870 job 159485564861 (Passed) | 51599457017 job 159484336602 (release-blockers-main, no fix: failed) |
| F10 | D9 261224-094318-7b5fee (case 3b) | D9 at image_magic_refused.patch 261224-081809-9a0a89 (fails-without) |

| Criterion | Evidence |
|---|---|
| A1 | Landed: rc5-platforms (Detent:978513c7; run 49514602202, job 261215-020509-65ca3e; fails-without 261215-012408-347f2c, 261215-012410-6c69c2). Candidate: suite 261224-094312-245507 (rc5-freeze's gate command; this quest has no gate check), `ci:freebsd-acl-zfs`, `ci:freebsd-acl-ufs`, `ci:linux-nfs4`, `ci:freebsd-suite`, `ci:linux-asan-ubsan`, `ci:linux-tsan` |
| A2 | Candidate: clean_install 261224-094314-d80d5c, pins 261224-094316-d6c560, fails-without 261224-065906-33d53e (failed as it must: FAIL full, agent, sdk prefixes) at mutant/rc5-release-candidate-F5 (Detent:9a55f4a5, the candidate without `detent_install_no_dependency()`, as mutant/rc5-install-F5), `ci:install-linux-x86_64`, `ci:install-linux-arm64`, `ci:install-macos-arm64`, `ci:install-freebsd` |
| A3 | Landed: rc5-services (Detent:0d9e1b24), packaging-first-run, cli-set. Candidate: `ci:Build (ubuntu-24.04)`, `ci:Build (macos-15)`, `ci:Build (macos-26)`, `ci:rc.d (FreeBSD 14)`, `ci:systemd` (release-services), `ci:Bottle (` (bottles, three legs), `ci:Pins`, `ci:Build RPM`, `ci:State door`, `ci:Founding`, `ci:Package e2e`, `ci:Producer command`, `ci:Agent default source`, `ci:Install (` (rpm) |
| A4 | Candidate: D9 `cross_version.sh` PREV=HEAD=9fa19485, --inputs cmake/dependencies.json, 261224-094318-7b5fee (D10 steps 2-3: case 0 regenerates and compares the fixtures); comparator self-test 261224-081802-7e706c; F10 fails-without 261224-081809-9a0a89; D266 fails-without 261224-065908-f1ee73 (MUTANT KILLED at result_digest_literal.patch). Landed: rc5-freeze (Detent:4fb67e1f; D9 261217-065835-70bc52), rc5-operator-values (Detent:39ef3502) |
| A5 | [artifact] `docs/PRODUCTION_CONTRACT.md` (rc5-docs, Detent:60dcabfb; Detent:8c119ae9) |
| A6 | [decision] the lead's Decisions row in `.campaign/detent/PLAN.md` (D1 lead row): not written yet; no keep-local row for `docs/EXTRACTION_CHECKLIST.md` items 1-3 found in PLAN.md |
| A7 | [artifact] `docs/USAGE.md`: "take the founded credential as their source" (line 112, Detent:7fa7d913) and `site/src/content/docs/reference/limits.md` (rc5-docs, Detent:60dcabfb); `docs/dev/docs-e2e.md` (Detent:7fa7d913) |
| A8 | [decision] the owner's `v1.0.0` tag, recorded by the lead after D10 passes; never tagged here |

Design-round probes (no `--for`): 261209-053034-0c0cb0 (knfsd NFSv4 ACL probe), 261209-054057-85300e
(overlap check); details in git history (Detent:a2bb6fbe).

## Rulings I made

1. Release legs that need root on Linux and macOS run on GitHub-hosted runners; FreeBSD legs run on
   hosted `vmactions/freebsd-vm`; local qemu only for what hosted cannot do, from a committed driver
   (D2).
2. The relay mirror follows the agent store's rule: a foreign table layout is refused once and
   rebuilt (D5). It is a cache.
3. The service templates raise the memory-lock limit for R2's residency (D7); the cap is the owner's
   (Q7).
4. The "legacy consumer" install profile is dropped: the legacy formats are removed from source.
5. Fixtures keep PREV only (D208 confirmed).
6. Session title: this contributor runs as a subagent of the lead, not its own titled session.
7. The RPM builds on `rockylinux:8` with OpenSSL 3, lz4 and zstd static from pinned sources (the EL8
   floor, as EternalTerminal's `deploy_linux_rpm.yml` at MisterTea/EternalTerminal 2a775e591);
   the cost is a Detent patch release per OpenSSL advisory. Alternative: EL9 floor (D11).
8. Packaging needs no CMake file: the RPM build passes `CMAKE_PROJECT_INCLUDE=packaging/rpm/cpack.cmake`,
   keeping `rc5-services` disjoint from `rc5-install`. `docs/SERVICES.md` moves to `rc5-docs`.
9. The commit reaches tarball builds through `.git_archival.txt` (`export-subst`), so the formula
   and any archive build name their commit (D12).
10. The library compatibility quests are named `journal-compat` and `consensus-compat`, one per
    repository as Xapiand's compat-rules contract says; `compatibility.md` is not yet written on
    `quest/xapiand/compat-rules`, so D1 cites its audit rows F2, F6, F7 for the mechanisms.
11. `agent-residency-cap` as its own quest after last-mile-reads (or a criterion of R2: lead's call).
12. D10 step 2 is D9's case 0 at release 1: `cross_version.sh` with PREV = HEAD = the candidate runs
    the candidate's `make_fixtures.sh` into a fresh set and `compare_fixtures.py sets` against the
    committed `release-1/` (transcript and state, ids mapped). One job proves steps 2 and 3; its
    case-0 lines are step 2's result. A second build of the same commit would add nothing.
13. The push of the merge starts push-triggered runs of some of the six workflows at the candidate;
    the dispatches are the cited evidence. bottles, rpm and release-services share a per-ref
    concurrency group, so a dispatch cancels their push run. The push duplicates of
    release-platforms and release-install (FreeBSD VMs, macOS runners) are cancelled to keep the
    macOS queue short; ci.yml keeps its push run beside the dispatch.
14. D266's mapping is learned per /transactions exchange (recorded hash to replayed hash), not
    looked up by generation and sequence: "result 1, another request's digest" carries transaction
    6's digest at sequence 1, which a lookup by sequence would misread.
15. The A2 mutant at the candidate is a local branch (mutant/rc5-release-candidate-F5), not pushed:
    a mutant/** push starts release-platforms and release-install on scarce macOS runners.
16. F10 is a D9 case (`image_roundtrip.sh`), not a re-recorded fixture: the corpus commits under 32
    entries, below any checkpoint (`consensus_limits.log_entries` floors at 64, a checkpoint at half),
    and 40 unrecorded transactions in make_fixtures.sh would rewrite every committed fixture and move
    the writer's generation that check_fixtures.sh's publish fences. The case runs PREV's script at
    every release, PREV's image to HEAD and HEAD's back.
17. F8's cause (a make comparing whole-second mtimes keeps the killing case's objects; the suite ran
    all six cases in 1.23 s on FreeBSD) is a hypothesis; the FreeBSD run decides. tests/ctest_mutant.sh
    shares one default build directory across runs too, outside this set: reported to the lead.
18. D10 attempt 2's dispatches at d232bf65 (51589638918, 51589647423, 51589651721, 51589655701,
    51589659615) and the push CI 51589602015 were cancelled: superseded, the candidate moves.

# rc5-release-candidate: journal

State: blocked on lead: split ready (docs/design/release-candidate.md D1 final; the lead writes the five quests and opens the before-tag ones)
Quest: .campaign/detent/quests/rc5-release-candidate.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Final design revision: the owner's answers D204-D210 folded in (text only, no new review), D1
rewritten as the final split. Round done: split ready.

## Next

1. Lead: write the five quest files from D1 (ids, file sets, criteria, evidence, order), open
   `journal-compat`, `consensus-compat` and `agent-residency-cap`, amend `detent-on-drivers` to two
   steps, and set the `after=` edges D1's Order lists.

## Blocked on

The lead: the split (D1). Owner action before the tag (D10 step 4): add `HOMEBREW_TAP_TOKEN` to
Kronuz/Detent (absent; Xapiand has it).

## Owner answers folded in (this round)

| Row | Where |
|---|---|
| D204 nothing unstable; s6 and api-unprefixed before the freeze | D3 (no "Not frozen" list; routes unprefixed, no v1 sessions), D1 before-tag table and Order |
| D205 `--version`, `detent_version`, C++ version API | D12; built by `rc5-install` (D1) |
| D206 brew bottles (tap), portable RPM, tap moves to tag | D11, D10 steps 1 and 4 and the tag push; built by `rc5-services` |
| D207 `v1.0.0` | D10 |
| D208 scope (a); D5 as written; spki pins and one-barrier before tag; residency cap; Linux nfs4 ACL rule | D1, D5 named case 1, D6, D7, D2 "Linux's rule" |
| D209, D210 no major; configuration and CLI subset rule; detent-on-drivers two steps; library version fields before tag; release-compat-sketch slot | D5 (Order, Configuration and CLI, Voter peer protocol, named case 2), D9 cases 1, 3, 4, D1 before-tag table (`journal-compat`, `consensus-compat`, pin bump, slot) |

"Questions for the owner" is replaced by "Owner answers" (question, answer, D-row).

## Fixes (review F1-F10), by section

| Finding | Fix | Where |
|---|---|---|
| F1 | Agent-store rule is R2's (Detent:a9cd77ef); quest 4 drops `store_table.cc`, `disk_store.cc`, `test_foreign_layout.cc`, `tests/detent_local/CMakeLists.txt`; A4 cites R2's tests and mutant; quest 4's own fails-without is a frozen-byte mutant; Q6 and R2's F2 newer half merged | Recommendation, D1 (table, Ownership, A4 row), D5 Refusals, D6, Q2 |
| F2 | Authority row rests on the existing stamp; `test_format_refusal` gains a byte-identical-directory assertion; stamp 3 is the real newer format; relay rule decided (layout read first, refused once, table dropped, rebuild; upstream answer stays a sync error); relay files named in quest 4; `newer_format.sh` dropped | D4 A4 row, D5 Refusals, D1 quest 4 set |
| F3 | Refusal text names both formats and says run a release that reads it, never delete; `format-refusal.md` and the comment restated to D5 (K accepts F and F', writes F); three paths in quest 4, after voter-read-freshness | D5 Refusals (Authority), D1 |
| F4 | D5 covers pinned libraries: two steps inside the library or a `storage_format` bump; journal-append-one-barrier's truncation named (journal:c0e0e75 `journal.h:333-337`); rule in `docs/DEPENDENCY_UPGRADES.md`; D9 fails on truncation | D5 Pinned libraries, D9 case 2, Q5 |
| F5 | Cross-version job: forward, backward, requests and producers, peers; head vs head at release 1. D5 states the request and response direction, replicated commands apply identically, producers last in the order | D5 Order and Two steps, D9 |
| F6 | D3 completed: `DTSGOWN2`, `DTASEAL1`, stamp, `change` and `.lease`, layouts body, response headers and bodies, knob JSON and evaluation semantics, config files, CLI flags (N12), `/v1/health`; explicit not-frozen list (C++ API, bindings, `--status` text, voter peer protocol, Q3-Q5 surfaces) | D3 |
| F7 | One owner question per after-release quest with options (before tag, two releases, freeze, unstable) and a recommendation: s6 delete (Q3), api-unprefixed (Q4), spki pins and journal one-barrier (Q5) | Questions 3-5, D1 quest 4 order |
| F8 | knfsd cannot show the condition (mask = group bits); Linux leg mounts the FreeBSD guest's ZFS NFSv4 export; every leg first asserts the foreign write succeeds with no write in the mode; one mutant per leg; Q3(a) reworded as Q9 (a) matching FreeBSD's trivial-ACL rule | D2 ACL legs and Linux NFSv4 leg, Q9, Probe |
| F9 | FreeBSD legs on hosted `vmactions/freebsd-vm` (`release-platforms.yml`, quest 1); Detent's own qemu driver and provisioning under `tests/release/platform/vm/` (own dir, user, ports 18790-18799) | D2, D1 quest 1 set |
| F10 | A8 candidate step: at the commit to tag, rerun A1-A3, regenerate and compare fixtures and transcript, run D9; run ids in A8's row | D10, D8 (N9) |

Non-blocking folded in: N1 (Q6 paths, test under `tests/release/install/`), N2 (quest 5 paths), N3
(daemon-by-manager legs), N4 and R2's N2 (Q7), N5 (offsetof, `sizeof` at least), N6 (archives with
modes, semantic compare, PREV-only window in Q2), N7 (Q10), N8 (Q1), N9 (D8), N10 (macOS install
leg), N11 (D5 skew), N12 (D3 CLI row).

## Evidence

| Criterion | Evidence |
|---|---|
| A1-A8 | none yet: this round is the design; criteria are proved by the split quests (D1's evidence table) |

Probe jobs (no `--for`):

- 261209-053034-0c0cb0 (light, at Detent:6d3fc4b0): knfsd NFSv4 ACL probe for F8; scripts in
  `~/.scratch/detent/rc5-release-candidate/` (`run_probe.sh`, `guest_probe.sh`). Done, exit 0, read
  whole: six cases; every successful foreign write had mode 664 or 666 (refused by `0022`), every
  mode-644 case denied it; client `system.posix_acl_access` ENOTSUP, `system.nfs4_acl` always
  present. knfsd cannot show F8's condition (design "Probe").
- 261209-054057-85300e (none, at Detent:b5c508c2, exit 0): the review's `overlap.py` on the revised
  D1 with sets refreshed from `campaign get <quest> files` (`~/.scratch/detent/rc5-release-candidate/overlap/`):
  "disjoint as claimed"; quests 4-5 overlap only voter-read-freshness, as sequenced; parked
  after-release quests overlap (api-unprefixed all five; history-batch-descriptors and
  paged-first-touch-one-shape `src/detent_relay/mirror.cc`), all after the tag.

- Overlap check of the final D1 (this round, at Detent:5a58369a plus the design; sets refreshed
  from `campaign get <quest> files` for 23 quests into `inflight-sets.tsv`): the five sets are
  pairwise disjoint; against in-flight quests only `rc5-install` x `authority-spki-pins`
  (`src/detent_authority/main.cc`), sequenced (install starts when it lands); quests 4-5 overlap
  voter-read-freshness and authority-spki-pins, sequenced; s6 and api-unprefixed overlap 1-3 as D1's
  Order sequences; parked after-release quests overlap, all after the tag.

Sources checked: main CI run 48241557516 at Detent:35c64670; job 261208-125139-935a5d (profile
configure checks).

## Result

`docs/design/release-candidate.md`: the split (D1), where legs run (D2), the freeze and what is not
frozen (D3), the A1-A4 inventory (D4), the upgrade and rollback contract (D5), R2's step 3 (D6),
memlock (D7), standalone workflows (D8), the cross-version job (D9), the candidate step (D10), owner
questions 1-10.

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

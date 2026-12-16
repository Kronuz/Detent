# rc5-freeze review: design

Commit: 462fc1427e4847b1536963df0d0fbc6d48d30734
Verdict: CHANGES
Date: 2026-12-16

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

The shape is right: committed fixtures and a transcript, ABI asserts, the relay and authority
refusals, the configuration and CLI rules, and a cross-version job. The blocking findings change the
criteria, not the plan. The quest freezes a peer hello and a feature level that consensus-compat no
longer builds (F1, F2). A2 can land proven at the old consensus pin (F3). Nothing stops the fixtures
from being re-recorded at HEAD (F4). D9 cannot fail at the head and proves startup rather than
upgrade and rollback (F5, F6). Four surfaces are frozen nowhere (F7, F8), and A3 shows only one
check failing when the thing it checks changes (F9).

## Evidence I relied on

- No job proves a criterion yet (`campaign status rc5-freeze`: 0 of 5). Every `needs` quest has
  landed (last-mile-reads 9353f75d, voter-read-freshness 7d7e7574, authority-spki-pins caa9e058,
  namespace-s6-authority-delete 51633b93, api-unprefixed 53f8048f, agent-residency-cap 0522d865,
  rc5-install a6f8211a; journal-append-one-barrier journal:bef285c4, journal-compat journal:496f8bea,
  consensus-append-answer-overlap consensus:d6c8a9fd). consensus-compat is active at
  consensus:a875102b.
- consensus-compat's quest file and branch (consensus:a875102b), read for what it builds; Xapiand's
  `docs/design/compatibility.md` at Xapiand:c0ffd7d3e (D3, Requests R1 and R2), which that quest
  builds from verbatim.
- GitHub API, read only: `Kronuz/homebrew-tap` defaults to `master`, which is unprotected, and
  `rules/branches/master` returns `[]`; `Kronuz/Detent` holds `HOMEBREW_TAP_TOKEN` (updated
  2026-12-16T11:47:09Z).

## What I checked myself

Scripts under `.scratch/detent/review-rc5-freeze-design/` in the home checkout.

- Probe job 261216-145911-94c7ae (level none, exit 0, at Detent:462fc142), `facts.sh`: the
  consensus and journal pins, Detent's peer transport, the hello code at both consensus commits, the
  profile's inputs, every mention of a feature level, the Configuration entry's encoding, the reader
  library's install name, the environment variables and the CLI text. Results:
  1. Detent pins consensus fbb69f5 and journal fa01cde. The journal pin holds bef285c4 and
     496f8bea; the consensus pin does not hold a875102b.
  2. Detent's voters use `Peers<Node>` (`src/detent_authority/peers.hh:9`), and nothing in `src/`,
     `include/` or `tests/` uses the host transport or `node_hello`.
  3. No Detent code, test, doc or quest has a feature level; only PLAN's D210 and consensus-compat's
     quest file mention one.
  4. No CMake file sets `VERSION` or `SOVERSION` on any target.
- Probe job 261216-145941-0403fe (light, exit 0), `hello_refusal.sh`, builds `hello_refusal.cc`
  against consensus's headers at fbb69f5 and at a875102b (journal fa01cde, crc32c 52889db) and feeds
  Peers' decoder:

  | Hello | consensus fbb69f5 (Detent's pin) | consensus a875102b (consensus-compat) |
  |---|---|---|
  | `DTHL0002`, 120 bytes | `Corruption`: invalid peer hello frame | `Unsupported`: unsupported DTHL0002: this build reads DTHL0001 through DTHL0001 |
  | `DTHL0001`, 121 bytes | `Corruption`: invalid peer hello frame | `HelloRefused`: peer hello: 121 bytes, DTHL0001 is 120 |
  | `DTHL0003`, 180 bytes | `Corruption`: invalid peer hello frame | `Unsupported`: unsupported DTHL0003: this build reads DTHL0001 through DTHL0001 |
  | profile fingerprint differs | `invalid_argument`: incompatible authenticated peer hello | the same |

- Rerun: `campaign job submit --quest rc5-freeze --commit <main> --level none -- bash
  <dir>/facts.sh <home> <main> <consensus repo> <consensus-compat head> <journal repo>`, and
  `campaign job submit --quest rc5-freeze --level light -- bash -c 'bash <dir>/hello_refusal.sh
  "$JOB_OUT/hello" <consensus repo> <journal repo>@<pin> <crc32c repo>@<pin> <consensus refs...>'`.
- Read on the quest branch only to calibrate A4 and A5, not reviewed: the `tap-dry-run` job in
  `.github/workflows/bottles.yml`, the release tests in `tests/CMakeLists.txt`, and
  `tests/release/compat/cli_flags.sh`.

## Answers to the named risks

1. **Completeness.** D3 lists every 8-byte magic in Detent's `src/` and `include/` at main:
   DTTABLE1, DTROOT04, DTPAGE03, DTREAD02, DTLIVE01, DTSGOWN2, DTMIRR01, DTAIMG03, DTACMD01,
   DTABAT02, DTAADM01, DTABAS01, DTABLK01, DTALAY01, DTASEAL1 and DTDIST01. It also lists the
   routes api-unprefixed left: `/health`, `/open`, `/close`, `/transactions`, `/read`, `/result`,
   `/history/{layouts,file}` and `/distribution/session/{open,next,close}` (authority
   `service.cc:239-241`, relay `service.cc:34`). api-unprefixed changes no criterion: D3 already
   names the unprefixed routes and one session protocol, and the transcript records requests without
   `version`. These are frozen nowhere:
   1. The peer hello as consensus-compat builds it, and the profile that gates it (F1).
   2. The group's feature level (F2).
   3. The reader library's install name, and a consumer built at PREV running on HEAD's library
      (F7).
   4. Environment variables, configuration file locations, `detent get` and `--status` (F8).
   A1 says "fixtures" without naming D3's rows (F8).
2. **Proof strength.** A3's two named mutants change frozen bytes and can be killed: the
   transcript compares DTDIST01 bytes, and `test_reader_abi.c` asserts offsets. But A3 asks for one
   mutant in all, and the relay rule and the refusal text, both behavior changes, have no revert job
   (F9). Fixtures can be re-recorded at HEAD, and D9 does not say whose fixtures and comparator it
   uses (F4). A4 tests flags and unknown keys by value, but its rollback clause is a procedure (F10).
3. **D9.** No tag exists, so PREV is the head. Every case compares a build with itself, so the job
   cannot fail. It opens static fixtures and parses recorded requests: that proves startup and
   parsing, not an upgrade followed by a rollback on the same directories (F5). Its authority
   backward case also passes on refusals D5 does not allow (F6).
4. **Ordering.** Safe for the bytes: consensus-compat changes no byte Detent writes by default, so
   fixtures recorded at consensus fbb69f5 stay valid. Not safe for A2: D9's refusals by name exist
   only with consensus-compat (probe 0403fe), and A2's light job at the old pin still counts after
   the merge of the pin bump (F3).
5. **A5.** The dry run shows the token authenticates with push permission, and the credential helper
   keeps it out of URLs and logs. It does not prove tag day: the token can expire between the dry
   run and the tag, and the branch's dry run is a separate copy of the push (F11). The tap's master
   has no protection or rules, so nothing a dry run skips would refuse a push today.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| F1 | yes | gap | this branch | A2's peer case and D3's peer row describe a hello that consensus-compat does not build. Detent's voters speak Peers' `DTHL0001`, not the host transport's `DTHL0003`. consensus-compat keeps `DTHL0001` at 120 bytes with no flags and no version ranges. So D3's "Peers' hello with its version range", D5's "refuses at the hello, naming both version ranges" and D9 case 4 cannot be built as written, and D9's "scripted DTHL0003 dial ... against the host transport's hello" targets a transport Detent does not run. Two voters whose profile fingerprints differ refuse each other with "incompatible authenticated peer hello", which names neither side, at both commits. The fingerprint hashes Detent's `semantic_profile`, its configured or default `Limits`, so a 1.x release that raises a default limit splits a mixed group with a refusal that names nothing. The profile's inputs are the de facto peer version, and they are frozen nowhere. | `src/detent_authority/peers.hh:9-17`; consensus a875102b `docs/mechanisms/hello.md:54-57`, `hello.h` `hello_format{"DTHL", 4, 1, 1}`; consensus fbb69f5 `include/consensus/transport/profile.h`, `hello.h:53`; `src/detent_authority/state.hh:41-50`, `service_options.cc:92`; probes 94c7ae, 0403fe. | Restate A2's peer case for the mechanism that lands. Two HEAD voters and one PREV voter commit the same entries. A `DTHL0002` hello and a 121-byte hello sent to Detent's peer listener are refused by name, with the texts in probe 0403fe. A1 adds a golden of the profile fingerprint's input bytes for the fixture's configuration. A3 adds a mutant that raises one default limit and must be killed. | frozen surface named against a superseded mechanism | |
| F2 | yes | gap | this branch | The group's feature level appears in D3's authority row ("feature level 1"), D5's replicated-commands row and D1's pin-bump row ("voters advertise and record level 1"), and nothing builds it. consensus-compat's Outcome says consensus carries no feature level. Xapiand's R2 places the level in "Detent's own authority-group state", and no Detent code, quest or test has one. A1's voter fixture cannot record level 1, and D9 cannot check it. D210 (4) is the owner's decision. | `.campaign/detent/quests/consensus-compat.md:8-9`; Xapiand:c0ffd7d3e `docs/design/compatibility.md` D3 (Alternatives) and Requests R2; PLAN D210; probe 94c7ae. | Owner's call, between two options. (a) A before-tag Detent quest gives the authority group an active level and each voter a read level and a write level, refused at start naming both (Xapiand's D3 shape); it joins rc5-freeze's `needs`, and A1's voter fixture records level 1. (b) An owner row says Detent's release 1 carries no level, because its voters restart together and replicated commands take D5's two steps; the level comes out of D3, D5 and D9. Recommendation: (b). The level only adds a refusal at start for a skip upgrade or a voter left two releases behind, which D5 already forbids, and today such a voter stops at its first unknown command: the decode throws (`state_codec.cc:137`) and the group's application fails (`node.cc:639-641`). | frozen surface with no builder | |
| F3 | yes | gap | this branch | `after=consensus-compat` waits for consensus-compat to land in `../consensus`, not for Detent's pin to include it. The pin bump is the lead's `campaign pin` on main. A passed light job still counts after a merge from main that touches none of the quest's files, so D9's A2 run at consensus fbb69f5 still counts after the bump's merge. At fbb69f5 every hello Detent's voters do not speak is a bare `Corruption`, so A2's refusal by name (F1) cannot pass there. The bytes are safe: by default `encode_membership` writes the same version as before, `storage.h` adds version checks and keeps every magic, and the hello stays 120 bytes. Fixtures recorded at fbb69f5 therefore stay valid. The journal side is already settled: its pin holds both journal quests. | `cmake/dependencies.json` (consensus fbb69f5); `~/.agents/skills/campaign/references/host.md` (Reuse: "a merge from main whose changes touch none of the quest's files"); consensus a875102b `membership.h:146-161`, `storage.h:49-53`; probes 94c7ae, 0403fe. | A1 and A2 name the consensus they hold at: "at a head whose consensus pin includes consensus-compat's landing". D9's command names `cmake/dependencies.json`, so the pin bump voids its run. The lead bumps the pin before the last round, and A2 runs again after the merge. | evidence at the wrong dependency pin | |
| F4 | yes | gap | this branch | Nothing in A1-A3 keeps the frozen fixtures, the transcript or their comparison rules from being re-recorded at HEAD. `make_fixtures.sh` "regenerates them from any commit". `compare_fixtures.py` and its list of volatile transcript fields live in the same tree. D10 step 2 says "a difference is fixed and committed". After the tag the committed set is PREV's ("a build keeps the fixtures of PREV only"). A 1.x quest that changes a frozen byte and reruns `make_fixtures.sh` therefore passes A1's ctests. It passes D9 too, if D9 reads the working tree's fixtures or HEAD's comparator. | Design (91ab11c0) D3 last paragraph, D9, D10 step 2. | A2: D9 takes PREV's fixtures, transcript, volatile-field list and comparator from PREV's checkout (`$JOB_REF_PREV`), never from HEAD's tree. It checks the committed copy against a set it regenerates with PREV's `make_fixtures.sh`. A1: the ctests read committed archives only, and `make_fixtures.sh` writes outside `tests/release/fixtures/` unless told to record. Fails-without: at a mutant HEAD that changes a frozen byte and re-records the fixtures, D9 run against the unmutated commit must fail. | frozen copy can be re-recorded | |
| F5 | yes | gap | this branch | A2 cannot fail at the head, and D9 proves startup, not upgrade and rollback. No tag exists, so PREV is the head, every case compares a build with itself, and no criterion shows the job detects a difference. Its cases open static fixtures and parse recorded requests. None upgrades a running deployment in D5's order and then rolls it back on the same directories: PREV writes, HEAD opens and writes more, PREV reopens. That sequence is where a writer appending under an older frontier (journal-compat's writer rule, R1 item 5) or a lease passed between a HEAD SDK and a PREV agent goes wrong. | Design (91ab11c0) Terms, D9 last paragraph, Limits 1; Xapiand:c0ffd7d3e Requests R1 item 5. | A2 adds two runs. (1) A fails-without: `cross_version.sh <mutant> HEAD`, with PREV at a mutant commit that changes a frozen byte (A3's), fails in the forward case and in the backward case, and each failure names its comparison. (2) A round trip per component, in D5's order: PREV writes a workload, HEAD opens the same directories and writes more, and PREV reopens them and reads every acknowledged value; the agent and the relay may instead refuse once and rebuild. A lost acknowledged entry fails the job. | cross-version check that cannot fail | |
| F6 | yes | gap | this branch | D9's backward case passes on any authority refusal that names both formats and leaves the directory byte-identical. D5 lets a one-release rollback refuse only at the storage stamp, when a pin bump raised `storage_format`. The libraries' own refusals of a newer record also name both and change nothing (consensus-compat A3; journal-compat per R1). So a pin bump that writes records PREV cannot read, taking neither D5 route, passes A2. | Design (91ab11c0) D5 "Pinned libraries" and "Refusals, by store", D9 case 2; consensus-compat quest A3. | A2: when PREV's and HEAD's storage stamps are equal, the backward case requires the same state. A refusal passes only when HEAD's stamp is newer and the text is the stamp's ("authority storage format error: ..."). The job prints which outcome it took. | pass condition wider than D5 | |
| F7 | yes | gap | this branch | Nothing freezes the reader library's install name or checks a consumer built at PREV against HEAD's library. The shared library sets no `VERSION` or `SOVERSION` and installs one unversioned file. The Rust crate, and the Python extension that links it, record that name. A `SOVERSION` added in 1.x changes the name every release-1 consumer looks for. `test_reader_abi.c` compares HEAD's header with numbers held in HEAD's own tree. D3's C++ API row names "the consumer test ... against PREV's headers", but neither D9 nor any criterion carries it. | `src/detent_reader/CMakeLists.txt:19-20`; `tests/release/install/expected/{agent,full,sdk}.txt:3`; `bindings/rust/build.rs:20`; probe 94c7ae (no `VERSION` or `SOVERSION` property). | Before the tag, the lead decides between setting `SOVERSION 1` now (and the macOS compatibility version), by adding `src/detent_reader/CMakeLists.txt` to the set, and freezing the unversioned name. `test_reader_abi` or `clean_install.sh` asserts the install name. A2 adds a case: `tests/release/install/consumer.c` and the bindings' tests, built at PREV, run against HEAD's library on PREV's fixture store, comparing values. | frozen surface missing (library linkage) | |
| F8 | yes | gap | this branch | Four more release-1 surfaces are in no criterion. (1) Environment variables, which the code already treats as a surface beside flags and fields (`kRemoved`): `DETENT_RUNTIME_DIR`, `DETENT_MANAGED_CONFIG`, `DETENT_GENERATION_DIR`, `DETENT_READER_MAPPING_BYTES`, `DETENT_READER_<field>`, and `DETENT_AUTHORITY_{RUNTIME_DIR,PORT,REACTORS}`; the test hooks `DETENT_AUTHORITY_STOP_AT` and `DETENT_AUTHORITY_STOP_SIGNAL` should be ruled out. (2) Configuration file names, search paths and precedence (flags over environment over file). (3) `detent get`'s output and exit codes, and `--status` output: D3's CLI row names a golden for `--status`, but A4 names neither. (4) A1 says "fixtures" without D3's rows, so the transcript, the knob JSON corpus, the agent store with its `change` word and `.lease` files, the relay directory and the voter directory have no named check. | `src/detent_cli/config.cc:107-121`; `src/detent_agent/main.cc:226,291,322-330,390-392`; `src/detent_agent/reader_capacity.cc:25`; `src/detent_authority/main.cc:74-76,112,228-230`; design (91ab11c0) D3. | A1 lists each D3 row with the ctest or D9 case that proves it. A4 adds four checks: each binary's environment variables, with PREV's a subset of HEAD's and the test hooks excluded by name; the configuration file locations and precedence; `detent get`'s output and exit codes; and a `--status` golden. | frozen surface missing (operator surfaces) | |
| F9 | yes | gap | this branch | A3 asks for one mutant, and two behavior changes have no revert job. The relay's refuse-once-and-rebuild (new in release 1, D5) and the authority's new refusal text with its byte-identical check are fixes, so each needs a revert job that fails its test. A1 only asks that they pass. With one killed mutant in all, no other fixture family's check is shown to fail when its bytes change: a voter-fixture test that recovers without comparing values passes all five criteria. | `~/.agents/skills/campaign/references/review.md`, Proof standards 2; design (91ab11c0) D5 "Refusals, by store". | A3 requires one killed mutant per frozen family: an authority encoder's field order, an agent-store field, the relay layout, `DTDIST01`, an offset in `detent_open_options`, a renamed configuration key, a dropped flag, and a raised default limit (F1). It also requires revert jobs for the relay rule and for the refusal text. | check not shown to discriminate | |
| F10 | no | gap | this branch | A4's "rollback restores the previous configuration" is an operator step from D5, not a test by value, and at release 1 every A4 check compares HEAD with itself. D3's "every documented key" depends on rc5-docs, which lands after this quest. | Design (91ab11c0) D3 configuration row, D5 "Configuration and CLI"; `src/detent_cli/config.cc:153`. | Restate A4 in three checks. HEAD loads PREV's corpus with the same effective values for every PREV key, including defaults for keys the corpus leaves out. PREV's loader refuses a key only HEAD has, naming it (`unknown field: <key>`). The corpus covers every key the loaders accept, checked against their key tables (`src/detent_authority/main.cc:212-224`, `service_options.cc:84-339`, `src/detent_relay/main.cc:58-69`, `src/detent_agent/config.cc:44-64`), not against the docs. | criterion not checkable by value | |
| F11 | no | gap | this branch | A5's dry run shows the token authenticates with push permission, since GitHub refuses the receive-pack handshake without write access, and the branch passes the token through a credential helper, so it never appears in a URL or a log. That does not prove tag day. A fine-grained token can expire between the dry run and the tag. The branch's dry run is a separate job with its own copy of the push, so a broken publish step still passes it. | GitHub API (tap master unprotected, rules `[]`); quest branch `.github/workflows/bottles.yml` `tap-dry-run` job. | Rerun the dry run in D10's candidate step, and record the token's expiry in A5's row. The dry run and the publish step run one push command (a shared script, or a dry-run input to the publish step). | manual proof not at tag time | |

Blocking: yes or no. Kind: defect (wrong behavior), gap (unproven claim or missing test), nit. A
failing probe is blocking until root-caused to a finding whose fix has a fails-without test. A
finding that would remove or narrow user-visible behavior offers options, including keeping it,
and is never blocking. Introduced: `this branch` or `main`, required on a blocking row; a `main` row
blocks nothing and is listed as a hunt candidate, a hunt row for the lead. Class: the invariant the
finding belongs to, in a few words; a blocking finding whose Class an earlier round on this lens had
opens the converge item at once. Regression: the round whose fix introduced it, "" when it was always
there.

## Not run

- No build or ctest of the freeze, no D9 and no fixtures.
- No dry run with a token that lacks write access. F11's claim that GitHub refuses the receive-pack
  handshake without write access is GitHub's documented behavior; I did not observe it.
- Nothing on Linux or FreeBSD.
- The branch's relay rule, refusal text, ABI test, configuration corpus and journal are the
  correctness lens's; I read only the three files listed above, to calibrate A4 and A5.
- I did not inspect a built Python extension for the install name it records; F7 rests on how it
  links.

## Notes

- The fixture ctests and D9 run only on this host; FreeBSD first runs them at the candidate
  (`release-platforms.yml`). Dispatch that workflow once at the quest head.
- D10 step 2's "a difference is fixed and committed" should name the quest that moved the byte
  before anything is re-recorded (an owner row).
- D190's future versioning, an optional header, relies on release-1 servers ignoring a request
  header they do not know. A transcript entry with an unknown `X-Detent-*` header freezes that.
- I ran as a subagent of the lead, not as a session titled `detent · reviewer rc5-freeze design`.
- The probe scripts stay under `.scratch/detent/review-rc5-freeze-design/` for a rerun on the
  restated quest.

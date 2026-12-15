# rc5-install: journal

State: ready for review
Quest: .campaign/detent/quests/rc5-install.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 4: A1's git_version.sh no-change rows failed at Detent:ed7f0fc4 (261214-231500-f87515: Ninja 58
compiles and links, Make 7); F4's mutant 62d2ac failed the same row, so it proved nothing.
- Cause (probe 261215-015023-899aa5, `ninja -d explain` at Detent:ed7f0fc4): "output ... older than most
  recent input _deps/sha256-src/..." for every object. The machine's environment sets
  CMAKE_CXX_COMPILER_LAUNCHER=ccache with `file_clone = true`: a cache hit is an APFS clone with the
  cached object's old mtime, older than the sources FetchContent just checked out. Not the version
  stamp: the split alone (probe 261215-014955-cacb72 at Detent:f7572a7d) failed the same 58/7.
  Fix Detent:e333147c: git_version.sh configures with empty C/CXX launchers.
- The class anyway (lead's steps 1-3), Detent:f7572a7d: table in tests/release/install/README.md
  "Generated files". The commit moves to detent_source_commit.h (file(CONFIGURE), only on change),
  included only by src/detent_reader/version.cc, the `detent_version` static library (whole-archived
  into libdetent_reader, linked by every binary through detent_cli); version.h holds the release at
  configure; the export lists use file(CONFIGURE) and are LINK_DEPENDS of their library. Binaries print
  the commit from detent_version(); consumer.c prints detent_version() and DETENT_VERSION_STRING.
- git_version.sh rows per generator: no-change rebuild and no-change reconfigure each compile and link 0
  and rewrite no generated file; a new commit compiles only version.cc.
- Mutants on Detent:47d8a8cd (merge of main): mutant/rc5-install-stamp (Detent:cbca46d4, the commit header
  written with file(WRITE) at every build), mutant/rc5-install-F4-r4 (Detent:0912176e, git without
  safe.directory: the other-user row).

## Next

1. Lead: `campaign accept rc5-install correctness --confirm F1=<Release install 49526257582>
   F2=261215-030911-9d055e F3=261215-030906-1efb17 F4=261215-030857-6692d2` (F4 fails without:
   261215-030903-61e84b, killed only by the other-user rows).

## Blocked on

1. Lead: the file set lacks files rounds 2-3 change, so `land` would refuse them: add
   `cmake/dependencies.json` (crc32c pin), `src/detent_testing/CMakeLists.txt` (its install rule), and
   F2's `site/src/content/docs/reference/cli/{detent,detent-agent,detent-authority}.md` (rc5-docs, the
   other quest naming site docs, is blocked). Recommendation: add all five.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | suite 261215-035023-3b57dc (passed), clean_install 261215-030854-2fb19b (passed), git_version 261215-030857-6692d2 (passed, 26 rows; fails without: 261215-030900-28a1a0 at mutant/rc5-install-stamp Detent:933eceb5, killed by the 8 no-change rows only; 261215-030903-61e84b at mutant/rc5-install-F4-r4 Detent:52565259, killed by the 2 other-user rows only), pins 261215-030906-1efb17 (passed), docs (F2) 261215-030911-9d055e (passed); ci: Release install 49526257582 at Detent:a4ce535d green on all four legs (F1) |
| A2 | 261215-030854-2fb19b (passed) |
| A3 | 261215-030906-1efb17; fails without: 261214-231452-313739 (mutant Detent:5399a1df; check_pins.cmake unchanged since) |
| A4 | 261215-030909-db6b35 (passed) |

CI at Detent:db3b04d0: Release install 49516628198 failed on Linux x86_64/arm64 and macOS: "git 2.56.1 does not
refuse a checkout under GIT_TEST_ASSUME_DIFFERENT_OWNER" (also round 3's 49485966134, so F1's cited run
was red). Hypothesis: the runner's global/system config trusts every directory; Detent:6b16c682 runs the
other-user case without them and prints any safe.directory left. Confirmed: 49526257582 passed every leg.
Suite 261215-030914-cce0e9 failed only test_authority_frames_service, the known load flake owned by
quest frames-service-race (code this quest does not touch); rerun 3b57dc passed.
Round 4 examined: superseded at Detent:6b16c682 and cancelled: 3a236c 70bcf7 f6eeb6 d2a4d8 8ce4ee e799d4 fba8dc. the first submission (c4bf66 960fb4 c68baa a75ae7 8444a7 87b2e0) passed `"$JOB_OUT"` quoted, so the
scripts wrote into the slot and the suite's system tests refused the dirty tree; cleaned and resubmitted; 9d3ad2 (docs, F2) passed. 261214-231500-f87515 and 261214-231507-62d2ac failed the no-change row (ccache file_clone,
above); 261215-014955-cacb72 (probe at Detent:f7572a7d, same failure); 261215-015023-899aa5 (explain
probe, cancelled once read); 261215-014222-561469 cancelled by the tool (superseded).
Round 3 (at Detent:25d91074): db3a7f e78318 2872b6 e3b30e cd3e7f passed; e6ba86 313739 a465cb fails-without.
History (git log has it whole): round 3's F2/F3/A3 mutants are mutant/rc5-install-{F2,F3,A3}; probes
775548 (pinned lz4/zstd pass check_pins) and 727451 (CMake 4.4 copies a toolchain override into the
cache); round 1's 8682ac failed (crc32c unpinned, sdk lacked libdetent_reader; fixed Detent:12467cc7).

## Result

Round 4: a no-change rebuild compiles and links 0 under Ninja and Make, and a new commit recompiles only
version.cc (was 4 files: three main.cc and version.cc) (6692d2). The A1 failure was the machine's ccache
file_clone, not the project; the CI red since round 3 was the runners' git config trusting every
directory. Generated-files table: tests/release/install/README.md.

## Rulings I made

- Round 4: git_version.sh configures with empty C/CXX compiler launchers: it checks the project's
  generated files, and a cloning cache restores objects with stale mtimes. The other-user case runs
  without the global and system git config (CI runners trust every directory there).
- Round 4: detent/version.h (installed) carries the release only; the commit is detent_version()'s,
  from one TU. DETENT_SOURCE_COMMIT in the header was this quest's, never on main, so no contract moves.
- Profiles: full (authority, relay, managed on), agent (authority, relay off; managed on), sdk (all
  three off). Each also installs the development component, so each leg has a libdetent_reader for
  the C consumer. Tests, examples and benchmarks off in the install builds.
- Every install builds from `git archive HEAD` (D4's "no check from a clean export"), so every leg
  is also the tarball build that reads `.git_archival.txt`; the git source is checked once per run
  by running cmake/Version.cmake on the checkout.
- Commit precedence follows D12 as written: git, then .git_archival.txt, then
  -DDETENT_SOURCE_COMMIT, then `unknown`. git counts only when the source directory is its
  repository's top level (a tarball unpacked inside another checkout is not that checkout).
  The commit is the full 40-hex SHA; no dirty marker.
- version.h is regenerated by a build-time target (unchanged content keeps its timestamp), so an
  incremental build at a new commit prints the new commit without reconfiguring.
- Live overrides refused: a non-empty FETCHCONTENT_SOURCE_DIR_<NAME> and
  FETCHCONTENT_TRY_FIND_PACKAGE_MODE=ALWAYS; plus every _deps/<name>-src must be pinned, at its
  pin, with no tracked edits. The check is a CMake script (cmake is on every leg; FreeBSD has no
  python by default).
- P1 (A4): detent_cli links task::task (header-only) in every profile; TASK_ASIO is forced ON with
  any daemon and OFF without, so the sdk profile fetches no Asio.
- Round 2: a dependency fetched through a library (crc32c through journal) is pinned in the
  manifest, not exempted by the check. Why: the outcome is "every dependency pinned", and D1 row 2's
  gap is "each `_deps/*-src` HEAD equal to the manifest"; the manifest is the one source. Pinning it
  also brings journal's crc32c declaration under ci:pin-check (`tools/check_pins.py`: 33 libraries,
  44 shared declarations, 0 mismatches, run locally at Detent:12467cc7). Same commit as journal's
  (52889db3), so no build changes.
- Round 2: libdetent_reader owns the development component's install and the `Detent` package
  (every profile); libdetent_testing adds itself where it builds (full, agent).
- `--version` is handled before any other parsing, like `--help`, in every binary; `detent` takes it
  as its command.
- Round 3, F3's class (a dependency's source not the pinned `_deps/<name>-src`), every path I found,
  each a test_check_pins.sh case: cache FETCHCONTENT_SOURCE_DIR (`source-dir`), cache
  TRY_FIND_PACKAGE_MODE=ALWAYS (`find-package`), the same override as a normal variable from a
  toolchain file (`toolchain-source-dir`, <name>-build without <name>-src) or a project include
  (`project-include`, outside input), a dependency provider from the cache (`provider`) and from a
  toolchain file (`toolchain-provider`, outside input), a pinned dependency found on the system
  (`system`, N1), drift in _deps (`moved`, `modified`, `untracked` for N5, `unpinned`, `empty`); a
  toolchain file with no override passes (`toolchain-plain`). The provider cases fetch a second pinned
  dependency, so the old check (which passed any pinned _deps) is the mutant they kill.
- Round 3, outside-input rule: a configure may read CMake's own files, the source tree, `_deps`, the
  build's `CMakeFiles/` and the toolchain file; anything else is refused. The reply comes from the file
  API (`clean_install.sh` asks before configuring; otherwise the check asks and reconfigures once).
- Round 3, F4: git runs with `-c safe.directory=<source>` (protected command-line scope), not a kept
  header: the commit stays git's for another user's build, including the first one. The build already
  runs the owner's commands, so trusting the checkout for one rev-parse adds no privilege. F4's class
  (paths to the commit): checkout (`checkout --version`/`detent_version()`), incremental after a commit,
  another user's rebuild after a commit, checkout over -D, tarball nested in a checkout, tarball over
  -D, unsubstituted archival with and without -D, non-hex -D; each a git_version.sh check, Ninja and
  Unix Makefiles. FreeBSD runs clean_install only (bmake and Makefiles untested there).
- Round 3, N1 (lead): release builds (clean_install.sh) set COMPRESSORS_LZ4_PINNED and
  COMPRESSORS_ZSTD_PINNED; the project default stays the system's (Homebrew's formula depends on them).
- Round 3, N4: not a gap in the sdk profile (it passes DETENT_INSTALL_TESTING=ON and A1 shows
  libdetent_reader installed there); a separate reader-only option is a follow-up.

## Follow-ups (not this quest)

- N2: agent and sdk installs ship authority/relay service files (`install(DIRECTORY packaging/)`);
  rc5-services owns packaging/**.
- N3: release-install.yml runs only on quest/** and mutant/** pushes and dispatch, never on main; add
  main or dispatch it at D10's candidate step.
- N4: libdetent_reader installs only with DETENT_INSTALL_TESTING=ON, which in agent also ships
  libdetent_testing; a reader-only option would separate them.
- N6: CI linux-tsan test_reader_core race (lazy_page_access.cc:167 vs verified_pages.hh:20), code this
  quest does not touch; the lead's hunt row.
- check_docs.py exits 1 at main (2 unlisted gaps, residency_bytes/residency_files): Docs stays red
  until their owner lists or documents them.

# rc5-install: journal

State: waiting on jobs 261215-053542-e7c8a9 261215-053545-5001f5 261215-053547-fe7d79 261215-053550-df5de2 261215-053552-ef993d 261215-053554-2f0b18 261215-053559-f25c5c
Quest: .campaign/detent/quests/rc5-install.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 5, F5 (closure review: the release install ships zstd's development files).
- Class: every dependency the release fetches installs nothing into Detent's prefix. Table (A1 2fb19b's
  `_deps/*-build/cmake_install.cmake` and every `install(` in `_deps/*-src`): only zstd's build/cmake
  has live install rules (no component); lz4's are off in `LZ4_BUNDLED_MODE`; rapidjson and cppcodec
  are `do-not-configure`; no Kronuz library installs; asio has no CMake. In tests/release/install/README.md.
- Mechanism (probe in .scratch, CMake 4.4.4): a FetchContent directory marked EXCLUDE_FROM_ALL drops its
  install rules, whether by FetchContent_Declare's keyword or by setting the directory property after
  MakeAvailable (install rules are generated after the configure).
- Source fix, Kronuz/compressors fix/no-dependency-install at compressors:4de3c206 (on main f753731):
  marks the fetched lz4 and zstd directories after MakeAvailable; test `compressors_pinned_install`
  installs the test/pinned consumer and expects an empty prefix. Mutant compressors:48c9d2d8 (local
  branch mutant/no-dependency-install). CI: workflow_dispatch run 49551989304 (ci.yml runs on push only
  for main/quest/**).
- Detent fix Detent:ace32622: the root CMakeLists.txt ends with `detent_install_no_dependency()`, which
  marks every populated manifest dependency's directory EXCLUDE_FROM_ALL. clean_install.sh asserts each
  profile's whole prefix against tests/release/install/expected/{full,agent,sdk}.txt (`@LIBDIR@`,
  `@SO@`). Mutant mutant/rc5-install-F5 (Detent:da0ad987, CMakeLists.txt as before the fix).
- Main merged at Detent:966f42a4 (no packaging/ change).

## Next

1. Lead: land compressors:4de3c206 on compressors main once run 49551989304 is green.
2. Lead: `campaign accept rc5-install correctness --confirm F1=<Release install 49552930165>
   F2=261215-053552-ef993d F3=261215-053547-fe7d79 F4=261215-053550-df5de2 F5=261215-053542-e7c8a9`
   (F5 fails without: 261215-053545-5001f5). compressors: 261215-053833-3d3f15 passed `compressors_pinned_install` at
   4de3c206; 261215-053835-13eddc failed it at mutant 48c9d2d8 (zstd 1.6.0's 10 files listed); Linux,
   FreeBSD and sanitizer legs of 49551989304 green, macOS legs queued.

## Blocked on

Nothing.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | suite 261215-053559-f25c5c, clean_install 261215-053542-e7c8a9 (F5: whole prefix per profile; fails without: 261215-053545-5001f5 at mutant/rc5-install-F5 Detent:da0ad987), git_version 261215-053550-df5de2, pins 261215-053547-fe7d79, docs (F2) 261215-053552-ef993d; ci: Release install 49552930165 (dispatch at Detent:b298b49a; F1), CI 49552681980 |
| A2 | 261215-053542-e7c8a9 |
| A3 | 261215-053547-fe7d79; fails without: 261214-231452-313739 (mutant Detent:5399a1df; check_pins.cmake unchanged since) |
| A4 | 261215-053554-2f0b18 |

Round 5 examined: compressors jobs 95960f and c56966 failed at the build (Homebrew llvm against
/usr/local/include's libc++ headers), resubmitted with Apple clang as 3d3f15 and 13eddc.
Round 4 (git log has it whole): CI red at db3b04d0 (49516628198) was the runners' git config trusting
every directory, fixed by Detent:6b16c682 (49526257582 green); suite cce0e9 failed only
test_authority_frames_service (frames-service-race's flake), rerun 3b57dc passed; superseded and
cancelled: 3a236c 70bcf7 f6eeb6 d2a4d8 8ce4ee e799d4 fba8dc c4bf66 960fb4 c68baa a75ae7 8444a7 87b2e0;
f87515 and 62d2ac failed the no-change row (ccache file_clone); probes cacb72, 899aa5; 561469 cancelled.
Round 3 (Detent:25d91074): db3a7f e78318 2872b6 e3b30e cd3e7f passed; e6ba86 313739 a465cb fails-without;
mutants mutant/rc5-install-{F2,F3,A3}; probes 775548, 727451. Round 1: 8682ac failed (fixed Detent:12467cc7).

## Result

Round 5: no fetched dependency installs into the prefix (Detent:ace32622, `detent_install_no_dependency`),
and clean_install.sh checks each profile's whole prefix by value (tests/release/install/expected/). The
source fix is compressors:4de3c206 (branch fix/no-dependency-install). Round 4: a no-change rebuild
compiles and links 0 under Ninja and Make, and a new commit recompiles only version.cc (6692d2).

## Rulings I made

- Round 5, F5: Detent keeps fetched dependencies' install rules out itself (one function at the end of
  the root CMakeLists.txt, every manifest dependency), and does not pin compressors at 4de3c206 in this
  quest. Why: http declares compressors at 54dd2f0b, so a Detent-only bump fails ci:pin-check
  (tools/check_pins.py) until http moves too (D186's chain), and compressors main also moves zstd to 1.6.0
  and LZ4 to 1.11.1 and adds a startup check: a pin move for the release, not this finding. The
  compressors fix serves its other consumers; Detent takes it at the next compressors pin chain. Named
  install components (option b) would leave a plain `cmake --install` shipping zstd.
- Round 5: the property is set after the fact, not FetchContent_Declare's EXCLUDE_FROM_ALL: Detent's
  minimum is CMake 3.24 (the keyword is 3.28), and it holds whoever declared the dependency first.
- Round 5: expected/*.txt encode N2 (agent and sdk ship authority/relay service files) as installed
  today; rc5-services, which owns packaging/**, updates them with its fix.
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
- Round 2: a dependency fetched through a library (crc32c through journal) is pinned in the manifest,
  the one source, not exempted; journal's declaration agrees (tools/check_pins.py, 0 mismatches).
- Round 2: libdetent_reader owns the development component's install and the `Detent` package
  (every profile); libdetent_testing adds itself where it builds (full, agent).
- `--version` is handled before any other parsing, like `--help`, in every binary; `detent` takes it
  as its command.
- Round 3, F3's class (a source not the pinned `_deps/<name>-src`): each path a test_check_pins.sh case
  (cache and toolchain overrides, project include, providers, system find, drift in _deps); the
  provider cases fetch a second pinned dependency, so the old check is the mutant they kill.
- Round 3, outside-input rule: a configure may read CMake's own files, the source tree, `_deps`, the
  build's `CMakeFiles/` and the toolchain file; anything else is refused. The reply comes from the file
  API (`clean_install.sh` asks before configuring; otherwise the check asks and reconfigures once).
- Round 3, F4: git runs with `-c safe.directory=<source>` (command scope), so another user's build
  names the commit; every path to the commit is a git_version.sh row under Ninja and Makefiles.
  FreeBSD runs clean_install only.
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

# rc5-install: journal

State: waiting on jobs 261215-021525-c4bf66 261215-021534-960fb4 261215-021536-c68baa 261215-021539-a75ae7 261215-021541-8444a7 261215-021544-87b2e0 261215-021546-fba8dc 261215-021548-9d3ad2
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

1. Read round 4's jobs (Evidence); push; then the lead: accept correctness --confirm F1=<Release install
   run> F2=<docs job> F3=<pins job> F4=<git_version job>.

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
| A1 | suite 261215-021525-c4bf66, clean_install 261215-021534-960fb4, git_version 261215-021536-c68baa (fails without: 261215-021539-a75ae7 at mutant/rc5-install-stamp Detent:cbca46d4; 261215-021541-8444a7 at mutant/rc5-install-F4-r4 Detent:0912176e), pins 261215-021544-87b2e0, docs (F2) 261215-021548-9d3ad2; ci: legs of the push of Detent:47d8a8cd+ (pending) |
| A2 | 261215-021534-960fb4 |
| A3 | 261215-021544-87b2e0; fails without: 261214-231452-313739 (mutant Detent:5399a1df; check_pins.cmake unchanged since) |
| A4 | 261215-021546-fba8dc |

Round 4 examined: 261214-231500-f87515 and 261214-231507-62d2ac failed the no-change row (ccache file_clone,
above); 261215-014955-cacb72 (probe at Detent:f7572a7d, same failure); 261215-015023-899aa5 (explain
probe, cancelled once read); 261215-014222-561469 cancelled by the tool (superseded).
Round 3 (at Detent:25d91074): db3a7f e78318 2872b6 e3b30e cd3e7f passed; e6ba86 313739 a465cb fails-without.
Round 3 merged main (Detent:bf9be8b0: authority-stop-tests' fixes to main's 2 known reds) before its
jobs ran; the first submission at Detent:2e09bd54 (70cfff 0cc1dd 4e74e0 45f2f3 fb99ba a083bc 4fe4a4)
was cancelled as superseded, f3d66a (F2 fails-without at Detent:c6923bad) cancelled by the tool.
Mutants (local branches): mutant/rc5-install-{F2,F3,F4,A3}, each one commit on the merge Detent:bf9be8b0.

Round 3 probes: 261214-225924-775548 (real full and sdk configures pass check_pins with pinned
lz4/zstd: "pins: 34 dependencies ... no outside input"; without the flags it names system lz4 and zstd
and zstd's Homebrew config files); the review's
261214-222432-727451 passed at ab2b6a52: under CMake 4.4 FetchContent copies a toolchain file's
FETCHCONTENT_SOURCE_DIR_VARINT into the cache, so the old check refused it; a dependency provider from a
toolchain file leaves no cache entry and no _deps entry for the dependency (my experiment), the gap the
new outside-input rule closes. 261214-225446-c20420 cancelled (superseded by the head; resubmitted).

Examined, round 1 at Detent:4a86aa2f: 261214-193447-8682ac failed (full pins: crc32c unpinned; sdk: no
libdetent_reader; fixed in Detent:12467cc7); suite 261214-193456-fabde8 failed only on
test_authority_restart_wake and test_authority_daemon_stop, main's known reds owned by
authority-stop-tests (not fixed here). 261214-210221-69d757 cancelled (tagged A2 only; resubmitted).

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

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

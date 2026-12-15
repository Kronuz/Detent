# rc5-install: journal

State: waiting on jobs 261214-231223-70cfff 261214-231225-0cc1dd 261214-231228-4e74e0 261214-231232-45f2f3 261214-231235-fb99ba 261214-231242-a083bc 261214-231245-f3d66a 261214-231247-4fe4a4 261214-225924-775548
Quest: .campaign/detent/quests/rc5-install.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

Round 3: the correctness review's F1-F4 (reviews/rc5-install-correctness.md at Detent:ab2b6a52) and
the lead's N1 ruling. Code: Detent:c6923bad, Detent:365088af, Detent:9b2e162f.
- F1: release-install.yml passes macOS `-DCMAKE_CXX_FLAGS=-fexperimental-library` through
  DETENT_INSTALL_CMAKE_ARGS (ci.yml's macOS bindings job, the Homebrew formula). Test: ci:install-macos-arm64.
- F2: --version on reference/cli/detent.md, detent-agent.md, detent-authority.md (the docs check's
  CLI_PAGES); check_docs.py: 34 gaps, 2 unlisted (main's), no `--version`.
- F3: check_pins.cmake reads three sources (README.md "The pin check"); self-test configures a real
  one-dependency project per case. Mutant: mutant/rc5-install-F3 (Detent:42ba4ba0, old check).
- F4: Version.cmake runs git with `-c safe.directory=<source>`, warns when git cannot read a checkout;
  tests/release/install/git_version.sh. Mutant: mutant/rc5-install-F4 (Detent:6fe9ed88).
- N1 (lead's ruling): clean_install.sh passes COMPRESSORS_{LZ4,ZSTD}_PINNED=ON; check_pins refuses a
  pinned dependency found on the system (self-test case `system`).

## Next

1. Read round 3's jobs (below) and the ci: legs of the push of Detent:2e09bd54 (Release install,
   CI, Docs); fix what fails. Then the lead: `accept rc5-install correctness --confirm F1=<CI run>
   F2=261214-231242-a083bc F3=261214-231225-0cc1dd F4=261214-231232-45f2f3`.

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
| A1 | 261214-231223-70cfff (clean_install.sh full agent sdk at Detent:2e09bd54), suite 261214-231247-4fe4a4, F2 261214-231242-a083bc (fails without: 261214-231245-f3d66a at Detent:c6923bad), F3 261214-231225-0cc1dd (fails without: 261214-231228-4e74e0 at mutant Detent:42ba4ba0), F4 261214-231232-45f2f3 (fails without: 261214-231235-fb99ba at mutant Detent:6fe9ed88); ci: legs of the push of Detent:2e09bd54 (F1: install-macos-arm64) |
| A2 | 261214-231223-70cfff |
| A3 | 261214-210227-6c0ef5 (self-test at round 2), 261214-193452-1ef94f (--fails-without at mutant Detent:dcbe8e13); round 3's self-test 261214-231225-0cc1dd keeps the `source-dir` case |
| A4 | 261214-210227-6ce249 (agent-only config rerun at round 2) |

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

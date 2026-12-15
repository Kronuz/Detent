# rc5-install review: correctness

Commit: ab2b6a52
Verdict: CHANGES
Date: 2026-12-14

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

## Evidence I relied on

- 261214-210238-78e011 (clean_install.sh full agent sdk at Detent:fd760871; code unchanged at
  ab2b6a52): 11 PASS lines. I read its out tree: bin/ per profile is exact; sdk's `_deps` holds no
  `asio-src` (TASK_ASIO OFF fetches no Asio); every `*-src` has its `*-build`. The C consumer and the
  installed `libdetent_reader.dylib` depend only on `@rpath/libdetent_reader.dylib`, libc++ and
  libSystem (`otool -L`): the consumer links the installed tree, not the build tree.
- 261214-210227-6c0ef5 (self-test) and 261214-193452-1ef94f (fails-without at mutant Detent:dcbe8e13):
  the mutant removes exactly the FETCHCONTENT_SOURCE_DIR_* refusal and the job's log shows
  `FAIL source-dir: expected refuse, the check said pass`; each case greps the refusal's text and the
  `moved` case names the SHA (values, not counts). A3 is the right mutant.
- 261214-210227-6ce249 (A4 agent-only, 156/156).
- GitHub runs at Detent:fd760871: Release install 49467801639, CI 49467802082, Docs 49467801530.

## What I checked myself

Scripts under `.scratch/detent/review-rc5-install-correctness/`:

- `probe-version.sh` (job 261214-222616-fee3df, queued at handback): git checkout builds (Ninja and
  Makefiles) name HEAD; an incremental build after a new commit names the new HEAD; a no-change
  rebuild compiles nothing; a rebuild where git refuses the checkout (dubious ownership, simulated with
  `GIT_TEST_ASSUME_DIFFERENT_OWNER=1`, as `sudo make install` does) keeps the commit;
  `find_package(Detent)` from the installed sdk tree in a C and a C+CXX project; Version.cmake's
  precedence (git, nested tarball, archival, -D, none, non-hex -D).
- `probe-pins.sh` (job 261214-222432-727451, running at handback): a toolchain file sets
  `FETCHCONTENT_SOURCE_DIR_VARINT` as a normal variable to a fork one commit past the pin; the build
  uses the fork, `_deps` has `varint-build` but no `varint-src`, and check_pins.cmake must refuse it.
- Read: CI logs of the three failing workflows; compressors' dependency discovery in the A1 tree.

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | `ci:install-macos-arm64` fails: all three profiles stop at configure on the jthread check (libc++ 19 needs `-fexperimental-library`); release-install.yml gives macOS no flag or LLVM, unlike ci.yml's bindings job. A1 requires this leg green. | run 49467801639, job install-macos-arm64: `CMakeLists.txt:43 ... Detent requires C++20 std::jthread`; `.github/workflows/release-install.yml:63-70` | On macOS pass `DETENT_INSTALL_CMAKE_ARGS=-DCMAKE_CXX_FLAGS=-fexperimental-library` (or Homebrew LLVM, as ci.yml's `macos_llvm`); the leg passing is the test. |
| F2 | yes | defect | Docs check gains an unlisted gap from this quest: `GAP source-only flag --version`. main has 2 unlisted; this head has 3. | run 49467801530 check-docs: `35 gaps, 32 listed, 3 unlisted`; main's latest Docs run: `34 gaps, 32 listed, 2 unlisted` | Document `--version` for each binary (or list the gap in the docs check's list if rc5-docs owns the text); check-docs no longer naming it is the test. |
| F3 | yes | gap | check_pins.cmake reads overrides only from CMakeCache.txt and checks only the `*-src` dirs that exist. An override with no cache entry (a normal variable from a toolchain file or `CMAKE_PROJECT_INCLUDE`, or a dependency provider through `CMAKE_PROJECT_TOP_LEVEL_INCLUDES`) leaves no `*-src`, so nothing is checked. probe-pins.sh settles it; its result was not in at handback. | `tests/release/install/check_pins.cmake:9-18,29-31`; job 261214-222432-727451 | Refuse any `_deps/<name>-build` with no pinned `<name>-src`, and refuse a non-empty `CMAKE_PROJECT_TOP_LEVEL_INCLUDES`; add a `test_check_pins.sh` case (a `foo-build` with no `foo-src`) that fails without the fix. |
| F4 | yes | gap | Version identity when not built from a tarball is unproven: A1 builds only from `git archive` exports. No job shows (a) a git-checkout build's `--version`, (b) an incremental build after a commit picking up the new commit (the journal's ruling only), (c) that a build where git refuses the checkout (`sudo make install`) does not turn the binaries into `(unknown)`. In (c), `cmake/Version.cmake:13-19` falls through to the unsubstituted archival, then to `unknown`, and the build-time target rewrites the header. probe-version.sh covers all three; queued at handback. | `cmake/Version.cmake:131-166,193-198`; job 261214-222616-fee3df | If the probe passes, cite it as evidence. If (c) fails: run git as `git -c safe.directory=<source>`, or keep the header when the source has a `.git` but git fails; the probe's case is the fails-without test. |
| N1 | no | gap | lz4 and zstd are manifest entries, but compressors uses the system's when found. The A1 macOS tree links Homebrew `liblz4.1.dylib` 1.11.1 (pin v1.10.0) and `libzstd.1.dylib`, and check_pins passes without saying so. The design accepts system lz4/zstd for Homebrew (formula `depends_on`), so this is the owner's call. | `otool -L .../full/prefix/bin/detent-authority`; A1 configure.log `compressors: found system lz4`; `packaging/homebrew/detent.rb:21-23` | Options: keep and have check_pins print manifest entries it did not find in `_deps`; or set `COMPRESSORS_{LZ4,ZSTD}_PINNED=ON` for release builds. |
| N2 | no | gap | The agent and sdk installs ship authority and relay service units, plists and rc.d scripts for daemons they do not build (pre-existing `install(DIRECTORY packaging/)`, `src/CMakeLists.txt:109`); the profile check covers only `bin/`. | A1 out tree, `agent/prefix/share/detent/systemd/detent-authority.service` | rc5-services owns `packaging/**`; filter by profile there, or keep. |
| N3 | no | gap | release-install.yml runs only on `quest/**`, `mutant/**` and dispatch, with a narrow path filter (not `src/detent_cli/**`, `packaging/**`, other headers): nothing re-runs the install legs on main. | `.github/workflows/release-install.yml:6-23` | Add `main`, or dispatch it at D10's candidate step. |
| N4 | no | nit | The development component (libdetent_reader, `Detent` package) installs only with `DETENT_INSTALL_TESTING=ON`, which in agent also ships libdetent_testing; an sdk configure without that flag installs no library. | `src/detent_reader/CMakeLists.txt:13`; `clean_install.sh:615` | Gate the reader's install on its own option. |
| N5 | no | nit | check_pins ignores untracked files in a dependency (`--untracked-files=no`); a globbing dependency would compile them. | `check_pins.cmake:45` | `--untracked-files=normal`. |
| N6 | no | nit | CI linux-tsan failed `test_reader_core` (a race in `PageTable` teardown in `fork_adoption`, code this quest does not touch); not seen in main's last runs. Not attributed to this quest. | run 49467802082 linux-tsan, `lazy_page_access.cc:167` vs `verified_pages.hh:20` | Hunt row for the lead. |

## Not run

- probe-version.sh and probe-pins.sh results: neither had finished when I handed back (F3 and F4
  stay blocking gaps until their jobs settle them; rerun with the same commands).
- sdk profile with `DETENT_BUILD_TESTS=ON`; Makefiles generator in the install script; the `-D`
  precedence in a full configure (script mode only, in the queued probe).
- The suite at ab2b6a52 (261214-221920-25ed1e) was still running.
- Session: subagent of the lead, not a session titled `detent · reviewer rc5-install correctness`.

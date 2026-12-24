# rc5-install review: correctness

Commit: 6fa60122
Verdict: CHANGES
Date: 2026-12-15

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned.

Closure re-review of round 2's F1-F4 (review at Detent:ab2b6a52), plus round 4's generated-files
split (Detent:f7572a7d), the launcher-free git_version.sh (Detent:e333147c) and the isolated
other-user case (Detent:6b16c682). The code at 6fa60122 equals 3dd272e8 and a4ce535d (`git diff
--stat` outside `.campaign` is empty), so the jobs below are at this code.

## Evidence I relied on

- 261215-030857-6692d2 (git_version.sh at 3dd272e8): 26 PASS lines, read whole. Per generator
  (Ninja, Unix Makefiles): checkout `--version` and `detent_version()` name HEAD; a no-change rebuild
  and a no-change reconfigure compile and link 0 and rewrite no generated file; after a commit only
  `version.cc` compiles and both name the new commit; another user's rebuild names the next commit.
  Then the six script-mode precedence rows.
- Fails-without, both read whole and both diffed against the head code (each touches only
  cmake/Version.cmake): 261215-030900-28a1a0 at Detent:933eceb5 (`file(WRITE)` of the commit header)
  fails exactly the 8 no-change rows (Ninja 4 compiles and links, Make 6, the header rewritten);
  261215-030903-61e84b at Detent:52565259 (git without `-c safe.directory`) fails exactly the 2
  other-user rows with `detent 1.0.0 (unknown)`.
- 261215-030854-2fb19b (clean_install full agent sdk): 11 PASS lines (each binary's `--version`,
  each profile's `detent_version()` and installed `DETENT_VERSION_STRING`). I read its trees: every
  profile installs `include/detent/{reader.h,reader.hh,version.h}`; the installed version.h holds
  the release only and reader.hh includes only reader.h and standard headers.
- 261215-030906-1efb17 (test_check_pins.sh, 15 cases pass). F3's fails-without is
  261214-231442-e6ba86 at Detent:10faba0a, whose check_pins.cmake equals ab2b6a52's and whose
  test_check_pins.sh equals the head's: it fails `toolchain-source-dir`, `project-include`,
  `provider`, `toolchain-provider`, `system`, `untracked`. A3's 261214-231452-313739 at
  Detent:5399a1df differs from the head's check_pins.cmake only by the mutation.
- 261215-030911-9d055e (docs check at the head: no `source-only flag --version`); fails-without
  261214-231517-a465cb at Detent:d9b62f38 (CLI pages as on main): `35 gaps, 32 listed, 3 unlisted`
  and the `--version` gap.
- Release install 49526257582 at Detent:a4ce535d: all four legs green. I read its log: the macOS leg
  passes the jthread configure (F1's failure in 49467801639) with `-fexperimental-library` from
  `DETENT_INSTALL_CMAKE_ARGS`, and git_version.sh passes on Linux x86_64, arm64 and macOS, other-user
  rows included, behind the script's guard that git refuses the checkout.
- 261215-035023-3b57dc (suite, 245/245). 261215-030909-db6b35 (A4).

## What I checked myself

Scripts under `.scratch/detent/review-rc5-install-correctness/`:

- `probe-ccache-clone.sh` (job 261215-050742-057b5a): a two-file C project, no Detent code, with a
  private ccache at `file_clone` true and false; build in one directory, then a fresh directory whose
  source is newer than the cache entry, then two no-change rebuilds, counting compiles.
- The ccache explain probe 261215-015023-899aa5 (the contributor's): every dirty object's mtime
  (1797328596...) predates the fresh `_deps` sources it is compared with (1797329597...), i.e. the
  cache entry's time. This machine's `~/.ccache/ccache.conf` sets `file_clone = true` (ccache
  4.14.1), and the environment sets `CMAKE_{C,CXX}_COMPILER_LAUNCHER=ccache`.
- A1's build.ninja (2fb19b, full): `detent`, `detent-agent`, `detent-authority`, `detent-relay` and
  `libdetent_reader.dylib` each list `libdetent_version.a` as a link input, so a new `version.cc.o`
  relinks every binary and the library; the commit header's rule is the `detent_source_commit` custom
  command with `restat = 1`; the library's link lists `detent_reader_shared.exports` as an implicit
  input (LINK_DEPENDS).
- Every `file(WRITE|CONFIGURE)` and `configure_file` in the project's CMake: the README table's three
  rows are the only build inputs; `exports-without-close.list` and `tls_certificates.cmake` are
  test-time inputs, not build inputs.
- A1's install manifests (2fb19b): what the plain `cmake --install` puts in each prefix (F5).

## Findings

| ID | Blocking | Kind | Finding | Evidence | Fix |
|---|---|---|---|---|---|
| F1 | yes | defect | Closed. macOS gets `-fexperimental-library` through `DETENT_INSTALL_CMAKE_ARGS` in both install steps; the macOS leg is green. Fails without: run 49467801639's macOS leg, red at the jthread configure check. | `.github/workflows/release-install.yml:49-56`; Release install 49526257582 (all four legs) | Confirm with run 49526257582. |
| F2 | yes | defect | Closed. `--version` is on the three CLI pages; the docs check no longer names it. | 261215-030911-9d055e; fails without 261214-231517-a465cb | Confirm with 261215-030911-9d055e. |
| F3 | yes | gap | Closed. check_pins.cmake reads the cache, `_deps` (a `-build` or `-subbuild` without its `-src` is refused) and the file API's `cmakeFiles` (outside input). Each source has its own case. | 261215-030906-1efb17; fails without 261214-231442-e6ba86 (6 cases fail at the old check, same test file) | Confirm with 261215-030906-1efb17. |
| F4 | yes | gap | Closed. git runs with `-c safe.directory=<source>` (command scope, which git honors as protected config with the global and system files gone); another user's rebuild names the commit under both generators, and the script exits 1 unless git really refuses the checkout in that environment, so the row cannot pass vacuously. | 261215-030857-6692d2; fails without 261215-030903-61e84b (2 other-user rows, `(unknown)`); Release install 49526257582 | Confirm with 261215-030857-6692d2. |
| F5 | yes | defect | The release install ships zstd's development files. With `COMPRESSORS_ZSTD_PINNED=ON` (round 3's N1 ruling; clean_install.sh:53), compressors adds facebook/zstd's own CMake, whose install rules have no component, so the plain `cmake --install` puts `lib/libzstd.a`, `include/{zstd,zstd_errors,zdict}.h`, `lib/cmake/zstd/*` and `lib/pkgconfig/libzstd.pc` into every profile's prefix. A release install into `/usr/local` overwrites a system zstd's headers and package config with the pin's. The check sees `bin/` only (clean_install.sh:60-62), so A1 passes it. Present on main only when no system zstd is found; this quest makes it every release build. | 2fb19b: `out/sdk/build/install_manifest.txt` lists the zstd files (also full, agent); `_deps/compressors-src/CMakeLists.txt:99-104` (zstd's `build/cmake` through FetchContent_MakeAvailable) | Test: clean_install.sh asserts each profile's whole installed file list (or at least nothing outside `bin/`, `include/detent*`, `lib/libdetent_*`, `lib/cmake/Detent`, `share/detent`); it fails at this head. Fix options: (a) compressors builds the pinned zstd from its sources as its own static target with no install rules (cpp-libraries); (b) Detent's install rules take named components and the release install asks for those; (c) the owner moves it with `--deferred` to rc5-services or a compressors quest. |
| N1 | no | gap | The ccache workaround (Detent:e333147c) hides nothing in the project. The dirty objects in 899aa5 are third-party `_deps` objects (sha256, random, allocators) and `src/` objects, each carrying the cache entry's mtime, older than the freshly fetched sources; the split alone failed the same 58/7 (cacb72), so no generated file is involved. A user with ccache's default (`file_clone = false`, a copy with a new mtime) does not hit it; one with `file_clone = true` on APFS hits it in any project. Probe 057b5a (no Detent code) was still queued at handback. | 261215-015023-899aa5; 261215-050742-057b5a; `git_version.sh:65` | For the owner, not this quest: this machine's `file_clone = true` makes every fresh build directory with cache hits recompile those objects at every build, Detent's own builds and jobs included; `file_clone = false` (copying sets a new mtime) avoids it. |
| N2 | no | gap | Carried: agent and sdk installs ship authority and relay service files (`install(DIRECTORY packaging/)`); rc5-services owns `packaging/**`. | journal Follow-ups | As before. |
| N3 | no | gap | Carried: release-install.yml runs on `quest/**`, `mutant/**` and dispatch only, never on main. | `.github/workflows/release-install.yml:6-23` | As before. |
| N4 | no | nit | git_version.sh's incremental rows check `detent` and libdetent_reader only; the other binaries rely on the same link dependency (`libdetent_version.a`, read in A1's build.ninja), and clean_install checks each one's `--version` from scratch. | `git_version.sh:43` (`targets`) | Optional: build `all` in one generator and check each binary's `--version` after the commit. |
| N5 | no | gap | CI at a4ce535d (49526258145) was still running at handback with only `macos-x86_64` left; round 3's CI (49486433680) failed there in `test_authority_daemon_stop` ("authority committed application/profile mismatch"), a test this quest does not touch. `land` needs this CI result. | run 49486433680 macos-x86_64 | Lead: read 49526258145 when it ends. |

## Not run

- `probe-ccache-clone.sh` (job 261215-050742-057b5a) was queued behind 17 jobs at handback; rerun or read it to settle N1 with a run (expected: `file_clone=true` rebuilds compile 1 each, `false` compile 0).
- The FreeBSD leg runs clean_install only (no git_version.sh, no Makefiles); nothing here checks
  bmake.
- The other-user case is simulated with `GIT_TEST_ASSUME_DIFFERENT_OWNER`; no run builds as a real
  second account or under `sudo` (modern git trusts a `SUDO_UID` owner anyway).
- No Python or Rust binding build (both link `detent_reader_shared`, which whole-archives
  `detent_version`).
- Session: subagent of the lead, not a session titled `detent · reviewer rc5-install correctness`.

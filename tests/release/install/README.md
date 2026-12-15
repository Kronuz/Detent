# Clean install per profile

The release-1 install checks (`docs/design/release-candidate.md` D1 row 2, D12). They run here as a
campaign job and on each platform in `.github/workflows/release-install.yml`.

```sh
tests/release/install/clean_install.sh full agent sdk OUT
tests/release/install/git_version.sh OUT
tests/release/install/test_check_pins.sh WORK
```

On macOS with libc++ 19, pass `DETENT_INSTALL_CMAKE_ARGS=-DCMAKE_CXX_FLAGS=-fexperimental-library`
(the workflow does).

## Profiles

| Profile | Configure | Installed binaries |
|---|---|---|
| `full` | authority, relay and managed delivery on | `detent`, `detent-agent`, `detent-authority`, `detent-relay` |
| `agent` | authority and relay off, managed delivery on | `detent`, `detent-agent` |
| `sdk` | authority, relay and managed delivery off | `detent`, `detent-agent` (local reads only) |

Every profile builds lz4 and zstd from the manifest's pins (`COMPRESSORS_LZ4_PINNED` and
`COMPRESSORS_ZSTD_PINNED`), never the system's, and also installs the `development` component (`libdetent_reader`, its headers,
`detent/version.h` and the `Detent` CMake package; `libdetent_testing` and its headers in `full` and
`agent`, which build the publication code it needs), with tests, examples and benchmarks off.

## What `clean_install.sh` asserts

For each profile, from `git archive HEAD` (no `.git`, no untracked file):

1. The export's `.git_archival.txt` names HEAD (`.gitattributes` marks it `export-subst`).
2. `check_pins.cmake` passes on the configured build (below).
3. The build and both install steps succeed, and `bin/` holds exactly the profile's binaries.
4. Each binary's `--version` prints `<binary> <MAJOR.MINOR.PATCH> (<commit>)` and exits 0, with the
   version from `project(detent VERSION ...)` and the commit HEAD.
5. `consumer.c`, compiled with `cc` against the installed headers and library, prints
   `detent_version()` and the installed `detent/version.h`'s constants, both
   `<MAJOR.MINOR.PATCH>+<commit>`.

Once per run it also checks the git source: `cmake/Version.cmake` run on the checkout names HEAD.

## The pin check

`check_pins.cmake BUILD MANIFEST` refuses a configured build whose dependencies are not exactly
`cmake/dependencies.json`'s. It reads three things:

1. The cache: a non-empty `FETCHCONTENT_SOURCE_DIR_<NAME>`, `FETCHCONTENT_TRY_FIND_PACKAGE_MODE=ALWAYS`,
   a dependency provider (`CMAKE_PROJECT_TOP_LEVEL_INCLUDES`), and a pinned dependency found on the
   system (`<NAME>_INCLUDE_DIR`, `<NAME>_LIBRARY` or `<name>_DIR` set).
2. `_deps`: each `<name>-src` must be pinned, at its revision, with no edits or untracked files; a
   `<name>-build` or `<name>-subbuild` without its `<name>-src` means the source came from elsewhere
   (an override set as a normal variable, in a toolchain file or a project include). A library's own
   dependency (journal's crc32c) is pinned in the manifest too: Detent's declaration comes first and
   wins, and `tools/check_pins.py` holds the library's declaration to the same commit.
3. Every CMake file the configure read, from the file API's `cmakeFiles` reply: each must be CMake's
   own, in the source tree, under `_deps`, under the build's `CMakeFiles/`, or the toolchain file.
   A provider, a fork or an installed package's configuration read from anywhere else is refused.
   `clean_install.sh` asks for the reply before configuring; without one, the check asks and
   reconfigures the build once.

`test_check_pins.sh` configures a one-dependency project per case: the clean case and a plain
toolchain file pass, and each override (cache, toolchain file, project include, provider from the
cache and from a toolchain file, a system library) and each drift (moved, edited, untracked,
unpinned, nothing fetched) is refused with its message.

## Versions

`project(detent VERSION 1.0.0)` is the one source. `cmake/Version.cmake` takes the commit from git
when the source directory is its repository's top level, else from `.git_archival.txt`, else from
`-DDETENT_SOURCE_COMMIT`, else `unknown`, and writes `detent/version.h` at each build, so a new commit
needs no reconfigure. It runs git with `safe.directory` set to the source, so another user's build of
the checkout (`sudo make install`) reads the commit too, and warns when git cannot read a checkout.

`git_version.sh` checks a git checkout's build with Ninja and Unix Makefiles (sdk profile): `--version`
and `detent_version()` name HEAD; a no-change rebuild compiles nothing; after a new commit an
incremental build names it, and so does a rebuild where git refuses the checkout as another user's
(`GIT_TEST_ASSUME_DIFFERENT_OWNER`). Then the precedence in script mode: a checkout over `-D`, a
tarball inside another checkout, a tarball over `-D`, `-D` and `unknown` with an unsubstituted
`.git_archival.txt`, and a non-hexadecimal `-D` refused. The workflow runs it on Linux and macOS.

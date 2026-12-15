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
3. The build and both install steps succeed, and the prefix holds exactly the files
   `expected/<profile>.txt` names (`@LIBDIR@` is `CMAKE_INSTALL_LIBDIR`, `@SO@` the shared-library
   suffix); a missing or extra file fails with the diff.
4. Each binary's `--version` prints `<binary> <MAJOR.MINOR.PATCH> (<commit>)` and exits 0, with the
   version from `project(detent VERSION ...)` and the commit HEAD.
5. `consumer.c`, compiled with `cc` against the installed headers and library, prints
   `detent_version()`, `<MAJOR.MINOR.PATCH>+<commit>`, and the installed `detent/version.h`'s
   `DETENT_VERSION_STRING`, `<MAJOR.MINOR.PATCH>`.

Once per run it also checks the git source: `cmake/Version.cmake` run on the checkout names HEAD.

## Fetched dependencies install nothing

Every dependency in `cmake/dependencies.json` is added with FetchContent, and a dependency's own
install rules would run with Detent's `cmake --install`. The root `CMakeLists.txt` ends by marking each
populated dependency's directory `EXCLUDE_FROM_ALL`, which drops its install rules (its targets still
build where Detent links them). Set at the end, it covers a dependency whichever file or library made
it available.

| Dependency | Own install rules | Kept out by |
|---|---|---|
| zstd (through compressors, `build/cmake`) | yes, no component: `libzstd.a`, `zstd.h`, `zstd_errors.h`, `zdict.h`, `lib/cmake/zstd`, `libzstd.pc` | `EXCLUDE_FROM_ALL` (compressors marks it too from Kronuz/compressors 4de3c206 on) |
| lz4 (through compressors, `build/cmake`) | yes, skipped by its `LZ4_BUNDLED_MODE` (on as a subproject) | `EXCLUDE_FROM_ALL` too |
| rapidjson, cppcodec (`do-not-configure`) | yes, never configured | nothing to add |
| every Kronuz library (asio has no CMake) | none | `EXCLUDE_FROM_ALL` too |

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

`project(detent VERSION 1.0.0)` is the one source of the release, in `detent/version.h`. The commit
comes from git when the source directory is its repository's top level, else from
`.git_archival.txt`, else from `-DDETENT_SOURCE_COMMIT`, else `unknown`. `cmake/Version.cmake` writes it
into `detent_source_commit.h` at each build, so a new commit needs no reconfigure; one file,
`src/detent_reader/version.cc`, includes it and defines `detent_version()`, and the binaries print
the commit from there, so a new commit recompiles that file and relinks. Git runs with
`safe.directory` set to the source, so another user's build of the checkout (`sudo make install`)
reads the commit too; it warns when git cannot read a checkout.

### Generated files

Every file the project's own CMake writes into a build. Each is written only when its content
changes, so a no-change rebuild or reconfigure compiles and links nothing.

| File | Writer | Dependents | Unchanged content |
|---|---|---|---|
| `generated/include/detent/version.h` (release) | `configure_file`, at configure | the three `main.cc`, `version.cc`; installed | untouched |
| `generated/commit/detent_source_commit.h` (commit) | `file(CONFIGURE)`, at configure and at each build (`detent_source_commit` target) | `version.cc` only | untouched |
| `<library>.exports` (Apple) or `<library>.map` | `detent_export_only`, `file(CONFIGURE)` at configure | the link of `libdetent_reader` and `libdetent_testing` (`LINK_DEPENDS`) | untouched |

Not build inputs: `tests/detent_reader`'s `exports-without-close.list` (configure, read by a test
script), the file API query (`clean_install.sh`), `install_manifest.txt` (`cmake --install`), and
`.git_archival.txt` (a source file `git archive` substitutes).

`git_version.sh` checks a git checkout's build with Ninja and Unix Makefiles (sdk profile): `--version`
and `detent_version()` name HEAD; a no-change rebuild, and a no-change reconfigure and build, compile and
link nothing and rewrite none of the files above; after a new commit an incremental build compiles only
`version.cc` and names the commit, and so does a rebuild where git refuses the checkout as another
user's (`GIT_TEST_ASSUME_DIFFERENT_OWNER`, without the global and system git config). Then the precedence in script mode: a checkout over `-D`, a
tarball inside another checkout, a tarball over `-D`, `-D` and `unknown` with an unsubstituted
`.git_archival.txt`, and a non-hexadecimal `-D` refused. The workflow runs it on Linux and macOS.

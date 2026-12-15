# Clean install per profile

The release-1 install checks (`docs/design/release-candidate.md` D1 row 2, D12). They run here as a
campaign job and on each platform in `.github/workflows/release-install.yml`.

```sh
tests/release/install/clean_install.sh full agent sdk OUT
tests/release/install/test_check_pins.sh WORK
```

## Profiles

| Profile | Configure | Installed binaries |
|---|---|---|
| `full` | authority, relay and managed delivery on | `detent`, `detent-agent`, `detent-authority`, `detent-relay` |
| `agent` | authority and relay off, managed delivery on | `detent`, `detent-agent` |
| `sdk` | authority, relay and managed delivery off | `detent`, `detent-agent` (local reads only) |

Every profile also installs the `development` component (`libdetent_reader`, its headers,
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
`cmake/dependencies.json`'s:

- A live override: a non-empty `FETCHCONTENT_SOURCE_DIR_<NAME>`, or
  `FETCHCONTENT_TRY_FIND_PACKAGE_MODE=ALWAYS`, which would let an installed package stand in.
- A populated `_deps/<name>-src` that the manifest does not pin, that is checked out at another
  commit, or that has tracked edits. A library's own dependency (journal's crc32c) is pinned in the
  manifest too: Detent's declaration comes first and wins, and `tools/check_pins.py` holds the
  library's declaration to the same commit.

`test_check_pins.sh` builds a one-dependency manifest and a build directory per case and expects the
clean case to pass and each drift to be refused with its message.

## Versions

`project(detent VERSION 1.0.0)` is the one source. `cmake/Version.cmake` takes the commit from git
when the source directory is its repository's top level, else from `.git_archival.txt`, else from
`-DDETENT_SOURCE_COMMIT`, else `unknown`, and writes `detent/version.h` at each build, so a new commit
needs no reconfigure.

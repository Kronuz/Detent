# hunt-rust-dependent-rpath review: correctness

Commit: 4c67922418a379f3ea95ece6a3bc73b2df2bc2f3
Verdict: APPROVE
Date: 2027-01-01

## Evidence I relied on

- 270101-111537-50e91e (A1 head, at journal commit 0b2336f8, same code as 4c679224): the log shows
  "no library-path variable in the environment", `dependent: t:rev = 7, revision Some(1)`, exit 0,
  and the binary's two absolute LC_RPATHs (src/detent_reader, src/detent_testing of the job's
  non-default DETENT_BUILD_DIR, so DETENT_BUILD_DIR is honored and canonicalized to absolute).
- 270101-111542-69d694 (A1 fails-without at f36bc07b, main's build.rs and Cargo.toml): the same
  command aborts in dyld, `Library not loaded: @rpath/libdetent_testing.dylib ... no LC_RPATH's
  found`, exit 134. Same check, fails on the load, not at build time.
- 270101-111547-add275 and 270101-111550-ef7465 (A2 head and main): LC_ID_DYLIB
  `@rpath/libdetent_reader.1.dylib` at both; test_reader_scenarios, test_reader_exports,
  test_reader_exports_unlisted, test_testing_exports and detent_rust_test (the crate's own `cargo
  test`) pass at both; detent_rust_test_dependent passes at the head.
- CI run 53168704217 at 01a2c46c (code of 4c679224), green: bindings-ubuntu-24.04 runs
  detent_rust_test_dependent (Test #172) and passes it 3 of 3 under `--repeat until-fail:3`;
  bindings-macos-15 the same (Test #173). run.sh unsets LD_LIBRARY_PATH and RUSTFLAGS and the
  binary exits non-zero unless it reads 7, so the Linux pass is a value read with no library-path
  variable. Logs kept as `ci-linux.log` and `ci-macos.log` in the probe directory.

## What I checked myself

Scripts in `.scratch/detent/review-hunt-rust-dependent-rpath-correctness/` (`probe.sh`).

- Probe 270101-125344-1e916c at 4c679224 (fresh checkout, exit 0), after the fixture's run.sh:
  - P1 passed: a reader-only dependent whose build.rs is the README's snippet extracted verbatim
    (only DEP_DETENT_READER_LIBDIR, no test writer) loads `@rpath/libdetent_reader.1.dylib` through
    its one LC_RPATH and prints `reader-only: t:rev = 7, revision Some(1)` with no DYLD/LD/RUSTFLAGS
    variable: the README's instruction works as a real consumer writes it.
  - P2 passed: the fixture with only DEP_DETENT_READER_TESTING_LIBDIR in its rpath aborts with
    `dyld: Library not loaded: @rpath/libdetent_reader.1.dylib`, exit 134: the reader's own rpath
    is load-bearing. This covers what the fails-without leaves implicit, since that one names
    libdetent_testing, the first library dyld resolves, not the reader of the N2 symptom.
- `otool -L` of the fixture binaries (head and mutant slots): the binary itself loads
  `@rpath/libdetent_testing.dylib` and `@rpath/libdetent_reader.1.dylib`; libdetent_testing.dylib
  links no libdetent_reader (its only LC_RPATH is /usr/local/lib), so the reader resolves through
  the binary's rpath alone.
- Diff scope: `git diff --stat main...4c679224` touches only bindings/rust/** and the journal; no
  file under src/ or cmake/ that sets OUTPUT_NAME, VERSION, SOVERSION or INSTALL_NAME_DIR, so the
  Linux soname cannot change.
- Cargo metadata: `links = "detent_reader"` is the only `links` key in the repository; the crate has
  the build script `links` requires; `cargo:libdir=` and `cargo:testing_libdir=` become
  DEP_DETENT_READER_LIBDIR and DEP_DETENT_READER_TESTING_LIBDIR; `rerun-if-env-changed=DETENT_BUILD_DIR`
  is kept (bindings/rust/build.rs:19). The fixture's own `[workspace]` keeps it out of the crate's
  package; `cargo test` in bindings/rust does not discover it.
- What a dependent writes: a build.rs of three lines turning DEP_DETENT_READER_LIBDIR into
  `-Wl,-rpath`. Cargo gives a dependency no way to add link arguments to another crate's targets,
  and Linux has no install-name equivalent, so a build.rs (or RUSTFLAGS/config, which the quest
  excludes) is the least a dependent can be asked for on both platforms. The README says exactly
  this.
- The fixture checks values it reads (`t:rev` = 7, revision Some(1), writer revision 1) and
  refuses to run when DYLD_LIBRARY_PATH, DYLD_FALLBACK_LIBRARY_PATH or LD_LIBRARY_PATH is set
  (fixtures/dependent/src/main.rs:19-24, 38).

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| N1 | no | nit | this branch | README says cargo hands the directory to "every crate that depends on it"; cargo sets DEP_ variables for direct dependents only, so a binary that reaches detent-rust through an intermediate library crate gets none and must have that crate re-publish it (its own `links` metadata). | bindings/rust/README.md:17 | Say "every crate that depends on it directly", one clause on re-publishing | docs of the dependent mechanism | "" |
| N2 | no | nit | this branch | README gives the installed install name as `libdetent_reader.1.dylib`; it is `@rpath/libdetent_reader.1.dylib` (LC_ID_DYLIB in 270101-111547-add275). | bindings/rust/README.md:31 | Write `@rpath/libdetent_reader.1.dylib` | docs of the dependent mechanism | "" |
| N3 | no | gap | this branch | A2 asks for the Linux soname in a job log before and after; the journal's "Linux soname: CI" cites a log that prints none. The diff touches no file that sets it, so the soname is unchanged by construction. | journal A2 row; `git diff --stat main...4c679224` | Reword the row to cite the diff scope, or print `readelf -d` in the CI leg later | A2 evidence | "" |

## Not run

- A Linux fails-without (main's build.rs on Linux); the quest asks for the mutant on macOS only, and
  CI's Linux pass shows the head works there.
- A dependent of a dependent (N1) as a run; the note rests on cargo's documented DEP_ scope.
- An installed (`cmake --install`) library with a dependent; the quest keeps the installed library
  unchanged and the README defers to the application's own rpath.

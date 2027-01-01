# hunt-rust-dependent-rpath: A binary that depends on detent-rust finds libdetent_reader at launch

Risk: normal. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status hunt-rust-dependent-rpath`.

## Outcome

A binary in another crate that depends on `detent-rust` starts and loads libdetent_reader from the
build directory with no `DYLD_LIBRARY_PATH`, `LD_LIBRARY_PATH` or `RUSTFLAGS`. Today
`bindings/rust/build.rs:18` emits `cargo:rustc-link-arg=-Wl,-rpath,...`, which cargo applies to the
crate's own targets only, so a dependent fails with `Library not loaded:
@rpath/libdetent_reader.1.dylib` (short-string-codec correctness review N2, probe
261229-153920-444ae4, exit 134). The crate's own tests keep passing as they do.

## Acceptance criteria

- A1 A dependent crate committed as a test fixture (under bindings/rust/) builds against
  `detent-rust`, runs, and opens a Reader over a store written by the test writer, checking a
  value it reads, with the library-path variables and `RUSTFLAGS` unset: a job at the head, on
  macOS, and a `--fails-without --commit` job at a mutant with main's build.rs (or main's
  mechanism), failing on the load.
- A2 Nothing else changes (D152): the crate's own tests and the reader's C ABI tests pass; the
  installed library's install name (macOS) and soname (Linux) are what they are on main (show
  them in the job log before and after).
- A3 [artifact] The binding's README (or docs page for Rust) says how a dependent finds the
  library, in present tense.
- A4 [ci] CI is green at the head (its Linux binding legs build and run the fixture, if the
  contributor adds it to CI's existing binding step without changing the workflow's structure;
  else the journal says why not).

## Contracts

The `detent-rust` crate's public API is unchanged. Cargo metadata (`links`, `DEP_*` variables) may
be added; the installed library's name and install name may not change (packaging).

## Decisions

Lead, 2027-01-01: the contributor picks the mechanism (cargo `links` metadata a dependent's build
reads, an absolute install name for the build-tree library only, or another), with the reason in
the journal; one mechanism, no per-platform special case unless the platform forces it. One
correctness review, whose questions: does a dependent work on both macOS and Linux; is the
installed or packaged library unchanged; does the crate's own test path still work.

## May land early

None.

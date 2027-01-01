# hunt-rust-dependent-rpath: journal

State: waiting on jobs 270101-123943-7998b4
Quest: .campaign/detent/quests/hunt-rust-dependent-rpath.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, evidence
round at <sha>, waiting on jobs <ids>, ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Mechanism: `links = "detent_reader"` + `cargo:libdir=` / `cargo:testing_libdir=` metadata from bindings/rust/build.rs; a dependent's build.rs turns DEP_DETENT_READER_LIBDIR into an rpath. Fixture bindings/rust/fixtures/dependent (bin, own workspace), started by run.sh with the library-path variables and RUSTFLAGS unset; CTest `detent_rust_test_dependent` (named so CI's `detent_rust_test` pattern selects it, no workflow change). README at bindings/rust/README.md.
- Mutant for A1 fails-without: refs/mutants/hunt-rust-dependent-rpath (f36bc07be8ea) = head with main's build.rs and Cargo.toml.

## Next

1. Wait for the suite 270101-123943-7998b4 and CI (A4); the correctness reviewer runs at 4c679224: change no code unless it reports a finding.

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
| A1 | head 270101-111537-50e91e: the fixture binary prints `dependent: t:rev = 7, revision Some(1)` with no DYLD/LD/RUSTFLAGS variable (macOS; LC_RPATH of the binary shown). Fails without: 270101-111542-69d694 at refs/mutants/hunt-rust-dependent-rpath (f36bc07be8ea, main's build.rs and Cargo.toml): `dyld: Library not loaded: @rpath/libdetent_testing.dylib ... no LC_RPATH's found`, exit 134 |
| A2 | head 270101-111547-add275: test_reader_scenarios, test_reader_exports, test_reader_exports_unlisted, test_testing_exports, detent_rust_test and detent_rust_test_dependent pass; install name `@rpath/libdetent_reader.1.dylib`, LC_ID_DYLIB as at main (270101-111550-ef7465, same five tests pass, same install name). CMake's library targets are untouched (Linux soname: CI) |
| A3 | `bindings/rust/README.md` ("A crate that depends on detent-rust") |
| A4 | CI at the pushed head (see below) |

## Result

`detent-rust` declares `links = "detent_reader"` and build.rs publishes the reader and test-writer directories as `DEP_DETENT_READER_LIBDIR` and `DEP_DETENT_READER_TESTING_LIBDIR`; a dependent's three-line build.rs turns them into an rpath. Fixture `bindings/rust/fixtures/dependent` (run by `run.sh`, CTest `detent_rust_test_dependent`, selected by CI's existing `detent_rust_test` pattern, workflow unchanged) starts with no library-path variable: passes at the head, aborts on the load at main's build.rs. Docs: `bindings/rust/README.md`. Open: the Linux leg runs in CI only; the site's Rust reference page (outside this quest's file set) does not yet link the README.
Examined, failed at build setup (ninja "unknown target 'test_reader_exports'"), superseded by 270101-111537-50e91e and 270101-111547-add275 (lead waives them at landing): 270101-105018-c2bb87, 270101-105025-ecdde5; also 270101-105022-4f6248 and 270101-105027-94db8a, superseded by 270101-111542-69d694 and 270101-111550-ef7465.
Earlier round (jobs 105018.. to 105027..) failed at my build command (ctest names passed as ninja targets), not at the code.

## Rulings I made

- Mechanism: cargo `links` metadata (DEP_DETENT_READER_LIBDIR) rather than an absolute macOS install name: one mechanism on both platforms, the installed library's install name and soname untouched (an install-name change would be macOS-only and would touch packaging, which the contract forbids). Cost: a dependent adds a three-line build.rs.
- The fixture's build.rs emits the rpath only when the variable is present, so a build without the metadata fails on the load (the N2 symptom), not at build time.
- build.rs canonicalizes the build directory when it exists, so a relative DETENT_BUILD_DIR or `../../build` gives a dependent an absolute rpath.

First round (105018.., 105022.., 105025.., 105027..) failed at the build step: `ninja: unknown target test_reader_exports` (ctest names, not targets; my command, not the code). Resubmitted with CI's three targets.

# hunt-rust-dependent-rpath: journal

State: waiting on jobs 270101-111537-50e91e 270101-111542-69d694 270101-111547-add275 270101-111550-ef7465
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

1. Wait for the jobs (A1 head 50e91e, A1 mutant 4f6248, A2 head add275, A2 main ef7465), fill Evidence and Result.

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
| <A1> | <from `campaign brief`> |

## Result

<When the round's jobs pass: what changed, its measured effect with numbers and the jobs behind them,
and what it leaves open. Results and how it works go in the docs of the repository it changed
(docs/perf/, docs/mechanisms/, a library's own); name them here. `campaign map` shows this.>

## Rulings I made

- Mechanism: cargo `links` metadata (DEP_DETENT_READER_LIBDIR) rather than an absolute macOS install name: one mechanism on both platforms, the installed library's install name and soname untouched (an install-name change would be macOS-only and would touch packaging, which the contract forbids). Cost: a dependent adds a three-line build.rs.
- The fixture's build.rs emits the rpath only when the variable is present, so a build without the metadata fails on the load (the N2 symptom), not at build time.
- build.rs canonicalizes the build directory when it exists, so a relative DETENT_BUILD_DIR or `../../build` gives a dependent an absolute rpath.

First round (105018.., 105022.., 105025.., 105027..) failed at the build step: `ninja: unknown target test_reader_exports` (ctest names, not targets; my command, not the code). Resubmitted with CI's three targets.

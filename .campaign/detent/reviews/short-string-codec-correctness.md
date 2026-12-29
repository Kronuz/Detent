# short-string-codec review: correctness

Commit: 6560c9b4ee5df597139b0650d4e0646a9968a7e1
Verdict: APPROVE
Date: 2026-12-29

APPROVE: lands as is, at this commit's code, with no blocking finding. CHANGES: lands once each
blocking finding's fix and its test pass the suite at the fixed commit; with only nits, an APPROVE.
REJECT: the approach is wrong; the quest is re-planned. APPROVE pending J1 J2: an APPROVE once the
named jobs pass (a fails-without job by failing); the tool settles it, CHANGES naming a job that does
not pass, and reads it pending until then. A job still running is never a gap, nor a CHANGES. A
re-check after an APPROVE covers the diff since that APPROVE's commit; a new class outside the diff is
a new quest or a hunt row, not a CHANGES.

## Evidence I relied on

The round-2 jobs ran at `Detent:cfa0128d`. The only change from there to `Detent:6560c9b4` is the
journal (`git diff --stat cfa0128d 6560c9b4`), so they stand for this head. The mutants' parent,
`Detent:3bedb532`, differs from `Detent:cfa0128d` only in the journal too.

- Suite 261229-144838-a4c7f1: 270 of 270 passed.
- C++ codec 261229-144700-288eff and C++ scenarios 261229-144707-034ee0 passed. So did Python
  261229-144715-c965b7, Rust 261229-144722-18a822 and the A5 allocation check 261229-144729-7f2951
  (the allocation check fails the test if it counts any allocation).
- Each of the seven fails-without jobs exited 8, which is ctest's failure exit, not run.sh's 126
  "no verdict". I read each log for the assertion that killed it:
  - cxx-digit-off-by-one 261229-144739-56acf8: `decode(149094710658345) is not "v2:canary"`.
  - cxx-decode-length 261229-144747-e78449: `decode(-1239343048068525975) accepted`.
  - cxx-fallback 261229-144757-f96872: the `t:not_text` short_string row differs.
  - rust-digit-off-by-one 261229-144806-b2a767: `integration.rs:55`, a scenario value assertion.
  - rust-decode-length 261229-144815-680481 and rust-fallback 261229-144823-6b8646:
    `lib.rs:416`, `assert_eq!(ShortString::from_knob(-1), None)`.
  - python-fallback 261229-144831-c68a59: AssertionError on the `t:not_text` row.

  Each kill is a wrong value, not a build error (risk 5).

## What I checked myself

My scripts are under `.scratch/detent/review-short-string-codec/`. `codec.sh` drives `oracle.py`,
`probe.cc`, `main.rs` and `py_probe.py`. The rerun is
`campaign job submit --quest short-string-codec -- bash <dir>/codec.sh`.

- **Probe 261229-154215-1615a8, at `Detent:6560c9b4`, clean checkout: passed.**
  - **Oracle.** `oracle.py` is an independent oracle. It ranks texts in shortlex order: code =
    S(L-1) + the text's plain base-40 value, with 0-based digits. It does not use the code's
    subtract-one loop. It reproduces issue #104's seven vectors and `u.xn8m0po78h` = INT64_MIN.
  - **Codes (decode).** 748,854 codes, 83,664 of them invalid. They cover S(n)-2..S(n)+2 for
    n = 0..13, which takes in every length transition and the top 12-character code. They also
    cover 0, ±1, -2, INT64_MIN/MAX and their neighbours, 500k uniform 64-bit codes, 20k codes per
    length from 1 to 12, and 50k codes past S(12).
  - **Texts (encode).** 250,024 texts, 87,489 of them refused. They include lengths 13 to 15, and
    50k texts with one character from outside the alphabet: every ASCII byte that is not in it
    (NUL, uppercase, space and DEL among them), é, €, 😀, ı, ſ, U+0080, NBSP and fullwidth A.
    They also include NUL in leading, middle and trailing positions.
  - **Raw bytes, C++ only.** 50,005 byte strings with invalid UTF-8 and high bytes.
  - **Agreement (risks 1 and 2).** C++, Rust and Python each match the oracle byte for byte on
    every decode and encode row.
  - **Exhaustive check.** Codes 0..S(5)-1 in C++, 0..S(4)-1 in Rust and 0..S(3)-1 in Python
    decode in strictly increasing shortlex order (by alphabet index). Each re-encodes to itself,
    and S(n) decodes as n+1 `a`s.
  - **Arithmetic.** C++ was built with `-fsanitize=undefined,unsigned-integer-overflow`: no
    report. Rust was built in debug, so any overflow would panic: no panic.
  - **Python errors.** A lone surrogate raises ValueError. A value outside int64 (2^63, -2^63-1,
    2^64-1) raises OverflowError, and float, bool or None raises TypeError.
- **Compile-time surface (risk 3), `probe.cc`'s static_asserts.** `get_as` still takes every
  integral type: bool, char, signed char, int8, uint16, int, int64, uint64. Its return types are
  unchanged (`get_as<uint8_t>` is `uint8_t`). It now also takes `ShortString`, and still refuses
  double, float, `std::string_view` and `std::string`. `ShortString` is trivially copyable and
  24 bytes. It converts implicitly from neither `const char *` nor `int64_t`, and `encode`/`decode`
  run in a constant expression.
- **Reading the diff (risk 3).**
  - The C++ `get_as` keeps the old integral paths. `knob(T)` is `std::int64_t(value)`, as the old
    cast was.
  - In Rust, `get_as` is unchanged and `ShortString: Knob` only adds an impl to the sealed trait.
  - `include/detent/reader.h`, `src/` and the CLI have no diff (`git diff main...6560c9b4 --
    include/detent/reader.h src/ cli/` is empty), so the C ABI, storage, wire and CLI do not
    change.
  - The scenario file's existing rows are unchanged. The only removed line is its comment,
    rewritten.
- **D274's intent (risk 4).** R3 keeps it. Python has no `get_as` on main: its typed read is one
  method per type, `get_bool`. Issue #104 itself names `get_short_string` as the Python shape.
  `get_short_string` passes the fallback's code to `detent_get` and decodes with
  `value_or(fallback)`, the same contract as C++ `get_as<ShortString>`. The scenario rows check it
  (default, forced group, 100% rollout, -1 to the fallback), and the python-fallback mutant kills
  it. The header fold keeps the public C++ surface in one header-only file with no install-list
  change. No ABI symbol is added.

## Findings

| ID | Blocking | Kind | Introduced | Finding | Evidence | Fix | Class | Regression |
|---|---|---|---|---|---|---|---|---|
| N1 | no | nit | this branch | `get_as<ShortString>` returns the fallback both when the lookup fails and when the code is invalid. Issue #104's option 2 says "distinguish invalid encoding from ordinary lookup failure". The quest's A4 asks for fallback-on-invalid, and docs/design/short-string.md documents `lookup` + `decode` as the way to tell the two apart. So this is as specified, and whether to add a status is the owner's call. Options: (a) keep it as it is, which I recommend because it matches A4 and the integer `get_as`; (b) a later typed status on `lookup`. | include/detent/reader.hh `get_as`; docs/design/short-string.md "Reading one" | none required | read contract | |
| N2 | no | defect | main | A binary that depends on the `detent-rust` crate fails at launch with `Library not loaded: @rpath/libdetent_reader.1.dylib`. The cause is `build.rs`'s `cargo:rustc-link-arg=-Wl,-rpath,...`: cargo applies that link argument only to the crate's own targets, never to dependents. My first probe failed this way. Its rerun with an explicit `RUSTFLAGS` rpath passed, so the failure is not in this quest's code. Hunt candidate. | probe 261229-153920-444ae4 (exit 134, dyld); bindings/rust/build.rs:18 | a `links` key plus `cargo:rustc-link-search` (or documenting the rpath) | rust packaging | |

## Not run

- CI at `Detent:6560c9b4`: CI and Release install were still queued when I wrote this. A7's CI
  half is `campaign land`'s gate, not this review's.
- Linux and the sanitizer flavors are left to CI. My probe ran on macOS with Apple clang 17
  only.
- I did not rerun any of the contributor's jobs.

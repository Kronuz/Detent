# short-string-codec: journal

State: ready to land: round 2 passed at cfa0128d (13 of 13 as required), correctness APPROVE at 6560c9b4 (accepted); CI green but macos-arm64, which had no runner (rerun queued)
Quest: .campaign/detent/quests/short-string-codec.md (the lead's; never edit it)

Keep this current and commit it with the work, so a fresh contributor can continue. `campaign
status` reads State and the first step under Next. State is one of: working, waiting on jobs <ids>,
ready for review, fixing <findings>, blocked on <who>: <what>.

## Doing

One entry (a `-` bullet) per step, newest last; the live part of this journal (State, Next, Evidence,
open findings) stays under about 150 lines: `campaign journal <id> --trim` moves old entries out.

- Round 1 code written: `include/detent/short_string.hh` (detent::ShortString), `reader.hh` get_as
  over a `Knob` concept, Rust `ShortString: Knob`, Python `get_short_string` + `encode_short_string`
  / `decode_short_string`, golden file `bindings/tests/short_string.json`, scenario rows
  (`type: short_string`), allocation check in `test_reader_syscalls`, docs/design + docs/mechanisms.
  Probe 261229-125459-08b386 (run.sh: test_short_string, test_reader_scenarios, test_reader_syscalls,
  Python, Rust; until-fail:3) passed at `Detent:71059237`. Mutants at refs/mutants/short-string-codec/
  (pushed): cxx-digit-off-by-one c4af3783, cxx-decode-length 33eadce0, cxx-fallback b4f73d1d,
  rust-digit-off-by-one 5bcb6059, rust-decode-length f9602025, rust-fallback ff920e58,
  python-fallback 60eb9072. Script: .scratch/short-string-codec/mutants.py (untracked).
- Round 1 jobs: all 5 head jobs and 7 fails-without passed (each mutant killed by value: e.g.
  cxx-digit "decode(149094710658345) is not v2:canary", cxx-decode-length "decode(-1239343048068525975)
  accepted", fallback mutants on the t:not_text row). Suite 261229-133742-230f4a failed 1 of 270:
  test_installed_testing_component, "fatal error: 'detent/short_string.hh' file not found" (the
  installed reader.hh included a header the install list lacks).
- Round 2 (msg-1644 answered by the lead: fold): ShortString moved into include/detent/reader.hh,
  short_string.hh deleted (`Detent:514b033b`); main merged (`Detent:3bedb532`). Mutants remade at
  3bedb532 and force-pushed: cxx-digit-off-by-one 59af9a84, cxx-decode-length dcc0b28d, cxx-fallback
  5aa3e34b, rust-digit-off-by-one e8758d2e, rust-decode-length 96174650, rust-fallback b44af6d4,
  python-fallback 57f325db.

## Next

1. `campaign wait --quest short-string-codec`; read each log whole (grep FAIL/terminating/panicked).
   All pass: paste `campaign brief`'s Evidence table here, write the Result (below), State "ready for
   review"; the lead runs the correctness review. A suite failure: check it at main's commit first.
2. CI: the branch is pushed at the round-2 head; A7 also needs CI green there.

## Blocked on

Nothing. msg-1644: the lead ruled the fold (no install-list change; tests/release/** is
operator-input-doors'); done in `Detent:514b033b`, docs name reader.hh.

## Evidence

Jobs prove criteria by their tags (`--for A1`); paste `campaign brief`'s generated table here.
Write the rows of [artifact], [decision] and [manual] criteria (a `path`, a decision id, who
checked what). A row cites only what proves its criterion: every job it names passed at the code,
or is a fails-without result that still holds; a proof job still running stays in its row, where
`land` waits for it. Name the other jobs you examined, failures included, below the table (`campaign brief`
lists failed jobs no journal names), and answer each message by its id (msg-N).

| Criterion | Evidence |
|---|---|
| A1 | `docs/design/short-string.md` ("The alphabet's order is the encoding", "**Length.**", "**Bits.**", "**Invalid.**", "**No type tag.**", "## Golden vectors"); `docs/mechanisms/short-string.md` ("# Reading a knob as a short string") |
| A2 | C++ 261229-144700-288eff, Python 261229-144715-c965b7, Rust 261229-144722-18a822 (pending) |
| A3 | the same three (pending) |
| A4 | C++ 261229-144707-034ee0, Python 261229-144715-c965b7, Rust 261229-144722-18a822 (pending) |
| A5 | 261229-144729-7f2951 (pending) |
| A6 | fails-without: cxx-digit-off-by-one 261229-144739-56acf8, cxx-decode-length 261229-144747-e78449, cxx-fallback 261229-144757-f96872, rust-digit-off-by-one 261229-144806-b2a767, rust-decode-length 261229-144815-680481, rust-fallback 261229-144823-6b8646, python-fallback 261229-144831-c68a59 (pending) |
| A7 | suite 261229-144838-a4c7f1 (pending); CI at the pushed head |

Examined: round 1 (`Detent:e023f28d`): 12 targeted jobs passed (261229-133756-b1f310 .. 261229-133914-5ca41a); suite 261229-133742-230f4a failed on test_installed_testing_component (short_string.hh not installed), fixed by the fold. Probe 261229-125459-08b386 passed at `Detent:71059237`; probe 261229-125150-33fedc cancelled (superseded).

## Result

`detent::ShortString` in include/detent/reader.hh: the #104
bijective base-40 codec (encode/decode -> optional, 24-byte owning value), read by
`get_as<ShortString>` over a `detent::Knob` concept; Rust `ShortString: Knob`; Python
`get_short_string`, `encode_short_string`, `decode_short_string`. Golden file
bindings/tests/short_string.json (53 vectors, 14 refused texts, 4 refused codes) run by all three;
short_string scenario rows; allocation check over 1M warm reads. Docs: docs/design/short-string.md,
docs/mechanisms/short-string.md. No storage, wire, C ABI or CLI change.
Round 2 (cfa0128d): suite 261229-144838-a4c7f1, C++, Python, Rust and A5 jobs passed; the seven
fails-without mutants each failed by a value assertion (exit 8). The correctness review (Detent:6560c9b4)
matched all three languages against an independent oracle on 748,854 codes and 250,024 texts.

## Rulings I made

- R1 Type name `detent::ShortString`, a class holding (int64 code, 12 bytes, uint8 size), 24 bytes;
  built only by `encode`/`decode` (std::optional) or default (empty, 0). Equality is by code.
  `view() const&&` deleted (no dangling view of a temporary); `operator==(ShortString, string_view)`
  covers comparisons on temporaries.
- R2 C++ `get_as` is constrained by a `detent::Knob` concept (integral or ShortString), the name of
  Rust's trait; a private `knob(T)` gives the fallback's int64 so the body stays one flat chain.
- R3 Python has no `get_as` (its typed read is `get_bool`): the short-string read is
  `get_short_string(name, fallback: str, hash, switch_value) -> str`, following that shape; codec
  functions `encode_short_string` / `decode_short_string` (ValueError when invalid; decode's
  OverflowError outside int64, TypeError for non-int/bool, as `get`'s fallback).
- R4 Encode's overflow guard from #104's reference is dropped: the 12-character check bounds the code
  by S(12) - 1 < 2^64, so the guard is unreachable.
- R5 Python's codec is the C++ header compiled into the extension; Rust reimplements it (no C ABI
  change allowed), so mutants cover both implementations.
- R6 test_detent.py is not ruff-formatted at main (233-line format diff; two ruff-check findings, both
  pre-existing at lines 35 and the threads test). I keep its hand style and leave those; the new
  blocks add no ruff-check finding.
- R8 (lead's ruling on msg-1644) ShortString lives in reader.hh beside Lookup: the public C++ surface
  stays one header and the install lists are unchanged.
- R7 Golden file sits beside scenarios.json; Rust reads it via CARGO_MANIFEST_DIR, Python via
  `__file__`, C++ via a CTest argument (no CMake change in the bindings).

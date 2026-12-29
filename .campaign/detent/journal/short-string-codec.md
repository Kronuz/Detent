# short-string-codec: journal

State: ready for review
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

## Next

1. Probe job: build + run test_short_string, test_reader_scenarios, test_reader_syscalls, Python, Rust.
2. Mutant commits under refs/mutants/short-string-codec/ (C++ and Rust: off-by-one digit, decode length
   check, fallback on invalid code; Python: fallback), then the round's evidence jobs.

## Blocked on

msg-1644 (to the lead, not blocking the code): add src/detent_reader/CMakeLists.txt and
tests/release/install/expected/{sdk,agent,full}.txt to the file set so the installed SDK ships
include/detent/short_string.hh beside reader.hh (which includes it). Alternative: fold ShortString into
reader.hh. Until ruled, an installed reader.hh does not compile without the new header.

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
- R7 Golden file sits beside scenarios.json; Rust reads it via CARGO_MANIFEST_DIR, Python via
  `__file__`, C++ via a CTest argument (no CMake change in the bindings).

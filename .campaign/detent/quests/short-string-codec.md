# short-string-codec: short string-valued knobs as one integer (D274, issue #104 step 1)

Risk: high. The lead writes this quest; contributors read it and never edit it. Its machine state
(status, branch, checks, reviews) is in `state.json`: `campaign status short-string-codec`.

## Outcome

A knob still holds one signed 64-bit integer (D65 stands). A caller can read it as a short string through the reader's existing conversion, `get_as`, in C++, Python and Rust. The codec is issue Kronuz/Detent#104's: bijective base-40 over the alphabet `abcdefghijklmnopqrstuvwxyz0123456789_-.:` (digit = index + 1), the empty string is 0, at most 12 characters, all 64 bits used (the signed value is the bit pattern of the unsigned code), and any code that decodes past 12 characters is invalid. The alphabet's order is part of the contract from the first landing. Nothing else changes: no storage, page, wire, journal, C ABI or CLI change; evaluation, rollouts and fallbacks stay integer-only. A read as a short string returns an owning fixed-capacity value, never a view into a mapped page, and a warm read allocates nothing.

## Acceptance criteria

- A1 [artifact] docs/design/short-string.md states the alphabet, the digit mapping, the length policy, the signed bit representation, what "invalid" means for encode and decode, that the value carries no type tag (an integer may decode as text; 0 is both), and the golden vectors; docs/mechanisms/short-string.md says how a caller reads one.
- A2 One golden-vector file under bindings/tests/ (the shared scenarios or its own JSON) holds at least issue #104's seven vectors (empty, `a`, `aa`, `hello`, `us-west-2`, `v2:canary`, `::::::::::::`) plus the boundaries: the largest 12-character code, the first code past it, `aaaaaaaaaaaa`, -1 and INT64_MIN. C++, Python and Rust each pass it, encode and decode, from the same file (a job per language).
- A3 Each language rejects, by value: 13 characters, a character outside the alphabet (uppercase, space, NUL), and every code past S(12) on decode; and round-trips 100,000 random valid strings and accepts no raw code that does not re-encode to itself (a job).
- A4 The reader reads a knob as a short string through `get_as` (C++ `get_as<detent::ShortString>` or the type the design names; Rust through the `Knob` trait; Python through its `get_as`), with the existing status and fallback contract: a value that is not a valid code returns the fallback, as an out-of-range integer does today. A scenario test sets a knob to `us-west-2`'s code by default, by a forced group override and by a percentage rollout, and reads the text back in all three languages (a job).
- A5 A warm `get_as` short-string read allocates nothing (the reader's existing allocation check, extended to it; a job).
- A6 Each criterion's test fails without its code: a `--fails-without` job at a mutant commit under refs/mutants/short-string-codec/ for the codec (an off-by-one digit), for decode's length check, and for the fallback on an invalid code.
- A7 The suite check passes at the landed code, and CI is green.

## Contracts

detent:short-string (the encoding: alphabet, mapping, length, bit representation), frozen at landing.

## Decisions

Owner, 2026-12-29 (D274): step 1 of issue #104, the 64-bit codec only. Step 2 (CLI and publisher string input, its JSON syntax) waits for operator-input-doors and the owner's ruling on the syntax. 128-bit values are parked. One correctness review before landing: the encoding is permanent once a value is stored, so the review checks the golden vectors and the decode bounds by its own probes.

## May land early

None.

## Tasks

None.

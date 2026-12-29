> Status: CURRENT (2026-12-29) Short strings, D274 (`docs/design/short-string.md`).

# Reading a knob as a short string

A knob that holds a short string holds its code, an ordinary integer: `us-west-2` is
140896577249549. The publisher sets the integer (by default, group override or rollout, as any
knob); a caller reads it back as text through the typed read. Code: `include/detent/short_string.hh`
(the codec), `include/detent/reader.hh` (`get_as`), `bindings/rust/src/lib.rs`,
`bindings/python/detent_python.cc`.

## C++

```cpp
#include "detent/reader.hh"

const auto fallback = *detent::ShortString::encode("us-east-1");
const auto region = reader.get_as<detent::ShortString>("payments:region", fallback, user_id);
connect(region.view());                    // std::string_view into `region`, which owns the bytes
```

`get_as<detent::ShortString>` makes one `detent_get` call with the fallback's code and decodes the
answer into the returned object; a value past 12 characters returns `fallback`. `ShortString` is a
24-byte value: no allocation, no page reference. `view()` is refused on a temporary, so keep the
result in a variable. `encode` and `decode` return `std::nullopt` for an invalid text or code;
`code()` is the integer to publish.

## Rust

```rust
use detent::ShortString;

let fallback = ShortString::encode("us-east-1").unwrap();
let region = reader.get_as("payments:region", fallback, Some(user_id), None);
connect(region.as_str());
```

`ShortString` implements `Knob`, so `get_as` reads it with the same fallback contract as `bool`
and the integers. It is `Copy`, compares with `&str`, and prints as its text.

## Python

```python
region = reader.get_short_string("payments:region", "us-east-1", hash=user_id)  # -> str
detent.encode_short_string("us-west-2")         # 140896577249549, the integer to publish
detent.decode_short_string(140896577249549)     # "us-west-2"
```

A fallback that is not a short string raises `ValueError`; `decode_short_string` raises
`ValueError` for a code past 12 characters and `OverflowError` outside int64.

## Publishing one

Until the publisher takes text (step 2 of issue #104), publish the code as the integer: the codec
functions above give it, and `bindings/tests/short_string.json` lists the vectors. The `detent get`
CLI prints the integer.

## Tests

- `test_short_string` (C++), `detent_rust_test`'s `short_string.rs` and `detent_python_test`'s
  `test_short_string_*`: the golden vectors, the refused texts and codes, every code within 4,096 of
  S(12), 2^63, 2^64 and 0, and 100,000 random texts and 200,000 random codes (each accepted code
  re-encodes to itself).
- `bindings/tests/scenarios.json`'s `short_string` rows, run by all three: `us-west-2` by default,
  by a forced group override and by a 100% rollout; the fallback for a missing knob, a name outside
  the handle, and the invalid code -1; plain integers read as text (2 is `b`).
- `test_reader_syscalls`: no allocation across 1M warm `get_as<ShortString>` reads.

# Short strings (D274)

A knob holds one signed 64-bit integer ([one-knob-type.md](one-knob-type.md), D65). A caller may
read that integer as a short string: up to 12 characters of a fixed 40-character alphabet, written
as one bijective base-40 number. Nothing about the knob changes. Storage, pages, the wire, the
journal, the C ABI and the CLI carry the integer as today, and evaluation, rollouts and fallbacks
select one integer as today. The codec lives at the reader's typed read, `get_as`, and nowhere
else. This note is the contract `detent:short-string`; it is frozen once a value is stored. The
proposal is issue Kronuz/Detent#104, step 1.

## The encoding

Alphabet, in order (the order is the encoding):

```text
abcdefghijklmnopqrstuvwxyz0123456789_-.:
```

A character's digit is its index in the alphabet plus one, so `a` is 1 and `:` is 40. A text
`c1 c2 ... cn` encodes to the unsigned number

```text
code = (...((d(c1)) * 40 + d(c2)) * 40 + ...) * 40 + d(cn)        (the empty text is 0)
```

Decoding repeats, while the number is not zero: subtract one, take the remainder modulo 40 as the
last character's index, divide by 40. Because no digit is zero, each text has exactly one code and
leading `a` characters are kept (`a` is 1, `aa` is 41); no length field is needed.

**Length.** S(L) = 1 + 40 + ... + 40^L counts the texts of at most L characters. S(12) =
17,207,401,025,641,025,641 is below 2^64 and S(13) is not, so every text of at most 12 characters
has a 64-bit code and 12 is the limit. The largest code, `::::::::::::`, is S(12) - 1.

**Bits.** The knob's signed value is the bit pattern of the unsigned code (two's complement, a
`bit_cast`). Codes from 2^63 up are negative values: `::::::::::::` is -1239343048068525976, and
INT64_MIN is `u.xn8m0po78h`. Keeping codes nonnegative would cap texts at 11 characters.

**Invalid.** Encode refuses a text longer than 12 characters, even one whose number would fit,
and a text with any character outside the alphabet: uppercase, space, NUL, any non-ASCII byte.
Decode refuses every value whose unsigned code is S(12) or more: those numbers would decode past 12
characters. They are the signed values from -1239343048068525975 (S(12), the code 13 `a`s would
have) through -1. Every other value decodes, and re-encodes to itself.

**No type tag.** The bits say nothing about whether a knob is text. An ordinary integer may decode
as a valid text (2 is `b`, 25 is `y`), and 0 is both the empty text and the number zero. Reading a
knob as a short string is the caller's choice of interpretation, not inference. A typed publisher
schema would be a separate design.

## Golden vectors

`bindings/tests/short_string.json` holds them; the C++, Python and Rust tests read that one file.
Among them:

| Text | Signed value |
|---|---:|
| empty | 0 |
| `a` | 1 |
| `aa` | 41 |
| `hello` | 20819695 |
| `us-west-2` | 140896577249549 |
| `v2:canary` | 149094710658345 |
| `aaaaaaaaaaaa` | 430185025641025641 |
| `::::::::::::` (S(12) - 1) | -1239343048068525976 |
| `u.xn8m0po78h` | -9223372036854775808 (INT64_MIN) |
| `u.xn8m0po78g` | 9223372036854775807 |
| refused: S(12), 13 `a`s | -1239343048068525975 |
| refused | -1 |

The file also has each single character (pinning the alphabet's order) and the refused texts.

## Reading one

The read is the reader's existing typed conversion. C++: `get_as<detent::ShortString>(name,
fallback, hash, switch)`. Rust: `ShortString` implements the `Knob` trait, so `get_as::<ShortString>`
reads it. Python's typed reads are one method per type (`get_bool`), so the read is
`get_short_string(name, fallback, hash=None, switch_value=None) -> str`, with `encode_short_string`
and `decode_short_string` for the codec alone.

The fallback is a `ShortString` (in Python a `str` that encodes; one that does not raises
`ValueError`, as an int fallback outside int64 raises `OverflowError`). The lookup passes the
fallback's code to the core, so any lookup failure returns the fallback; a value that is not a valid
code also returns the fallback, as an integer out of `T`'s range does for an integer `T`. A caller
that must tell the two apart reads `lookup` and decodes the integer itself.

## Shape

`detent::ShortString` (`include/detent/reader.hh`, beside `Reader`; header-only and `constexpr`) is a
validated pair of a code and its text: an `int64` code, 12 bytes and a length, 24 bytes in all.
It is the only way to hold one: `encode(text)` and `decode(code)` return `std::optional`, and the
default value is the empty text. It owns its bytes, so a read never returns a view into a mapped
page, and a warm read allocates nothing. `view()` returns the text while the object lives and is
deleted on a temporary, so `get_as<ShortString>(...).view()` cannot dangle. Rust's `ShortString`
is the same shape (`encode`, `decode`, `code`, `as_str`; `Copy`, as `Knob` requires). Python's
codec is the C++ class compiled into the extension.

## Outside this note

String input at the publisher and the CLI (step 2 of #104, with its JSON syntax) waits for its own
ruling. A 128-bit knob, which would carry 24 characters, is parked.

//! detent::ShortString against bindings/tests/short_string.json, the golden vectors C++ and Python also
//! run (docs/design/short-string.md), plus 100,000 random texts and 100,000 random codes each way.
use detent::ShortString;
use serde_json::Value as Json;

/// Unsigned codes below S(12) = 1 + 40 + ... + 40^12 decode; the rest are past 12 characters.
const S12: u64 = 17_207_401_025_641_025_641;

/// SplitMix64: a seeded, dependency-free source for the random rows.
struct Random(u64);

impl Random {
    fn next(&mut self) -> u64 {
        self.0 = self.0.wrapping_add(0x9e37_79b9_7f4a_7c15);
        let mut z = self.0;
        z = (z ^ (z >> 30)).wrapping_mul(0xbf58_476d_1ce4_e5b9);
        z = (z ^ (z >> 27)).wrapping_mul(0x94d0_49bb_1331_11eb);
        z ^ (z >> 31)
    }
    fn below(&mut self, n: u64) -> u64 {
        self.next() % n
    }
}

fn check_decode(code: i64, place: &str) {
    let got = ShortString::decode(code);
    assert_eq!(got.is_some(), (code as u64) < S12, "{place}: decode({code})");
    if let Some(text) = got {
        assert_eq!(text.code(), code, "{place}: decode({code}) keeps its code");
        let again = ShortString::encode(text.as_str()).map(|s| s.code());
        assert_eq!(again, Some(code), "{place}: decode({code}) = {text:?} re-encodes");
    }
}

#[test]
fn golden_vectors() {
    let path = concat!(env!("CARGO_MANIFEST_DIR"), "/../tests/short_string.json");
    let table: Json = serde_json::from_str(&std::fs::read_to_string(path).unwrap()).unwrap();
    assert_eq!(table["alphabet"].as_str(), Some(ShortString::ALPHABET));
    assert_eq!(table["max_size"].as_u64(), Some(ShortString::MAX_LEN as u64));
    assert_eq!(table["largest_code"].as_i64(), Some((S12 - 1) as i64));
    assert_eq!(table["first_invalid_code"].as_i64(), Some(S12 as i64));
    for v in table["vectors"].as_array().unwrap() {
        let (text, code) = (v["text"].as_str().unwrap(), v["code"].as_i64().unwrap());
        let encoded = ShortString::encode(text).unwrap_or_else(|| panic!("encode({text:?}) refused"));
        assert_eq!(encoded.code(), code, "encode({text:?})");
        assert_eq!(encoded.as_str(), text, "encode({text:?}) keeps its text");
        let decoded = ShortString::decode(code).unwrap_or_else(|| panic!("decode({code}) refused"));
        assert_eq!(decoded, encoded, "decode({code})");
        assert_eq!(decoded, text, "decode({code})");
    }
    for v in table["invalid_texts"].as_array().unwrap() {
        let text = v.as_str().unwrap();
        assert_eq!(ShortString::encode(text), None, "encode({text:?}) accepted");
    }
    for v in table["invalid_codes"].as_array().unwrap() {
        let code = v.as_i64().unwrap();
        assert_eq!(ShortString::decode(code), None, "decode({code}) accepted");
    }
}

#[test]
fn boundaries() {
    for d in 0..4096u64 {
        check_decode((S12 - 1 - d) as i64, "below S(12)");
        check_decode((S12 + d) as i64, "past S(12)");
        check_decode((u64::MAX - d) as i64, "below 2^64");
        check_decode(((1u64 << 63) + d) as i64, "from i64::MIN");
        check_decode(d as i64, "from 0");
    }
}

#[test]
fn random_round_trips() {
    let mut random = Random(104);
    let alphabet = ShortString::ALPHABET.as_bytes();
    for _ in 0..100_000 {
        let len = random.below(ShortString::MAX_LEN as u64 + 1) as usize;
        let text: String = (0..len).map(|_| alphabet[random.below(40) as usize] as char).collect();
        let encoded = ShortString::encode(&text).unwrap_or_else(|| panic!("encode({text:?}) refused"));
        assert_eq!(ShortString::decode(encoded.code()).map(|s| s.to_string()), Some(text.clone()));
        let longer = format!("{text}{}", "a".repeat(ShortString::MAX_LEN + 1 - len));
        assert_eq!(ShortString::encode(&longer), None, "encode({longer:?}) accepted 13 characters");
    }
    for _ in 0..100_000 {
        check_decode(random.next() as i64, "random code");
        check_decode((S12 + random.below(u64::MAX - S12 + 1)) as i64, "random code past S(12)");
    }
}

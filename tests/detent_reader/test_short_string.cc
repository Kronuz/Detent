// detent::ShortString against bindings/tests/short_string.json, the golden vectors Python and Rust also
// run (docs/design/short-string.md), plus 100,000 random texts and 100,000 random codes each way.
// Usage: test_short_string short_string.json
#include "detent/short_string.hh"
#include <rapidjson/document.h>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
using detent::ShortString;

[[noreturn]] void fail(const std::string &what) { throw std::runtime_error(what); }

// The contract at compile time: the issue's vectors and both sides of the 12-character boundary.
constexpr std::int64_t code_of(std::string_view text) { return ShortString::encode(text)->code(); }
static_assert(code_of("") == 0 && code_of("a") == 1 && code_of("aa") == 41 && code_of("hello") == 20819695);
static_assert(code_of("us-west-2") == 140896577249549 && code_of("v2:canary") == 149094710658345);
static_assert(code_of("::::::::::::") == -1239343048068525976);
static_assert(ShortString::decode(-1239343048068525976)->size() == 12);
static_assert(!ShortString::decode(-1239343048068525975) && !ShortString::decode(-1));
static_assert(!ShortString::encode("aaaaaaaaaaaaa") && !ShortString::encode("A"));

// Unsigned codes below S(12) = 1 + 40 + ... + 40^12 decode; the rest are past 12 characters.
constexpr std::uint64_t s12 = 17207401025641025641ull;

std::string show(std::string_view text) {
	std::string out = "\"";
	for (const char ch : text)
		out += ch >= 0x20 && ch < 0x7f ? std::string(1, ch) : "\\x" + std::to_string(std::uint8_t(ch));
	return out + "\"";
}

void check_decode(std::int64_t code, const std::string &where) {
	const auto got = ShortString::decode(code);
	const bool valid = std::uint64_t(code) < s12;
	if (got.has_value() != valid)
		fail(where + ": decode(" + std::to_string(code) + ") " + (valid ? "refused a valid code" : "accepted"));
	if (!got)
		return;
	if (got->code() != code)
		fail(where + ": decode(" + std::to_string(code) + ") keeps code " + std::to_string(got->code()));
	const auto again = ShortString::encode(got->view());
	if (!again || again->code() != code)
		fail(where + ": decode(" + std::to_string(code) + ") = " + show(got->view()) + " does not re-encode to it");
}
} // namespace

int main(int argc, char **argv) {
	if (argc != 2)
		fail("usage: test_short_string short_string.json");
	std::ifstream in(argv[1]);
	std::stringstream contents;
	contents << in.rdbuf();
	rapidjson::Document doc;
	doc.Parse(contents.str().c_str());
	if (doc.HasParseError() || !doc.IsObject())
		fail("short_string.json does not parse");

	if (std::string_view(doc["alphabet"].GetString()) != ShortString::alphabet)
		fail("the alphabet differs from short_string.json's");
	if (doc["max_size"].GetUint() != ShortString::max_size)
		fail("max_size differs from short_string.json's");
	if (doc["largest_code"].GetInt64() != std::int64_t(s12 - 1) || doc["first_invalid_code"].GetInt64() != std::int64_t(s12))
		fail("S(12) differs from short_string.json's");

	std::size_t vectors = 0;
	for (const auto &v : doc["vectors"].GetArray()) {
		const std::string_view text(v["text"].GetString(), v["text"].GetStringLength());
		const auto code = v["code"].GetInt64();
		const auto encoded = ShortString::encode(text);
		if (!encoded || encoded->code() != code || encoded->view() != text)
			fail("encode(" + show(text) + ") is not " + std::to_string(code));
		const auto decoded = ShortString::decode(code);
		if (!decoded || decoded->view() != text || decoded->code() != code || !(*decoded == *encoded))
			fail("decode(" + std::to_string(code) + ") is not " + show(text));
		++vectors;
	}
	for (const auto &v : doc["invalid_texts"].GetArray()) {
		const std::string_view text(v.GetString(), v.GetStringLength());
		if (ShortString::encode(text))
			fail("encode(" + show(text) + ") accepted");
		++vectors;
	}
	for (const auto &v : doc["invalid_codes"].GetArray()) {
		if (ShortString::decode(v.GetInt64()))
			fail("decode(" + std::to_string(v.GetInt64()) + ") accepted");
		++vectors;
	}

	// Every code within 4,096 of the boundary, and of both ends of the signed range.
	for (std::uint64_t d = 0; d != 4096; ++d) {
		check_decode(std::int64_t(s12 - 1 - d), "below S(12)");
		check_decode(std::int64_t(s12 + d), "past S(12)");
		check_decode(std::int64_t(~std::uint64_t(0) - d), "below 2^64");
		check_decode(std::int64_t((std::uint64_t(1) << 63) + d), "from INT64_MIN");
		check_decode(std::int64_t(d), "from 0");
	}

	std::mt19937_64 random(104);
	std::uniform_int_distribution<std::size_t> length(0, ShortString::max_size), pick(0, ShortString::alphabet.size() - 1);
	for (int i = 0; i != 100'000; ++i) {
		std::string text(length(random), ' ');
		for (auto &ch : text)
			ch = ShortString::alphabet[pick(random)];
		const auto encoded = ShortString::encode(text);
		if (!encoded)
			fail("encode(" + show(text) + ") refused a valid text");
		const auto decoded = ShortString::decode(encoded->code());
		if (!decoded || decoded->view() != text)
			fail("encode(" + show(text) + ") does not round-trip");
		std::string longer = text + std::string(ShortString::max_size + 1 - text.size(), 'a');
		if (ShortString::encode(longer))
			fail("encode(" + show(longer) + ") accepted 13 characters");
	}
	// Raw codes: uniform over 64 bits, and uniform over the invalid range [S(12), 2^64).
	std::uniform_int_distribution<std::uint64_t> past(s12, ~std::uint64_t(0));
	for (int i = 0; i != 100'000; ++i) {
		check_decode(std::int64_t(random()), "random code");
		check_decode(std::int64_t(past(random)), "random code past S(12)");
	}
	std::cout << "ok: " << vectors << " vectors, 20,480 boundary codes, 100,000 random texts, 200,000 random codes\n";
	return 0;
}

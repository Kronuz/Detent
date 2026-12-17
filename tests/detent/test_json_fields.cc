// The shared field check: its refusals name the field, escaped and capped.
#include "detent/json_fields_internal.hh"
#include <cstdlib>
#include <iostream>
#include <rapidjson/document.h>

namespace {
using detent::internal::field;
using detent::internal::fields;
using Object = rapidjson::Document;

void expect(bool value, int line) {
	if (!value) {
		std::cerr << "json fields invariant at " << line << '\n';
		std::exit(1);
	}
}
#define EXPECT(x) expect((x), __LINE__)

Object parse(const char *json) {
	Object object;
	object.Parse(json);
	EXPECT(!object.HasParseError());
	return object;
}
template <class F> std::string refusal(F &&call) {
	try {
		call();
	} catch (const std::invalid_argument &error) {
		return error.what();
	}
	return {};
}
} // namespace

int main() {
	const auto ok = parse(R"({"a":1,"b":2})");
	EXPECT(refusal([&] { fields(ok, "", {"a", "b", "c"}); }).empty());
	EXPECT(refusal([&] { fields(ok, "", {"a"}, {"b"}); }).empty());

	const auto unknown = parse(R"({"a":1,"typo":2})");
	EXPECT(refusal([&] { fields(unknown, "", {"a", "b"}); }) == R"(unknown field "typo")");
	EXPECT(refusal([&] { fields(unknown, "relay configuration", {"a", "b"}); }) ==
		   R"(relay configuration: unknown field "typo")");
	EXPECT(refusal([&] { fields(unknown, "", {"a"}, {"typo"}); }).empty());

	const auto duplicate = parse(R"({"a":1,"b":2,"a":3})");
	EXPECT(refusal([&] { fields(duplicate, "session", {"a", "b"}); }) == R"(session: duplicate field "a")");
	const auto duplicate_also = parse(R"({"a":1,"x":2,"x":3})");
	EXPECT(refusal([&] { fields(duplicate_also, "", {"a"}, {"x"}); }) == R"(duplicate field "x")");

	EXPECT(refusal([&] { (void)field(ok, "", "a"); }).empty());
	EXPECT(refusal([&] { (void)field(ok, "", "address"); }) == R"(missing field "address")");
	EXPECT(refusal([&] { (void)field(ok, "managed configuration", "address"); }) ==
		   R"(managed configuration: missing field "address")");
	const auto array = parse("[]");
	EXPECT(refusal([&] { fields(array, "", {"a"}); }) == "expected object");
	EXPECT(refusal([&] { fields(array, "session", {"a"}); }) == "session: expected object");

	// A client's key is echoed escaped (no control byte, quote or backslash) and capped at 64 bytes.
	{
		std::string key = std::string("a\x01\"\\\x7f") + std::string(1000, 'b');
		rapidjson::Document hostile;
		hostile.SetObject();
		hostile.AddMember(rapidjson::Value(key.data(), static_cast<rapidjson::SizeType>(key.size()),
										   hostile.GetAllocator()),
						  rapidjson::Value(1), hostile.GetAllocator());
		const auto message = refusal([&] { fields(hostile, "", {"a"}); });
		EXPECT(message == R"(unknown field "a\x01\"\\\x7f)" + std::string(64 - 5, 'b') + R"(...")");
		for (unsigned char c : message)
			EXPECT(c >= 0x20 && c != 0x7f);
		EXPECT(message.size() < 128);
	}
	// A cut never splits a multi-byte character: byte 64 here is the middle of one.
	{
		std::string key = std::string(63, 'a') + "\xc3\xa9" + std::string(10, 'b');
		rapidjson::Document hostile;
		hostile.SetObject();
		hostile.AddMember(rapidjson::Value(key.data(), static_cast<rapidjson::SizeType>(key.size()),
										   hostile.GetAllocator()),
						  rapidjson::Value(1), hostile.GetAllocator());
		EXPECT(refusal([&] { fields(hostile, "", {"a"}); }) == "unknown field \"" + std::string(63, 'a') + "...\"");
	}
	// A 64-byte key is echoed whole.
	{
		std::string key(64, 'k');
		rapidjson::Document exact;
		exact.SetObject();
		exact.AddMember(rapidjson::Value(key.data(), 64, exact.GetAllocator()), rapidjson::Value(1),
					exact.GetAllocator());
		EXPECT(refusal([&] { fields(exact, "", {"a"}); }) == "unknown field \"" + key + "\"");
	}
	std::cout << "json fields passed\n";
}

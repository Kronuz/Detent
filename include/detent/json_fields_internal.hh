#pragma once

// The one object-field check every JSON loader and request parser shares: a refusal names the field.
// Messages are `[prefix: ]unknown field "x"`, `duplicate field "x"`, `missing field "x"` and `expected
// object`; the echoed name is escaped and capped, since request bodies come from clients.

#include <algorithm>
#include <bitset>
#include <initializer_list>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace detent::internal {

inline constexpr std::size_t field_name_cap = 64;
inline constexpr std::size_t field_list_cap = 128;

// A test-only seam (A4's dumper, tests/release/compat/config_dump.cc): each parser reports the list
// it runs on, `kind` "key", "flag" or "env" under `scope`, with the names present, and "value" for a
// default it chose. Null in every binary: one pointer test per parse.
using InputObserver = void (*)(std::string_view kind, std::string_view scope,
							   std::span<const std::string_view> accepted, std::span<const std::string_view> present);
inline InputObserver input_observer = nullptr;

inline void observe_inputs(std::string_view kind, std::string_view scope, std::span<const std::string_view> accepted,
						   std::span<const std::string_view> present = {}) {
	if (input_observer) [[unlikely]]
		input_observer(kind, scope, accepted, present);
}

// `name` in quotes: `"` and `\` backslash-escaped, control bytes as `\xNN`, at most 64 bytes then `...`.
[[nodiscard]] inline std::string quoted_field(std::string_view name) {
	constexpr char digits[] = "0123456789abcdef";
	const bool cut = name.size() > field_name_cap;
	if (cut) {
		auto length = field_name_cap;
		while (length && (static_cast<unsigned char>(name[length]) & 0xC0) == 0x80)
			--length;
		name = name.substr(0, length);
	}
	std::string out = "\"";
	for (unsigned char c : name) {
		if (c == '"' || c == '\\') {
			out += '\\';
			out += static_cast<char>(c);
		} else if (c < 0x20 || c == 0x7f) {
			out += "\\x";
			out += digits[c >> 4];
			out += digits[c & 15];
		} else {
			out += static_cast<char>(c);
		}
	}
	if (cut)
		out += "...";
	out += '"';
	return out;
}

[[noreturn]] inline void refuse_field(std::string_view prefix, std::string_view what) {
	std::string message;
	if (!prefix.empty()) {
		message.append(prefix).append(": ");
	}
	message.append(what);
	throw std::invalid_argument(message);
}

// `object` is an object whose members are each in `allowed` or `also` (an extra allowance such as the relay's
// process settings) and none repeats. Linear, without allocation beyond the refusal's text.
template <class Value>
void fields(const Value &object, std::string_view prefix, std::initializer_list<std::string_view> allowed,
			std::initializer_list<std::string_view> also = {}) {
	if (!object.IsObject())
		refuse_field(prefix, "expected object");
	if (allowed.size() + also.size() > field_list_cap)
		throw std::logic_error("too many allowed fields");
	if (input_observer) [[unlikely]] {
		std::vector<std::string_view> accepted(allowed), present;
		accepted.insert(accepted.end(), also.begin(), also.end());
		for (auto member = object.MemberBegin(); member != object.MemberEnd(); ++member)
			present.emplace_back(member->name.GetString(), member->name.GetStringLength());
		input_observer("key", prefix, accepted, present);
	}
	std::bitset<field_list_cap> seen;
	for (auto member = object.MemberBegin(); member != object.MemberEnd(); ++member) {
		std::string_view name(member->name.GetString(), member->name.GetStringLength());
		std::size_t index = 0;
		bool found = false;
		for (const auto &list : {allowed, also}) {
			for (auto candidate = list.begin(); candidate != list.end() && !found; ++candidate, ++index)
				found = *candidate == name;
		}
		if (!found)
			refuse_field(prefix, "unknown field " + quoted_field(name));
		--index;
		if (seen.test(index))
			refuse_field(prefix, "duplicate field " + quoted_field(name));
		seen.set(index);
	}
}

template <class Value> decltype(auto) field(const Value &object, std::string_view prefix, const char *name) {
	if (!object.HasMember(name))
		refuse_field(prefix, "missing field " + quoted_field(name));
	return object[name];
}

} // namespace detent::internal

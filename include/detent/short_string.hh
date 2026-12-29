#pragma once
// detent::ShortString: up to 12 characters carried in one knob's int64, as bijective base 40
// (docs/design/short-string.md, the contract detent:short-string). Header-only; no allocation.
#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace detent {
// A validated pair of a text and its code; owning and fixed-capacity, never a view into a page.
class ShortString {
  public:
	// The alphabet's order is the encoding: a character's digit is its index + 1.
	static constexpr std::string_view alphabet = "abcdefghijklmnopqrstuvwxyz0123456789_-.:";
	static constexpr std::size_t max_size = 12;

	constexpr ShortString() noexcept = default; // the empty text, code 0

	// The text's code; nullopt when it is longer than max_size or has a character outside the alphabet.
	static constexpr std::optional<ShortString> encode(std::string_view text) noexcept {
		if (text.size() > max_size)
			return std::nullopt;
		ShortString out;
		std::uint64_t code = 0; // at most S(12) - 1 for 12 characters: it cannot wrap
		for (const char ch : text) {
			const auto index = alphabet.find(ch);
			if (index == std::string_view::npos)
				return std::nullopt;
			code = code * radix + index + 1;
			out.bytes_[out.size_++] = ch;
		}
		out.code_ = std::bit_cast<std::int64_t>(code);
		return out;
	}
	// The text a code stands for; nullopt for a code past 12 characters (unsigned, S(12) and above).
	static constexpr std::optional<ShortString> decode(std::int64_t code) noexcept {
		ShortString out;
		out.code_ = code;
		for (auto value = std::bit_cast<std::uint64_t>(code); value != 0; value /= radix) {
			if (out.size_ == max_size)
				return std::nullopt;
			--value;
			out.bytes_[out.size_++] = alphabet[value % radix];
		}
		std::reverse(out.bytes_.begin(), out.bytes_.begin() + out.size_);
		return out;
	}

	constexpr std::int64_t code() const noexcept { return code_; }
	constexpr std::size_t size() const noexcept { return size_; }
	constexpr bool empty() const noexcept { return size_ == 0; }
	// The text, valid while this object lives; a temporary's is refused so it cannot dangle.
	constexpr std::string_view view() const & noexcept { return {bytes_.data(), size_}; }
	std::string_view view() const && = delete;

	friend constexpr bool operator==(const ShortString &a, const ShortString &b) noexcept { return a.code_ == b.code_; }
	friend constexpr bool operator==(const ShortString &a, std::string_view text) noexcept { return a.view() == text; }

  private:
	static constexpr std::uint64_t radix = alphabet.size();

	std::int64_t code_ = 0;
	std::array<char, max_size> bytes_{};
	std::uint8_t size_ = 0;
};
} // namespace detent

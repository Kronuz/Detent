#pragma once
// Header-only C++ face of libdetent_reader (docs/design/reader.md D7; docs/mechanisms/reader-core.md).
// Every lookup returns the caller's default on any error; lookup() also gives the status (Q2 (a)).
#include "detent/reader.h"
#include <algorithm>
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace detent {
class ReaderError : public std::runtime_error {
  public:
	ReaderError(detent_status status, const std::string &what) : std::runtime_error(what), status_(status) {}
	detent_status status() const noexcept { return status_; }

  private:
	detent_status status_;
};
// detent::ShortString: up to 12 characters carried in one knob's int64, as bijective base 40
// (docs/design/short-string.md, the contract detent:short-string). No allocation.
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
// A type Reader::get_as reads a knob as: a fixed-width integer, bool or ShortString.
template <typename T>
concept Knob = std::integral<T> || std::same_as<T, ShortString>;
struct Lookup {
	detent_status status;
	std::int64_t value; // the caller's default for any status but DETENT_OK
	explicit operator bool() const noexcept { return status == DETENT_OK; }
};
// One handle per process, owned by the application (R4). Lookups are thread-safe; moving or
// destroying the reader must not race them.
class Reader {
  public:
	// Throws ReaderError when the library's ABI differs from this header's or the open fails.
	// `mapping_bytes` caps mapped packs and their bitmaps (detent_open_options); 0: 512 MiB.
	explicit Reader(std::string_view store, std::uint32_t publisher_uid,
	                const std::vector<std::string_view> &namespaces = {}, std::uint64_t mapping_bytes = 0) {
		if (detent_abi_version() != DETENT_ABI_VERSION)
			throw ReaderError(DETENT_INVALID_ARGUMENT, "libdetent_reader ABI version differs from its header");
		std::vector<detent_str> names;
		names.reserve(namespaces.size());
		for (const auto ns : namespaces)
			names.push_back(str(ns));
		detent_open_options options{sizeof(detent_open_options), str(store), names.data(), names.size(),
		                            publisher_uid, mapping_bytes};
		const auto status = detent_open(&options, &handle_);
		if (status != DETENT_OK)
			throw ReaderError(status, std::string("detent_open: ") + detent_status_name(status));
	}
	Reader(Reader &&other) noexcept : handle_(std::exchange(other.handle_, nullptr)) {}
	Reader &operator=(Reader &&other) noexcept {
		if (this != &other) {
			detent_close(handle_);
			handle_ = std::exchange(other.handle_, nullptr);
		}
		return *this;
	}
	Reader(const Reader &) = delete;
	Reader &operator=(const Reader &) = delete;
	~Reader() { detent_close(handle_); }

	std::int64_t get(std::string_view name, std::int64_t fallback, std::optional<std::string_view> hash = {},
	                 std::optional<std::string_view> switch_value = {}) const noexcept {
		return lookup(name, fallback, hash, switch_value).value;
	}
	// The value as T, or `fallback` when it is not one: out of T's range, for bool other than 0 or 1,
	// for ShortString a code past 12 characters.
	template <Knob T>
	T get_as(std::string_view name, T fallback, std::optional<std::string_view> hash = {},
	         std::optional<std::string_view> switch_value = {}) const noexcept {
		const auto found = lookup(name, knob(fallback), hash, switch_value);
		if constexpr (std::is_same_v<T, ShortString>)
			return ShortString::decode(found.value).value_or(ShortString{});
		else if constexpr (std::is_same_v<T, bool>)
			return found.value == 0 || found.value == 1 ? found.value == 1 : fallback;
		else
			return std::in_range<T>(found.value) ? T(found.value) : fallback;
	}
	Lookup lookup(std::string_view name, std::int64_t fallback, std::optional<std::string_view> hash = {},
	              std::optional<std::string_view> switch_value = {}) const noexcept {
		Lookup out{DETENT_OK, fallback};
		out.status = detent_get(handle_, str(name), str(hash), str(switch_value), fallback, &out.value);
		return out;
	}
	detent_status refresh() const noexcept { return detent_refresh(handle_); }
	std::optional<std::uint64_t> revision(std::string_view name_space) const noexcept {
		std::uint64_t out = 0;
		if (detent_revision(handle_, str(name_space), &out) != DETENT_OK)
			return std::nullopt;
		return out;
	}
	detent_reader *native() const noexcept { return handle_; }

  private:
	template <Knob T>
	static std::int64_t knob(T value) noexcept {
		if constexpr (std::is_same_v<T, ShortString>)
			return value.code();
		else
			return std::int64_t(value);
	}
	static detent_str str(std::string_view s) noexcept { return {s.data() ? s.data() : "", s.size()}; }
	static detent_str str(std::optional<std::string_view> s) noexcept {
		return s ? str(*s) : detent_str{nullptr, 0};
	}
	detent_reader *handle_ = nullptr;
};
} // namespace detent

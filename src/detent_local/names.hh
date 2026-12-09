#pragma once
#include "detent_local/generation.hh"
#include <algorithm>
#include <optional>
#include <stdexcept>
#include <string_view>

namespace detent::local::detail {
enum class GenerationFile { Lease, Image, Live };
struct NamedGeneration {
	GenerationId generation;
	GenerationFile kind;
};
inline std::string_view suffix(GenerationFile kind) {
	switch (kind) {
	case GenerationFile::Lease:
		return ".lease";
	case GenerationFile::Image:
		return ".image";
	case GenerationFile::Live:
		return ".live";
	}
	throw std::invalid_argument("unsupported generation file kind");
}
class GenerationName {
  public:
	GenerationName(const GenerationId &id, GenerationFile kind) : GenerationName(id, suffix(kind)) {}
	GenerationName(const GenerationId &id, std::string_view ending) {
		size_ = generation_name(id, bytes_).size();
		if (ending.size() > bytes_.size() - size_)
			throw std::length_error("generation name exceeds fixed capacity");
		std::copy(ending.begin(), ending.end(), bytes_.begin() + size_);
		size_ += ending.size();
	}
	std::string_view view() const noexcept { return {bytes_.data(), size_}; }

  private:
	std::array<char, 64> bytes_;
	std::size_t size_ = 0;
};
// The generation of any `generation-<32 hex>.<suffix>` name: collection removes every such name with
// its generation, including suffixes this layout does not write.
inline std::optional<GenerationId> parse_generation_id(std::string_view name) noexcept {
	constexpr std::string_view prefix = "generation-";
	constexpr auto base_length = prefix.size() + 32;
	if (!name.starts_with(prefix) || name.size() < base_length + 2 || name[base_length] != '.')
		return {};
	auto digit = [](unsigned char value) -> int {
		if (value >= '0' && value <= '9')
			return value - '0';
		if (value >= 'a' && value <= 'f')
			return value - 'a' + 10;
		return -1;
	};
	GenerationId id{};
	for (std::size_t at = 0; at < id.size(); ++at) {
		auto high = digit(name[prefix.size() + at * 2]);
		auto low = digit(name[prefix.size() + at * 2 + 1]);
		if (high < 0 || low < 0)
			return {};
		id[at] = static_cast<char>((high << 4) | low);
	}
	return id;
}
// One of the names this layout writes. Syntactic canonicality only: even a zero-identity anchor counts
// toward inventory debt. Ownership codecs separately reject that generation.
inline std::optional<NamedGeneration> parse_generation_name(std::string_view name) noexcept {
	const auto id = parse_generation_id(name);
	if (!id)
		return {};
	const auto ending = name.substr(std::string_view("generation-").size() + 32);
	if (ending == ".lease")
		return NamedGeneration{*id, GenerationFile::Lease};
	if (ending == ".image")
		return NamedGeneration{*id, GenerationFile::Image};
	if (ending == ".live")
		return NamedGeneration{*id, GenerationFile::Live};
	return {};
}
} // namespace detent::local::detail

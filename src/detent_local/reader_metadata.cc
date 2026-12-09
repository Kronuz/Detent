#include "detent_local/read_counters.hh"
#include "reader_metadata.hh"
#include <algorithm>
#include <limits>
#include <sha256.h>
#include <stdexcept>

namespace detent::local::detail {
namespace {
void require(bool value) {
	if (!value)
		throw std::invalid_argument("invalid prepared-reader metadata");
}
template <class Bytes> bool nonzero(const Bytes &value) {
	return std::any_of(value.begin(), value.end(), [](char byte) { return byte != 0; });
}
void validate(const ReaderMetadata &value) {
	const auto &counts = value.counts;
	require(nonzero(value.generation) && nonzero(value.root_checksum) &&
	        counts.maximum_overrides <= 256 && (counts.overrides == 0) == (counts.maximum_overrides == 0) &&
	        counts.overrides <= std::uint64_t(counts.records) * counts.maximum_overrides &&
	        value.physical_bytes >= paged::root_bytes);
}
paged::Digest checksum(std::span<const char> bytes) {
	SHA256 hash;
	hash.add(bytes.data(), bytes.size());
	std::array<unsigned char, 32> digest{};
	hash.getHash(digest.data());
	paged::Digest result;
	std::copy(digest.begin(), digest.end(), result.begin());
	return result;
}
} // namespace
std::array<char, reader_metadata_bytes> encode_reader_metadata(const ReaderMetadata &value) {
	validate(value);
	std::array<char, reader_metadata_bytes> bytes{};
	constexpr std::string_view magic = "DTREAD02";
	std::copy(magic.begin(), magic.end(), bytes.begin());
	write_integer(bytes, 8, 1, 4);
	write_integer(bytes, 12, bytes.size(), 4);
	std::copy(value.generation.begin(), value.generation.end(), bytes.begin() + 16);
	std::copy(value.root_checksum.begin(), value.root_checksum.end(), bytes.begin() + 32);
	write_integer(bytes, 64, value.counts.records, 4);
	write_integer(bytes, 72, value.counts.overrides, 8);
	write_integer(bytes, 80, value.counts.strings, 8);
	write_integer(bytes, 88, value.physical_bytes, 8);
	write_integer(bytes, 96, value.counts.maximum_overrides, 4);
	write_integer(bytes, 100, 1, 4);
	const auto digest = checksum(std::span(bytes).first(160));
	std::copy(digest.begin(), digest.end(), bytes.begin() + 160);
	return bytes;
}
ReaderMetadata decode_reader_metadata(std::span<const char> bytes) {
	require(bytes.size() == reader_metadata_bytes && std::string_view(bytes.data(), 8) == "DTREAD02" &&
	        read_integer(bytes, 8, 4) == 1 && read_integer(bytes, 12, 4) == reader_metadata_bytes &&
	        read_integer(bytes, 100, 4) == 1 &&
	        std::all_of(bytes.begin() + 104, bytes.begin() + 160, [](char byte) { return byte == 0; }));
	DETENT_COUNT(bytes_hashed, 160);
	const auto digest = checksum(bytes.first(160));
	require(std::equal(digest.begin(), digest.end(), bytes.begin() + 160));
	ReaderMetadata value;
	std::copy_n(bytes.begin() + 16, value.generation.size(), value.generation.begin());
	std::copy_n(bytes.begin() + 32, value.root_checksum.size(), value.root_checksum.begin());
	require(read_integer(bytes, 68, 4) == 0);
	value.counts.records = read_integer(bytes, 64, 4);
	value.counts.overrides = read_integer(bytes, 72, 8);
	value.counts.strings = read_integer(bytes, 80, 8);
	value.physical_bytes = read_integer(bytes, 88, 8);
	value.counts.maximum_overrides = read_integer(bytes, 96, 4);
	validate(value);
	return value;
}
paged::Digest reader_metadata_digest(std::span<const char> bytes) { return checksum(bytes); }
} // namespace detent::local::detail

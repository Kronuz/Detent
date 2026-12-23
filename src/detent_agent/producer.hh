// detent set, the producer command (design quickstart-zero-config.md D5;
// docs/mechanisms/producer-state.md): its credential file, and the publish through the authority's
// publisher API with the production contract's retry rule kept in S/producer/<cluster>.
// The credential loader is inline: A4's dumper (tests/release/compat/config_dump.cc) runs it as
// detent set does, without the HTTPS client.
#pragma once

#include "../detent_cli/host.hh"
#include "detent/config_trust_internal.hh"
#include "detent/json_fields_internal.hh"

#include <rapidjson/document.h>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>

namespace detent_agent::producer {

inline constexpr int kTempFail = 75; // EX_TEMPFAIL: the outcome stays unknown, the request is kept
inline constexpr char kStateName[] = "producer"; // S/producer, the producer's state directory
// The authority's default request_bytes (Limits in src/detent_authority/state.hh; test_set_bound pins
// them equal): detent set refuses a larger request before saving or sending it.
inline constexpr std::size_t kRequestBytes = 256 * 1024;

// producer.json (First run): managed.json's connection fields and defaults, plus group and epoch.
struct Credential {
	std::filesystem::path path;
	std::string cluster, group, epoch, token, address = "127.0.0.1", hostname = "localhost";
	std::uint16_t port = 8317;
	std::filesystem::path ca; // absolute: a relative name is the file's sibling
};

namespace detail {
inline void require(bool condition, const std::string& message) {
	if (!condition) throw std::invalid_argument(message);
}
inline std::string text(const rapidjson::Value& value, const char* name, std::size_t maximum) {
	require(value.IsString() && value.GetStringLength() && value.GetStringLength() <= maximum &&
				std::find(value.GetString(), value.GetString() + value.GetStringLength(), '\0') ==
					value.GetString() + value.GetStringLength(),
		std::string("producer credential: invalid ") + name);
	return {value.GetString(), value.GetStringLength()};
}
// An authority identity field: 32 lowercase hex characters, not all zero.
inline std::string identity(const rapidjson::Value& object, const char* name) {
	auto value = text(detent::internal::field(object, "producer credential", name), name, 32);
	require(value.size() == 32 && std::all_of(value.begin(), value.end(),
								  [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); }) &&
				value != std::string(32, '0'),
		std::string("producer credential: invalid ") + name);
	return value;
}
} // namespace detail

// Reads PATH through the private-file reader (no group or other access, as managed.json) and
// validates every field; throws std::invalid_argument naming the file and the field.
inline Credential load_credential(const std::filesystem::path& path) {
	std::string bytes;
	try {
		bytes = detent::internal::read_private_configuration(path, detent::internal::secret_file);
	} catch (const std::invalid_argument& error) {
		throw std::invalid_argument("producer credential " + path.string() + ": " + error.what() +
									"; it must be a regular single-link file of at most 1 MiB, owned by root or "
									"the effective user, with no group or other access");
	}
	rapidjson::Document object;
	object.Parse<rapidjson::kParseIterativeFlag | rapidjson::kParseValidateEncodingFlag>(bytes.data(), bytes.size());
	detail::require(!object.HasParseError(), "producer credential " + path.string() + ": invalid JSON");
	detent::internal::fields(object, "producer credential",
		{"cluster", "group", "epoch", "token", "ca", "address", "port", "hostname"});
	Credential credential;
	credential.path = path;
	credential.cluster = detail::identity(object, "cluster");
	credential.group = detail::identity(object, "group");
	credential.epoch = detail::identity(object, "epoch");
	credential.token = detail::text(detent::internal::field(object, "producer credential", "token"), "token", 128);
	detail::require(credential.token.size() >= 32 && std::all_of(credential.token.begin(), credential.token.end(),
														 [](unsigned char c) { return c > 32 && c != 127; }),
		"producer credential: invalid token");
	if (object.HasMember("address")) credential.address = detail::text(object["address"], "address", 253);
	if (object.HasMember("hostname")) credential.hostname = detail::text(object["hostname"], "hostname", 253);
	detail::require(credential.hostname.find_first_of("\r\n") == std::string::npos, "producer credential: invalid hostname");
	if (object.HasMember("port")) {
		const auto& port = object["port"];
		detail::require(port.IsUint64() && port.GetUint64() >= 1 && port.GetUint64() <= 65535,
			"producer credential: invalid port");
		credential.port = static_cast<std::uint16_t>(port.GetUint64());
	}
	credential.ca = detail::text(detent::internal::field(object, "producer credential", "ca"), "ca", 4096);
	if (credential.ca.is_relative()) credential.ca = path.parent_path() / credential.ca;
	return credential;
}

// Publishes NAME's DEFINITION (a knob definition, or null to delete) in the namespace before NAME's
// colon, through the door's S/producer/<cluster>, and prints the outcome. Returns the exit status:
// 0 applied or no_change, 1 any other terminal outcome, kTempFail when the outcome stays unknown at
// the deadline. Throws for a refusal before any request (S, the state file, the credential).
int set(const detent_cli::Host& host, bool system, const Credential& credential, std::string_view name,
	std::string_view definition);

} // namespace detent_agent::producer

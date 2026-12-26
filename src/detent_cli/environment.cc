#include "environment.hh"

#include <cstddef>
#include <cstdlib>
#include <iterator>

namespace detent_cli {

namespace {
// By Variable's order.
constexpr const char* kNames[]{
	"XDG_CONFIG_HOME", "HOME", "XDG_STATE_HOME", "XDG_RUNTIME_DIR",
	"DETENT_AUTHORITY_RUNTIME_DIR", "DETENT_AUTHORITY_PORT", "DETENT_AUTHORITY_REACTORS", "DETENT_AUTHORITY_WORKERS",
	"DETENT_RUNTIME_DIR", "DETENT_MANAGED_CONFIG", "DETENT_GENERATION_DIR", "DETENT_PRODUCER_CONFIG",
	"DETENT_READER_RECORDS", "DETENT_READER_NAMESPACES", "DETENT_READER_OVERRIDES", "DETENT_READER_IMAGE_BYTES",
	"DETENT_READER_STRING_BYTES", "DETENT_READER_PAGES", "DETENT_READER_SEGMENTS", "DETENT_READER_HEAP_BYTES",
	"DETENT_READER_MAPPING_BYTES", "DETENT_READER_OWNERS",
};
static_assert(std::size(kNames) == std::size_t(Variable::reader_owners) + 1);
} // namespace

std::string_view name(Variable variable) { return kNames[std::size_t(variable)]; }

std::optional<std::string> environment(Variable variable) {
	const char* value = std::getenv(kNames[std::size_t(variable)]);
	if (!value || !*value) return std::nullopt;
	return std::string(value);
}

} // namespace detent_cli

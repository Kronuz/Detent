#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace detent_cli {

// Every environment variable Detent's own code reads (docs/mechanisms/operator-input-freeze.md,
// "Environment door"). A variable outside this enum has no reader: config.cc's object, which defines
// these, is the only one of a shipped image that imports getenv (tests/release/imports/imports.txt).
enum class Variable {
	xdg_config_home, home, xdg_state_home, xdg_runtime_dir,
	authority_runtime_dir, authority_port, authority_reactors, authority_workers,
	runtime_dir, managed_config, generation_dir, producer_config,
	reader_records, reader_namespaces, reader_overrides, reader_image_bytes, reader_string_bytes,
	reader_pages, reader_segments, reader_heap_bytes, reader_mapping_bytes, reader_owners,
};

// VARIABLE's name, as the environment spells it.
std::string_view name(Variable variable);
// VARIABLE's value; unset and empty both answer none.
std::optional<std::string> environment(Variable variable);

} // namespace detent_cli

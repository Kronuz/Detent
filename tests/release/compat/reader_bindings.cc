// A5 in the shipped detent's flavor (docs/mechanisms/operator-input-freeze.md, "Args"): detent compiles
// agent main.cc with DETENT_READER, config_dump.cc includes it without. This object binds detent's
// configure result whole in detent's flavor, by the dumper's get and set roles' names less the
// dumper flavor's `logging`, so a field only DETENT_READER compiles, which no dump line can print,
// does not compile.
#define DETENT_PROCESS_SETTINGS_ONLY 1
#include "detent_agent/main.cc"

namespace {
[[maybe_unused]] void bind(const detent_agent::process::Get& get, const detent_agent::process::ExecSet& exec_set) {
	[[maybe_unused]] const auto& [host, name, settings, launch] = get;
	[[maybe_unused]] const auto& [system, daemonize, status, initialize_managed, request, values, config_path,
								  runtime_dir, managed, generation_dir, default_store] = settings;
	[[maybe_unused]] const auto& [set_words] = exec_set;
}
} // namespace

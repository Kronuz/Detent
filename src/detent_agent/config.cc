#include "config.hh"
#include "reader_capacity.hh"
#include "detent/json_fields_internal.hh"

#include <algorithm>
#include <charconv>
#include <stdexcept>

namespace detent_agent {

std::uint32_t publisher_uid(const detent_cli::Host& host, std::optional<std::string> user, bool system) {
	if (!user && !system) return host.uid;
	if (!user) {
#ifdef __APPLE__
		user = "_detent";
#else
		user = "detent";
#endif
		const std::string_view account[]{*user};
		detent::internal::observe_inputs("value", "system publisher", account);
	}
	if (user->empty() || user->size() > 255 || user->find('\0') != std::string::npos)
		throw std::invalid_argument("invalid publisher user");
	if (std::all_of(user->begin(), user->end(), [](unsigned char c) { return c >= '0' && c <= '9'; })) {
		std::uint32_t id = 0;
		const auto [end, error] = std::from_chars(user->data(), user->data() + user->size(), id);
		if (error != std::errc{} || end != user->data() + user->size() || id == UINT32_MAX)
			throw std::invalid_argument("publisher UID exceeds supported width");
		return id;
	}
	return host.account(*user);
}

Config load_config(const detent_cli::Host& host, const std::vector<std::string>& args, bool system_fallback) {
	using enum detent_cli::FieldKind;
	detent_cli::ConfigSchema schema =
										{
											{"log_level", {"--log-level", String}},
											{"verbosity", {"--verbosity", NonnegativeInt}},
											{"color", {"--color", String}},
											{"runtime_dir", {"--runtime-dir", Path}},
											{"managed_path", {"--managed", Path}},
											{"producer_path", {"producer_path", Path}}, // detent set's; no flag names it
											{"shutdown_timeout_ms", {"--shutdown-timeout-ms", PositiveInt}},
											{"generation_dir", {"--generation-dir", Path}},
											{"publisher_user", {"--publisher-user", StringOrUint64}},
											{"reader_validation", {"--reader-validation", String}},
										};
	for (auto field : reader_fields) {
		std::string suffix(field);
		std::replace(suffix.begin(), suffix.end(), '_', '-');
		schema.emplace("reader_" + std::string(field), detent_cli::ConfigField{
			"--reader-" + suffix, field == "overrides" ? NonnegativeUint64 : PositiveUint64});
	}
	auto file = detent_cli::load_config(host, args, "detent-agent.json", schema, false, system_fallback);
	auto& settings = file.values;
	return std::move(settings);
}

} // namespace detent_agent

#include "logging.hh"
#include <algorithm>
#include <charconv>
#include <stdexcept>

namespace detent_logging {
Settings parse(const detent_cli::LoggingWords& words, const detent_cli::Config& config) {
	using L = detent_cli::LoggingInputs;
	auto values = config;
	for (const auto& [entry, word] : {std::pair{&L::log_level, &words.log_level}, std::pair{&L::verbosity, &words.verbosity},
			 std::pair{&L::color, &words.color}})
		if (*word) values[std::string(entry->flag())] = **word;
	const unsigned verbose = words.verbose;
	Settings result;
	if (auto it = values.find("--log-level"); it != values.end()) {
		const std::map<std::string, int> levels{{"emergency",LOG_EMERG},{"alert",LOG_ALERT},{"critical",LOG_CRIT},{"error",LOG_ERR},{"warning",LOG_WARNING},{"notice",LOG_NOTICE},{"info",LOG_INFO},{"debug",LOG_DEBUG}};
		auto found = levels.find(it->second);
		if (found == levels.end()) throw std::invalid_argument("invalid log level: " + it->second);
		result.level = found->second;
	}
	unsigned verbosity = 0;
	if (auto it = values.find("--verbosity"); it != values.end()) {
		auto [end, ec] = std::from_chars(it->second.data(), it->second.data()+it->second.size(), verbosity);
		if (ec != std::errc{} || end != it->second.data()+it->second.size() || verbosity > 2) throw std::invalid_argument("verbosity must be 0..2");
	}
	if (verbose || verbosity) result.level = std::min<int>(MAX_LOG_PRIORITY, result.level + verbose + verbosity);
	if (auto it = values.find("--color"); it != values.end()) {
		const auto& mode = it->second;
		if (mode == "auto") result.color = LogColorMode::automatic;
		else if (mode == "always" || mode == "on") result.color = LogColorMode::always;
		else if (mode == "never" || mode == "off") result.color = LogColorMode::never;
		else {
			result.color = LogColorMode::always;
			if (mode == "truecolor" || mode == "24bit") result.color_depth = LogColorDepth::truecolor;
			else if (mode == "256" || mode == "256color") result.color_depth = LogColorDepth::ansi256;
			else if (mode == "16" || mode == "ansi") result.color_depth = LogColorDepth::ansi16;
			else if (mode == "stacked") result.color_depth = LogColorDepth::stacked;
			else throw std::invalid_argument("color must be auto, always, never, truecolor, 256, 16, or stacked");
		}
	}
	return result;
}
Session::Session(Settings settings) {
	Logging::config.log_level = settings.level;
	Logging::config.color = settings.color;
	Logging::config.color_depth = settings.color_depth;
	Logging::config.tint = true;
	Logging::config.timestamp_gradient = true;
	Logging::config.iterm2 = false;
	Logging::config.max_pending = 4096;
	Logging::add_handler(std::make_unique<StderrLogger>());
}
Session::~Session() {
	try { Logging::finish(); Logging::join(); } catch (...) { /* Shutdown must not throw. */ }
}
}

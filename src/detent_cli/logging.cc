#include "logging.hh"
#include "../../include/detent/json_fields_internal.hh" // detent_logging links no detent target
#include <algorithm>
#include <charconv>
#include <iterator>
#include <stdexcept>

namespace detent_logging {
namespace {
// The flags parse runs on: each value flag as `FLAG VALUE` or `FLAG=VALUE`, --no-color, and -v, -vv,
// -vvv... (each v one level, two at most). The observer lists each spelling through the clamp.
constexpr std::string_view kValueFlags[]{"--log-level", "--verbosity", "--color"};
constexpr std::string_view kSpellings[]{"--log-level", "--log-level=", "--verbosity", "--verbosity=", "--color",
	"--color=", "--no-color", "-v", "-vv", "-vvv"};
static_assert(std::size(kSpellings) == 2 * std::size(kValueFlags) + 4);
// The environment the pinned logger reads: term_color's NO_COLOR, COLORTERM and TERM, the timestamp's
// TZ, iTerm2 detection's TERM_PROGRAM and LC_TERMINAL. The release tests match it to their getenv calls.
constexpr std::string_view kLoggerVariables[]{"NO_COLOR", "COLORTERM", "TERM", "TZ", "TERM_PROGRAM", "LC_TERMINAL"};
bool verbose_flag(const std::string& arg) {
	return arg.size() >= 2 && arg[0] == '-' && arg.find_first_not_of('v', 1) == std::string::npos;
}
} // namespace

Settings parse(std::vector<std::string>& args, const detent_cli::Config& config) {
	detent::internal::observe_inputs("flag", "logging", kSpellings);
	detent::internal::observe_inputs("env", "logging", kLoggerVariables);
	auto values = config;
	std::vector<std::string> remaining;
	unsigned verbose = 0;
	for (std::size_t i = 0; i < args.size(); ++i) {
		auto arg = args[i];
		const auto equal = arg.find('=');
		const auto* flag = std::find(std::begin(kValueFlags), std::end(kValueFlags), std::string_view(arg).substr(0, equal));
		if (verbose_flag(arg)) {
			verbose = std::min<unsigned>(2, verbose + std::min<std::size_t>(2, arg.size() - 1));
		} else if (arg == "--no-color") {
			values["--color"] = "never";
		} else if (flag != std::end(kValueFlags) && equal == std::string::npos) {
			if (++i >= args.size() || args[i].starts_with('-')) throw std::invalid_argument(arg + " requires a value");
			values[arg] = args[i];
		} else if (flag != std::end(kValueFlags)) {
			values[std::string(*flag)] = arg.substr(equal + 1);
		} else {
			remaining.push_back(arg);
		}
	}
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
	args = std::move(remaining);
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

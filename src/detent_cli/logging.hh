#pragma once
#include "config.hh"
#include <logger.h>

namespace detent_logging {
struct Settings {
	int level = LOG_INFO;
	LogColorMode color = LogColorMode::automatic;
	LogColorDepth color_depth = LogColorDepth::automatic;
};
// The logging group's words (detent_cli::Args::take_logging) over the file's values.
Settings parse(const detent_cli::LoggingWords& words, const detent_cli::Config& config);
class Session {
public:
	explicit Session(Settings settings);
	~Session();
	Session(const Session&) = delete;
	Session& operator=(const Session&) = delete;
};
}

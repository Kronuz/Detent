#include "../../src/detent_cli/args.hh"
#include "../../src/detent_cli/logging.hh"
#include "../../src/detent_cli/testing.hh"
#include <cassert>
#include <stdexcept>

// The words take_logging leaves, read back through a table that spells them.
struct Left {
	using E = detent_cli::Entry<Left>;
	using hands_to = detent_cli::Tables<detent_cli::LoggingInputs>;
	static constexpr std::string_view kValueRule = "-", kUnknown = "unknown: ";
	static constexpr E start{"start", detent_cli::Kind::mode}, runtime_dir{"--runtime-dir", detent_cli::Kind::value};
	static constexpr const E* all[]{&start, &runtime_dir};
};

std::vector<std::string> left(const detent_cli::Args<Left>& args) {
	std::vector<std::string> words;
	args.check([&](detent_cli::Flag<Left> entry, const std::string* value) {
		words.emplace_back(entry.flag());
		if (value) words.push_back(*value);
	});
	return words;
}

int main(int, char**) {
	using namespace detent_logging;
	auto args = detent_cli::testing::args<Left>({"start", "-v", "--color=never", "--runtime-dir", "run"});
	auto settings = parse(args.take_logging(), {});
	assert(settings.level == LOG_DEBUG);
	assert(settings.color == LogColorMode::never);
	assert((left(args) == std::vector<std::string>{"start", "--runtime-dir", "run"}));
	args = detent_cli::testing::args<Left>({"-vv", "--no-color", "--color", "always"});
	settings = parse(args.take_logging(), {{"--log-level", "warning"}, {"--verbosity", "1"}});
	assert(settings.level == LOG_DEBUG);
	assert(settings.color == LogColorMode::always);
	assert(args.empty());
	args = detent_cli::testing::args<Left>(std::vector<std::string>{});
	assert(parse(args.take_logging(), {{"--verbosity", "0"}}).level == LOG_INFO);
	for (const auto& [name, depth] : std::vector<std::pair<std::string, LogColorDepth>>{
		{"truecolor", LogColorDepth::truecolor}, {"24bit", LogColorDepth::truecolor},
		{"256", LogColorDepth::ansi256}, {"256color", LogColorDepth::ansi256},
		{"16", LogColorDepth::ansi16}, {"ansi", LogColorDepth::ansi16},
		{"stacked", LogColorDepth::stacked}}) {
		args = detent_cli::testing::args<Left>({"--color", name});
		settings = parse(args.take_logging(), {});
		assert(settings.color == LogColorMode::always);
		assert(settings.color_depth == depth);
		assert(args.empty());
	}
	for (const auto& bad : std::vector<std::vector<std::string>>{{"--color"}, {"--color=bad"}, {"--log-level", "bad"}, {"--verbosity", "3"}, {"--verbosity=-1"}, {"--verbosity=1x"}}) {
		args = detent_cli::testing::args<Left>(bad);
		bool rejected = false;
		try { (void)parse(args.take_logging(), {}); } catch (const std::invalid_argument&) { rejected = true; }
		assert(rejected);
	}
}

// D260 and D261: where detent set reads producer_path and which detent-agent detent get starts.
#define DETENT_PROCESS_SETTINGS_ONLY 1
#include "../../src/detent_agent/main.cc"
#include "../../src/detent_cli/testing.hh"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <variant>

namespace {
int failures = 0;
void check(const char* name, bool ok) {
	std::cout << (ok ? "PASS " : "FAIL ") << name << '\n';
	if (!ok) ++failures;
}
// The credential file's name: producer_path is resolved against the file that holds it.
std::string named(const detent_agent::process::SetSettings& set) {
	return set.credential ? std::filesystem::path(*set.credential).string() : std::string();
}
void write(const std::filesystem::path& path, const std::string& text, std::filesystem::perms mode) {
	std::filesystem::create_directories(path.parent_path());
	std::ofstream(path) << text;
	std::filesystem::permissions(path, mode, std::filesystem::perm_options::replace);
}
// What F throws, else empty.
template <class F> std::string refusal(F f) {
	try {
		f();
	} catch (const detent_cli::Refused& refused) {
		return detent_cli::testing::text(refused);
	} catch (const std::exception& refused) {
		return refused.what();
	}
	return {};
}
template <class Table> detent_cli::Args<Table> args(std::vector<std::string> words) {
	return detent_cli::testing::args<Table>(std::move(words));
}
using detent_agent::process::GetInputs;
using detent_agent::process::SetInputs;
// The words RECORDER, started as the agent with WORDS, wrote to RECORDED; empty when it did not run.
std::string received(const std::filesystem::path& recorder, const std::filesystem::path& recorded,
					 const detent_cli::Forwarded& words) {
	std::filesystem::remove(recorded);
	if (!refusal([&] { detent_agent::process::start(recorder.string(), words); }).empty()) return {};
	std::ifstream in(recorded);
	return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
} // namespace

int main(int argc, char** argv) {
	if (argc != 2) return 2;
	namespace fs = std::filesystem;
	const auto root = fs::absolute(argv[1]);
	fs::remove_all(root);
	fs::create_directories(root / "config");
	fs::create_directories(root / "state");
	::setenv("XDG_CONFIG_HOME", (root / "config").c_str(), 1);
	::setenv("XDG_STATE_HOME", (root / "state").c_str(), 1);
	::unsetenv("DETENT_PRODUCER_CONFIG");
	const detent_cli::Host host{root / "host", ::geteuid(), {}};
	const auto readable = fs::perms::owner_read | fs::perms::owner_write | fs::perms::group_read | fs::perms::others_read;
	write(detent_cli::system_config_dir(host) / "detent-agent.json", R"({"producer_path":"system-producer.json"})", readable);

	// D260: a user with no config never reads the system file.
	check("user, no config: the system file's producer_path is not read", !detent_agent::process::load_set(host, args<SetInputs>({})).credential);
	check("--system reads the system file", named(detent_agent::process::load_set(host, args<SetInputs>({"--system"}))) == (detent_cli::system_config_dir(host) / "system-producer.json").string());
	write(root / "config" / "detent" / "detent-agent.json", R"({"producer_path":"user-producer.json"})", readable);
	check("the user file names the credential", named(detent_agent::process::load_set(host, args<SetInputs>({}))) == (root / "config" / "detent" / "user-producer.json").string());
	const auto file = root / "named.json";
	write(file, R"({"producer_path":"named-producer.json"})", readable);
	check("--config names the credential", named(detent_agent::process::load_set(host, args<SetInputs>({"--config", file.string()}))) == (root / "named-producer.json").string());

	// get's and set's positionals: each by its entry, a missing one and one more refused by name.
	const auto get = detent_agent::process::check_get_args(args<GetInputs>({"--system", "app:k", "--hash", "1"}));
	check("get's knob is its NAME, between its flags", get.name == "app:k");
	check("get without a knob is refused",
		refusal([] { detent_agent::process::check_get_args(args<GetInputs>({"--system"})); }) == "get requires a knob name");
	check("get's word more is refused by name",
		refusal([] { detent_agent::process::check_get_args(args<GetInputs>({"app:k", "--system", "more"})); }) == "unknown argument: more");
	check("get refuses a bad flag before a word more",
		refusal([] { detent_agent::process::check_get_args(args<GetInputs>({"app:k", "more", "--bogus"})); }) == "unknown argument: --bogus");
	const auto set = detent_agent::process::check_set_args(args<SetInputs>({"app:k", "--config", "c.json", "{}"}));
	check("set's NAME and DEFINITION, around a flag", set.name == "app:k" && set.definition == "{}");
	check("set without a definition is refused", refusal([] { detent_agent::process::check_set_args(args<SetInputs>({"app:k"})); }) ==
		"set requires a knob name and a definition");
	check("set's word more is refused by name",
		refusal([] { detent_agent::process::check_set_args(args<SetInputs>({"app:k", "{}", "more"})); }) == "unknown argument: more");

	// D261: the launch's words drop the read's own, and start never searches PATH. A recorder run as
	// the agent writes the words it receives, one a line: Forwarded has no other reader than exec.
	const auto recorder = root / "bin" / "recorder", recorded = root / "recorded";
	write(recorder, "#!/bin/sh\nprintf '%s\\n' \"$@\" > '" + recorded.string() + "'\n", fs::perms::owner_all);
	check("the read's own arguments are dropped",
		received(recorder, recorded, detent_agent::process::launch_words(get.flags)) == "--daemonize\n--quiet\n--system\n");
	const auto configured = detent_agent::process::configure(
		host, args<GetInputs>({"set", "app:k", "--system", "{}"}));
	const auto* exec_set = std::get_if<detent_agent::process::ExecSet>(&configured);
	check("detent set forwards its words after `set`, untouched",
		exec_set && received(recorder, recorded, exec_set->words) == "set\napp:k\n--system\n{}\n");
	const auto marker = root / "ran";
	write(root / "bin" / "detent-agent", "#!/bin/sh\n: > '" + marker.string() + "'\n", fs::perms::owner_all);
	::setenv("PATH", (root / "bin").c_str(), 1);
	bool refused = false;
	try {
		detent_agent::process::start(
			"detent-agent", detent_agent::process::launch_words(detent_agent::process::check_get_args(args<GetInputs>({"app:k"})).flags));
	} catch (const std::exception&) {
		refused = true;
	}
	check("a bare detent-agent is not found through PATH", refused && !fs::exists(marker));
	fs::remove_all(root);
	return failures ? 1 : 0;
}

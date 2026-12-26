// D260 and D261: where detent set reads producer_path and which detent-agent detent get starts.
#define DETENT_PROCESS_SETTINGS_ONLY 1
#include "../../src/detent_agent/main.cc"

#include <cstdlib>
#include <fstream>
#include <iostream>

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
	const detent_cli::Host host{root / "host", ::geteuid(), {}, "detent"};
	const auto readable = fs::perms::owner_read | fs::perms::owner_write | fs::perms::group_read | fs::perms::others_read;
	write(detent_cli::system_config_dir(host) / "detent-agent.json", R"({"producer_path":"system-producer.json"})", readable);

	// D260: a user with no config never reads the system file.
	check("user, no config: the system file's producer_path is not read", !detent_agent::process::load_set(host, {}).credential);
	check("--system reads the system file", named(detent_agent::process::load_set(host, {"--system"})) == (detent_cli::system_config_dir(host) / "system-producer.json").string());
	write(root / "config" / "detent" / "detent-agent.json", R"({"producer_path":"user-producer.json"})", readable);
	check("the user file names the credential", named(detent_agent::process::load_set(host, {})) == (root / "config" / "detent" / "user-producer.json").string());
	const auto file = root / "named.json";
	write(file, R"({"producer_path":"named-producer.json"})", readable);
	check("--config names the credential", named(detent_agent::process::load_set(host, {"--config", file.string()})) == (root / "named-producer.json").string());

	// D261: the plan runs the agent it is given, and start never searches PATH.
	const auto get = detent_agent::process::check_get_args({"app:k", "--hash", "1", "--system"});
	const auto plan = detent_agent::process::launch_plan("/opt/detent/bin/detent-agent", get.flags);
	check("the plan's program is the given agent", plan.program == "/opt/detent/bin/detent-agent");
	check("the read's own arguments are dropped",
		plan.argv == std::vector<std::string>{plan.program, "--daemonize", "--quiet", "--system"});
	const auto marker = root / "ran";
	write(root / "bin" / "detent-agent", "#!/bin/sh\n: > '" + marker.string() + "'\n", fs::perms::owner_all);
	::setenv("PATH", (root / "bin").c_str(), 1);
	bool refused = false;
	try {
		detent_agent::process::start(
			detent_agent::process::launch_plan("detent-agent", detent_agent::process::check_get_args({"app:k"}).flags));
	} catch (const std::exception&) {
		refused = true;
	}
	check("a bare detent-agent is not found through PATH", refused && !fs::exists(marker));
	fs::remove_all(root);
	return failures ? 1 : 0;
}

// A voter started on a directory of another storage format refuses it with a named error and
// never fences and waits (docs/mechanisms/format-refusal.md).
#include "service.hh"
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <thread>
#include <unistd.h>

using namespace detent::authority;
namespace {
namespace fs = std::filesystem;
void require(bool condition, const std::string &message) {
	if (!condition) {
		std::cerr << "FAIL: " << message << "\n";
		std::_Exit(1);
	}
}
ServiceOptions options(const fs::path &directory) {
	ServiceOptions o;
	o.directory = directory;
	o.node.context.cluster[0] = 'c';
	o.node.context.group[0] = 'g';
	o.node.context.epoch[0] = 'e';
	o.node.configuration.cluster = o.node.context.cluster;
	o.node.configuration.configuration = o.node.context.group;
	o.node.configuration.local = 1;
	o.node.configuration.voters = {1};
	o.node.timing = {.heartbeat = 20, .rpc_timeout = 40, .election_min = 100, .election_max = 200};
	o.credentials.push_back({"0123456789abcdef0123456789abcdef", "writer", {"ns"}});
	o.timeout = std::chrono::milliseconds(3000);
	return o;
}
// Constructs a service under a watchdog: a voter that fences and waits instead of settling its
// start ends the process. Returns what() when the start is refused, empty when it started.
std::string start(const fs::path &directory) {
	std::atomic<bool> settled{false};
	std::thread watchdog([&] {
		for (int i = 0; i < 200 && !settled; ++i)
			std::this_thread::sleep_for(std::chrono::milliseconds(100));
		if (!settled) {
			std::cerr << "FAIL: the voter neither started nor refused within 20 s\n";
			std::_Exit(3);
		}
	});
	std::string refusal;
	try {
		Service service(options(directory));
	} catch (const std::exception &error) {
		refusal = error.what();
	}
	settled = true;
	watchdog.join();
	return refusal;
}
void stamp(const fs::path &history, const std::string &text) {
	std::ofstream(history / "format", std::ios::binary | std::ios::trunc) << text;
}
std::string read(const fs::path &path) {
	std::ifstream file(path, std::ios::binary);
	return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}
bool has(const std::string &text, const std::string &part) { return text.find(part) != std::string::npos; }
// Every entry under `roots`, by path: its type, mode and bytes. Two equal trees are byte-identical.
using Tree = std::map<std::string, std::string>;
Tree tree(std::initializer_list<fs::path> roots) {
	Tree out;
	for (const auto &root : roots)
		for (const auto &entry : fs::recursive_directory_iterator(root)) {
			const auto status = entry.symlink_status();
			auto &value = out[entry.path().string()];
			value = std::to_string(int(status.type())) + ":" + std::to_string(int(status.permissions())) + ":";
			if (status.type() == fs::file_type::regular)
				value += read(entry.path());
		}
	return out;
}
// The refusal of a stamped directory: both formats, the release that reads it, nothing deleted.
std::string stamped_refusal(const fs::path &directory, unsigned format) {
	return "authority storage format error: " + directory.string() + " is in storage format " + std::to_string(format) +
		   "; this build reads storage format 2; run a Detent release that reads format " + std::to_string(format) +
		   " (the directory is unchanged)";
}
// Starts a voter that must refuse `directory`: returns the refusal, after checking that the journal and
// history directories are byte-identical to what they were before the start.
std::string refuse(const fs::path &directory, const fs::path &history) {
	const auto before = tree({directory, history});
	auto refusal = start(directory);
	require(!refusal.empty(), "the start is refused");
	require(tree({directory, history}) == before, "the refusal changes nothing, after '" + refusal + "'");
	require(!has(refusal, "empty directory") && !has(refusal, "delete") && !has(refusal, "remove"),
			"the refusal never suggests deleting, got '" + refusal + "'");
	return refusal;
}
} // namespace
int main() {
	auto directory = fs::current_path() / ".scratch" / ("authority-format-" + std::to_string(getpid()));
	auto history = fs::path(directory.string() + ".history");
	fs::create_directories(directory.parent_path());
	fs::remove_all(directory);
	fs::remove_all(history);

	// A new directory is stamped and its journal recovers on restart.
	require(start(directory).empty(), "a new directory starts");
	auto current = read(history / "format");
	require(current == "detent authority storage format 2\n", "a new directory is stamped, got '" + current + "'");
	require(start(directory).empty(), "a journal of the current format recovers");

	// A journal with no stamp is read by replay: this one reads as format 2 and is stamped.
	fs::remove(history / "format");
	require(start(directory).empty(), "an unstamped journal of format 2 opens");
	require(read(history / "format") == current, "an unstamped journal of format 2 is stamped on open");

	// A journal stamped format 1 is refused naming both formats and the remedy, changing nothing; it
	// neither fences nor waits.
	stamp(history, "detent authority storage format 1\n");
	auto refused = refuse(directory, history);
	require(refused == stamped_refusal(directory, 1), "a journal stamped format 1 is refused, got '" + refused + "'");

	// A newer format: the stamp is the one check that runs before the journal opens, so a stamp of 3
	// over this journal is what a release reading format 3 leaves behind for a rollback.
	stamp(history, "detent authority storage format 3\n");
	refused = refuse(directory, history);
	require(refused == stamped_refusal(directory, 3), "format 3 is refused, got '" + refused + "'");
	stamp(history, "garbage");
	refused = refuse(directory, history);
	require(refused == "authority storage format error: " + directory.string() +
						   " has an unreadable format stamp; this build reads storage format 2 (the directory is unchanged)",
			"an unreadable stamp is refused, got '" + refused + "'");

	// The refusals changed nothing: the stamp restored, the journal recovers.
	stamp(history, current);
	require(start(directory).empty(), "the journal recovers once its stamp is whole");

	// A failure before admission settles the start with its error, never a hang.
	{
		std::ofstream manifest(directory / "manifest", std::ios::binary | std::ios::trunc);
		manifest << "not a manifest";
	}
	require(!start(directory).empty(), "an unreadable manifest refuses the start");

	// Unstamped, a journal that does not read as format 2 is format 1, naming both and the failure.
	fs::remove(history / "format");
	refused = refuse(directory, history);
	const auto prefix = "authority storage format error: " + directory.string() +
						" is in storage format 1 (no format stamp, and it does not read as format 2: ";
	const std::string suffix = "); this build reads storage format 2; run a Detent release that reads format 1";
	require(refused.starts_with(prefix) && refused.ends_with(suffix) && !fs::exists(history / "format"),
			"an unstamped journal that does not read is refused as format 1, got '" + refused + "'");

	fs::remove_all(directory);
	fs::remove_all(history);
	std::cout << "format refusal passed\n";
	return 0;
}

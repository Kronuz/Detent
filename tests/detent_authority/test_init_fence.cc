// A storage fence drained during authority storage initialization reaches the startup error with its
// reason. The service starts under a file-size limit that fails the store's first append (EFBIG).
#include "service.hh"

#include <csignal>
#include <filesystem>
#include <iostream>
#include <string>
#include <sys/resource.h>
#include <unistd.h>

using namespace detent::authority;
namespace {
ServiceOptions options(const std::filesystem::path &directory) {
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
	o.storage_backend = "fallback"; // its worker thread is what RLIMIT_FSIZE binds; FreeBSD's AIO daemons are not
	return o;
}
} // namespace

// Under these limits (bytes) the format stamp is written and the first journal write fails.
int main() {
	const auto root = std::filesystem::current_path() / ".scratch" / ("authority-init-fence-" + std::to_string(::getpid()));
	std::signal(SIGXFSZ, SIG_IGN);
	const std::string want = "authority storage initialization fenced: storage fenced outside worker";
	int status = 0;
	for (const rlim_t limit : {64, 100}) {
		std::filesystem::remove_all(root);
		std::filesystem::create_directories(root);
		rlimit before{};
		getrlimit(RLIMIT_FSIZE, &before);
		rlimit capped{limit, before.rlim_max};
		setrlimit(RLIMIT_FSIZE, &capped);
		std::string error;
		try {
			Service service(options(root / "state"));
		} catch (const std::exception &caught) {
			error = caught.what();
		}
		setrlimit(RLIMIT_FSIZE, &before);
		std::cout << "limit " << limit << ": " << (error.empty() ? "started" : error) << '\n';
		if (error != want) {
			std::cerr << "init fence: limit " << limit << ": want \"" << want << "\"\n";
			status = 1;
		}
	}
	std::filesystem::remove_all(root);
	return status;
}

#include "../../src/detent_agent/config.hh"
#include "../../src/detent_agent/reader_capacity.hh"
#include "../../src/detent_cli/host.hh"
#include "../../src/detent_cli/testing.hh"
#include <cassert>
#include <fstream>
#include <sys/stat.h>
#include <unistd.h>
#include <pwd.h>
#ifdef __APPLE__
#include <sys/wait.h>
#include <unistd.h>
#endif

using detent_agent::ReaderCapacity;
static_assert(!std::is_move_constructible_v<ReaderCapacity>);
static_assert(!std::is_copy_constructible_v<ReaderCapacity>);
int main(int argc, char **argv) {
	assert(argc == 2);
	const std::filesystem::path root(argv[1]), path = root / "detent-agent.json";
	std::filesystem::remove_all(root);
	std::filesystem::create_directories(root);
	auto write = [&](std::string_view value) {
		std::ofstream file(path); file << value; file.close();
		assert(::chmod(path.c_str(), 0644) == 0);
	};
	auto load = [&] { return detent_agent::load_config(detent_cli::Host::live(), detent_cli::testing::args<detent_cli::ConfigInputs>({"--config", path.string()})); };
	auto refused = [&](auto &&call) {
		bool rejected = false;
		try { call(); } catch (const std::exception &) { rejected = true; }
		assert(rejected);
	};
	// D4: the live Host is this host's; every location and the publisher read only the Host.
	const auto host = detent_cli::Host::live();
	assert(host.root == "/" && host.uid == ::geteuid());
	assert(detent_agent::publisher_uid(host, {}, false) == ::geteuid());
	assert(detent_agent::publisher_uid(host, std::to_string(::geteuid()), true) == ::geteuid());
	const auto account = ::getpwuid(::geteuid());
	assert(account && detent_agent::publisher_uid(host, std::string(account->pw_name), true) == ::geteuid());
	auto message = [&](auto &&call) {
		try { call(); } catch (const std::exception &error) { return std::string(error.what()); }
		return std::string("accepted");
	};
	assert(message([&] { host.account("detent-no-such-user-4242"); }) ==
		   "cannot resolve publisher user: detent-no-such-user-4242");
	refused([&] { detent_agent::publisher_uid(host, "4294967296", false); });
	refused([&] { detent_agent::publisher_uid(host, "4294967295", false); });
	refused([&] { detent_agent::publisher_uid(host, "", false); });
#ifdef __APPLE__
	assert(detent_cli::system_config_dir(host) == "/Library/Application Support/Detent");
#elif defined(__FreeBSD__)
	assert(detent_cli::system_config_dir(host) == "/usr/local/etc/detent");
#else
	assert(detent_cli::system_config_dir(host) == "/etc/detent");
#endif
#ifdef __linux__
	assert(detent_cli::default_runtime_dir(host, true) == "/run/detent");
	assert(detent_cli::default_state_dir(host, true) == "/var/lib/detent");
	assert(detent_cli::locate_agent_store(host, true) == "/var/lib/detent-agent");
#else
	assert(detent_cli::default_runtime_dir(host, true) == "/var/run/detent");
	assert(detent_cli::default_state_dir(host, true) == "/var/db/detent");
	assert(detent_cli::locate_agent_store(host, true) == "/var/db/detent-agent");
#endif
	const detent_cli::Host fake{root / "host", 60123, [](const std::string &name) -> std::uint32_t {
		if (name == "row-user") return 60125;
		throw std::runtime_error("cannot resolve publisher user: " + name);
	}};
	assert(detent_agent::publisher_uid(fake, {}, false) == 60123);
	assert(detent_agent::publisher_uid(fake, "row-user", false) == 60125);
	assert(detent_agent::publisher_uid(fake, "4242", false) == 4242);
	assert(message([&] { detent_agent::publisher_uid(fake, "other", false); }) == "cannot resolve publisher user: other");
	for (const auto &path : {detent_cli::system_config_dir(fake), detent_cli::default_runtime_dir(fake, true),
							 detent_cli::default_state_dir(fake, true), detent_cli::locate_agent_store(fake, true)})
		assert(path.string().starts_with((root / "host").string() + "/"));
	// The user store is S/agent; empty where S cannot be located.
	const std::string home = std::getenv("HOME") ? std::getenv("HOME") : "";
	::setenv("XDG_STATE_HOME", (root / "xdg").c_str(), 1);
	assert(detent_cli::locate_agent_store(fake) == root / "xdg" / "detent" / "agent");
	assert(detent_cli::locate_agent_store(fake) == detent_cli::locate_state_dir(fake) / "agent");
	::unsetenv("XDG_STATE_HOME");
	::unsetenv("HOME");
	assert(detent_cli::locate_agent_store(fake).empty());
	if (!home.empty()) ::setenv("HOME", home.c_str(), 1);
	::unsetenv("XDG_RUNTIME_DIR");
	::setenv("TMPDIR", root.c_str(), 1);
	assert(detent_cli::default_runtime_dir(fake) == std::filesystem::temp_directory_path() / "detent-60123");
	write("{\"publisher_user\":0,\"reader_validation\":\"prepared\"}");
	assert(load().at("--publisher-user") == "0");
	assert(::chmod(path.c_str(), 0664) == 0);
	refused(load);
	write("{\"publisher_user\":\"root\"}");
	assert(load().at("--publisher-user") == "root");
	ReaderCapacity prepared([](const auto &) { return std::nullopt; }, true);
	assert(prepared.limits().records == detent::local::ViewLimits::prepared().records);
	ReaderCapacity defaults([](const auto &) { return std::optional<std::string>{}; });
	assert(defaults.limits().records == 500000 && !defaults.limits().retirement_domain);
	write(R"({"reader_records":5000000,"reader_heap_bytes":3221225472,"reader_mapping_bytes":3221225472})");
	const auto config = load();
	assert(config.at("--reader-heap-bytes") == "3221225472");
	std::shared_ptr<detent::distribution::StorageLedger> heap, mapping;
	{
		ReaderCapacity capacity([&](const auto &limit) -> std::optional<std::string> {
			const auto found = config.find(std::string(limit.entry.flag()));
			return found == config.end() ? std::nullopt : std::optional(found->second);
		});
		assert(capacity.limits().records == 5000000);
		heap = capacity.limits().retirement_domain->storage_account();
		mapping = capacity.limits().mapping_account;
	}
	assert(heap->used() == 0 && mapping->used() == 0);
	assert(::chmod(path.c_str(), 0664) == 0);
	refused(load);
#ifdef __APPLE__
	write(R"({"reader_records":1})");
	const auto child = ::fork();
	assert(child >= 0);
	if (child == 0) {
		::execlp("chmod", "chmod", "+a", "everyone allow write", path.c_str(), nullptr);
		::_exit(127);
	}
	int status = 0;
	assert(::waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 0);
	struct stat acl_file{};
	assert(::stat(path.c_str(), &acl_file) == 0 && (acl_file.st_mode & 0777) == 0644);
	refused(load);
	write(R"({"verbosity":1})"); // every field of the main file is checked (D175)
	refused(load);
	const auto cleanup = ::fork();
	assert(cleanup >= 0);
	if (cleanup == 0) {
		::execlp("chmod", "chmod", "-N", path.c_str(), nullptr);
		::_exit(127);
	}
	assert(::waitpid(cleanup, &status, 0) == cleanup && WIFEXITED(status) && WEXITSTATUS(status) == 0);
#endif
	write(R"({"reader_records":1,"reader_records":2})"); refused(load);
	write(R"({"reader_heap_bytes":18446744073709551616})"); refused(load);
	write(R"({"reader_overrides":0})"); assert(load().at("--reader-overrides") == "0");
	const auto link = root / "link.json";
	std::filesystem::create_symlink(path.filename(), link);
	refused([&] { detent_agent::load_config(detent_cli::Host::live(), detent_cli::testing::args<detent_cli::ConfigInputs>({"--config", link.string()})); });
	write(R"({"verbosity":1})");
	refused([&] { detent_agent::load_config(detent_cli::Host::live(), detent_cli::testing::args<detent_cli::ConfigInputs>({"--config", link.string()})); });
	assert(load().at("--verbosity") == "1");
	for (const auto value : {"4294967296", "-1", "18446744073709551616"})
		refused([&] {
			ReaderCapacity capacity([&](const auto &limit) -> std::optional<std::string> {
				return limit.entry.flag() == "--reader-records" ? std::optional<std::string>(value) : std::nullopt;
			});
		});
	std::filesystem::remove_all(root);
}

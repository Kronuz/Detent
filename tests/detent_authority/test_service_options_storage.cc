// storage_backend selects the completion policy on every platform: `auto` Automatic, `native`
// RequireNative, `fallback` Fallback. The configuration parse keeps each name and refuses any other, and
// `native` where the platform has no native completion IO (macOS); the service refuses that too. For
// each accepted name a service starts, appends once, and its health shows the queue it built:
// `fallback` never touches the kernel's IO (no native submission, no setup error); `auto` and `native`
// submit natively on Linux (io_uring) and FreeBSD (AIO); macOS's `auto` runs on the worker and reports
// ENOTSUP as its setup error.
#include "service.hh"
#include "support/handler_harness.hh"

#include <cerrno>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <thread>
#include <unistd.h>

using namespace detent::authority;
namespace {
#if defined(__linux__) || defined(__FreeBSD__)
constexpr bool native_platform = true;
#else
constexpr bool native_platform = false;
#endif
const std::string refusal = "authority storage backend native: this platform has no native completion IO";
const std::string identity = R"("cluster":"63000000000000000000000000000000","group":"67000000000000000000000000000000",)"
							 R"("epoch":"65000000000000000000000000000000")";
int status = 0;
void fail(const std::string &what) {
	std::cerr << "storage backend: " << what << '\n';
	status = 1;
}
void write_private(const std::filesystem::path &path, const std::string &text) {
	std::ofstream(path) << text;
	std::filesystem::permissions(path, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
								 std::filesystem::perm_options::replace);
}
// The parse of a configuration whose storage_backend is `backend` ("" leaves it out): the value it keeps,
// or the refusal's text after "refused: ".
std::string parsed(const std::filesystem::path &root, const std::string &backend) {
	const auto config = root / "detent-authority.json";
	write_private(root / "secrets.json",
				  R"({"credentials":[{"token":"0123456789abcdef0123456789abcdef","producer":"writer","namespaces":["ns"]}]})");
	write_private(config, "{" + identity + R"(,"directory":"state","secrets":"secrets.json")" +
							  (backend.empty() ? "" : R"(,"storage_backend":")" + backend + "\"") + "}");
	try {
		return load_service_options(config).storage_backend;
	} catch (const std::exception &error) {
		return std::string("refused: ") + error.what();
	}
}
ServiceOptions options(const std::filesystem::path &directory, const std::string &backend) {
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
	o.storage_backend = backend;
	return o;
}
std::string health(Service &service) {
	http::Request r;
	r.method = "GET";
	r.path = "/v1/health";
	detent_test::Writer w;
	detent_test::run_handle(service, r, w);
	return w.body;
}
std::optional<long long> number(const std::string &body, const std::string &key) {
	const auto at = body.find("\"" + key + "\":");
	if (at == std::string::npos || body.compare(at + key.size() + 3, 4, "true") == 0 ||
		body.compare(at + key.size() + 3, 5, "false") == 0)
		return std::nullopt;
	return std::stoll(body.substr(at + key.size() + 3));
}
std::optional<bool> flag(const std::string &body, const std::string &key) {
	const auto at = body.find("\"" + key + "\":");
	if (at == std::string::npos)
		return std::nullopt;
	return body.compare(at + key.size() + 3, 4, "true") == 0;
}
// One append (/v2/open, once the lone voter leads), then the health snapshot that has published it.
std::optional<std::string> appended(Service &service, const std::string &name) {
	detent_test::Writer opened;
	for (unsigned attempt = 0; attempt < 100 && opened.code != 200; ++attempt) {
		http::Request r;
		r.method = "POST";
		r.path = "/v2/open";
		r.headers.emplace_back("Authorization", "Bearer 0123456789abcdef0123456789abcdef");
		opened = {};
		try {
			detent_test::run_handler(service, r, opened,
									 "{" + identity + R"(,"expected_generation":0,"nonce":"6e000000000000000000000000000000"})");
		} catch (const http::RequestRejected &error) {
			opened.code = error.status();
			opened.body = error.what();
		}
		if (opened.code != 200)
			std::this_thread::sleep_for(std::chrono::milliseconds(20));
	}
	if (opened.code != 200) {
		fail(name + ": open: " + std::to_string(opened.code) + " " + opened.body);
		return std::nullopt;
	}
	// The open's writes completed before its reply; the first snapshot that counts any submission.
	for (unsigned attempt = 0;; ++attempt) {
		auto body = health(service);
		if (number(body, "io_native_submitted").value_or(0) + number(body, "io_fallback_submitted").value_or(0) > 0 ||
			attempt == 250)
			return body;
		std::this_thread::sleep_for(std::chrono::milliseconds(20));
	}
}
void run(const std::filesystem::path &root, const std::string &backend) {
	const auto directory = root / ("service-" + backend);
	std::filesystem::remove_all(directory);
	std::optional<std::string> body;
	try {
		Service service(options(directory, backend));
		if (!native_platform && backend == "native")
			return fail("native: a service started on a platform with no native completion IO");
		body = appended(service, backend);
	} catch (const std::exception &error) {
		if (!native_platform && backend == "native") {
			if (error.what() != refusal)
				fail("native: refused with another error: " + std::string(error.what()));
			return;
		}
		return fail(backend + ": " + error.what());
	}
	if (!body)
		return;
	const auto available = flag(*body, "io_native_available");
	const auto setup_error = number(*body, "io_setup_error");
	const auto native = number(*body, "io_native_submitted").value_or(-1);
	const auto fallback = number(*body, "io_fallback_submitted").value_or(-1);
	const auto line = backend + ": io_native_available " + (available ? (*available ? "true" : "false") : "missing") +
					  ", io_setup_error " + (setup_error ? std::to_string(*setup_error) : "missing") +
					  ", io_native_submitted " + std::to_string(native) + ", io_fallback_submitted " +
					  std::to_string(fallback);
	std::cout << line << '\n';
	if (backend == "fallback") {
		if (available != false || setup_error != 0 || native != 0 || fallback <= 0)
			fail(line + ": expected no native IO (false, 0, 0) and the worker's submissions");
	} else if (native_platform) {
		if (available != true || setup_error != 0 || native <= 0)
			fail(line + ": expected native IO (true, 0, some native submissions)");
	} else if (available != false || setup_error != ENOTSUP || native != 0 || fallback <= 0) {
		fail(line + ": expected the worker (false, ENOTSUP " + std::to_string(ENOTSUP) + ", 0, some)");
	}
}
} // namespace

int main() {
	const auto root =
		std::filesystem::current_path() / ".scratch" / ("authority-storage-backend-" + std::to_string(::getpid()));
	std::filesystem::remove_all(root);
	std::filesystem::create_directories(root);
	std::filesystem::permissions(root, std::filesystem::perms::owner_all, std::filesystem::perm_options::replace);
	for (const std::string backend : {"", "auto", "native", "fallback", "io_uring"}) {
		const auto value = parsed(root, backend);
		const auto expected = backend.empty()			  ? std::string("auto")
							  : backend == "io_uring"	  ? "refused: authority storage backend policy"
							  : backend == "native" && !native_platform ? "refused: " + refusal
																		: backend;
		if (value != expected)
			fail("parse " + (backend.empty() ? std::string("(absent)") : backend) + ": " + value + ", expected " + expected);
	}
	for (const std::string backend : {"auto", "native", "fallback"})
		run(root, backend);
	std::filesystem::remove_all(root);
	if (!status)
		std::cout << "storage_backend: auto, native and fallback select their completion policy\n";
	return status;
}

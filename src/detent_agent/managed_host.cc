#include "managed_host.hh"
#include "config.hh"
#include "managed_host_internal.hh"
#include "../detent_cli/config.hh"
#include "../detent_cli/logging.hh"
#include "detent_distribution/memory_resource.hh"
#include "detent_local/directory.hh"
#include "detent_transport/await_io.hh"
#include <asio.hpp>
#include <atomic>
#include <cassert>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <functional>
#include <future>
#include <lifecycle.hh>
#include <optional>
#include <sys/stat.h>
#include <sysexits.h>
#include <system_error>
#include <thread>
#include <tuple>
#include <unistd.h>
#include <utility>

namespace detent_agent {
namespace d = detent::distribution;
namespace t = detent::delivery;
namespace l = detent::local;
namespace detail {
// Ready when every followed namespace is published or the source has answered for it (C4).
bool may_announce_ready(const t::CoordinatorStatus &state) noexcept {
	return state.initialized && state.ready && state.phase != t::CoordinatorPhase::Fenced &&
		   state.phase != t::CoordinatorPhase::Closing && state.phase != t::CoordinatorPhase::Closed;
}
task::task<void> monitor(task::asio_scheduler &scheduler, std::shared_ptr<t::Coordinator> coordinator,
						 detent_cli::Ready ready, std::chrono::milliseconds preparation_timeout) {
	asio::steady_timer timer(scheduler.executor());
	bool announced = false;
	bool timed_out = false;
	const auto preparation_deadline = std::chrono::steady_clock::now() + preparation_timeout;
	std::uint64_t reported = 0;
	std::uint64_t failures = 0, rotations = 0, refresh_failures = 0, damaged_packs = 0;
	l::SyncCounters published_sync;
	l::ResidencyStats residency;
	t::TransferStatus transfers;
	std::optional<std::tuple<t::BuildStatus, std::uint64_t, std::uint64_t, std::uint64_t>> builds;
	std::optional<std::chrono::steady_clock::time_point> quorum_open;
	// The start's phases, each logged once when first seen (docs/mechanisms/agent-start-at-scale.md).
	const auto started = std::chrono::steady_clock::now();
	bool framed = false, building = false;
	auto phase = [&](const char *name) {
		const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() -
																					started);
		L_DEBUG("detent-agent: start phase {} at {} ms", name, elapsed.count());
	};
	while (!coordinator->drained()) {
		const auto state = coordinator->status();
		if (!framed && state.hash.frame.bytes) {
			framed = true;
			phase("frames");
		}
		if (!building && state.worker_pending && state.initialized) {
			building = true;
			phase("build");
		}
		if (!announced && !timed_out && std::chrono::steady_clock::now() >= preparation_deadline) {
			timed_out = true;
			coordinator->close();
		}
		if (!announced && !timed_out && may_announce_ready(state)) {
			L_INFO("detent-agent: managed local store ready, {} namespaces selected",
				   state.selected.namespaces.size());
			try {
				ready();
			} catch (...) {
				coordinator->close();
				throw;
			}
			announced = true;
		}
		if (state.responses != reported) {
			L_DEBUG("detent-agent: managed publication of response {}, {} namespaces selected", state.responses,
					state.selected.namespaces.size());
			reported = state.responses;
		}
		if (state.source_rotations != rotations) {
			L_INFO("detent-agent: managed source endpoint {} after {} rotations", state.source_endpoint_index,
				   state.source_rotations);
			rotations = state.source_rotations;
		}
		if (state.quorum_refresh_failures != refresh_failures) {
			L_WARNING("detent-agent: managed quorum refresh failures {}", state.quorum_refresh_failures);
			refresh_failures = state.quorum_refresh_failures;
		}
		if (!(state.sync.publication == published_sync)) {
			published_sync = state.sync.publication;
			L_INFO("detent-agent: publication synced {} files in {} groups, {} directory syncs, {} device flushes; "
				   "{} device flushes since start (startup {})",
				   published_sync.files, published_sync.groups, published_sync.directory_syncs,
				   published_sync.device_flushes, state.sync.total.device_flushes,
				   state.sync.startup.device_flushes);
			L_INFO("detent-agent: hashed {} bytes since start: {} to build, {} to check, {} in frames",
				   state.hash.total_bytes(), state.hash.built_bytes(), state.hash.checked_bytes(),
				   state.hash.frame.bytes);
		}
		// Residency's line at a new state, a new refusal or a change in skipped files, not at every publish.
		if (const auto &now = state.residency; now.state != residency.state || now.refusals != residency.refusals ||
											   now.skipped_files != residency.skipped_files ||
											   now.capped_files != residency.capped_files) {
			residency = now;
			if (residency.state == l::ResidencyState::On)
				L_INFO("detent-agent: {}", l::residency_line(residency));
			else
				L_WARNING("detent-agent: {}", l::residency_line(residency));
		}
		if (state.transfers.received != transfers.received || state.transfers.refused != transfers.refused) {
			transfers = state.transfers;
			L_INFO("detent-agent: page transfers {} received ({} bytes), {} refused", transfers.received,
				   transfers.bytes, transfers.refused);
		}
		// The build-sites line (agent-no-tree-builds D2) at the first status and whenever it changes,
		// between worker jobs, so a job's bytes and its site's count are read together.
		if (const auto now = std::tuple(state.builds, state.hash.built_bytes(), state.sync.total.tables,
										state.sync.total.table_bytes);
			!state.worker_pending && builds != now) {
			builds = now;
			const auto &b = state.builds;
			L_INFO("detent-agent: builds since start: {} bytes hashed to build; records_delta {} ({} bytes), "
				   "records_full_copy {} ({} bytes), compaction {} ({} bytes), pages_full_copy {} ({} bytes), "
				   "pages_delta {} ({} bytes); {} plans, {} unchanged, {} failed; {} tables ({} bytes)",
				   state.hash.built_bytes(), b.records_delta.count, b.records_delta.bytes, b.records_full_copy.count,
				   b.records_full_copy.bytes, b.compaction.count, b.compaction.bytes, b.pages_full_copy.count,
				   b.pages_full_copy.bytes, b.pages_delta.count, b.pages_delta.bytes, b.plans, b.unchanged, b.failed,
				   state.sync.total.tables, state.sync.total.table_bytes);
		}
		if (state.scrub.damaged_packs != damaged_packs) {
			L_WARNING("detent-agent: managed scrub found {} damaged packs in the selected generation after {} "
					  "passes; reads of their pages fail with a source failure",
					  state.scrub.damaged_packs, state.scrub.passes);
			damaged_packs = state.scrub.damaged_packs;
		}
		if (state.last_quorum_open != quorum_open) {
			L_DEBUG("detent-agent: managed quorum Open succeeded at endpoint {}",
					state.source_endpoint_index);
			quorum_open = state.last_quorum_open;
		}
		if (state.failures != failures) {
			std::string detail;
			if (state.error) {
				try {
					std::rethrow_exception(state.error);
				} catch (const std::exception &error) {
					detail = error.what();
				} catch (...) {
					detail = "unknown failure";
				}
			}
			L_WARNING("detent-agent: managed delivery failures {}, preserving durable selection: {}",
					  state.failures, detail);
			failures = state.failures;
		}
		timer.expires_after(std::chrono::milliseconds(20));
		co_await detent::transport::await_timer(timer);
	}
	if (timed_out)
		throw std::runtime_error("managed preparation timed out after draining accepted work");
	const auto terminal = coordinator->status();
	if (terminal.phase == t::CoordinatorPhase::Fenced) {
		if (terminal.error)
			std::rethrow_exception(terminal.error);
		throw std::runtime_error("managed delivery fenced after drainage");
	}
	if (!announced && terminal.error)
		std::rethrow_exception(terminal.error);
	if (!announced)
		throw std::runtime_error("managed local startup failed before readiness");
}
} // namespace detail
namespace {
constexpr std::chrono::milliseconds kShutdownGrace{5'000};
// The coordinator as a component. start() runs it; stop() closes it, so it refuses new work and drains;
// drain() ends when it has, or at the stop bound's abandon.
struct CoordinatorComponent {
	std::shared_ptr<t::Coordinator> coordinator;
	std::function<void()> launch;
	task::event &done;
	std::atomic<bool> &finished;
	task::task<void> start(task::cancel_token) {
		launch();
		co_return;
	}
	void stop() { coordinator->close(); }
	task::task<std::vector<std::string>> drain(const task::stop_bound &bound) {
		task::cancel_callback abandoned(bound.abandon, [this] { done.set(); });
		co_await done;
		if (!finished.load(std::memory_order_acquire))
			co_return std::vector<std::string>{"managed delivery: still draining"};
		co_return std::vector<std::string>{};
	}
	void flush() {}
	std::string name() const { return "coordinator"; }
};
// Ready once the monitor announces it: start() waits for that, or for the stop.
struct ReadyComponent {
	task::event &announced;
	task::task<void> start(task::cancel_token stop) {
		task::cancel_callback ended(stop, [this] { announced.set(); });
		co_await announced;
	}
	void stop() {}
	task::task<std::vector<std::string>> drain(const task::stop_bound &) { co_return std::vector<std::string>{}; }
	void flush() {}
	std::string name() const { return "ready"; }
};
task::task<void> supervise(task::asio_scheduler &scheduler, std::shared_ptr<t::Coordinator> coordinator,
						   detent_cli::Ready ready) {
	co_await task::when_all(coordinator->run(), detail::monitor(scheduler, coordinator, std::move(ready),
																managed_startup_timeout));
}

#ifdef DETENT_AGENT_HOLD_HOOK
// Test-only twin (tests/detent_agent/CMakeLists.txt): with DETENT_AGENT_HOLD_AT=PHASE and
// DETENT_AGENT_HOLD_FILE=PATH it writes its pid to PATH.held at that phase and waits until PATH exists.
void hold_at(const char *phase) {
	const char *want = std::getenv("DETENT_AGENT_HOLD_AT"), *file = std::getenv("DETENT_AGENT_HOLD_FILE");
	if (!want || !file || std::strcmp(want, phase))
		return;
	const auto held = std::string(file) + ".held", writing = held + ".new";
	if (std::FILE *out = std::fopen(writing.c_str(), "w")) {
		std::fprintf(out, "%d\n", int(::getpid()));
		std::fclose(out);
		std::rename(writing.c_str(), held.c_str());
	}
	while (::access(file, F_OK))
		std::this_thread::sleep_for(std::chrono::milliseconds{5});
}
#else
void hold_at(const char *) {}
#endif

// D4: an absent or empty store directory initializes; one holding anything opens as release 1's does.
bool uninitialized(const std::filesystem::path &directory) {
	const int descriptor = ::open(directory.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (descriptor < 0)
		return errno == ENOENT;
	DIR *entries = ::fdopendir(descriptor);
	if (!entries) {
		::close(descriptor);
		return false;
	}
	bool empty = true;
	while (const dirent *entry = ::readdir(entries))
		if (std::strcmp(entry->d_name, ".") && std::strcmp(entry->d_name, "..")) {
			empty = false;
			break;
		}
	::closedir(entries);
	return empty;
}

[[noreturn]] void store_failure(const char *operation, const std::filesystem::path &directory) {
	throw std::system_error(errno, std::generic_category(), std::string(operation) + " " + directory.string());
}

// D4's default user store, S/agent: created 0700 or opened relative to the door's descriptor, which
// passed R2. Both descriptors are held until the store's identity is checked against this one's.
struct DefaultStore {
	l::ProvisionedDirectory state;
	int descriptor = -1;
	l::DirectoryIdentity identity;
	DefaultStore(const DefaultStore &) = delete;
	DefaultStore &operator=(const DefaultStore &) = delete;
	DefaultStore(const detent_cli::Host &host, const std::filesystem::path &directory)
		: state(detent_cli::provision_state_dir(host)) {
		const int parent = state.descriptor();
		const bool created = ::mkdirat(parent, "agent", 0700) == 0;
		if (!created && errno != EEXIST)
			store_failure("create managed store", directory);
		constexpr int flags = O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC;
		descriptor = ::openat(parent, "agent", flags);
		// A umask that clears the owner's bits leaves it unopenable; S is the caller's own (R2).
		if (descriptor < 0 && created && errno == EACCES) {
			if (::fchmodat(parent, "agent", 0700, AT_SYMLINK_NOFOLLOW))
				store_failure("set managed store permissions", directory);
			descriptor = ::openat(parent, "agent", flags);
		}
		if (descriptor < 0)
			store_failure("open managed store", directory);
		if (created && (::fchmod(descriptor, 0700) || ::fsync(descriptor) || ::fsync(parent)))
			fail("provision managed store", directory);
		struct stat status{};
		if (::fstat(descriptor, &status))
			fail("inspect managed store", directory);
		identity = {std::uint64_t(status.st_dev), std::uint64_t(status.st_ino)};
	}
	~DefaultStore() {
		if (descriptor >= 0)
			::close(descriptor);
	}

  private:
	[[noreturn]] void fail(const char *operation, const std::filesystem::path &directory) {
		const int error = errno;
		::close(std::exchange(descriptor, -1));
		errno = error;
		store_failure(operation, directory);
	}
};
} // namespace
static int run_managed_owned(const detent_cli::Host &host, const std::filesystem::path &configuration,
							 const std::filesystem::path &directory, detent::local::StoreOpenMode mode, bool system,
							 bool default_store, const ManagedSettings &settings, const detent_cli::Ready &ready,
							 task::stop_signals &signals) {
	asio::io_context io(1);
	task::asio_scheduler scheduler(io.get_executor());
	asio::thread_pool worker(1);
	// Configuration, TLS files, entropy, census and semantic startup recovery
	// belong on the configuration worker, before owner admission starts.
	std::promise<ManagedOptions> configured;
	auto prepared = configured.get_future();
	asio::post(worker, [&] {
		try {
			configured.set_value(load_managed_options(configuration, directory, mode, system));
		} catch (...) {
			configured.set_exception(std::current_exception());
		}
	});
	auto options = prepared.get();
	auto account = std::make_shared<d::StorageLedger>(options.heap_bytes);
	d::RetirementRuntime runtime(account, 2);
	auto domain = runtime.domain(account, 4096);
	options.coordinator.view_limits.retirement_domain = &domain;
	options.coordinator.view_limits.mapping_account =
		std::make_shared<d::StorageLedger>(options.mapping_bytes);
	options.disk.recovery_limits = options.coordinator.view_limits;
	options.disk.residency = true; // the agent keeps its readers' files wired (D201)
	auto queue = kronuz::io::completion::make_native_queue(
		kronuz::io::completion::AllocationContext(d::make_storage_resource(account)));
	auto driver = std::allocate_shared<t::NativeDriver>(d::StorageAllocator<t::NativeDriver>(account),
														scheduler, queue, true);
	options.coordinator.source.scheduler = &scheduler;
	auto coordinator = t::prepare_coordinator(std::move(options.coordinator), driver, domain, worker);
	std::promise<std::shared_ptr<l::DiskStore>> opened;
	auto opening = opened.get_future();
	asio::post(worker, [&] {
		try {
			// D4: a start initializes an absent or empty store, root never implicitly (R1). The default user
			// store goes through the door; a named one and the system store are provisioned by path.
			if (options.disk.mode == l::StoreOpenMode::ExistingManaged && host.uid != 0 && uninitialized(directory))
				options.disk.mode = l::StoreOpenMode::FreshEmpty;
			std::optional<l::ProvisionedDirectory> provisioned;
			std::optional<DefaultStore> created;
			if (options.disk.mode == l::StoreOpenMode::FreshEmpty) {
				hold_at("door");
				if (default_store && !system)
					created.emplace(host, directory);
				else
					provisioned.emplace(l::provision_directory(directory, system ? 0755 : 0700));
			}
			hold_at("store");
			auto store = l::make_disk_store(domain, directory, account, options.disk);
			if (provisioned)
				provisioned->verify_name();
			if ((provisioned && provisioned->identity() != store->directory_identity()) ||
				(created && created->identity != store->directory_identity()))
				throw std::runtime_error("managed store differs from provisioned root");
			hold_at("opened");
			opened.set_value(std::move(store));
		} catch (...) {
			opened.set_exception(std::current_exception());
		}
	});
	auto store = opening.get();
	coordinator->attach_store(store);
	task::event announced, done;
	std::atomic<bool> finished{false};
	CoordinatorComponent coordinator_component{coordinator, [&] {
		task::spawn(task::scheduler_ref::of(scheduler),
					supervise(scheduler, coordinator, [&] { announced.set(); }),
					[&](std::exception_ptr error) {
						if (error)
							signals.fail(error);
						finished.store(true, std::memory_order_release);
						done.set();
					});
	}, done, finished};
	ReadyComponent ready_component{announced};
	const task::stop_timing timing{settings.shutdown_timeout,
								   std::min<std::chrono::nanoseconds>(kShutdownGrace, settings.shutdown_timeout)};
	task::stopped result;
	task::spawn(task::scheduler_ref::of(scheduler),
				task::lifecycle(scheduler, signals, timing, ready, coordinator_component, ready_component),
				[&](std::exception_ptr error, std::optional<task::stopped> stopped) {
					result = stopped ? std::move(*stopped) : task::stopped{error};
					io.stop();
				});
	io.run(); // the lifecycle holds the loop's work guard until every flush returned
	// Teardown (D15): the loop has stopped, so close the scheduler, then destroy what is still suspended on it.
	scheduler.close();
	scheduler.destroy_roots();
	worker.join();
	coordinator.reset();
	driver.reset();
	queue.reset();
	store.reset();
	domain.close().wait();
	for (const auto &line : result.unfinished)
		L_WARNING("detent-agent: unfinished: {}", line);
	if (result.failure)
		std::rethrow_exception(result.failure);
	if (!result.ready && settings.detach)
		throw std::runtime_error("stopped before startup completed");
	L_NOTICE("detent-agent: managed delivery drained");
	return result.unfinished.empty() ? 0 : EX_TEMPFAIL;
}
int run_managed(const detent_cli::Host &host, const std::filesystem::path &configuration,
				const std::filesystem::path &directory, detent::local::StoreOpenMode mode, bool system,
				bool default_store, const ManagedSettings &settings, const detent_cli::Ready &ready,
				task::stop_signals &signals) {
	// The io_context may hold a cancelled deadline's handler until it is destroyed, so the check
	// follows the owned run (T13).
	[[maybe_unused]] const auto frames = task::detail::live_frames();
	const int result = run_managed_owned(host, configuration, directory, mode, system, default_store, settings,
										 ready, signals);
	assert(task::detail::live_frames() == frames && "a task frame outlived the managed host (T13)");
	return result;
}
} // namespace detent_agent

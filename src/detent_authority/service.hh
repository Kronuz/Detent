#pragma once
#include <atomic>
#include "../detent_cli/config.hh"
#include "detent/owner_loop.hh"
#include "detent_distribution/grants.hh"
#include "detent_distribution/protocol.hh"
#include "detent_distribution_http/session_request.hh"
#include "frames_export.hh"
#include "namespace_sessions.hh"
#include "node.hh"
#include "subscription.hh"
#include "subscription_admission.hh"
#include "peers.hh"
#include <chrono>
#include <connection_admission.h>
#include <deque>
#include <filesystem>
#include <functional>
#include <future>
#include <variant>
#include <http_handler.h>
#include <mutex>
#include <optional>
#include <set>

namespace detent::authority {
class LayoutExport;
struct Credential {
	std::string token, producer;
	// W13 patterns: exact names, whole-component prefixes `p.*` and `*`.
	std::set<std::string> namespaces;
	std::string principal;
	std::uint64_t policy_epoch = 1;
	bool publish = true;
	distribution::NamespaceGrants grants; // The service builds it from `namespaces`.
};
struct ServiceOptions {
	NodeOptions node;
	std::filesystem::path directory;
	std::vector<Credential> credentials;
	std::optional<kronuz::consensus::transport::PeerOptions> peers;
	std::optional<reactor::tls::Options> publisher_tls;
	asio::ip::address publisher_bind = asio::ip::make_address(detent_cli::kLoopbackHost);
	std::string publisher_name = "localhost";
	// Linux queue setup policy; namespace/open composites may still use bounded fallback.
	std::string storage_backend = "auto";
	std::size_t requests = 1024, queued_bytes = 16 * 1024 * 1024;
	std::size_t reply_bytes = 16 * 1024 * 1024;
	std::size_t delivery_heap_bytes = 128 * 1024 * 1024;
	distribution::Limits delivery;
	SubscriptionLimits subscriptions;
	SubscriptionRequestLimits subscription_requests;
	std::chrono::milliseconds subscription_wait{30000};
	// The leader's idle seal (D136): changes unsealed this long get a seal entry, so a relay
	// mirrors a quiet cluster's writes within it.
	std::chrono::milliseconds seal_after{1000};
	std::chrono::milliseconds timeout{5000};
	std::optional<std::chrono::milliseconds> delivery_timeout;
};
// With `main_only` it validates the whole main file and opens neither the secrets file nor a TLS key.
ServiceOptions load_service_options(const std::filesystem::path &path, bool main_only = false);
// What --status reads from the main file, after the whole file validates: where the publisher listens and how to verify it. It never opens the
// secrets file or a TLS key, so an operator who cannot read them can still probe.
struct StatusTarget {
	asio::ip::address bind = asio::ip::make_address(detent_cli::kLoopbackHost);
	std::optional<std::string> certificate_authority; // the publisher's TLS CA, when it serves HTTPS
	std::string name = "localhost";
};
StatusTarget load_status_target(const std::filesystem::path &path);
class Service final : public http::HttpHandler {
  public:
	explicit Service(ServiceOptions options);
	~Service() override;
	void observe_connections(std::shared_ptr<const reactor::ConnectionAdmission> observer);
	task::task<void> handle(http::Request &request, http::ResponseWriter &response) override;
	std::unique_ptr<http::RequestExtension> create_extension(const http::Request &request) override;
	std::unique_ptr<http::BodySink> on_request_body(http::Request &request) override;
	// Ends every owner wait with its truthful reply (D10) and stops admitting. Call before the HTTP
	// service stops.
	void begin_shutdown() noexcept;
	// Waits until the runtime has settled every task and left its loop; the owner keeps running.
	// Call after the HTTP service stops and before the owner's phases.
	void drain();
	// The runtime's loop; its D15 phases belong to the process.
	[[nodiscard]] detent::OwnerLoop &owner() noexcept { return owner_; }
	// Whether this node leads or follows a known leader: health reports ready only then, and
	// /v2/open is accepted once it holds. Set after health is published, so health never lags it.
	[[nodiscard]] bool has_leader() const noexcept { return leader_known_.load(std::memory_order_acquire); }
	// Why the runtime stopped after admission (the exception's text), or nothing while it runs.
	[[nodiscard]] std::optional<std::string> failure() const;

  private:
	struct ReplyAdmission;
	struct Reply {
		int status;
		std::string body;
		bool enveloped = false;
		std::shared_ptr<ReplyAdmission> reservation;
		// A binary body (a relay's layouts or history file) is never enveloped.
		std::string_view content_type = "application/json";
		std::vector<std::pair<std::string, std::string>> headers;
	};
	struct Admission;
	struct Runtime;
	struct Accounting;
	struct Delivery;
	struct Task {
		enum class Kind {
			Command,
			Read,
			Result,
			Distribution,
			SessionOpen,
			SessionNext,
			SessionClose,
			HistoryLayouts, // W8: a relay reads layouts and files by name, answered from this voter's history
			HistoryFile
		} kind;
		std::shared_ptr<Delivery> delivery;
		std::shared_ptr<const AuthorizedScope> retiring_scope;
		std::shared_ptr<Admission> admission;
		Command command;
		bool retiring = false, settled = false;
		bool quorum_pending = false, quorum_ready = false, exporting = false, session_initialized = false;
		bool force_snapshot = false, export_ready = false;
		bool authorization_queued = false, authorization_ready = false;
		distribution::Identity session{};
		SubscriptionPrincipal principal;
		std::optional<SubscriptionRequestToken> subscription_request;
		std::optional<SubscriptionOfferToken> subscription_offer;
		std::optional<distribution::Cursor> published;
		std::size_t authorization_cursor = 0, retirement_remaining = 0, retirement_slot = 0;
		std::size_t grant_cursor = 0;
		std::uint64_t authorization_incarnation = 0;
		std::string name_space;
		std::vector<std::string> keys;
		std::uint64_t generation = 0, sequence = 0;
		// HistoryFile: the range asked (D138), an offset and a length; none asks the whole file.
		std::optional<std::pair<std::uint64_t, std::uint64_t>> range;
		std::function<void(Reply)> complete;
		// A command, read or result waits on `done` on the owner; `outcome` is set once, by complete.
		task::event done;
		std::optional<Reply> outcome;
		std::chrono::steady_clock::time_point deadline;
		std::chrono::steady_clock::time_point poll_deadline;
		// W5 (version 2): the followed namespaces and their stores, `all`'s directory cursor, and
		// the group revision of the last look for changes, and the request's seal stamp: a next with
		// nothing new answers 204 at once while this voter's seal is above it.
		bool frames = false, bound = false, compressed = false;
		std::vector<Followed> follows;
		std::optional<distribution::DirectoryCursor> all;
		std::uint64_t looked = UINT64_MAX, seal = UINT64_MAX;
		SessionPrincipal frames_principal;
		std::optional<Reply> refused;
		// While its member's apply trails its lease: the applied index an Open, a Next, layouts or a file
		// waits past, and the lease's end (Core time) read when the wait began, where it refuses.
		struct Trailing {
			std::uint64_t applied = 0, until = 0;
		};
		std::optional<Trailing> trailing;
	};
	ServiceOptions options_;
	std::shared_ptr<Accounting> accounting_;
	mutable std::mutex mutex_;
	std::deque<std::shared_ptr<Task>> queue_;
	std::deque<std::shared_ptr<Task>> subscription_queue_;
	std::deque<std::shared_ptr<Task>> subscription_close_queue_;
	std::deque<std::shared_ptr<Task>> frames_queue_;
	std::set<std::string> busy_producers_;
	bool stopping_ = false;
	std::optional<std::string> failure_;
	std::atomic<bool> leader_known_{false};
	std::string health_ = "{}";
	std::shared_ptr<const reactor::ConnectionAdmission> connections_;
	std::chrono::steady_clock::time_point health_stamp_{};
	task::cancel_source stop_;
	std::shared_future<void> runtime_done_;
	std::shared_ptr<Admission> admit(const http::Request &request);
	task::task<void> run(std::promise<void> ready);
	void distribute(const http::Request &, http::ResponseWriter &, std::shared_ptr<Admission>);
	void subscription(const http::Request &, http::ResponseWriter &, std::shared_ptr<Admission>);
	void frames_request(const distribution_http::SessionRequest &, http::ResponseWriter &, std::shared_ptr<Task>);
	struct Extension;
	struct Outcome;
	struct Prepared;
	std::shared_ptr<Delivery> distribution_request(const distribution_http::SessionRequest &,
												   const Admission &);
	void stream_task(http::ResponseWriter &, const std::shared_ptr<Task> &);
	// Parses and validates a command, read or result on the loop; nothing is queued.
	Prepared prepare(const http::Request &request, std::shared_ptr<Admission> admission,
					 std::chrono::steady_clock::time_point deadline);
	// On the owner: queues a prepared task, or answers it at once (stopping, producer busy).
	void enqueue(const std::shared_ptr<Task> &task);
	Outcome reply_for(Task &task, task::cancel_reason why);
	Reply enveloped(Reply reply) const;
	// The history file a relay reads in ranges (D138), read and checked once: held by name and the
	// table's seal until its last range is answered, another file or seal is asked, or a range misses.
	struct HeldFile {
		std::string name_space, name;
		std::uint64_t seal = 0;
		std::string bytes;
	};
	static Reply history_reply(const Task &task, Node &node, LayoutExport &exporter, std::optional<HeldFile> &held,
							   std::uint64_t maximum);
	// Answers a submitted request through an owned stream that keeps the connection (D8).
	void write_owned(http::Request &, http::ResponseWriter &, Reply, std::shared_ptr<Admission>,
					 std::chrono::steady_clock::time_point outcome_deadline);
	// Declared last: destroyed first, so the loop is joined before anything the runtime uses goes.
	detent::OwnerLoop owner_;
};
} // namespace detent::authority

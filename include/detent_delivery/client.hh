#pragma once
#include "detent_distribution/allocator.hh"
#include "http_client_tls.h"
#include "reactor_tls.h"
#include "response.hh"
#include "task_asio.hh"
#include <asio/any_io_executor.hpp>
#include <asio/ip/tcp.hpp>
#include <chrono>
#include <stdexcept>
#include <string_view>
#include <variant>
namespace detent::delivery {
// The session's pooled TLS connections, charged to the client's ledger: ConnectionPool::make(executor,
// capacity, distribution::StorageAllocator<std::byte>(ledger)). Its executor runs every call; idle
// sockets count toward the caller's FD and TLS memory budgets until the pool retires them.
using ConnectionPool = http::client::Pool<distribution::StorageAllocator<std::byte>>;
struct ClientOptions {
	asio::ip::tcp::endpoint endpoint;
	std::string hostname, token;
	// Prepared on the startup/configuration worker. Runtime requests never
	// reopen certificate files or relax chain/hostname verification.
	std::shared_ptr<asio::ssl::context> tls_context;
	distribution::Limits limits;
	std::chrono::milliseconds timeout{60000};
	std::size_t request_bytes = 256 * 1024;
	bool compression = true;
	std::shared_ptr<ConnectionPool> connections;
	// The loop every operation, timer and socket of a call runs on; required.
	task::asio_scheduler *scheduler = nullptr;
};
enum class SessionResetReason {
	HistoryLost,
	RepresentationLimit,
	Expired,
	IdentityChanged,
	OutOfSync,
	Busy,
	AdmissionFull,
	Forbidden,
	Unauthorized,
	InvalidRequest,
	SourceBehind,
	NotLeader,
	Unavailable
};
class SourceUnavailableError : public std::runtime_error {
  public:
	using std::runtime_error::runtime_error;
};
class SourceTrustError : public std::runtime_error {
  public:
	using std::runtime_error::runtime_error;
};
class SessionResetError : public std::runtime_error {
  public:
	// `refusal` is what the authority answered ("503 distribution_unavailable"); the message names it.
	explicit SessionResetError(SessionResetReason reason, std::string_view refusal = {});
	SessionResetReason reason() const noexcept { return reason_; }

  private:
	SessionResetReason reason_;
};
} // namespace detent::delivery

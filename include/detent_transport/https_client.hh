#pragma once
#include "http_client_tls.h"
#include "reactor_tls.h"
#include <chrono>
#include <stdexcept>
#include <string>

namespace detent::transport {
namespace detail {
// Sends GET /v1/health on a connected stream and returns the 200 body; `maximum_bytes` bounds the
// bytes read. The client's failures keep the probe's messages: framing, bound, endpoint failed.
template <class Stream>
task::task<std::string> exchange_health(Stream &stream, const std::string &hostname, std::size_t maximum_bytes,
										task::cancel_token token) {
	http::Request request;
	request.method = "GET";
	request.target = "/v1/health";
	request.headers = {{"Host", hostname}};
	request.keep_alive = false;
	http::ResponseParser parser({.body_bytes = maximum_bytes, .wire_bytes = maximum_bytes});
	try {
		co_await http::client::exchange(stream, request.serialize(), parser, token);
	} catch (const http::client::Error &error) {
		throw std::runtime_error(error.failure() == http::client::Failure::framing ? "health response framing"
																				   : "health response bound");
	}
	if (parser.response().status != 200)
		throw std::runtime_error("health endpoint failed");
	co_return parser.take().body;
}
// Runs `fetch(scheduler, token)` on a private loop under one deadline for connect, handshake, write
// and read; an expired deadline throws "health deadline".
template <class Fetch> std::string health_before_deadline(std::chrono::milliseconds timeout, Fetch fetch) {
	try {
		return http::client::run<std::string>(std::chrono::steady_clock::now() + timeout, {}, std::move(fetch));
	} catch (const http::client::Error &error) {
		if (error.failure() == http::client::Failure::deadline)
			throw std::runtime_error("health deadline");
		throw;
	}
}
} // namespace detail
// CLI convenience: all network operations have one absolute asynchronous deadline.
inline std::string https_health(reactor::tls::Options options, asio::ip::tcp::endpoint endpoint, std::string hostname,
								std::chrono::milliseconds timeout = std::chrono::seconds(2),
								std::size_t maximum_bytes = 65536) {
	if (timeout <= std::chrono::milliseconds::zero() || !maximum_bytes ||
		hostname.find_first_of("\r\n") != std::string::npos)
		throw std::invalid_argument("HTTPS health options");
	asio::ssl::context context(asio::ssl::context::tls);
	reactor::tls::configure(context, options, reactor::tls::Role::Client);
	return detail::health_before_deadline(
		timeout, [&](task::asio_scheduler &scheduler, task::cancel_token token) -> task::task<std::string> {
			auto stream = co_await http::client::connect(scheduler.executor(), endpoint, context, hostname, token);
			co_return co_await detail::exchange_health(stream, hostname, maximum_bytes, token);
		});
}
// The same probe over plain HTTP, for an authority whose publisher is not TLS.
inline std::string http_health(asio::ip::tcp::endpoint endpoint, std::string hostname,
							   std::chrono::milliseconds timeout = std::chrono::seconds(2),
							   std::size_t maximum_bytes = 65536) {
	if (timeout <= std::chrono::milliseconds::zero() || !maximum_bytes ||
		hostname.find_first_of("\r\n") != std::string::npos)
		throw std::invalid_argument("HTTP health options");
	return detail::health_before_deadline(
		timeout, [&](task::asio_scheduler &scheduler, task::cancel_token token) -> task::task<std::string> {
			auto socket = co_await http::client::connect(scheduler.executor(), endpoint, token);
			co_return co_await detail::exchange_health(socket, hostname, maximum_bytes, token);
		});
}
} // namespace detent::transport

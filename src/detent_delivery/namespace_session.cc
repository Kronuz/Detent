#include "detent_delivery/namespace_session.hh"
#include "detent_distribution/framing.hh"
#include "detent_distribution/grants.hh"
#include "http_client_tls.h"
#include "session_control_internal.hh"
#include <algorithm>
#include <array>
#include <charconv>
#include <rapidjson/document.h>

namespace detent::delivery {
namespace d = distribution;
namespace {
void require(bool condition, const char *message) {
	if (!condition)
		throw std::invalid_argument(message);
}
void hex(std::string &out, std::span<const char> value) {
	for (unsigned char byte : value) {
		out += "0123456789abcdef"[byte >> 4];
		out += "0123456789abcdef"[byte & 15];
	}
}
std::string hex(std::span<const char> value) {
	std::string out;
	hex(out, value);
	return out;
}
std::uint64_t number(std::string_view value) {
	std::uint64_t result = 0;
	auto parsed = std::from_chars(value.data(), value.data() + value.size(), result);
	require(!value.empty() && parsed.ec == std::errc{} && parsed.ptr == value.data() + value.size(),
			"invalid session response integer");
	return result;
}
d::Identity identity(std::string_view text) {
	d::Identity result{};
	require(text.size() == 2 * result.size(), "invalid session identity length");
	auto digit = [](char c) -> unsigned {
		require((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'), "invalid session identity digit");
		return c <= '9' ? c - '0' : c - 'a' + 10;
	};
	for (std::size_t i = 0; i < result.size(); ++i)
		result[i] = static_cast<char>((digit(text[2 * i]) << 4) | digit(text[2 * i + 1]));
	require(result != d::Identity{}, "zero session identity");
	return result;
}
} // namespace

std::string namespace_session_body(SessionResponsePurpose purpose, const Following &following, bool compression,
								   d::Identity session, std::chrono::milliseconds wait) {
	std::string body = "{";
	if (purpose != SessionResponsePurpose::Open) {
		require(session != d::Identity{}, "a session request names its session");
		body += "\"session\":\"" + hex(session) + '"';
		if (purpose == SessionResponsePurpose::Close)
			return body + '}';
	} else {
		body += "\"profile\":1,\"coding\":\"";
		body += compression ? "zstd\"" : "raw\"";
	}
	d::Identity cluster{};
	if (following.all && following.all->cluster != d::Identity{})
		cluster = following.all->cluster;
	for (const auto &followed : following.namespaces)
		if (cluster == d::Identity{} && followed.cursor)
			cluster = followed.cursor->cluster;
	if (cluster != d::Identity{})
		body += ",\"cluster\":\"" + hex(cluster) + '"';
	body += ",\"namespaces\":[";
	std::string_view previous;
	for (const auto &followed : following.namespaces) {
		require(d::valid_namespace_name(followed.name) && (previous.empty() || previous < followed.name),
				"followed namespaces are not valid names in order");
		if (!previous.empty())
			body += ',';
		previous = followed.name;
		body += "[\"" + followed.name + '"';
		if (const auto &at = followed.cursor; at && at->cluster == cluster && at->incarnation != d::Identity{}) {
			body += ",\"" + hex(at->incarnation) + "\"," + std::to_string(at->position);
			if (followed.repair)
				body += ",true";
		}
		body += ']';
	}
	body += ']';
	require(!following.namespaces.empty() || following.all, "a session follows at least one namespace or all");
	if (following.all)
		body += ",\"all\":" +
				std::to_string(following.all->cluster == cluster ? following.all->position : std::uint64_t{0});
	if (purpose == SessionResponsePurpose::Next) {
		body += ",\"wait_ms\":" + std::to_string(wait.count()) + ",\"seal\":" + std::to_string(following.seal);
		if (const auto &resume = following.resume) {
			require(d::valid_namespace_name(resume->name) && resume->offset, "a resumed transfer is named");
			body += ",\"resume\":[\"" + resume->name + "\",\"" + hex(resume->root) + "\"," +
					std::to_string(resume->after) + ',' + std::to_string(resume->offset) + ']';
		}
	}
	else if (following.pages)
		body += ",\"pages\":true";
	if (purpose == SessionResponsePurpose::Open && !following.records.empty()) {
		body += ",\"records\":[";
		previous = {};
		for (const auto &name : following.records) {
			require(d::valid_namespace_name(name) && (previous.empty() || previous < name),
					"records namespaces are not valid names in order");
			if (!previous.empty())
				body += ',';
			previous = name;
			body += '"' + name + '"';
		}
		body += ']';
	}
	return body + '}';
}

struct FramesResponseDecoder::Impl {
	SessionResponsePurpose purpose;
	d::Identity session;
	bool compression;
	d::FrameSink *sink;
	d::Limits limits;
	http::ResponseParser parser{{.head_bytes = 65536, .fields = 128}};
	std::string control;
	d::StorageLedger::Ticket header_charge, control_charge; // The headers and the control body held.
	std::optional<d::FragmentDecoder> fragments;
	std::optional<d::SessionFramesDecoder> frames;
	std::optional<NamespaceSession> opened;
	std::optional<SessionResetReason> reset;
	std::string refusal; // the status and error the reset answered, for its message
	FramesOutcome outcome = FramesOutcome::Idle;
	// The body's bytes and its end, from the parser.
	struct Body final : http::BodySink {
		Impl &impl;
		explicit Body(Impl &owner) : impl(owner) {}
		void write(std::string_view bytes) override { impl.body(bytes); }
		void end() override { impl.finish(); }
	};
	Impl(SessionResponsePurpose kind, d::Identity id, bool coding, d::FrameSink *target, d::Limits bounds)
		: purpose(kind), session(id), compression(coding), sink(target), limits(d::detail::admitted_limits(bounds)) {
		require((purpose == SessionResponsePurpose::Open) == (session == d::Identity{}) &&
					(purpose != SessionResponsePurpose::Next || sink),
				"invalid session response binding");
		// Each header fragment and field is charged as it arrives: a refused charge stops the read.
		parser.set_head_admission([this](std::size_t n) { header_charge.absorb(limits.storage_account->admit(n)); });
		parser.set_headers_callback([this](const http::Response &response) -> std::unique_ptr<http::BodySink> {
			admit(response);
			return std::make_unique<Body>(*this);
		});
	}
	static std::string_view header(const http::Response &response, std::string_view key) {
		for (const auto &[name, value] : response.headers)
			if (name == key)
				return value;
		throw std::invalid_argument("missing session response header");
	}
	static bool has(const http::Response &response, std::string_view key) {
		return std::any_of(response.headers.begin(), response.headers.end(),
						   [&](const auto &field) { return field.first == key; });
	}
	void admit(const http::Response &response) {
		for (auto field = response.headers.begin(); field != response.headers.end(); ++field)
			require(std::none_of(std::next(field), response.headers.end(),
								 [&](const auto &other) { return other.first == field->first; }),
					"duplicate or excessive session response headers");
		require(parser.http_minor() == 1, "session response HTTP version");
		const auto status = response.status;
		if (status == 204) {
			require(purpose != SessionResponsePurpose::Open, "an open is answered with its session");
			return;
		}
		if (status == 200 && purpose == SessionResponsePurpose::Next) {
			require(header(response, "content-type") == "application/vnd.detent.frames" &&
						header(response, "x-detent-session") == hex(session) &&
						header(response, "x-detent-coding") == (compression ? "zstd" : "raw"),
					"session frames response negotiation mismatch");
			fragments.emplace(d::UpdateKind::Frames, limits.bytes, compression, limits.storage_account);
			frames.emplace(*sink, limits);
			outcome = FramesOutcome::Frames;
			return;
		}
		require(status == 200 ? purpose == SessionResponsePurpose::Open
							  : status == 400 || status == 401 || status == 403 || status == 409 || status == 410 ||
									status == 429 || status == 503,
				"session response status rejected");
		require(header(response, "content-type") == "application/json" && !has(response, "transfer-encoding") &&
					number(header(response, "content-length")) <= 4096,
				"session control body bound or type");
	}
	void body(std::string_view bytes) {
		require(parser.response().status != 204, "session response body unexpected");
		if (!fragments) {
			require(bytes.size() <= 4096 - control.size(), "session control body bound");
			control_charge.absorb(limits.storage_account->admit(bytes.size()));
			control.append(bytes);
			return;
		}
		auto input = std::span<const char>(bytes.data(), bytes.size());
		while (!input.empty()) {
			d::WorkBudget budget{input.size() + d::frame_header_bytes, 4};
			fragments->feed(input, budget);
			if (auto fragment = fragments->take()) {
				auto payload = std::span<const char>(fragment->bytes().data(), fragment->bytes().size());
				std::size_t work = payload.size();
				frames->feed(payload, work);
			}
		}
	}
	void finish() {
		const auto status = parser.response().status;
		if (fragments) {
			fragments->finish();
			frames->finish();
			return;
		}
		if (status == 204)
			return;
		rapidjson::Document json;
		json.Parse<rapidjson::kParseValidateEncodingFlag>(control.data(), control.size());
		require(!json.HasParseError() && json.IsObject(), "invalid session control JSON");
		auto text = [&](const char *key) -> std::string_view {
			require(json.HasMember(key) && json[key].IsString(), "invalid session control member");
			return {json[key].GetString(), json[key].GetStringLength()};
		};
		if (status != 200) {
			const auto error = text("error");
			reset = detail::session_reset_reason(status, error, json.HasMember("reason") ? text("reason") : std::string_view{});
			// Bounded and printable: the text is the authority's, and it lands in the agent's log.
			refusal = std::to_string(status) + " ";
			for (const char c : error.substr(0, 64))
				refusal += c >= ' ' && c < 127 ? c : '?';
			return;
		}
		require(json.MemberCount() == 2 && json.HasMember("wait_ms") && json["wait_ms"].IsUint64() &&
					json["wait_ms"].GetUint64() <= 60000,
				"invalid session opening response");
		opened = NamespaceSession{identity(text("session")), std::chrono::milliseconds(json["wait_ms"].GetUint64())};
	}
};
namespace {
// The parser's framing and limit refusals as the decoder has always reported them.
[[noreturn]] void refused(const http::client::Error &error) {
	if (error.failure() == http::client::Failure::truncated)
		throw std::invalid_argument("session response truncated");
	if (error.failure() == http::client::Failure::limit)
		throw std::invalid_argument("session response header bound");
	throw std::invalid_argument(std::string("invalid session response HTTP: ") + error.what());
}
} // namespace
FramesResponseDecoder::FramesResponseDecoder(SessionResponsePurpose purpose, d::Identity session, bool compression,
											 d::FrameSink *sink, d::Limits limits)
	: impl_([&] {
		  limits = d::detail::admitted_limits(std::move(limits));
		  auto account = limits.storage_account;
		  return d::make_storage_owner<Impl>(std::move(account), limits.storage_allocate, limits.storage_release,
											 purpose, session, compression, sink, limits);
	  }()) {}
FramesResponseDecoder::~FramesResponseDecoder() = default;
void FramesResponseDecoder::feed(std::span<const char> bytes) {
	auto &p = impl_->parser;
	require(!p.complete(), "bytes after the session response");
	std::size_t consumed = 0;
	try {
		consumed = p.feed(bytes.data(), bytes.size());
	} catch (const http::client::Error &error) {
		refused(error);
	}
	require(consumed == bytes.size(), "bytes after the session response");
}
void FramesResponseDecoder::eof() {
	try {
		impl_->parser.eof();
	} catch (const http::client::Error &error) {
		refused(error);
	}
}
bool FramesResponseDecoder::done() const noexcept { return impl_->parser.complete(); }
bool FramesResponseDecoder::reusable() const noexcept { return impl_->parser.keep_alive(); }
http::ResponseParser &FramesResponseDecoder::parser() noexcept { return impl_->parser; }
NamespaceSession FramesResponseDecoder::opened() const {
	require(done(), "session response incomplete");
	if (impl_->reset)
		throw SessionResetError(*impl_->reset, impl_->refusal);
	require(impl_->opened.has_value(), "not an opening response");
	return *impl_->opened;
}
FramesOutcome FramesResponseDecoder::outcome() const {
	require(done(), "session response incomplete");
	if (impl_->reset)
		throw SessionResetError(*impl_->reset, impl_->refusal);
	return impl_->outcome;
}

namespace {
task::task<void> exchange(ClientOptions options, std::string path, std::string body, FramesResponseDecoder &decoder,
						  task::cancel_token token) {
	detail::validate_transport(options);
	require(body.size() <= options.request_bytes, "session request byte bound");
	const auto expires = std::chrono::steady_clock::now() + options.timeout;
	task::deadline deadline(*options.scheduler, expires, token);
	http::Request request;
	request.method = "POST";
	request.target = std::move(path);
	request.headers = {{"Host", options.hostname},
					   {"Authorization", "Bearer " + options.token},
					   {"Content-Type", "application/json"}};
	request.keep_alive = options.connections != nullptr;
	request.body = std::move(body);
	const auto wire = request.serialize();
	const auto &executor = options.scheduler->executor();
	std::exception_ptr failure;
	try {
		const auto cancel = deadline.token();
		if (options.connections) {
			auto lease = options.connections->acquire(detail::connection_key(options), executor);
			co_await lease.connect(cancel);
			co_await lease.exchange(wire, decoder.parser(), cancel);
		} else {
			auto stream =
				co_await http::client::connect(executor, options.endpoint, *options.tls_context, options.hostname, cancel);
			co_await http::client::exchange(stream, wire, decoder.parser(), cancel);
		}
	} catch (...) {
		failure = std::current_exception();
	}
	if (failure) {
		if (deadline.expired())
			throw SourceUnavailableError("delivery network deadline");
		try {
			std::rethrow_exception(failure);
		} catch (const http::client::Error &error) {
			switch (error.failure()) {
			case http::client::Failure::trust: throw SourceTrustError("delivery TLS verification failed");
			case http::client::Failure::truncated:
				throw SourceUnavailableError("delivery transport closed before complete response");
			case http::client::Failure::pressure:
				throw SourceUnavailableError("delivery connection cache is fully leased");
			case http::client::Failure::framing:
				if (decoder.done())
					throw std::invalid_argument("bytes after the session response");
				refused(error);
			default: refused(error);
			}
		}
	}
}
} // namespace

task::task<NamespaceSession> open_namespace_session(ClientOptions options, Following following,
													task::cancel_token token) {
	FramesResponseDecoder decoder(SessionResponsePurpose::Open, {}, options.compression, nullptr, options.limits);
	auto body = namespace_session_body(SessionResponsePurpose::Open, following, options.compression);
	co_await exchange(std::move(options), "/distribution/session/open", std::move(body), decoder, std::move(token));
	co_return decoder.opened();
}
namespace {
// The frames of one response, prepared and charged to the ledger, and nothing published until
// publish(): destroying it without that discards them and refunds the ledger.
class StagedFrames final : public d::FrameSink {
  public:
	StagedFrames(FramePreparer &preparer, std::shared_ptr<d::StorageLedger> account)
		: preparer_(preparer), account_(std::move(account)) {}
	void directory(const d::DirectoryUpdate &update) override {
		std::size_t bytes = sizeof(update) + update.entries.size() * sizeof(d::DirectoryEntry);
		for (const auto &entry : update.entries)
			bytes += entry.name.size();
		held_.absorb(account_->admit(bytes));
		directory_ = update;
	}
	void frame(std::string_view name, d::FrameKind kind, std::uint64_t after, const d::NamespaceCursor &to) override {
		auto prepared = preparer_.prepare(name, kind, after, to);
		require(static_cast<bool>(prepared), "a frame prepared nothing");
		frames_.push_back(std::move(prepared));
		charged_ = 0;
		charge();
	}
	void piece(d::PieceKind kind, std::uint64_t first, std::uint64_t last) override {
		frames_.back()->piece(kind, first, last);
		charge();
	}
	void record(std::string_view key, std::uint64_t revision, const KnobDef *value) override {
		frames_.back()->record(key, revision, value);
		charge();
	}
	void root(const d::RootDigest &root) override { frames_.back()->root(root); }
	void pages(std::uint64_t offset) override { frames_.back()->pages(offset); }
	void chunk(std::string_view bytes) override {
		frames_.back()->chunk(bytes);
		charge();
	}
	void publish() {
		if (directory_)
			preparer_.directory(*directory_);
		for (auto &frame : frames_)
			frame->publish();
	}

  private:
	void charge() {
		const auto held = frames_.back()->bytes();
		if (held > charged_)
			held_.absorb(account_->admit(held - charged_));
		charged_ = std::max(charged_, held);
	}
	FramePreparer &preparer_;
	std::shared_ptr<d::StorageLedger> account_;
	d::StorageLedger::Ticket held_;
	std::optional<d::DirectoryUpdate> directory_;
	std::vector<std::unique_ptr<FramePreparer::Prepared>> frames_;
	std::size_t charged_ = 0; // Of the open frame.
};
} // namespace

task::task<FramesOutcome> next_namespace_session(ClientOptions options, NamespaceSession session, Following following,
												 std::chrono::milliseconds wait, FramePreparer &preparer,
												 task::cancel_token token) {
	require(session.valid() && wait >= std::chrono::milliseconds::zero() && wait <= session.maximum_wait,
			"invalid session next");
	options.limits = d::detail::admitted_limits(std::move(options.limits));
	StagedFrames staged(preparer, options.limits.storage_account);
	FramesResponseDecoder decoder(SessionResponsePurpose::Next, session.id, options.compression, &staged,
								  options.limits);
	auto body = namespace_session_body(SessionResponsePurpose::Next, following, options.compression, session.id, wait);
	co_await exchange(std::move(options), "/distribution/session/next", std::move(body), decoder, std::move(token));
	const auto outcome = decoder.outcome();
	if (outcome == FramesOutcome::Frames)
		staged.publish();
	co_return outcome;
}
task::task<void> close_namespace_session(ClientOptions options, NamespaceSession session, task::cancel_token token) {
	require(session.valid(), "invalid session close");
	FramesResponseDecoder decoder(SessionResponsePurpose::Close, session.id, options.compression, nullptr,
								  options.limits);
	auto body = namespace_session_body(SessionResponsePurpose::Close, {}, options.compression, session.id);
	co_await exchange(std::move(options), "/distribution/session/close", std::move(body), decoder, std::move(token));
	try {
		decoder.outcome();
	} catch (const SessionResetError &error) {
		if (error.reason() != SessionResetReason::Expired)
			throw;
	}
}
} // namespace detent::delivery

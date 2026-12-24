#include "detent_distribution_http/reply_pump.hh"

namespace detent::distribution_http {
void OwnedReplyPump::callbacks(http::StreamOptions &options, std::weak_ptr<OwnedReplyPump> weak,
								std::function<void()> changed) {
	options.on_writable = [weak, changed] {
		if (auto held = weak.lock()) {
			held->writable.store(true);
			changed();
		}
	};
	options.reply.on_settled = [weak, changed = std::move(changed)](http::ReplySettlement outcome) {
		if (auto held = weak.lock()) {
			held->written.store(outcome == http::ReplySettlement::Written);
			held->settled.store(true);
			changed();
		}
	};
}
void OwnedReplyPump::send_control(int status, std::string_view body,
								  std::shared_ptr<distribution::StorageLedger> account,
								  std::span<const std::pair<std::string, std::string>> headers) noexcept {
	if (!reply || started || settled.load())
		return;
	try {
		http::Response metadata;
		metadata.status = status;
		metadata.content_type = "application/json";
		metadata.headers.assign(headers.begin(), headers.end());
		auto bytes = distribution::make_owned_buffer(account, body.size());
		bytes->append(body);
		bytes->seal();
		if (!bytes->empty()) {
			control = std::move(bytes);
			if (reply->start(metadata, control->size(), true) != http::StreamSubmit::Accepted)
				reply->abandon();
			return;
		}
		if (reply->start(metadata, 0, true) != http::StreamSubmit::Accepted ||
			reply->finish() != http::StreamSubmit::Accepted)
			reply->abandon();
	} catch (...) {
		reply->abandon();
	}
}
http::StreamSubmit OwnedReplyPump::publish(std::shared_ptr<const distribution::OwnedBuffer> &pending) {
	if (!pending || !writable.exchange(false))
		return http::StreamSubmit::Busy;
	const auto result = reply->publish({pending, pending->view()});
	if (result == http::StreamSubmit::Accepted)
		pending.reset();
	return result;
}
void OwnedReplyPump::pump_control() noexcept {
	if (!control || settled.load())
		return;
	try {
		const auto result = publish(control);
		if (result == http::StreamSubmit::Accepted) {
			if (reply->finish() != http::StreamSubmit::Accepted)
				reply->abandon();
		} else if (result != http::StreamSubmit::Busy)
			reply->abandon();
	} catch (...) {
		reply->abandon();
	}
}
} // namespace detent::distribution_http

#include "frames_export.hh"
#include <algorithm>

namespace detent::authority {
namespace d = distribution;

FramesExport::FramesExport(std::vector<FramesRequest> requests, std::optional<d::DirectoryUpdate> directory,
						   d::Identity update, bool compress, std::shared_ptr<d::StorageLedger> account,
						   std::size_t maximum_bytes)
	: owned_(std::move(requests)), directory_(std::move(directory)), account_(std::move(account)),
	  maximum_(maximum_bytes), update_(update), compress_(compress) {
	requests_.reserve(owned_.size());
	for (const auto &request : owned_) {
		requests_.push_back({request.name, request.history.get(), request.store, request.dropped});
		requests_.back().repair = request.repair;
	}
	encoder_.emplace(directory_, requests_, account_);
	empty_ = !directory_; // A directory move with no granted entry still advances the client's cursor.
	for (const auto &answer : encoder_->answers())
		empty_ = empty_ && (answer.kind == d::AnswerKind::Current || answer.kind == d::AnswerKind::Ahead);
}
FramesExport::~FramesExport() = default;

FramesFailure frames_failure(const std::exception &error) noexcept {
	if (dynamic_cast<const FramesBehind *>(&error))
		return {503, "{\"error\":\"source_behind\"}"};
	return {503, "{\"error\":\"distribution_unavailable\"}"};
}

FramesPlan plan_frames(std::span<const Followed> follows, const std::optional<d::DirectoryCursor> &all,
					   const d::NamespaceGrants &grants, const State &state, const Identity &cluster,
					   const State &sealed, const history::Table &table, history::Files &files,
					   const ChangeHistory &ring) {
	FramesPlan plan;
	auto request = [&](const std::string &name, const std::optional<d::NamespaceCursor> &store, bool repair) {
		if (auto frozen = AuthorityHistory::freeze(name, cluster, state, sealed, table, files, ring)) {
			plan.requests.push_back({name, std::move(frozen), store, std::nullopt, repair});
			return;
		}
		const auto *entry = state.namespace_entry(name);
		if (!entry)
			return; // Not created on this voter.
		if (entry->live)
			throw FramesBehind("namespace history is not at the sealed state");
		// A store above the drop is at a later incarnation this voter has not applied: it gets no frame.
		if (store && !(store->cluster == cluster && store->position > entry->position))
			plan.requests.push_back({name, nullptr, store, d::NamespaceCursor{cluster, entry->incarnation, entry->position}});
	};
	for (const auto &[name, store, repair] : follows)
		request(name, store, repair);
	if (all) {
		d::DirectoryUpdate update;
		update.from = all->cluster == cluster ? all->position : 0;
		update.to = {cluster, state.directory_position()};
		if (update.from < update.to.position) {
			state.for_each_directory_entry(update.from, [&](std::uint64_t, const std::string &name, const Namespace &entry) {
				if (!grants.allows(name))
					return;
				update.entries.push_back({name, entry.incarnation, entry.live});
				const bool followed = std::any_of(follows.begin(), follows.end(),
												  [&](const auto &f) { return f.name == name; });
				if (entry.live && !followed)
					request(name, std::nullopt, false);
			});
			plan.directory = std::move(update);
		}
	}
	std::sort(plan.requests.begin(), plan.requests.end(), [](const auto &a, const auto &b) { return a.name < b.name; });
	return plan;
}

// Pass 1: the body's length; its bytes are discarded. The second encoder starts over the same
// frozen histories.
void FramesExport::count(d::WorkBudget &budget) {
	while (!counted_ && budget.tokens && budget.bytes) {
		--budget.tokens;
		const bool finished = encoder_->step(scratch_, std::min<std::size_t>(budget.bytes, 16384));
		budget.bytes -= std::min(budget.bytes, scratch_.size());
		if (scratch_.size() > maximum_ - total_)
			throw std::length_error("session answer above the delivery bound of " + std::to_string(maximum_) + " bytes");
		total_ += scratch_.size();
		scratch_.clear();
		if (finished) {
			encoder_.reset();
			encoder_.emplace(std::move(directory_), requests_, account_);
			directory_.reset();
			fragments_.emplace(d::UpdateKind::Frames, update_, total_, compress_, account_);
			counted_ = true;
		}
	}
}

// Pass 2: fills the next chunk and begins its fragment once it is full or holds the body's end. A
// full chunk that reaches the counted length waits for the encoder's end, so a longer second pass
// is caught before its final fragment goes out.
void FramesExport::fill(d::WorkBudget &budget) {
	while (!active_ && budget.tokens && budget.bytes) {
		if (consumed_ == scratch_.size() && encoder_) {
			scratch_.clear();
			consumed_ = 0;
			--budget.tokens;
			const bool finished = encoder_->step(scratch_, std::min<std::size_t>(budget.bytes, 16384));
			budget.bytes -= std::min(budget.bytes, scratch_.size());
			if (finished) {
				encoder_.reset();
				owned_.clear(); // The histories' frozen roots go with the encoder.
				requests_.clear();
			}
		}
		const std::string_view pending = std::string_view(scratch_).substr(consumed_);
		if (pending.size() > total_ - offered_ - (chunk_ ? chunk_->size() : 0))
			throw std::logic_error("session answer longer than its count");
		if (!pending.empty()) {
			if (!chunk_)
				chunk_ = d::make_owned_buffer(account_, d::fragment_bytes);
			const auto n = std::min(pending.size(), d::fragment_bytes - chunk_->size());
			chunk_->append(pending.substr(0, n));
			consumed_ += n;
		}
		const bool last = !encoder_ && consumed_ == scratch_.size();
		const std::uint64_t size = chunk_ ? chunk_->size() : 0;
		if (last && (!chunk_ || offered_ + size != total_))
			throw std::logic_error("session answer shorter than its count");
		if (last || (size == d::fragment_bytes && offered_ + size < total_)) {
			chunk_->seal_prefix();
			offered_ += size;
			fragments_->begin(std::move(chunk_), last);
			chunk_.reset();
			active_ = true;
		}
	}
}

void FramesExport::step(d::WorkBudget &budget) {
	if (done_)
		return;
	count(budget);
	while (counted_ && !fragments_->ready() && budget.tokens && budget.bytes) {
		fill(budget);
		if (!active_)
			break;
		fragments_->step(budget);
		if (!fragments_->ready())
			break;
	}
}
bool FramesExport::frame_ready() const noexcept { return fragments_ && fragments_->ready(); }
std::shared_ptr<const d::OwnedBuffer> FramesExport::take_frame() {
	auto frame = fragments_->take();
	active_ = false;
	done_ = offered_ == total_;
	return frame;
}
bool FramesExport::done() const noexcept { return done_; }
} // namespace detent::authority

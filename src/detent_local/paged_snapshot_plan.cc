#include "detent_local/derived_ids.hh"
#include "paged_limits.hh"
#include "paged_snapshot_plan.hh"
namespace detent::local::detail {
namespace d = distribution;
PagedSnapshotPlanBuilder::PagedSnapshotPlanBuilder(std::shared_ptr<const d::ValidatedSnapshot> source,
												   std::optional<RecoveredGeneration> base,
												   DirectoryIdentity directory, d::RetirementFactory factory,
												   std::shared_ptr<d::StorageLedger> heap, ViewLimits limits,
												   bool repair)
	: base_(std::move(base)), factory_(std::move(factory)), heap_(std::move(heap)), directory_(directory),
	  limits_(limits), repair_(repair) {
	if (!source || source->storage_account() != heap_ || !factory_.uses_account(heap_) ||
		(base_ && base_->directory_identity() != directory_) || limits_.bytes < paged::root_bytes)
		throw std::invalid_argument("snapshot plan requires actual bindings and exact resources");
	limits_.retirement_domain = nullptr;
	const auto bounds = paged_limits(limits_, paged::root_bytes);
	// A snapshot is a full copy, so its name has a zero base (D8.1).
	const auto name = next_generation(base_ ? std::optional(base_->descriptor()) : std::nullopt, source->namespace_cursor(),
									  source->profile(), true);
	if (base_ && !repair_ && source->namespace_cursor() == base_->descriptor().cursor) {
		if (source->profile() != base_->descriptor().profile)
			throw std::invalid_argument("same-cursor snapshot changes logical state");
		unchanged_target_ = {name.id, paged::root_bytes, {}, source->namespace_cursor(), source->profile(),
							 name.ordinal};
		base_rows_.emplace(*base_, heap_);
		copy_rows_.emplace(std::move(source));
		if (base_rows_->namespace_count() != copy_rows_->namespace_count() ||
			base_rows_->record_count() != copy_rows_->record_count())
			throw std::invalid_argument("same-cursor snapshot changes logical state");
		return;
	}
	encoder_.emplace(std::move(source), name, bounds);
}
PagedSnapshotPlanBuilder::PagedSnapshotPlanBuilder(PagedImage &&image, std::optional<RecoveredGeneration> base,
												   DirectoryIdentity directory, d::RetirementFactory factory,
												   std::shared_ptr<d::StorageLedger> heap, ViewLimits limits,
												   bool repair)
	: base_(std::move(base)), factory_(std::move(factory)), heap_(std::move(heap)), directory_(directory),
	  limits_(limits), repair_(repair) {
	if ((base_ && base_->directory_identity() != directory_) || limits_.bytes < paged::root_bytes)
		throw std::invalid_argument("snapshot plan requires actual bindings and exact resources");
	limits_.retirement_domain = nullptr;
	const auto &descriptor = image.descriptor();
	if (DerivedGeneration{descriptor.generation, descriptor.ordinal} !=
		next_generation(base_ ? std::optional(base_->descriptor()) : std::nullopt, descriptor.cursor,
						descriptor.profile, true))
		throw std::invalid_argument("received image is not named as a full copy over its base");
	validator_.emplace(std::move(image), factory_, heap_, limits_);
}
// Walks the base's rows beside the copy's; false when the budget runs out, a throw at the first difference.
bool PagedSnapshotPlanBuilder::compare(ValidationBudget &budget) {
	const auto advance = [&](StateCursor &rows) {
		switch (stream_) {
		case Stream::Namespaces:
			return rows.next_namespace(budget) ? Row::Ready : rows.namespaces_done() ? Row::End : Row::Pending;
		case Stream::Records:
			return rows.next_record(budget) ? Row::Ready : rows.records_done() ? Row::End : Row::Pending;
		case Stream::Overrides:
			break;
		}
		return rows.next_override(budget) ? Row::Ready : rows.overrides_done() ? Row::End : Row::Pending;
	};
	const auto same = [&](const StateCursor &a, const StateCursor &b) {
		switch (stream_) {
		case Stream::Namespaces: {
			const auto x = a.name_space(), y = b.name_space();
			return x.name == y.name && x.revision == y.revision;
		}
		case Stream::Records: {
			const auto x = a.record(), y = b.record();
			const auto &l = x.definition, &r = y.definition;
			return x.name_space == y.name_space && x.key == y.key && x.revision == y.revision &&
				   l.default_value == r.default_value && l.rollout_pct == r.rollout_pct &&
				   l.rollout_value == r.rollout_value && l.override_count == r.override_count;
		}
		case Stream::Overrides:
			break;
		}
		const auto x = a.override_value(), y = b.override_value();
		return x.name == y.name && x.value == y.value;
	};
	for (;;) {
		if (base_row_ == Row::Pending && (base_row_ = advance(*base_rows_)) == Row::Pending)
			return false;
		if (copy_row_ == Row::Pending && (copy_row_ = advance(*copy_rows_)) == Row::Pending)
			return false;
		if (base_row_ != copy_row_ || (base_row_ == Row::Ready && !same(*base_rows_, *copy_rows_)))
			throw std::invalid_argument("same-cursor snapshot changes logical state");
		const bool end = base_row_ == Row::End;
		base_row_ = copy_row_ = Row::Pending;
		if (!end)
			stream_ = stream_ == Stream::Records ? Stream::Overrides : stream_;
		else if (stream_ == Stream::Records)
			return true;
		else
			stream_ = Stream::Records;
	}
}
bool PagedSnapshotPlanBuilder::grant(std::size_t amount, ValidationBudget &budget) {
	if (!budget.rows)
		return false;
	if (!charge_)
		charge_ = amount;
	const auto bytes = std::min(charge_, budget.bytes);
	charge_ -= bytes;
	budget.bytes -= bytes;
	if (charge_)
		return false;
	--budget.rows;
	return true;
}
void PagedSnapshotPlanBuilder::step(ValidationBudget &budget) {
	if (failed_ || finished_ && !state_ && !unchanged_proof_)
		throw std::logic_error("inactive paged snapshot plan builder");
	if (finished_)
		return;
	try {
		if (copy_rows_) {
			if (!compare(budget))
				return;
			unchanged_proof_.emplace(StateEquivalenceProof(base_->descriptor(), unchanged_target_,
														   base_->directory_identity(), std::nullopt));
			base_rows_.reset();
			copy_rows_.reset();
			finished_ = true;
			return;
		}
		if (encoder_) {
			encoder_->step(budget);
			if (!encoder_->done())
				return;
			validator_.emplace(encoder_->take(), factory_, heap_, limits_);
			encoder_.reset();
		}
		if (!state_) {
			validator_->step(budget);
			if (!validator_->done())
				return;
			const auto &target = validator_->image()->image().descriptor();
			const auto intent = !base_										  ? PagedPlanIntent::Fresh
								: repair_ && target.cursor.same_identity(base_->descriptor().cursor)
									? PagedPlanIntent::Repair
								: target.cursor == base_->descriptor().cursor ? PagedPlanIntent::Maintenance
								: target.cursor.same_identity(base_->descriptor().cursor)
									? PagedPlanIntent::Forward
									: PagedPlanIntent::TrustedReset;
			state_ = factory_.make<PagedPlanState>(heap_, base_, validator_->image(), directory_,
												   intent);
			state_->counts_ = validator_->counts();
		}
		const auto segments = state_->replacement_->image().segments();
		while (copied_ < segments.size()) {
			if (!grant(sizeof(SegmentReachability), budget))
				return;
			state_->new_live_.push_back(
				validator_->segment_reachability(segments[copied_++].ownership.segment));
		}
		while (histogram_ < state_->histogram_.size()) {
			if (!grant(sizeof(std::uint32_t), budget))
				return;
			state_->histogram_[histogram_] = validator_->override_histogram()[histogram_];
			++histogram_;
		}
		if (state_->intent_ == PagedPlanIntent::Maintenance) {
			StateEquivalence equality(StateCursor(*base_, heap_), StateCursor(validator_->take(), heap_));
			if (!equality.equal())
				throw std::invalid_argument("same-cursor snapshot changes logical state");
			unchanged_proof_.emplace(equality.take_proof());
			if (!unchanged_proof_->binds_construction(*base_, state_->descriptor_))
				throw std::invalid_argument("unchanged snapshot proof binding mismatch");
		} else
			state_->sealed_ = true;
		finished_ = true;
		validator_.reset();
	} catch (...) {
		failed_ = true;
		throw;
	}
}
bool PagedSnapshotPlanBuilder::done() const noexcept { return finished_ && !failed_; }
bool PagedSnapshotPlanBuilder::unchanged() const {
	if (!done())
		throw std::logic_error("snapshot plan incomplete");
	return unchanged_proof_.has_value();
}
PagedPlan PagedSnapshotPlanBuilder::take() {
	if (!done() || !state_ || unchanged())
		throw std::logic_error("snapshot publication plan unavailable");
	return PagedPlan(std::move(state_));
}
StateEquivalenceProof PagedSnapshotPlanBuilder::take_unchanged_proof() {
	if (!done() || !unchanged_proof_)
		throw std::logic_error("unchanged snapshot proof unavailable");
	auto proof = std::move(*unchanged_proof_);
	unchanged_proof_.reset();
	state_.reset();
	return proof;
}
} // namespace detent::local::detail

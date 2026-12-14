#include "paged_publication_artifacts.hh"
#include "live_record.hh"
#include "names.hh"
#include "reader_metadata.hh"
#include "segment_names.hh"
#include <algorithm>
#include <cstring>
#include <limits>
#include <vector>
namespace detent::local::detail {
namespace d = distribution;
PagedPublicationArtifacts::PagedPublicationArtifacts(std::shared_ptr<d::StorageLedger> account)
	: artifacts_(Allocator(account)), reused_(d::StorageAllocator<ReusedDependency>(account)) {}
void PagedPublicationArtifacts::append(std::string_view name, std::span<const char> record,
									   std::shared_ptr<const d::OwnedBuffer> payload, bool generation) {
	if (name.size() > PublicationArtifact{}.name.size() || record.size() > segment_ownership_bytes)
		throw std::length_error("paged publication artifact exceeds fixed framing");
	const auto length = payload ? payload->size() : record.size();
	if (length > UINT64_MAX - usage_.bytes || usage_.entries == UINT64_MAX ||
		(generation && usage_.generations == UINT64_MAX))
		throw std::length_error("paged publication accounting overflow");
	PublicationArtifact row;
	std::copy(name.begin(), name.end(), row.name.begin());
	row.name_size = name.size();
	std::copy(record.begin(), record.end(), row.record.begin());
	row.record_size = record.size();
	row.payload = std::move(payload);
	row.prefix = {usage_.bytes + length, usage_.entries + 1, usage_.generations + generation};
	artifacts_.push_back(std::move(row));
	usage_ = artifacts_.back().prefix;
}
void PagedPublicationArtifacts::populate(const PagedPlan &plan) {
	if (populated_ || failed_ || !artifacts_.empty())
		throw std::logic_error("paged artifacts already populated or failed");
	try {
		if (artifacts_.get_allocator() != Allocator(plan.bytes()->account()))
			throw std::invalid_argument("paged artifact account mismatch");
		const auto segments = plan.segments();
		if (segments.size() > (std::numeric_limits<std::size_t>::max() - 4) / 2)
			throw std::length_error("paged publication artifact count exceeded");
		artifacts_.reserve(2 * segments.size() + 4);
		const auto registry = plan.registry();
		reused_.reserve(registry ? registry->inputs().size() : 0);
		LiveRecord live;
		for (std::size_t i = 0; registry && i < registry->inputs().size(); ++i) {
			if (plan.base_reachability(i).pages) {
				const auto &mapping = registry->mapping(i);
				if (mapping->ownership().length > UINT64_MAX - physical_bytes_)
					throw std::length_error("paged target physical size overflow");
				physical_bytes_ += mapping->ownership().length;
				reused_.push_back({mapping->ownership(), mapping->identity()});
				live.rows.push_back({mapping->ownership().segment, mapping->ownership().length,
									 mapping->ownership().checksum, plan.base_reachability(i)});
			}
		}
		for (std::size_t i = 0; i < segments.size(); ++i) {
			const auto &segment = segments[i];
			if (!plan.new_reachability(i).pages || segment.bytes->account() != plan.bytes()->account() ||
				segment.bytes->size() != segment.ownership.length)
				throw std::invalid_argument("invalid new paged publication dependency");
			const SegmentNames names(segment.ownership.segment);
			if (segment.ownership.length > UINT64_MAX - physical_bytes_)
				throw std::length_error("paged target physical size overflow");
			physical_bytes_ += segment.ownership.length;
			live.rows.push_back({segment.ownership.segment, segment.ownership.length,
								 segment.ownership.checksum, plan.new_reachability(i)});
			append(names.owner_name(), encode_segment_ownership(segment.ownership), {});
		}
		if (reused_.size() + segments.size() != plan.root().segments)
			throw std::invalid_argument("paged publication dependency count mismatch");
		const auto descriptor = plan.descriptor();
		for (const auto &segment : segments)
			append(SegmentNames(segment.ownership.segment).payload_name(), {}, segment.bytes);
		const auto metadata = encode_reader_metadata({descriptor.generation,
		                                              descriptor.checksum, plan.counts(), physical_bytes_});
		const auto root = plan.bytes()->view();
		if (root.size() != paged::root_bytes)
			throw std::invalid_argument("paged publication root size");
		// One record: the root, then the reader metadata, so a reader takes both from one inode.
		auto image = d::make_owned_buffer(plan.bytes()->account(), image_record_bytes);
		image->append(root);
		image->append({metadata.data(), metadata.size()});
		append(GenerationName(descriptor.generation, GenerationFile::Image).view(), {}, std::move(image), true);
		// The live record binds the reader metadata's digest, so a swapped pair is refused.
		live.generation = descriptor.generation;
		live.root_checksum = descriptor.checksum;
		live.read_digest = reader_metadata_digest(metadata);
		std::copy(plan.override_histogram().begin(), plan.override_histogram().end(), live.histogram.begin());
		std::sort(live.rows.begin(), live.rows.end(), [](const LiveRow &a, const LiveRow &b) {
			return std::memcmp(a.segment.data(), b.segment.data(), 16) < 0;
		});
		std::vector<char> live_bytes(live_record_size(live.rows.size()));
		encode_live_record(live, live_bytes);
		auto live_buffer = d::make_owned_buffer(plan.bytes()->account(), live_bytes.size());
		live_buffer->append({live_bytes.data(), live_bytes.size()});
		append(GenerationName(descriptor.generation, GenerationFile::Live).view(), {}, std::move(live_buffer));
		descriptor_ = descriptor;
		base_descriptor_ = plan.selected_base();
		directory_ = plan.directory_identity();
		populated_ = true;
	} catch (...) {
		failed_ = true;
		throw;
	}
}
void PagedPublicationArtifacts::attach(PagedPlan &&plan) {
	if (!populated_ || plan_ || plan.descriptor() != descriptor_ ||
		plan.selected_base() != base_descriptor_ || plan.directory_identity() != directory_)
		throw std::invalid_argument("paged artifact plan binding mismatch");
	plan_.emplace(std::move(plan));
}
std::span<const PublicationArtifact> PagedPublicationArtifacts::artifacts() const {
	if (!populated_)
		throw std::logic_error("unpopulated paged publication artifacts");
	return artifacts_;
}
std::span<const ReusedDependency> PagedPublicationArtifacts::reused() const {
	artifacts();
	return reused_;
}
const PagedPlan &PagedPublicationArtifacts::plan() const {
	if (!plan_)
		throw std::logic_error("unattached paged artifact plan");
	return *plan_;
}
DiskUsage PagedPublicationArtifacts::usage() const {
	artifacts();
	return usage_;
}
std::uint64_t PagedPublicationArtifacts::target_physical_bytes() const {
	artifacts();
	return physical_bytes_;
}
void PagedPublicationArtifacts::attach_recovery(d::RetirementHandle<MappedRecoveryAdmission> admission) {
	artifacts();
	if (!admission || recovery_ || plan_)
		throw std::logic_error("paged recovery admission attachment unavailable");
	admission->bind(descriptor_, directory_);
	recovery_ = std::move(admission);
}
d::RetirementHandle<MappedRecoveryAdmission> PagedPublicationArtifacts::recovery_admission() const {
	artifacts();
	if (!recovery_)
		throw std::logic_error("missing paged recovery admission");
	return recovery_;
}
bool PagedPublicationArtifacts::retire_step() noexcept {
	recovery_.reset();
	for (unsigned i = 0; i < 16 && !artifacts_.empty(); ++i)
		artifacts_.pop_back();
	if (!artifacts_.empty())
		return false;
	for (unsigned i = 0; i < 16 && !reused_.empty(); ++i)
		reused_.pop_back();
	if (!reused_.empty())
		return false;
	plan_.reset();
	return true;
}
} // namespace detent::local::detail

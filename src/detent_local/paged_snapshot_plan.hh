#pragma once
#include "candidate_paged_validator.hh"
#include "paged_plan.hh"
#include "state_equivalence.hh"
namespace detent::local::detail {
// Reset intent describes construction; only trusted host configuration authorizes publication.
class PagedSnapshotPlanBuilder {
  public:
	PagedSnapshotPlanBuilder(std::shared_ptr<const distribution::ValidatedSnapshot>,
							 std::optional<RecoveredGeneration>, DirectoryIdentity, distribution::RetirementFactory,
							 std::shared_ptr<distribution::StorageLedger>, ViewLimits, bool repair = false);
	// A full copy that arrived built: a received transfer's image (receive_image), named over the base.
	PagedSnapshotPlanBuilder(PagedImage &&, std::optional<RecoveredGeneration>, DirectoryIdentity,
							 distribution::RetirementFactory, std::shared_ptr<distribution::StorageLedger>,
							 ViewLimits, bool repair = false);
	void step(ValidationBudget &);
	bool done() const noexcept;
	bool unchanged() const;
	PagedPlan take();
	StateEquivalenceProof take_unchanged_proof();

  private:
	std::optional<RecoveredGeneration> base_;
	distribution::RetirementFactory factory_;
	std::shared_ptr<distribution::StorageLedger> heap_;
	DirectoryIdentity directory_;
	ViewLimits limits_;
	std::optional<PagedSnapshotBuilder> encoder_;
	std::optional<CandidatePagedValidator> validator_;
	std::optional<StateEquivalenceProof> unchanged_proof_;
	// A copy at the base's own cursor, not a repair, can only prove itself equal to the base: its rows are
	// compared with the base's, and nothing is encoded (docs/design/agent-no-tree-builds.md D9).
	enum class Stream : std::uint8_t { Namespaces, Records, Overrides };
	enum class Row : std::uint8_t { Pending, Ready, End };
	std::optional<StateCursor> base_rows_, copy_rows_;
	Descriptor unchanged_target_;
	Stream stream_ = Stream::Namespaces;
	Row base_row_ = Row::Pending, copy_row_ = Row::Pending;
	distribution::RetirementHandle<PagedPlanState> state_;
	std::size_t copied_ = 0, histogram_ = 0, charge_ = 0;
	bool failed_ = false, finished_ = false, repair_ = false;
	bool grant(std::size_t, ValidationBudget &);
	bool compare(ValidationBudget &);
};
} // namespace detent::local::detail

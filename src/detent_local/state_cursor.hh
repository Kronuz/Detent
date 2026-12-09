#pragma once
#include "detent/model.hh"
#include "detent_distribution/protocol.hh"
#include "paged_cursor.hh"
#include "validated_paged_state.hh"
namespace detent::local::detail {
struct SourceNamespace {
	std::string_view name;
	std::uint64_t revision = 0;
};
struct SourceDefinition {
	std::int64_t default_value = 0;
	std::optional<std::uint8_t> rollout_pct;
	std::optional<std::int64_t> rollout_value;
	std::uint64_t override_start = 0, override_count = 0;
};
struct SourceOverride {
	std::string_view name;
	GroupOverride value;
};
struct StateRecord {
	std::string_view name_space, key;
	std::uint64_t revision = 0;
	SourceDefinition definition;
};
// Borrowed rows remain valid until the next advance of the same stream.
class StateCursor {
  public:
	StateCursor(RecoveredGeneration, std::shared_ptr<distribution::StorageLedger>);
	StateCursor(ValidatedPagedState, std::shared_ptr<distribution::StorageLedger>);
	// A decoded full copy's rows, in the order a paged build lays them out; it has no state commitment.
	explicit StateCursor(std::shared_ptr<const distribution::ValidatedSnapshot>);
	std::uint32_t namespace_count() const;
	std::uint32_t record_count() const;
	bool next_namespace(ValidationBudget &);
	bool next_record(ValidationBudget &);
	bool next_override(ValidationBudget &);
	bool namespaces_done() const noexcept;
	bool records_done() const noexcept;
	bool overrides_done() const noexcept { return remaining_overrides_ == 0; }
	SourceNamespace name_space() const;
	StateRecord record() const;
	SourceOverride override_value() const;
	void reset();
	const Descriptor &descriptor() const noexcept { return descriptor_; }
	static paged::Digest state_commitment(const RecoveredGeneration &);
	paged::Digest state_commitment() const;
	std::optional<DirectoryIdentity> directory_identity() const;

  private:
	std::optional<RecoveredGeneration> generation_;
	Descriptor descriptor_;
	std::optional<paged::Root> candidate_root_;
	std::optional<PagedCursor> namespaces_, records_;
	std::shared_ptr<const distribution::ValidatedSnapshot> snapshot_;
	std::size_t namespace_row_index_ = 0, record_row_index_ = 0; // the snapshot's current rows
	std::uint64_t remaining_overrides_ = 0;
	std::span<const char> override_bytes_;
	std::size_t override_offset_ = 0, charge_ = 0; // a snapshot's override offset is the row's index
	SourceNamespace namespace_row_;
	StateRecord record_row_;
	SourceOverride override_row_;
	bool namespace_ready_ = false, record_ready_ = false, override_ready_ = false;
	bool pay(ValidationBudget &, std::size_t);
};
} // namespace detent::local::detail

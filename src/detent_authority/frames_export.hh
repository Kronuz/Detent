#pragma once
// One session answer (W5/W6) on the owner, in two passes over the same frozen histories: the first
// encodes the body only to count it, the second encodes it again and frames each chunk as DTDIST01
// fragments of UpdateKind::Frames, so the delivery ledger holds one chunk, not the body.
// docs/status/namespace-s6-cutover.md, docs/mechanisms/agent-start-at-scale.md.
#include "detent_distribution/framing.hh"
#include "detent_distribution/grants.hh"
#include "detent_distribution/session_frames.hh"
#include "namespace_history.hh"
#include <stdexcept>
#include <string_view>

namespace detent::authority {
struct FramesRequest {
	std::string name;
	std::unique_ptr<AuthorityHistory> history; // null for a dropped namespace
	std::optional<distribution::NamespaceCursor> store;
	std::optional<distribution::NamespaceCursor> dropped; // the dropped incarnation's cursor
	bool repair = false;
};
// A live namespace the voter cannot freeze yet (its layout is not at the sealed state): no answer
// is better than one that omits it, so the session's next fails and the client keeps its cursors.
class FramesBehind : public std::runtime_error {
  public:
	using std::runtime_error::runtime_error;
};
// The status and body a failed next answers: FramesBehind is 503 source_behind, which the client
// reads as SourceBehind; anything else is 503 distribution_unavailable.
struct FramesFailure {
	unsigned status;
	std::string_view body;
};
FramesFailure frames_failure(const std::exception &) noexcept;
struct FramesPlan {
	std::vector<FramesRequest> requests; // in name order
	std::optional<distribution::DirectoryUpdate> directory;
};
// A followed namespace, its store, and whether `store` is a repair's floor instead (D139).
struct Followed {
	std::string name;
	std::optional<distribution::NamespaceCursor> store;
	bool repair = false;
};
// What a next answers: a frame for each followed namespace (a drop for one the session stores and
// the voter has dropped), and with `all` the directory's changes the grants allow and a full copy of
// each live granted namespace they bring. Throws FramesBehind, and HistoryFailure for a history
// that breaks its contract.
FramesPlan plan_frames(std::span<const Followed> follows, const std::optional<distribution::DirectoryCursor> &all,
					   const distribution::NamespaceGrants &grants, const State &state, const Identity &cluster,
					   const State &sealed, const history::Table &table, history::Files &files,
					   const ChangeHistory &ring);
class FramesExport {
  public:
	// `requests` in strictly increasing name order. Throws HistoryFailure for a history that
	// breaks its contract.
	FramesExport(std::vector<FramesRequest> requests, std::optional<distribution::DirectoryUpdate> directory,
				 distribution::Identity update, bool compress, std::shared_ptr<distribution::StorageLedger> account,
				 std::size_t maximum_bytes);
	~FramesExport();
	FramesExport(const FramesExport &) = delete;
	FramesExport &operator=(const FramesExport &) = delete;
	// True when no namespace has a frame and the directory has no change: the session waits.
	bool empty() const noexcept { return empty_; }
	// Counts, then encodes and frames; throws std::length_error past `maximum_bytes`, and
	// std::logic_error when the second pass's bytes differ in length from the first's.
	void step(distribution::WorkBudget &);
	// The body is counted: its length is known and fragments follow.
	bool counted() const noexcept { return counted_; }
	std::uint64_t encoded_length() const noexcept { return total_; }
	bool frame_ready() const noexcept;
	std::shared_ptr<const distribution::OwnedBuffer> take_frame();
	bool done() const noexcept;

  private:
	void count(distribution::WorkBudget &);
	void fill(distribution::WorkBudget &);
	std::vector<FramesRequest> owned_;
	std::vector<distribution::NamespaceRequest> requests_;
	std::optional<distribution::DirectoryUpdate> directory_; // the second pass's
	std::optional<distribution::SessionFramesEncoder> encoder_;
	std::shared_ptr<distribution::StorageLedger> account_;
	std::size_t maximum_;
	std::string scratch_;
	std::size_t consumed_ = 0; // scratch_'s bytes already in chunks
	std::shared_ptr<distribution::OwnedBuffer> chunk_;
	std::optional<distribution::OwnedFragmentEncoder> fragments_;
	distribution::Identity update_;
	bool compress_, counted_ = false, empty_ = false, active_ = false, done_ = false;
	std::uint64_t total_ = 0, offered_ = 0;
};
} // namespace detent::authority

#pragma once
#include "detent/cursor.hh"
#include "detent_local/derived_ids.hh"
#include "detent_local/store_residency.hh"
#include "detent_local/store_table.hh"
#include "detent_local/sync_counters.hh"
#include <completion/api.h>
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// The agent store (docs/design/namespace-delivery.md D8, W9, W11; docs/status/namespace-s7.md): one
// directory holding `selected` (the namespace table), `change`, `owner.lock`, and every namespace's
// generation and segment files under names derived from what they hold. A generation's `.lease` is
// empty; readers hold it shared while they read the generation, and `collect()` takes it exclusively.
namespace detent::local {
using DirectoryPosition = DirectoryCursor; // agent_store.cc's spelling until namespace-s6-cutover
// One namespace generation ready in a publication cycle: views of its files' bytes as the build wrote
// them, which the caller keeps alive through publish().
struct PreparedGeneration {
	struct Segment {
		SegmentId id{};
		std::string_view pack, owner;
	};
	std::string name;
	NamespaceCursor cursor;
	GenerationId base{};
	std::uint32_t ordinal = 0;
	std::string_view image, live; // image: the root, then the reader metadata (image_record_bytes)
	// The segments this build wrote. The `.live` rows name these and the base's, which the table reaches.
	std::vector<Segment> segments;
};
// A published name the durable table reaches holds other bytes: D10's repair (a build at the next
// ordinal) applies to `name`'s namespace.
class ReachedNameMismatch : public std::runtime_error {
  public:
	ReachedNameMismatch(std::string name, std::string space)
		: std::runtime_error("agent store: a name the table reaches differs: " + name), name(std::move(name)),
		  space(std::move(space)) {}
	std::string name, space;
};
class StoreRefused : public std::runtime_error {
  public:
	using std::runtime_error::runtime_error;
};
// A reader holds the `.lease` of a generation the table no longer reaches but the cycle derives again
// (a revisited cursor). Nothing is written; the cycle is retried once the reader lets go.
class LeaseHeld : public std::runtime_error {
  public:
	explicit LeaseHeld(std::string name)
		: std::runtime_error("agent store: a reader holds an unreached lease: " + name), name(std::move(name)) {}
	std::string name;
};
// The named files of the store (`.tmp-` names aside): their bytes, their count, and the generations
// among them (one `.lease` each).
struct StoreUsage {
	std::uint64_t bytes = 0, entries = 0, generations = 0;
	bool operator==(const StoreUsage &) const = default;
};

// Qualification hook: runs after every primitive of startup and publication, naming it. Install before
// opening a store, never concurrently with one.
struct AgentStoreTesting {
	static void install(void (*)(void *, const char *) noexcept, void *) noexcept;
};

// The store's one writer. It holds `owner.lock` exclusively for its lifetime.
class AgentStore {
  public:
	struct Options {
		// The table's profile; a table of another refuses the store. None takes the table's (a new store's
		// is the default one).
		std::optional<distribution::Profile> profile;
		unsigned mode = 0644; // the PosixIO's artifact mode; `change` takes it too
		std::uint64_t maximum_segments = 1u << 20;
		// Keep the reader files of the held table wired (docs/mechanisms/store-residency.md).
		bool residency = false;
		// What it may wire: bytes and mappings (the default leaves vm.max_map_count headroom).
		ResidencyCap residency_cap = default_residency_cap;
	};
	// Takes `owner.lock` (creating it and `change` in a new store), then D11's startup: one barrier, the
	// `.tmp-` names removed, the table read and each entry's `.image` and `.live` checked against
	// it, and every `change` word bumped. A table of another layout, or naming a root of an older
	// format, is refused once under the lock: `selected` goes and the store opens empty (D43). Any other
	// table that does not decode refuses the store; an entry whose files do not verify fails that
	// namespace alone.
	AgentStore(std::shared_ptr<kronuz::io::completion::PosixIO>, Options);
	~AgentStore();
	AgentStore(const AgentStore &) = delete;
	AgentStore &operator=(const AgentStore &) = delete;
	const StoreTable &table() const noexcept;
	// The layout this open refused (LayoutRefused's message): it opened empty, for a full copy.
	const std::optional<std::string> &refusal() const noexcept;
	// Namespaces whose entry did not verify at startup or recovery and has not been republished since.
	std::span<const std::string> failed() const noexcept;
	// Fails table entry `name` until a cycle republishes it.
	void fail(std::string_view name);
	std::uint64_t change_word(std::size_t index) const noexcept;
	// One cycle (D8, D11): every file staged under `.tmp-` and linked to its derived name; owner records
	// and reused names synced as one group, payloads as another; the table written under `.tmp-`,
	// fsynced, renamed over `selected` and the directory synced; then `change`. A reused name is kept
	// when its bytes verify, and unlinked and relinked when they do not and the table does not reach it.
	// The entries named in `dropped` leave the table, their slots changed. Returns the new table's
	// sequence. Throws ReachedNameMismatch or LeaseHeld, leaving the table as it was.
	std::uint64_t publish(const DirectoryCursor &, std::span<const PreparedGeneration>,
						  std::span<const std::string> dropped = {});
	// Removes every generation and segment the table does not reach, except a generation whose `.lease`
	// a reader holds and the segments its `.live` names. A generation's `.lease` goes first, under an
	// exclusive lease, so a reader either holds it (and keeps it) or finds it gone. Syncs nothing: a cut
	// keeps any subset of its removals, all of names no table reaches. Returns what it removed.
	StoreUsage collect();
	// The next cycles derive their names under `profile`; the first that publishes writes it into the
	// table, and must drop or republish every entry the table holds.
	void adopt(const distribution::Profile &profile);
	StoreUsage usage() const noexcept;
	// What the store has asked storage to make durable since it opened (SyncCounters' contract).
	SyncCounters sync_counters() const noexcept;
	// What the store keeps wired: at open and after each publish, the held table's reader files.
	ResidencyStats residency() const noexcept;

  private:
	struct Impl;
	std::unique_ptr<Impl> impl_;
};
} // namespace detent::local

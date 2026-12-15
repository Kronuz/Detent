#pragma once
#include "detent_local/store_residency.hh"
#include <map>
#include <span>
#include <string>

namespace detent::local::detail {
// Wires the agent store's reader files (docs/mechanisms/store-residency.md): one read-only shared
// mapping of each whole file, mlocked, held until its name leaves the wanted set or its file changes.
// A refusal is counted, never thrown.
class StoreResidency {
  public:
	struct File {
		std::string name;
		bool changes = false; // renamed over or grown under its name (`selected`, `change`): checked each pass
	};
	explicit StoreResidency(bool enabled, ResidencyCap cap = default_residency_cap) noexcept;
	~StoreResidency();
	StoreResidency(const StoreResidency &) = delete;
	StoreResidency &operator=(const StoreResidency &) = delete;
	// Makes the wired set `wanted`, names under `directory`: unwires the names that left, then wires
	// the rest in order. A file that does not open, stat or map is skipped; the walk stops at the first
	// lock the limit refuses (ENOMEM, EPERM, EAGAIN). A file that would pass the cap's bytes or files is
	// left unwired and counted as capped; the walk goes on, a smaller one may fit.
	void wire(int directory, std::span<const File> wanted) noexcept;
	// Qualification hook: runs between a file's stat and its open, naming it. Install before any
	// store opens, never concurrently with one.
	static void install_stat_hook(void (*)(void *, const std::string &) noexcept, void *) noexcept;
	ResidencyStats stats() const noexcept { return stats_; }
	// Counts the limit's refusal: `error`, and the RLIMIT_MEMLOCK soft limit now.
	void refuse(int error) noexcept;
	// Counts a file not wired for another cause.
	void skip(int error) noexcept;

  private:
	struct Mapping {
		void *address = nullptr; // null for an empty file
		std::uint64_t size = 0, device = 0, inode = 0;
	};
	void wire_pass(int directory, std::span<const File> wanted);
	std::map<std::string, Mapping, std::less<>> wired_;
	ResidencyStats stats_;
	std::uint64_t held_bytes_ = 0; // the sum of wired_'s sizes, kept in step
};
} // namespace detent::local::detail

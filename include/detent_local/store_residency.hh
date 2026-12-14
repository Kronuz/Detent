#pragma once
#include <cstdint>
#include <string>

// What the agent store keeps resident (docs/mechanisms/store-residency.md): the files its readers read,
// wired with mlock, best effort within RLIMIT_MEMLOCK.
namespace detent::local {
// On: every wanted file wired. Partial: some, a refusal stopped the rest. Off: none, refused at the
// first. Disabled: the store does not wire.
enum class ResidencyState : std::uint8_t { Disabled, On, Partial, Off };
struct ResidencyStats {
	ResidencyState state = ResidencyState::Disabled;
	// The reader files of the table the store holds that exist and map, and those of them wired.
	std::uint64_t wanted_bytes = 0, wanted_files = 0, wired_bytes = 0, wired_files = 0;
	std::uint64_t refusals = 0; // locks the limit refused since the store opened: at most one per open or publish
	int last_errno = 0;         // the last refusal's
	std::uint64_t limit = 0;    // RLIMIT_MEMLOCK's soft limit at the last refusal; UINT64_MAX: unlimited
	// Reader files the last pass could not open, stat or map (not the limit's), and the last one's error.
	std::uint64_t skipped_files = 0;
	int skip_errno = 0;
	bool operator==(const ResidencyStats &) const = default;
};
// The agent's log line for `stats`, after its `detent-agent: ` prefix.
std::string residency_line(const ResidencyStats &);
} // namespace detent::local

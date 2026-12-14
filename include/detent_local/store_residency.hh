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
	// The cap in force, and what it left unwired in the last pass (counted in `wanted`, not refused:
	// readers page them in as before).
	std::uint64_t cap_bytes = 0, cap_files = 0, capped_files = 0, capped_bytes = 0;
	bool operator==(const ResidencyStats &) const = default;
};
// What the agent may wire: bytes and mappings (one per file). The default is 256 MiB in at most 16000
// files, under a quarter of Linux's default vm.max_map_count (65530), which leaves 49530 for everything else
// (about 6003 files at S1000); macOS has no RLIMIT_MEMLOCK bound, so the bytes bound it there.
struct ResidencyCap {
	std::uint64_t bytes = 256ull << 20, files = 16000;
	bool operator==(const ResidencyCap &) const = default;
};
inline constexpr ResidencyCap default_residency_cap{};
// The agent's log line for `stats`, after its `detent-agent: ` prefix.
std::string residency_line(const ResidencyStats &);
} // namespace detent::local

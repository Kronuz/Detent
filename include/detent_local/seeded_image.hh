#pragma once
#include "detent_distribution/protocol.hh"
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <sys/types.h>
#include <unistd.h>
#include <vector>

// A seeded store image (docs/mechanisms/seeded-image.md; namespace-delivery D9, T6): the agent
// store's layout built from saved full-copy frames, with no network and no host or process state.
namespace detent::local {
struct SeededImageOptions {
	// The namespaces to seed, each a full-copy frame of the body; empty: every frame's.
	std::vector<std::string> namespaces;
	// The owner of every file and of the directory; another than the caller's needs root.
	uid_t uid = ::geteuid();
	// The files' mode, as the agent's `artifact_mode`: 0600, 0640 or 0644.
	unsigned mode = 0644;
	// What the build may hold: the decoded frames and the plans (heap), the recovery's mappings.
	std::uint64_t heap_bytes = std::uint64_t{4} << 30, mapping_bytes = std::uint64_t{4} << 30;
	// Bounds on the frames' body; the storage account is the writer's.
	distribution::Limits frames = default_frame_limits();
	static distribution::Limits default_frame_limits();
};
struct SeededImage {
	std::uint64_t sequence = 0;			// `selected`'s
	std::vector<std::string> namespaces; // the table's entries, in name order
};
// Writes the image into `directory`, created when absent and otherwise empty: each namespace's
// generation and segment files at build ordinal 0, `selected` at sequence 1 and `change`, and no
// `owner.lock` or `.lease`. `frames` is a W6 session body (session_frames.hh) whose frames are full
// copies. Throws on a frame of another kind, a requested namespace without a frame, or a frame whose
// root digest its build does not reach; the directory's contents are then unspecified.
SeededImage write_seeded_image(const std::filesystem::path &directory, std::span<const char> frames,
							   const SeededImageOptions & = {});
} // namespace detent::local

#pragma once
// Founding an authority of one by directory state (design docs/design/quickstart-zero-config.md D1,
// D2, D7, "Founding lifecycle"; docs/mechanisms/authority-founding.md): a start with no main file
// stages S/.founding through the state door's descriptor and publishes it by one rename onto
// S/founded. It never writes the configuration directory.
#include "../detent_cli/host.hh"

#include <chrono>
#include <filesystem>
#include <functional>
#include <string>

namespace detent::authority::founding {

// Founding's staging name in S; the names it publishes there are config.hh's kFounded and kFoundedMain.
inline constexpr char kStaging[] = ".founding";

// The founded CA's lifetime, and the leaf's (D7). A leaf as long as its CA ends at the CA's notAfter.
inline constexpr std::chrono::seconds kCaLifetime = std::chrono::hours(24 * 3652);
inline constexpr std::chrono::seconds kLeafLifetime = kCaLifetime;

// What a start with no main file does (D1's rows).
struct Start {
	enum class Answer { run, no_configuration };
	Answer answer = Answer::run;
	std::filesystem::path main;  // run: the main file to run from
	std::string founded;         // the cluster's hex when this start founded, else empty
};

// A test seam called at each named step; the stop-hooked twin stops or holds there.
using Hook = void (*)(const char* phase);

// D1's rows past R1 and the founding lifecycle for a start whose parse found no main file and refused
// neither root nor S, in user mode or under --system. `lookup` is the configuration lookup
// (process::parse's), made again here: an empty path when it finds no main file. Answers
// no_configuration when S can no longer be located or searched (release 1's refusal); throws
// detent_cli::config_error naming the entry for every other refusal and for a failed founding; one that
// held S/.founding's lock removes it before releasing the lock. Founding never runs as root: the door's
// provisioning call refuses it.
Start start(const detent_cli::Host& host, bool system, const std::function<std::filesystem::path()>& lookup,
	Hook hook = nullptr);

// A start whose parse found `main`: when it is S/founded's, S is synced before it runs, since the
// rename that published it may not be durable yet. Any other main file reads nothing in S.
void settle(const detent_cli::Host& host, bool system, const std::filesystem::path& main);

} // namespace detent::authority::founding

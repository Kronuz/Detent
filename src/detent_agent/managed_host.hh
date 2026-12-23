#pragma once
#include "../detent_cli/daemon.hh"
#include "../detent_cli/host.hh"
#include "config.hh"
#include "managed_config.hh"
#include <chrono>
#include <lifecycle.hh>

namespace detent_agent {
// Called only inside run_daemon's child/foreground callback, after forking; `signals` is the first
// object the child constructed. `default_store`: `directory` is the agent's own store, which a user-mode
// start creates or initializes through the state directory's door (D4, docs/mechanisms/agent-store.md).
int run_managed(const detent_cli::Host &host, const std::filesystem::path &configuration,
				const std::filesystem::path &directory, detent::local::StoreOpenMode mode, bool system,
				bool default_store, const ManagedSettings &settings, const detent_cli::Ready &ready,
				task::stop_signals &signals);
} // namespace detent_agent

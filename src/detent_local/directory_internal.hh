#pragma once
#include "detent_local/directory.hh"
#include <sys/types.h>
namespace detent::local::detail {
class DirectoryProvisioning {
  public:
	using Sync = void (*)(int);
	// `caller` is whose rule the walk applies: provision_directory's effective uid; a test walks as another.
	static ProvisionedDirectory run(const std::filesystem::path &, unsigned, Sync, uid_t caller);
};
} // namespace detent::local::detail

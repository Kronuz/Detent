#pragma once
#include "generation.hh"

namespace detent::local {
namespace detail {
class DirectoryProvisioning;
}
// Startup-worker operation. Retain this descriptor through store construction
// and verify the resulting store identity before releasing it.
class ProvisionedDirectory {
  public:
	ProvisionedDirectory(const ProvisionedDirectory &) = delete;
	ProvisionedDirectory &operator=(const ProvisionedDirectory &) = delete;
	ProvisionedDirectory(ProvisionedDirectory &&) noexcept;
	~ProvisionedDirectory();
	DirectoryIdentity identity() const noexcept { return identity_; }
	int descriptor() const noexcept { return descriptor_; } // owned: valid while this lives
	void verify_name() const;

  private:
	friend class detail::DirectoryProvisioning;
	friend ProvisionedDirectory open_directory(const std::filesystem::path &);
	ProvisionedDirectory(int, std::filesystem::path, DirectoryIdentity);
	int descriptor_;
	std::filesystem::path path_;
	DirectoryIdentity identity_;
};
// Creates missing components without changing existing permissions. Directory
// namespace barriers precede handoff; the store's platform device flush still
// must succeed before readiness. Each component is opened relative to the one
// before (O_NOFOLLOW), from `/`: an ancestor owned by neither the caller nor root
// or writable by group or others (sticky excepted), a link not the caller's or
// root's, or a link as the leaf is refused, naming it; the leaf's owner and mode
// are the caller's to check (docs/mechanisms/directory-provisioning.md).
ProvisionedDirectory provision_directory(const std::filesystem::path &, unsigned mode);
// Opens an existing directory, creating nothing; a final symlink is refused (O_NOFOLLOW).
// Throws std::system_error with the open's errno.
ProvisionedDirectory open_directory(const std::filesystem::path &);
} // namespace detent::local

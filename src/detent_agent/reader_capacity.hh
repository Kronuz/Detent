#pragma once
#include "../detent_cli/environment.hh"
#include "config.hh"
#include "detent_local/view.hh"
#include <functional>
#include <string_view>

namespace detent_agent {
// The reader's limits, in ViewLimits's order: each a key of detent-agent.json, a flag and a variable.
struct ReaderLimit {
	std::string_view key, flag;
	detent_cli::Variable variable;
};
inline constexpr ReaderLimit reader_limits[]{
	{"reader_records", "--reader-records", detent_cli::Variable::reader_records},
	{"reader_namespaces", "--reader-namespaces", detent_cli::Variable::reader_namespaces},
	{"reader_overrides", "--reader-overrides", detent_cli::Variable::reader_overrides},
	{"reader_image_bytes", "--reader-image-bytes", detent_cli::Variable::reader_image_bytes},
	{"reader_string_bytes", "--reader-string-bytes", detent_cli::Variable::reader_string_bytes},
	{"reader_pages", "--reader-pages", detent_cli::Variable::reader_pages},
	{"reader_segments", "--reader-segments", detent_cli::Variable::reader_segments},
	{"reader_heap_bytes", "--reader-heap-bytes", detent_cli::Variable::reader_heap_bytes},
	{"reader_mapping_bytes", "--reader-mapping-bytes", detent_cli::Variable::reader_mapping_bytes},
	{"reader_owners", "--reader-owners", detent_cli::Variable::reader_owners},
};
bool is_reader_option(std::string_view flag);
class ReaderCapacity {
  public:
	using Setting = std::function<std::optional<std::string>(const ReaderLimit &)>;
	explicit ReaderCapacity(const Setting &setting, bool prepared = false);
	ReaderCapacity(const ReaderCapacity &) = delete;
	ReaderCapacity &operator=(const ReaderCapacity &) = delete;
	ReaderCapacity(ReaderCapacity &&) = delete;
	ReaderCapacity &operator=(ReaderCapacity &&) = delete;
	const detent::local::ViewLimits &limits() const noexcept { return limits_; }

  private:
	std::shared_ptr<detent::distribution::StorageLedger> baseline_, heap_;
	std::unique_ptr<detent::distribution::RetirementRuntime> runtime_;
	std::optional<detent::distribution::RetirementDomain> domain_;
	detent::local::ViewLimits limits_;
};
} // namespace detent_agent

#pragma once
#include "config.hh"
#include "detent_local/view.hh"
#include <functional>

namespace detent_agent {
using ReaderLimit = process::AgentInputs::Limit;
// The limits from SETTING's answer for each of AgentInputs::reader (ViewLimits's defaults for none).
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

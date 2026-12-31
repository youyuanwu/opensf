module;

#include "../../common/AsyncCallback.h"
#include "Reliability/Failover/ra/AgentTypes.h"
#include "Common/FabricNodeConfig.h"
namespace ServiceModel { class HealthReport; }
#include "Reliability/Failover/ra/IReliabilitySubsystemWrapper.h"
#include "Reliability/Failover/ra/Health.HealthContext.h"
#include "Reliability/Failover/ra/Health.HealthReportDescriptorBase.h"
#include "Reliability/Failover/ra/Health.ReplicaHealthEvent.h"
#include "Reliability/Failover/ra/Health.IHealthSubsystemWrapper.h"

export module opensf.failover.ra.agent;
import std;

// Force Clang to parse the delayed scheduling callbacks and entity ordering here.
template std::function<void(Common::AsyncOperationSPtr const &)>::function(Common::AsyncCallback const &);
template void std::function<void()>::operator()() const;
template std::strong_ordering std::operator<=>(
    Reliability::ReconfigurationAgentComponent::Infrastructure::EntityEntryBaseSPtr const &,
    Reliability::ReconfigurationAgentComponent::Infrastructure::EntityEntryBaseSPtr const &) noexcept;

export namespace Reliability::ReconfigurationAgentComponent
{
    using ::Reliability::ReconfigurationAgentComponent::ReconfigurationAgent;
}

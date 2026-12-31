module;

#include "Reliability/Failover/ra/Health.ReportTypes.h"

export module opensf.failover.ra.health;
import std;

// Health actions retain the concrete report through the shared descriptor base.
template std::shared_ptr<Reliability::ReconfigurationAgentComponent::Health::HealthReportDescriptorBase>::shared_ptr(
    Reliability::ReconfigurationAgentComponent::ReconfigurationStuckDescriptorSPtr const &) noexcept;
template std::wstring Common::detail::wformat_handler::operator()(
    Common::StringLiteral, std::wstring const &) const;

export namespace Reliability
{
    using ::Reliability::FailoverUnitId;
    using ::Reliability::ServiceDescription;
    namespace ReconfigurationAgentComponent
    {
        using ::Reliability::ReconfigurationAgentComponent::ClearWarningErrorHealthReportDescriptor;
        using ::Reliability::ReconfigurationAgentComponent::HealthReportReplica;
        using ::Reliability::ReconfigurationAgentComponent::PartitionHealthEventDescriptor;
        using ::Reliability::ReconfigurationAgentComponent::ProxyErrorCode;
        using ::Reliability::ReconfigurationAgentComponent::ReconfigurationHealthState;
        using ::Reliability::ReconfigurationAgentComponent::ReconfigurationStuckDescriptorSPtr;
        using ::Reliability::ReconfigurationAgentComponent::ReconfigurationStuckHealthReportDescriptor;
        using ::Reliability::ReconfigurationAgentComponent::Replica;
        using ::Reliability::ReconfigurationAgentComponent::TransitionErrorCode;
        using ::Reliability::ReconfigurationAgentComponent::TransitionHealthReportDescriptor;
        namespace Health
        {
            using ::Reliability::ReconfigurationAgentComponent::Health::HealthContext;
            using ::Reliability::ReconfigurationAgentComponent::Health::IHealthDescriptorSPtr;
            using ::Reliability::ReconfigurationAgentComponent::Health::IHealthSubsystemWrapper;
            using ::Reliability::ReconfigurationAgentComponent::Health::ReportReplicaHealthStateMachineAction;
        }
    }
}

module;

#include "Reliability/Failover/ra/FailoverUnitTypes.h"

export module opensf.failover.ra.state;

export namespace Reliability
{
    using ::Reliability::FailoverManagerId;
    using ::Reliability::FailoverUnitDescription;
    using ::Reliability::ServiceDescription;
    namespace ReconfigurationAgentComponent
    {
        using ::Reliability::ReconfigurationAgentComponent::EndpointPublishState;
        using ::Reliability::ReconfigurationAgentComponent::FailoverUnit;
        using ::Reliability::ReconfigurationAgentComponent::FMMessageState;
        using ::Reliability::ReconfigurationAgentComponent::ReconfigurationState;
        using ::Reliability::ReconfigurationAgentComponent::ReplicaUploadState;
        using ::Reliability::ReconfigurationAgentComponent::ServiceTypeRegistrationWrapper;
        namespace Communication
        {
            using ::Reliability::ReconfigurationAgentComponent::Communication::RequestFMMessageRetryAction;
        }
        namespace Infrastructure
        {
            using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntitySetIdentifier;
            using ::Reliability::ReconfigurationAgentComponent::Infrastructure::IClock;
            using ::Reliability::ReconfigurationAgentComponent::Infrastructure::IRetryPolicySPtr;
            using ::Reliability::ReconfigurationAgentComponent::Infrastructure::SetMembershipFlag;
            using ::Reliability::ReconfigurationAgentComponent::Infrastructure::StateMachineActionQueue;
            using ::Reliability::ReconfigurationAgentComponent::Infrastructure::StateUpdateContext;
        }
    }
}

export using ::TimeSpanConfigEntry;

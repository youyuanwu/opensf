module;

#include "Reliability/Failover/fm/ReplicaUpdateTypes.h"

export module opensf.failover.fm.replicas;

export namespace Reliability
{
    using ::Reliability::FailoverUnitId;
    using ::Reliability::FailoverUnitInfo;
    using ::Reliability::ReplicaDescription;
    namespace FailoverManagerComponent
    {
        using ::Reliability::FailoverManagerComponent::FailoverUnitMessageProcessor;
        using ::Reliability::FailoverManagerComponent::ReplicaDownOperationSPtr;
        using ::Reliability::FailoverManagerComponent::ReplicaDownTask;
        using ::Reliability::FailoverManagerComponent::ReplicasUpdateOperationSPtr;
        using ::Reliability::FailoverManagerComponent::ReplicaUpdateTask;
    }
}

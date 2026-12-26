module;

#include "Reliability/Failover/fm/FailoverUnitTypes.h"
#include "Reliability/LoadBalancing/FailoverUnitMovement.h"
#include "Reliability/Failover/fm/AutoScalingTask.h"
#include "Reliability/Failover/fm/BackgroundThreadContext.h"
#include "Reliability/Failover/fm/PlacementTask.h"
namespace Reliability::FailoverManagerComponent { class INodeCache; }
#include "Reliability/Failover/fm/StatelessCheckTask.h"
#include "Reliability/Failover/fm/TraceAction.h"

export module opensf.failover.fm.state;

export namespace Reliability
{
    using ::Reliability::FailoverUnitId;
    namespace PersistenceState { using ::Reliability::PersistenceState::NoChange; }
    namespace ReplicaRole
    {
        using ::Reliability::ReplicaRole::Enum;
        using ::Reliability::ReplicaRole::Primary;
    }
    namespace FailoverManagerComponent
    {
        using ::Reliability::FailoverManagerComponent::AutoScalingTask;
        using ::Reliability::FailoverManagerComponent::BackgroundThreadContext;
        using ::Reliability::FailoverManagerComponent::FailoverManager;
        using ::Reliability::FailoverManagerComponent::FailoverUnit;
        using ::Reliability::FailoverManagerComponent::FailoverUnitCacheEntrySPtr;
        using ::Reliability::FailoverManagerComponent::FailoverUnitConfiguration;
        using ::Reliability::FailoverManagerComponent::LockedFailoverUnitPtr;
        using ::Reliability::FailoverManagerComponent::PlacementTask;
        using ::Reliability::FailoverManagerComponent::Replica;
        using ::Reliability::FailoverManagerComponent::ReplicaConstIterator;
        using ::Reliability::FailoverManagerComponent::StateMachineAction;
        using ::Reliability::FailoverManagerComponent::StateMachineActionUPtr;
        using ::Reliability::FailoverManagerComponent::StateMachineTask;
        using ::Reliability::FailoverManagerComponent::StatelessCheckTask;
        using ::Reliability::FailoverManagerComponent::TraceAutoScaleAction;
        using ::Reliability::FailoverManagerComponent::TraceDataLossAction;
        using ::Reliability::FailoverManagerComponent::TraceMovementAction;
    }
}

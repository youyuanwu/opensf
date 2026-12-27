module;

#include <boost/iterator/filter_iterator.hpp>
#include "Common/VariableArgument.h"
#include "Reliability/Failover/ra/Infrastructure.SchedulingTypes.h"
#include "Reliability/Failover/ra/Infrastructure.FilteredVector.h"
#include "Reliability/Failover/ra/Infrastructure.ExpiringMap.h"
#include "Reliability/Failover/ra/Infrastructure.LookupTableValue.h"
#include "Reliability/Failover/ra/Infrastructure.LookupTable.h"
#include "Reliability/Failover/ra/Infrastructure.LookupTableBuilder.h"
#include "Reliability/Failover/ra/Infrastructure.EntityJobItemTraceInformation.h"

export module opensf.failover.ra.infrastructure;

export namespace Reliability::ReconfigurationAgentComponent
{
    using ::Reliability::ReconfigurationAgentComponent::ReconfigurationAgent;

    namespace Node
    {
        using ::Reliability::ReconfigurationAgentComponent::Node::PendingReplicaUploadState;
        using ::Reliability::ReconfigurationAgentComponent::Node::PendingReplicaUploadTraceData;
    }

    namespace Infrastructure
    {
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntityEntryBaseList;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntityEntryBaseSPtr;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntityEntryBaseSet;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntityExecutionContext;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntityJobItemBase;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntityJobItemBaseSPtr;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntityJobItemTraceInformation;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntitySet;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntitySetCollection;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntitySetIdentifier;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::ExpiringMap;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::FilteredVector;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::IEntityStateBase;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::IThreadpool;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::JobItemCheck;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::JobItemDescription;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::LookupTable;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::LookupTableBuilder;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::MultipleEntityBackgroundWorkManager;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::MultipleEntityWork;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::MultipleEntityWorkManager;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::MultipleEntityWorkSPtr;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::RAJobQueueManager;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::SetMembershipFlag;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::StateMachineAction;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::StateMachineActionQueue;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::StateMachineActionUPtr;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::StateUpdateContext;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::UpdateContext;
    }
}

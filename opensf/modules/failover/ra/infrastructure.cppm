module;

#include <boost/iterator/filter_iterator.hpp>
#include "Common/AssertWF.h"
#include "Common/EnumTrace.h"
#include "Common/ErrorCode.h"
#include "Common/FormatHandler.h"
#include "Common/Global.h"
#include "Common/StopwatchTime.h"
#include "Reliability/Failover/FailoverPointers.h"

namespace Reliability { struct FailoverUnitId; }

#include "Reliability/Failover/common/FailoverManagerId.h"
#include "Reliability/Failover/ra/Infrastructure.EntitySetName.h"
#include "Reliability/Failover/ra/Infrastructure.EntitySetIdentifier.h"
#include "Reliability/Failover/ra/Infrastructure.FilteredVector.h"
#include "Reliability/Failover/ra/Infrastructure.ExpiringMap.h"
#include "Reliability/Failover/ra/Infrastructure.LookupTableValue.h"
#include "Reliability/Failover/ra/Infrastructure.LookupTable.h"
#include "Reliability/Failover/ra/Infrastructure.LookupTableBuilder.h"
#include "Reliability/Failover/ra/Infrastructure.JobItemName.h"
#include "Reliability/Failover/ra/Infrastructure.JobItemCheck.h"
#include "Reliability/Failover/ra/Infrastructure.JobItemTraceFrequency.h"
#include "Reliability/Failover/ra/Infrastructure.JobItemDescription.h"
#include "Reliability/Failover/ra/Infrastructure.EntityJobItemBase.h"
#include "Reliability/Failover/ra/Infrastructure.StateMachineAction.h"
#include "Reliability/Failover/ra/Infrastructure.StateMachineActionQueue.h"
#include "Reliability/Failover/ra/Infrastructure.UpdateContext.h"
#include "Reliability/Failover/ra/Infrastructure.StateUpdateContext.h"

export module opensf.failover.ra.infrastructure;

export namespace Reliability::ReconfigurationAgentComponent
{
    using ::Reliability::ReconfigurationAgentComponent::ReconfigurationAgent;

    namespace Infrastructure
    {
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntityEntryBaseSPtr;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntityJobItemBase;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntitySetIdentifier;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::ExpiringMap;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::FilteredVector;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::JobItemCheck;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::JobItemDescription;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::LookupTable;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::LookupTableBuilder;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::MultipleEntityWorkSPtr;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::StateMachineAction;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::StateMachineActionQueue;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::StateMachineActionUPtr;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::StateUpdateContext;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::UpdateContext;
    }
}

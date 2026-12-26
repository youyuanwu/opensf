module;

#include "Common/VariableArgument.h"
#include "Common/ConfigEntry.h"
#include "Common/EnumTrace.h"
#include "Common/Stopwatch.h"
#include "Reliability/Failover/FailoverPointers.h"

using TimeSpanConfigEntry = Common::ConfigEntry<Common::TimeSpan>;

#include "Reliability/Failover/ra/Infrastructure.IRetryPolicy.h"
#include "Reliability/Failover/ra/Infrastructure.LinearRetryPolicy.h"
#include "Reliability/Failover/ra/Infrastructure.RetryState.h"
#include "Reliability/Failover/ra/Infrastructure.EntityRetryComponent.h"
#include "Reliability/Failover/ra/RetryableErrorStateName.h"
#include "Reliability/Failover/ra/RetryableErrorStateThresholdCollection.h"
#include "Reliability/Failover/ra/RetryableErrorAction.h"
#include "Reliability/Failover/ra/RetryableErrorState.h"

export module opensf.failover.ra.retry;

export using ::TimeSpanConfigEntry;

export namespace Reliability::ReconfigurationAgentComponent
{
    using ::Reliability::ReconfigurationAgentComponent::RetryableErrorState;
    using ::Reliability::ReconfigurationAgentComponent::RetryableErrorStateThresholdCollection;

    namespace Infrastructure
    {
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntityRetryComponent;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::IRetryPolicy;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::IRetryPolicySPtr;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::LinearRetryPolicy;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::RetryState;
    }
}

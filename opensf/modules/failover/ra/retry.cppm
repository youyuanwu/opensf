module;

#include "Common/VariableArgument.h"
#include "Common/ConfigEntry.h"
#include "Common/EnumTrace.h"
#include "Common/Stopwatch.h"
#include "Common/Timer.h"
#include "Reliability/Failover/FailoverPointers.h"

using TimeSpanConfigEntry = Common::ConfigEntry<Common::TimeSpan>;

#include "Reliability/Failover/ra/Infrastructure.IRetryPolicy.h"
#include "Reliability/Failover/ra/Infrastructure.LinearRetryPolicy.h"
#include "Reliability/Failover/ra/Infrastructure.RetryState.h"
#include "Reliability/Failover/ra/Infrastructure.EntityRetryComponent.h"
#include "Reliability/Failover/ra/Infrastructure.BackgroundWorkRetryType.h"
#include "Reliability/Failover/ra/Infrastructure.RetryTimer.h"
#include "Reliability/Failover/ra/Infrastructure.BackgroundWorkManager.h"
#include "Reliability/Failover/ra/Infrastructure.BackgroundWorkManagerWithRetry.h"
#include "Reliability/Failover/ra/RetryableErrorStateName.h"
#include "Reliability/Failover/ra/RetryableErrorStateThresholdCollection.h"
#include "Reliability/Failover/ra/RetryableErrorAction.h"
#include "Reliability/Failover/ra/RetryableErrorState.h"

export module opensf.failover.ra.retry;

export using ::TimeSpanConfigEntry;

export namespace Reliability::ReconfigurationAgentComponent
{
    using ::Reliability::ReconfigurationAgentComponent::ReconfigurationAgent;
    using ::Reliability::ReconfigurationAgentComponent::RetryableErrorState;
    using ::Reliability::ReconfigurationAgentComponent::RetryableErrorStateThresholdCollection;

    namespace Infrastructure
    {
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::BackgroundWorkManager;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::BackgroundWorkManagerWithRetry;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::RetryTimer;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::EntityRetryComponent;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::IRetryPolicy;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::IRetryPolicySPtr;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::LinearRetryPolicy;
        using ::Reliability::ReconfigurationAgentComponent::Infrastructure::RetryState;
    }
}

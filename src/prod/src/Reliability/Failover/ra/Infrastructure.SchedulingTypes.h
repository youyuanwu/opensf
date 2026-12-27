#pragma once

#include <algorithm>
#include <tuple>
#include "Common/AsyncOperationFwd.h"
#include "Common/Atomics.h"
#include "Common/CommonEventSource.h"
#include "Common/ConfigEntry.h"
#include "Common/PerformanceCounterData.h"
#include "Common/Stopwatch.h"
#include "Common/Threadpool.h"
#include "Common/Timer.h"
#include "Reliability/Failover/FailoverPointers.h"

using TimeSpanConfigEntry = Common::ConfigEntry<Common::TimeSpan>;
namespace Federation { struct NodeInstance; }
namespace Transport { class Message; }
namespace Reliability
{
    struct FailoverUnitId;
    template<typename R> class MessageProcessingJobItem;
}
namespace Reliability::ReconfigurationAgentComponent::Infrastructure
{
    template<typename T> class MultipleFailoverUnitWorkWithInput;
}

#include "Reliability/Failover/common/FailoverManagerId.h"
#include "Infrastructure.IThreadpool.h"
#include "Storage.Api.OperationType.h"
#include "Infrastructure.EntityEntryBase.h"
#include "Infrastructure.IEntityStateBase.h"
#include "Infrastructure.UpdateContext.h"
#include "Infrastructure.StateUpdateContext.h"
#include "Infrastructure.EntityAssertContext.h"
#include "Infrastructure.EntityExecutionContext.h"
#include "Infrastructure.JobItemName.h"
#include "Infrastructure.JobItemCheck.h"
#include "Infrastructure.JobItemTraceFrequency.h"
#include "Infrastructure.JobItemDescription.h"
#include "Infrastructure.EntityJobItemBase.h"
#include "Infrastructure.MultipleEntityWork.h"
#include "Infrastructure.MultipleEntityWorkManager.h"
#include "Infrastructure.JobQueueManager.h"
#include "Infrastructure.StateMachineAction.h"
#include "Infrastructure.StateMachineActionQueue.h"
#include "Infrastructure.EntitySetName.h"
#include "Infrastructure.EntitySetIdentifier.h"
#include "Infrastructure.EntitySetCollection.h"
#include "Infrastructure.SetMembershipFlag.h"
#include "Infrastructure.EntitySet.h"
#include "Infrastructure.BackgroundWorkRetryType.h"
#include "Infrastructure.RetryTimer.h"
#include "Infrastructure.BackgroundWorkManager.h"
#include "Infrastructure.BackgroundWorkManagerWithRetry.h"
#include "Infrastructure.MultipleEntityBackgroundWorkManager.h"
#include "Node.PendingReplicaUploadState.h"

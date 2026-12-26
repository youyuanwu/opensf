module;

#include "../../common/AsyncCallback.h"
#include "Reliability/Failover/fm/ServiceCacheTypes.h"
#include "Reliability/Failover/fm/ServiceCache.RemoveFromDisabledNodesAsyncOperation.h"
#include "Reliability/Failover/fm/ServiceCache.UpdateServiceTypesAsyncOperation.h"
#include "Reliability/Failover/fm/BackgroundThreadContext.h"
#include "Reliability/Failover/fm/DeleteServiceContext.h"
#include "Reliability/Failover/fm/ServiceToPartitionMapContext.h"

export module opensf.failover.fm.services;

export namespace Reliability::FailoverManagerComponent
{
    using ::Reliability::FailoverManagerComponent::BackgroundThreadContextUPtr;
    using ::Reliability::FailoverManagerComponent::DeleteServiceContext;
    using ::Reliability::FailoverManagerComponent::ServiceCache;
    using ::Reliability::FailoverManagerComponent::ServiceToPartitionMapContext;
}

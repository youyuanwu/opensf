module;

#include "Reliability/Failover/fm/CacheTypes.h"
#include "Reliability/Failover/fm/FailoverUnitCountsContext.h"
#include "Reliability/Failover/fm/SaveLookupVersionAction.h"
#include "Reliability/Failover/fm/DeleteServiceAction.h"

export module opensf.failover.fm.cache;

export namespace Reliability::FailoverManagerComponent
{
    using ::Reliability::FailoverManagerComponent::BackgroundManager;
    using ::Reliability::FailoverManagerComponent::BackgroundThreadContextUPtr;
    using ::Reliability::FailoverManagerComponent::DeleteServiceAction;
    using ::Reliability::FailoverManagerComponent::FailoverUnitCache;
    using ::Reliability::FailoverManagerComponent::FailoverUnitCacheEntry;
    using ::Reliability::FailoverManagerComponent::FailoverUnitCountsContext;
    using ::Reliability::FailoverManagerComponent::InBuildFailoverUnitCache;
    using ::Reliability::FailoverManagerComponent::SaveLookupVersionAction;
    using ::Reliability::FailoverManagerComponent::ServiceInfoSPtr;
}

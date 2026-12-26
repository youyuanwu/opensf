module;

#include "Common/AsyncOperation.h"
#include "Common/FabricVersionInstance.h"
#include "Common/RwLock.h"
#include "ServiceModel/ApplicationIdentifier.h"
#include "ServiceModel/federation/NodeInstance.h"
#include "Reliability/Failover/common/FailoverConfigTypes.h"
#include "Reliability/Failover/fm/NodeDeactivationTypes.h"
#include "ServiceModel/reliability/failover/NodeProgress.h"
#include "Reliability/Failover/fm/CacheEntry.h"
#include "Reliability/Failover/fm/UpgradeDomainSortPolicy.h"
#include "Reliability/Failover/fm/UpgradeDomains.h"

namespace Reliability::FailoverManagerComponent
{
    class NodeCounts;
    class NodePeriodicTaskCounts;
}

#include "Reliability/Failover/fm/NodeCache.h"

export module opensf.failover.fm.nodes;

// GetCompletedUpgradeDomains returns this set by value.
template std::set<std::wstring>::set(std::set<std::wstring> &&) noexcept;

export namespace Reliability::FailoverManagerComponent
{
    using ::Reliability::FailoverManagerComponent::INodeCache;
    using ::Reliability::FailoverManagerComponent::NodeCache;
    using ::Reliability::FailoverManagerComponent::NodeDeactivationInfo;
    using ::Reliability::FailoverManagerComponent::UpgradeDomains;
    namespace UpgradeDomainSortPolicy
    {
        using ::Reliability::FailoverManagerComponent::UpgradeDomainSortPolicy::Enum;
    }
}

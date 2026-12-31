module;

#include "Reliability/Failover/fm/NodeCacheTypes.h"

export module opensf.failover.fm.nodes;
import std;

// GetCompletedUpgradeDomains returns this set by value.
template std::set<std::wstring>::set(std::set<std::wstring> &&) noexcept;
template std::set<std::wstring>::~set();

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

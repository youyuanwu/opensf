#pragma once

#include <map>
#include <string>
#include <vector>

namespace Reliability::LoadBalancingComponent
{
    class Node;
    class ServiceDomainMetric;
    class TraceDefragMetricInfo;
    class TraceAllBalancingMetricInfo;

    template<typename Identifier, typename Item, typename ItemStatus,
        typename ItemMapType = std::map<Identifier, Item>,
        typename ItemStatusMapType = std::map<std::wstring, ItemStatus>>
    class TraceLoads;

    template<typename Identifier, typename Item, typename ItemStatus,
        typename ItemMapType = std::vector<Item>,
        typename ItemStatusMapType = std::map<std::wstring, ItemStatus>>
    class TraceLoadsVector;

    template<typename Identifier, typename Item, typename Description,
        typename ItemMapType = std::map<Identifier, Item>,
        typename ItemVectorType = std::vector<int>>
    class TraceDescriptions;

    template<typename Item, typename Description>
    class TraceVectorDescriptions;
}

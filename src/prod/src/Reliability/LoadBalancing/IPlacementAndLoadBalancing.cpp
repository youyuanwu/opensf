// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "EngineTypes.h"
#include "IFailoverManager.h"

import std;
import opensf.common.formatting;


using namespace Common;
using namespace Reliability::LoadBalancingComponent;

IPlacementAndLoadBalancingUPtr IPlacementAndLoadBalancing::Create(
    IFailoverManager & failoverManager,
    ComponentRoot const& root,
    bool isMaster,
    bool movementEnabled,
    std::vector<NodeDescription> && nodes,
    std::vector<ApplicationDescription> && applications,
    std::vector<ServiceTypeDescription> && serviceTypes,
    std::vector<ServiceDescription> && services,
    std::vector<FailoverUnitDescription> && failoverUnits,
    std::vector<LoadOrMoveCostDescription> && loadAndMoveCosts,
    Client::HealthReportingComponentSPtr const & healthClient,
    Api::IServiceManagementClientPtr const& serviceManagementClient,
    Common::ConfigEntry<bool> const& isSingletonReplicaMoveAllowedDuringUpgradeEntry)
{
    return std::make_unique<PlacementAndLoadBalancing>(
        failoverManager,
        root,
        isMaster,
        movementEnabled,
        std::move(nodes),
        std::move(applications),
        std::move(serviceTypes),
        std::move(services),
        std::move(failoverUnits),
        std::move(loadAndMoveCosts),
        healthClient,
        serviceManagementClient,
        isSingletonReplicaMoveAllowedDuringUpgradeEntry);
}

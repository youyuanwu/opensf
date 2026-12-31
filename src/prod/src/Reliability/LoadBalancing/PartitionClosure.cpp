// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "PlacementEntryTypes.h"
#include "ServicePackage.h"

import std;
import opensf.common.formatting;

using namespace Common;
using namespace Reliability::LoadBalancingComponent;

PartitionClosureType::Enum PartitionClosureType::FromPLBSchedulerAction(PLBSchedulerActionType::Enum action)
{
    switch (action)
    {
    case PLBSchedulerActionType::NewReplicaPlacement:
        return PartitionClosureType::NewReplicaPlacement;

    case PLBSchedulerActionType::ConstraintCheck:
        return PartitionClosureType::ConstraintCheck;

    case PLBSchedulerActionType::QuickLoadBalancing:
    case PLBSchedulerActionType::LoadBalancing:
        return PartitionClosureType::Full;

    case PLBSchedulerActionType::NewReplicaPlacementWithMove:
        return PartitionClosureType::NewReplicaPlacementWithMove;

    default:
        // Currently we don't expect that phase can be "Upgrade"
        TESTASSERT_IFNOT(action == PLBSchedulerActionType::None || action == PLBSchedulerActionType::NoActionNeeded);
        return PartitionClosureType::None;
    }
}

PartitionClosure::PartitionClosure(
    std::vector<Service const*> && services,
    std::vector<FailoverUnit const*> && partitions,
    std::vector<Application const*> && applications,
    std::set<Common::Guid> && partialClosureFailoverUnits,
    std::vector<ServicePackage const*> && servicePackages,
    PartitionClosureType::Enum closureType)
    : services_(std::move(services)),
    partitions_(std::move(partitions)),
    applications_(std::move(applications)),
    partialClosureFailoverUnits_(std::move(partialClosureFailoverUnits)),
    servicePackages_(std::move(servicePackages)),
    type_(closureType)
{
}

PartitionClosure::PartitionClosure(PartitionClosure && other)
    : services_(std::move(other.services_)),
    partitions_(std::move(other.partitions_)),
    applications_(std::move(other.applications_)),
    partialClosureFailoverUnits_(std::move(other.partialClosureFailoverUnits_)),
    servicePackages_(std::move(other.servicePackages_)),
    type_(std::move(type_))
{
}

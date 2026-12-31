// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Node.ServiceTypeUpdateTypes.h"

import std;
import opensf.common.formatting;

using namespace std;
using namespace Common;
using namespace Reliability;
using namespace ReconfigurationAgentComponent;
using namespace Node;
using namespace Infrastructure;
using namespace ServiceModel;

ServiceTypeUpdateStalenessChecker::ServiceTypeUpdateStalenessChecker(
    Infrastructure::IClock & clock,
    TimeSpanConfigEntry const& stalenessEntryTtl)
    : clock_(clock)
    , stalenessEntryTtl_(stalenessEntryTtl)
    , serviceTypeStalenessMap_()
    , partitionStalenessMap_()
{
}

bool ServiceTypeUpdateStalenessChecker::TryUpdateServiceTypeSequenceNumber(
    ServiceTypeIdentifier const& serviceTypeId,
    std::uint64_t sequenceNumber)
{
    return TryUpdateSequenceNumber<ServiceTypeIdentifier>(
        serviceTypeStalenessMap_,
        serviceTypeId,
        sequenceNumber);
}

bool ServiceTypeUpdateStalenessChecker::TryUpdatePartitionSequenceNumber(
    PartitionId & partitionId,
    std::uint64_t sequenceNumber)
{
    return TryUpdateSequenceNumber<PartitionId>(
        partitionStalenessMap_,
        partitionId,
        sequenceNumber);
}

void ServiceTypeUpdateStalenessChecker::PerformCleanup()
{
    auto expiredTime = clock_.Now() - stalenessEntryTtl_.GetValue();
    serviceTypeStalenessMap_.PerformCleanup(expiredTime);
    partitionStalenessMap_.PerformCleanup(expiredTime);
}

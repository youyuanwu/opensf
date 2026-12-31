// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.failover.fm.records;

using namespace Reliability;
using namespace Reliability::FailoverManagerComponent;

RepartitionInfo::RepartitionInfo()
    : added_()
    , removed_()
{
}

RepartitionInfo::RepartitionInfo(
    RepartitionType::Enum repartitionType,
    std::map<FailoverUnitId, ConsistencyUnitDescription> && added,
    std::map<FailoverUnitId, ConsistencyUnitDescription> && removed)
    : repartitionType_(repartitionType)
    , added_(std::move(added))
    , removed_(std::move(removed))
{
}

RepartitionInfo::RepartitionInfo(RepartitionInfo && other)
    : repartitionType_(other.repartitionType_)
    , added_(std::move(other.added_))
    , removed_(std::move(other.removed_))
{
}

RepartitionInfo & RepartitionInfo::operator=(RepartitionInfo && other)
{
    if (this != &other)
    {
        repartitionType_ = other.repartitionType_;
        added_ = std::move(other.added_);
        removed_ = std::move(other.removed_);
    }

    return *this;
}

bool RepartitionInfo::IsRemoved(FailoverUnitId const& failoverUnitId) const
{
    return (removed_.find(failoverUnitId) != removed_.end());
}

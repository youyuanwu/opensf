// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ReservationLoad.h"
#include "Common/AssertWF.h"

import std;
import opensf.common.formatting;

using namespace Common;
using namespace Reliability::LoadBalancingComponent;

std::wstring const ReservationLoad::FormatHeader = L"{ReservationLoad:Load}";


ReservationLoad::ReservationLoad()
    : nodeReservedLoad_(),
    totalReservedLoadUsed_()
{
}

ReservationLoad::ReservationLoad(ReservationLoad && other)
    : nodeReservedLoad_(std::move(other.nodeReservedLoad_)),
    totalReservedLoadUsed_(std::move(other.totalReservedLoadUsed_))
{
}

void ReservationLoad::AddNodeReservedLoadForAllApps(Federation::NodeId nodeId, std::int64_t loadChange)
{
    std::int64_t checkLoad = loadChange;
    auto it = nodeReservedLoad_.find(nodeId);
    if (it != nodeReservedLoad_.end())
    {
        it->second += loadChange;
        checkLoad = it->second;
    }
    else
    {
        nodeReservedLoad_.insert(std::make_pair(nodeId, loadChange));
    }
    ASSERT_IF(checkLoad < 0, "Existing reserved load {0} is less than the updated load {1} when updating reserved load", it->second, loadChange);
}

void ReservationLoad::DeleteNodeReservedLoadForAllApps(Federation::NodeId nodeId, std::int64_t loadChange)
{
    AddNodeReservedLoadForAllApps(nodeId, -loadChange);
}


std::int64_t ReservationLoad::GetNodeReservedLoadUsed(Federation::NodeId nodeId) const
{
    auto it = nodeReservedLoad_.find(nodeId);
    if (it != nodeReservedLoad_.end())
    {
        return it->second;
    }
    return 0;
}


void ReservationLoad::UpdateTotalReservedLoadUsed(std::int64_t loadChange)
{
    totalReservedLoadUsed_ += loadChange;
}


void ReservationLoad::MergeReservedLoad(ReservationLoad& other)
{
    for (auto itNodeOther = other.NodeReservedLoad.begin(); itNodeOther != other.NodeReservedLoad.end(); ++itNodeOther)
    {
        auto itNode = nodeReservedLoad_.find(itNodeOther->first);
        if (itNode != nodeReservedLoad_.end())
        {
            itNode->second += itNodeOther->second;
        }
        else
        {
            nodeReservedLoad_.insert(std::make_pair(std::move(itNodeOther->first), std::move(itNodeOther->second)));
        }
    }

    // merge total reserved load
    totalReservedLoadUsed_ += other.TotalReservedLoadUsed;
}

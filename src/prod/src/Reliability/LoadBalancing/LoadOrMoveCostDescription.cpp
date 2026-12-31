// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/Global.h"
#include "Common/Stopwatch.h"
#include "Common/Guid.h"
#include "Common/TextWriter.h"
#include "ServiceModel/Constants.h"
#include "Common/VariableArgument.h"
#include "ReplicaRole.h"

import std;
import opensf.common.formatting;
import opensf.loadbalancing.loads;

using namespace Common;
using namespace Reliability::LoadBalancingComponent;

LoadOrMoveCostDescription::LoadOrMoveCostDescription() :
    failoverUnitId_(Common::Guid::Empty()),
    serviceName_(),
    isStateful_(false),
    isReset_(false),
    primaryEntries_(),
    secondaryEntries_(),
    secondaryEntriesMap_()
{
}

LoadOrMoveCostDescription::LoadOrMoveCostDescription(
    Guid failoverUnitId,
    std::wstring && serviceName,
    bool isStateful,
    bool isReset) :
    failoverUnitId_(failoverUnitId),
    serviceName_(std::move(serviceName)),
    isStateful_(isStateful),
    isReset_(isReset)
{
}

LoadOrMoveCostDescription::LoadOrMoveCostDescription(LoadOrMoveCostDescription && other) :
    failoverUnitId_(other.failoverUnitId_),
    serviceName_(std::move(other.serviceName_)),
    isStateful_(other.isStateful_),
    isReset_(other.isReset_),
    primaryEntries_(std::move(other.primaryEntries_)),
    secondaryEntries_(std::move(other.secondaryEntries_)),
    secondaryEntriesMap_(std::move(other.secondaryEntriesMap_))
{
}

LoadOrMoveCostDescription & LoadOrMoveCostDescription::operator=(LoadOrMoveCostDescription && other)
{
    if (this != &other)
    {
        failoverUnitId_ = other.failoverUnitId_;
        serviceName_ = std::move(other.serviceName_);
        isStateful_ = other.isStateful_;
        isReset_ = other.isReset_;
        primaryEntries_ = std::move(other.primaryEntries_);
        secondaryEntries_ = std::move(other.secondaryEntries_);
        secondaryEntriesMap_ = std::move(other.secondaryEntriesMap_);
    }

    return *this;
}

void LoadOrMoveCostDescription::AdjustTimestamps(TimeSpan diff)
{
    if (diff != TimeSpan::Zero)
    {
        for (auto it = primaryEntries_.begin(); it != primaryEntries_.end(); ++it)
        {
            it->AdjustTimestamp(diff);
        }
        for (auto it = secondaryEntries_.begin(); it != secondaryEntries_.end(); ++it)
        {
            it->AdjustTimestamp(diff);
        }
        for (auto it = secondaryEntriesMap_.begin(); it != secondaryEntriesMap_.end(); ++it)
        {
            std::vector<LoadMetricStats>& loads = it->second;
            for (auto sIt = loads.begin(); sIt != loads.end(); ++sIt)
            {
                sIt->AdjustTimestamp(diff);
            }
        }
    }
}

bool LoadOrMoveCostDescription::CreateLoadReportForResources(
    Common::Guid const & ft, 
    std::wstring const & serviceName, 
    bool isStateful, 
    ReplicaRole::Enum replicaRole, 
    Federation::NodeId const& nodeId, 
    double cpuUsage, 
    std::uint64_t memoryUsage,
    LoadOrMoveCostDescription & loadDescription)
{
    if (replicaRole == ReplicaRole::Primary || replicaRole == ReplicaRole::Secondary)
    {
        loadDescription.failoverUnitId_ = ft;
        loadDescription.serviceName_ = serviceName;
        loadDescription.isStateful_ = isStateful;

        std::vector<LoadMetric> loads;
        //memory is in MB once it reaches the RA already
        //cpu is corrected for PLB
        LoadMetric loadStatMemory(std::wstring(*ServiceModel::Constants::SystemMetricNameMemoryInMB), (unsigned int)(memoryUsage));
        LoadMetric loadStatCpu(std::wstring(*ServiceModel::Constants::SystemMetricNameCpuCores), (unsigned int)(ceil(cpuUsage * ServiceModel::Constants::ResourceGovernanceCpuCorrectionFactor)));
        loads.push_back(loadStatMemory);
        loads.push_back(loadStatCpu);

        loadDescription.MergeLoads(replicaRole, std::move(loads), Stopwatch::Now(), true, nodeId);

        return true;
    }
    else
    {
        return false;
    }
}

bool LoadOrMoveCostDescription::MergeLoads(
    ReplicaRole::Enum replicaRole,
    std::vector<LoadMetric> && loads,
    StopwatchTime timestamp,
    bool useNodeId,
    Federation::NodeId const& nodeId)
{
    // this method is called when RA aggregate a load report
    ASSERT_IF(replicaRole == ReplicaRole::None || !isStateful_ && replicaRole == ReplicaRole::Primary, "Invalid role {0} for failover unit with stateful/less {1}", replicaRole, isStateful_);

    bool changed = false;
    std::vector<LoadMetricStats> & entries = !isStateful_ || replicaRole == ReplicaRole::Secondary ? secondaryEntries_ : primaryEntries_;
    for (auto it = loads.begin(); it != loads.end(); ++it)
    {
        changed = FindAndUpdate(entries, std::move(*it), timestamp) || changed;
    }

    if (useNodeId && (!isStateful_ || replicaRole == ReplicaRole::Secondary))
    {
        changed = FindAndUpdateSecondaryLoad(secondaryEntriesMap_, nodeId, std::move(loads), timestamp);
    }

    return changed;
}

bool LoadOrMoveCostDescription::MergeLoads(LoadOrMoveCostDescription && loads)
{
    // this method is called when FM receives a load report from RA
    ASSERT_IF(failoverUnitId_ != loads.failoverUnitId_ || serviceName_ != loads.serviceName_ || isStateful_ != loads.isStateful_, "Merge of two different load description {0}, {1}", *this, loads);

    bool changed = false;
    for (auto it = loads.primaryEntries_.begin(); it != loads.primaryEntries_.end(); ++it)
    {
        changed = FindAndUpdate(primaryEntries_, std::move(*it)) || changed;
    }
    for (auto it = loads.secondaryEntries_.begin(); it != loads.secondaryEntries_.end(); ++it)
    {
        changed = FindAndUpdate(secondaryEntries_, std::move(*it)) || changed;
    }
    for (auto it = loads.secondaryEntriesMap_.begin(); it != loads.secondaryEntriesMap_.end(); ++it)
    {
        changed = FindAndUpdateSecondaryLoad(secondaryEntriesMap_, it->first, std::move(it->second)) || changed;
    }

    return changed;
}

void LoadOrMoveCostDescription::WriteTo(Common::TextWriter& writer, Common::FormatOptions const&) const
{
    writer.Write("{0} {1} {2}: ", failoverUnitId_, serviceName_, isStateful_);

    if (isStateful_)
    {
        writer.Write("Primary: ");
        for (LoadMetricStats const & loadMetric : primaryEntries_)
        {
            writer.Write("{0} ", loadMetric);
        }

        writer.Write("Secondary: ");
    }

    for (auto it = secondaryEntriesMap_.begin(); it != secondaryEntriesMap_.end(); ++it)
    {
        writer.Write("Node ID: {0}", it->first);
        for (LoadMetricStats const & loadMetric : it->second)
        {
            writer.Write("{0} ", loadMetric);
        }
    }
}

//------------------------------------------------------------
// private members
//------------------------------------------------------------

bool LoadOrMoveCostDescription::FindAndUpdate(std::vector<LoadMetricStats> & loadList, LoadMetric && newLoad, StopwatchTime timestamp)
{
    auto it = std::find_if(loadList.begin(), loadList.end(), [&](LoadMetricStats const & load) -> bool
    {
        return load.Name == newLoad.Name;
    });

    if(it == loadList.end())
    {
        loadList.push_back(LoadMetricStats(std::wstring(newLoad.Name), newLoad.Value, timestamp));
        return true;
    }
    else
    {
        return it->Update(newLoad.Value, timestamp);
    }
}

bool LoadOrMoveCostDescription::FindAndUpdate(std::vector<LoadMetricStats> & loadList, LoadMetricStats && newLoad)
{
    auto it = std::find_if(loadList.begin(), loadList.end(), [&](LoadMetricStats const & load) -> bool
    {
        return load.Name == newLoad.Name;
    });

    if(it == loadList.end())
    {
        loadList.push_back(std::move(newLoad));
        return true;
    }
    else
    {
        return it->Update(std::move(newLoad));
    }
}

bool LoadOrMoveCostDescription::FindAndUpdateSecondaryLoad(
    std::map<Federation::NodeId, std::vector<LoadMetricStats>> & secondaryLoad,
    Federation::NodeId const& nodeId,
    std::vector<LoadMetricStats> && newLoad)
{
    auto it = std::find_if(secondaryLoad.begin(), secondaryLoad.end(), [&](std::pair<Federation::NodeId, std::vector<LoadMetricStats>> const & load) -> bool
    {
        return load.first == nodeId;
    });

    if (it == secondaryLoad.end())
    {
        secondaryLoad.insert(std::pair<Federation::NodeId, std::vector<LoadMetricStats>>(nodeId, std::move(newLoad)));
        return true;
    }
    else
    {
        bool changed = false;
        std::vector<LoadMetricStats> & currentLoads = it->second;
        for (auto newIt = newLoad.begin(); newIt != newLoad.end(); ++newIt)
        {
            changed = FindAndUpdate(currentLoads, std::move(*newIt)) || changed;
        }
        return changed;
    }
}

bool LoadOrMoveCostDescription::FindAndUpdateSecondaryLoad(
    std::map<Federation::NodeId, std::vector<LoadMetricStats>> & secondaryLoad,
    Federation::NodeId const& nodeId,
    std::vector<LoadMetric> && newLoad,
    StopwatchTime timestamp)
{
    auto it = std::find_if(secondaryLoad.begin(), secondaryLoad.end(), [&](std::pair<Federation::NodeId, std::vector<LoadMetricStats>> const & load) -> bool
    {
        return load.first == nodeId;
    });

    if (it == secondaryLoad.end())
    {
        std::vector<LoadMetricStats> newLoadStats;
        for (auto itVec = newLoad.begin(); itVec != newLoad.end(); ++itVec)
        {
            newLoadStats.push_back(LoadMetricStats(std::wstring(itVec->Name), itVec->Value, timestamp));
        }
        secondaryLoad.insert(std::pair<Federation::NodeId, std::vector<LoadMetricStats>>(nodeId, std::move(newLoadStats)));
        return true;
    }
    else
    {
        bool changed = false;
        std::vector<LoadMetricStats> & currentLoads = it->second;
        for (auto newIt = newLoad.begin(); newIt != newLoad.end(); ++newIt)
        {
            changed = FindAndUpdate(currentLoads, std::move(*newIt), timestamp) || changed;
        }
        return changed;
    }
}

void LoadOrMoveCostDescription::AlignSingletonReplicaLoads()
{
    secondaryEntries_.clear();
    secondaryEntries_.insert(
        secondaryEntries_.begin(),
        primaryEntries_.begin(),
        primaryEntries_.end());
}


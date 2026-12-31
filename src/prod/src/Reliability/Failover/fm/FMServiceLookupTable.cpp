// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CacheTypes.h"
#include "ManagerTypes.h"
#include "MessageTypes.h"
#include "Federation/FederationConfig.h"

import std;
import opensf.common.tracing;
import opensf.failover.config;
import opensf.failover.fm.events;

using namespace Common;
using namespace Transport;
using namespace Reliability;
using namespace Reliability::FailoverManagerComponent;

StringLiteral const TraceLookupTable("LookupTable");

FMServiceLookupTable::FMServiceLookupTable(
    FailoverManager& fm,
    std::vector<FailoverUnitUPtr>& failoverUnits,
    std::int64_t savedLookupVersion,
    Common::ComponentRoot const & root)
    : ServiceLookupTable(root),
    fm_(fm),
    endVersion_(savedLookupVersion + 1),
    lastBroadcast_(DateTime::Zero)
{
    for (FailoverUnitUPtr const& failoverUnit : failoverUnits)
    {
        if (failoverUnit->LookupVersion > 0)
        {
            if (failoverUnit->LookupVersion >= endVersion_)
            {
                endVersion_ = failoverUnit->LookupVersion + 1;
            }

            UpdateEntryCallerHoldingLock(*failoverUnit);
        }
    }

    versionRangeCollection_ = VersionRangeCollection(1, endVersion_);

    broadcastVersionRangeCollections_ = std::vector<VersionRangeCollection>(FailoverConfig::GetConfig().ServiceLookupTableBroadcastAttemptCount, versionRangeCollection_);

    fm_.WriteInfo(TraceLookupTable, "{0} restored lookup version {1}", fm_.Id, endVersion_ - 1);

    auto componentRoot = Root.CreateComponentRoot();
    broadcastTimer_ = Timer::Create("FM.Broadcast", [this, componentRoot] (TimerSPtr const&) { BroadcastTimerCallback(); });
    StartBroadcastTimer();
}

void FMServiceLookupTable::set_EndVersion(std::int64_t value)
{
	endVersion_ = value;

    // Set the VersionRangeCollection as this is called from GFUM Transfer
    versionRangeCollection_ = VersionRangeCollection(1, value);
}

void FMServiceLookupTable::Dispose()
{
    broadcastTimer_->Cancel();
}

void FMServiceLookupTable::UpdateLookupVersion(FailoverUnit & failoverUnit)
{
	failoverUnit.LookupVersion = endVersion_.fetch_add(1);
}

void FMServiceLookupTable::OnUpdateFailed(FailoverUnit const& failoverUnit)
{
    AcquireWriteLock grab(LockObject);
    UpdateVersionRangesCallerHoldingLock(failoverUnit);
}

void FMServiceLookupTable::Update(FailoverUnit const& failoverUnit)
{
    AcquireWriteLock grab(LockObject);

    UpdateEntryCallerHoldingLock(failoverUnit);
    UpdateVersionRangesCallerHoldingLock(failoverUnit);
}

void FMServiceLookupTable::UpdateEntryCallerHoldingLock(FailoverUnit const& failoverUnit)
{
    ServiceTableEntrySPtr serviceTableEntry = std::make_shared<ServiceTableEntry>(
        ConsistencyUnitId(failoverUnit.Id.Guid),
        failoverUnit.ServiceName,
        failoverUnit.CreateServiceReplicaSet(),
        !failoverUnit.IsOrphaned);

    ServiceLookupTable::TryUpdateEntryCallerHoldingLock(std::move(serviceTableEntry));
}

void FMServiceLookupTable::UpdateVersionRangesCallerHoldingLock(FailoverUnit const& failoverUnit)
{
    versionRangeCollection_.Add(VersionRange(failoverUnit.LookupVersion, failoverUnit.LookupVersion + 1));
}

void FMServiceLookupTable::RemoveEntry(FailoverUnit const& failoverUnit)
{
    AcquireWriteLock grab(LockObject);

    UpdateVersionRangesCallerHoldingLock(failoverUnit);
    TryRemoveEntryCallerHoldingLock(ConsistencyUnitId(failoverUnit.Id.Guid));
}

void FMServiceLookupTable::GetUpdatesCallerHoldingLock(
    std::size_t pageSizeLimit,
    VersionRangeCollection const& knownVersionRangeCollection,
    /* [out] */ std::vector<ServiceTableEntry> & entriesToUpdate,
    /* [out] */ VersionRangeCollection & versionRangesToUpdate) const
{
    versionRangesToUpdate = versionRangeCollection_;

    pageSizeLimit -= versionRangeCollection_.EstimateSize();

    std::int64_t nextVersion = GetUpdatedEntriesCallerHoldingLock(
        pageSizeLimit,
        entriesToUpdate,
        knownVersionRangeCollection);

    if (nextVersion > 0)
    {
        versionRangesToUpdate.Remove(VersionRange(nextVersion, versionRangeCollection_.EndVersion));
    }
}

bool FMServiceLookupTable::GetUpdates(
    std::size_t pageSizeLimit,
    GenerationNumber const& generation,
    std::vector<ConsistencyUnitId> const& consistencyUnitIds,
    VersionRangeCollection && knownVersionRangeCollection,
    /* [out] */ std::vector<ServiceTableEntry> & entriesToUpdate,
    /* [out] */ VersionRangeCollection & versionRangesToUpdate,
    /* [out] */ std::int64_t & endVersion) const
{
    AcquireReadLock grab(LockObject);

    if (generation > fm_.Generation)
    {
        return false;
    }

    VersionRangeCollection knownRange = (generation < fm_.Generation ? VersionRangeCollection() : knownVersionRangeCollection);
    VersionRangeCollection rangeToRemove = knownRange;

    for (ConsistencyUnitId const& consistencyUnitId : consistencyUnitIds)
    {
        ServiceTableEntry entry(consistencyUnitId);
        if (TryGetEntryCallerHoldsReadLock(consistencyUnitId, entry))
        {
            knownRange.AddRange(entry.Version, entry.Version + 1);
        }

        entriesToUpdate.push_back(std::move(entry));
        pageSizeLimit -= entry.EstimateSize();
    }

    GetUpdatesCallerHoldingLock(
        pageSizeLimit,
        knownRange,
        entriesToUpdate,
        versionRangesToUpdate);

    versionRangesToUpdate.Remove(rangeToRemove);

    endVersion = versionRangesToUpdate.EndVersion;

    return true;
}

void FMServiceLookupTable::StartBroadcastTimer()
{
    broadcastTimer_->Change(FailoverConfig::GetConfig().ServiceLocationBroadcastInterval);
}

bool FMServiceLookupTable::TryGetServiceTableUpdateMessageBody(/* [out] */ ServiceTableUpdateMessageBody & body)
{
    AcquireWriteLock grab(LockObject);

    fm_.ServiceEvents.LookupTableBroadcastRanges(versionRangeCollection_, broadcastVersionRangeCollections_[0]);

    auto pageSizeLimit = static_cast<std::size_t>(
        Federation::FederationConfig::GetConfig().SendQueueSizeLimit * FailoverConfig::GetConfig().MessageContentBufferRatio);

    std::vector<ServiceTableEntry> entries;
    VersionRangeCollection versionRanges;
    GetUpdatesCallerHoldingLock(pageSizeLimit, broadcastVersionRangeCollections_[0], entries, versionRanges);

    VersionRangeCollection versionRangesToBroadcast(versionRanges);
    versionRangesToBroadcast.Remove(broadcastVersionRangeCollections_[0]);

    if (!versionRangesToBroadcast.IsEmpty)
    {
        for (std::size_t i = 0; i < broadcastVersionRangeCollections_.size() - 1; i++)
        {
            broadcastVersionRangeCollections_[i] = broadcastVersionRangeCollections_[i + 1];
        }
        broadcastVersionRangeCollections_[broadcastVersionRangeCollections_.size() - 1] = versionRanges;
    }
    else if (fm_.IsMaster ||
        endVersion_ == 1u ||
        DateTime::Now() < lastBroadcast_ + FailoverConfig::GetConfig().ServiceLookupTableEmptyBroadcastInterval)
    {
        return false;
    }

    std::int64_t endVersion = (versionRangesToBroadcast.IsEmpty ? versionRangeCollection_.EndVersion : versionRangesToBroadcast.EndVersion);

    body = ServiceTableUpdateMessageBody(std::move(entries), fm_.Generation, std::move(versionRangesToBroadcast), endVersion, fm_.IsMaster);
    return true;
}

void FMServiceLookupTable::BroadcastTimerCallback()
{
    if (fm_.IsActive)
    {
        if (fm_.IsReady)
        {
            ServiceTableUpdateMessageBody body;
            if (TryGetServiceTableUpdateMessageBody(body))
            {
                fm_.ServiceEvents.LookupTableBroadcast(body);

                MessageUPtr serviceTableUpdateMessage = RSMessage::GetServiceTableUpdate().CreateMessage(body);

                lastBroadcast_ = DateTime::Now();
                fm_.Broadcast(std::move(serviceTableUpdateMessage));
            }
        }

        StartBroadcastTimer();
    }
}

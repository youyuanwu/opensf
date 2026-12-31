// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ActivityId.h"
#include "Common/TextTraceComponent.h"
#include "Common/VersionRangeCollection.h"

import std;
import opensf.common.tracing;
import opensf.failover.notifications;

using namespace Common;
using namespace Reliability;

StringLiteral const TraceComponent("MatchedServiceTableEntry");

MatchedServiceTableEntry::MatchedServiceTableEntry(
    CachedServiceTableEntrySPtr const & cachedEntry,
    bool checkPrimaryChangeOnly,
    bool matchedPrimaryOnly)
    : cachedEntry_(cachedEntry->Clone())
    , checkPrimaryChangeOnly_(checkPrimaryChangeOnly)
    , matchedPrimaryOnly_(matchedPrimaryOnly)
{
}

std::shared_ptr<MatchedServiceTableEntry> MatchedServiceTableEntry::CreateOnUpdateMatch(
    CachedServiceTableEntrySPtr const & cachedEntry,
    bool checkPrimaryChangeOnly)
{
    auto shouldCheck = cachedEntry->Partition->ServiceReplicaSet.IsStateful ? checkPrimaryChangeOnly : false;

    return std::shared_ptr<MatchedServiceTableEntry>(new MatchedServiceTableEntry(
        cachedEntry,
        //
        // Flags should simply be the same if the match results from
        // processing a broadcast
        //
        shouldCheck,
        shouldCheck));
}

std::shared_ptr<MatchedServiceTableEntry> MatchedServiceTableEntry::CreateOnConnectionMatch(
    CachedServiceTableEntrySPtr const & cachedEntry,
    bool matchedPrimaryOnly)
{
    return std::shared_ptr<MatchedServiceTableEntry>(new MatchedServiceTableEntry(
        cachedEntry,
        //
        // We've already performed the primary-only filtering during
        // connection matching so there's no need to check again later 
        // before sending (see ServiceNotificationSender)
        //
        false,
        //
        // Inform client that this notification resulted from
        // a primary-only match
        //
        cachedEntry->Partition->ServiceReplicaSet.IsStateful ? matchedPrimaryOnly : false));
}

void MatchedServiceTableEntry::UpdateCheckPrimaryChangeOnly(
    bool checkPrimaryChangeOnly)
{
    // The primary-only filter is more restrictive, so
    // we only allow making the match result less restrictive
    // if multiple filters are matched.
    //
    if (checkPrimaryChangeOnly_ && !checkPrimaryChangeOnly)
    {
        checkPrimaryChangeOnly_ = checkPrimaryChangeOnly;
        matchedPrimaryOnly_ = checkPrimaryChangeOnly_;
    }
}

void MatchedServiceTableEntry::UpdateMatchedPrimaryOnly(
    bool matchedPrimaryOnly)
{
    if (matchedPrimaryOnly_ && !matchedPrimaryOnly)
    {
        matchedPrimaryOnly_ = matchedPrimaryOnly;
    }
}

bool MatchedServiceTableEntry::TryGetServiceTableEntry(
    ActivityId const & activityId,
    VersionRangeCollectionSPtr const & clientVersions,
    /* [out] */ ServiceTableEntryNotificationSPtr & result)
{
    if (checkPrimaryChangeOnly_)
    {
        ServiceTableEntrySPtr ste;
        bool matched = cachedEntry_->TryGetServiceTableEntry(
            activityId,
            clientVersions,
            checkPrimaryChangeOnly_,
            ste);

        if (matched)
        {
            result = std::make_shared<ServiceTableEntryNotification>(
                ste, 
                matchedPrimaryOnly_);
        }

        return matched;
    }
    else
    {
        result = std::make_shared<ServiceTableEntryNotification>(
            cachedEntry_->Partition, 
            matchedPrimaryOnly_);

        return true;
    }
}

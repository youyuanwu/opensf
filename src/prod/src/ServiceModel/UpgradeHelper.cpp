// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/ScopedHeap.h"
#include "Common/Win32Types.h"

import std;
import opensf.fabrictypes.internal;
import opensf.servicemodel.upgrades;

using namespace Common;
using namespace ServiceModel;

TimeSpan UpgradeHelper::GetReplicaSetCheckTimeoutForInitialUpgrade(Common::Win32ULong wrapperTimeout)
{
    // Public API struct uses DWORD to express timeout in seconds, which is unsigned.
    //
    // Default structs in native will be initialized to 0, which should default to a max-value
    // safety check timeout (the default value for this undefined JSON member is also 0).
    //
    // Managed code will explicitly set the timeout to int.MaxValue, which should also default 
    // to a max-value safety check timeout.
    //
    return (wrapperTimeout > 0 && wrapperTimeout < std::numeric_limits<Common::Win32ULong>::max()
        ? TimeSpan::FromSeconds(wrapperTimeout)
        : TimeSpan::MaxValue);
}

TimeSpan UpgradeHelper::GetReplicaSetCheckTimeoutForModify(TimeSpan const timeout)
{
    // Allow setting the replica set check timeout to 0 during modification.
    //
    return (timeout < TimeSpan::FromSeconds(std::numeric_limits<Common::Win32ULong>::max())
        ? timeout
        : TimeSpan::MaxValue);
}

Common::Win32ULong UpgradeHelper::ToPublicReplicaSetCheckTimeoutInSeconds(TimeSpan const timeout)
{
    if (timeout == TimeSpan::MaxValue)
    {
        return std::numeric_limits<Common::Win32ULong>::max();
    }
    else
    {
        return static_cast<std::uint32_t>(timeout.TotalSeconds());
    }
}

void UpgradeHelper::GetChangedUpgradeDomains(
    std::wstring const& currentInProgress,
    std::vector<std::wstring> const& currentCompleted,
    std::wstring const& prevInProgress,
    std::vector<std::wstring> const& prevCompleted,
    /* [out] */ std::wstring &changedInProgressDomain,
    /* [out] */ std::vector<std::wstring> &changedCompletedDomains)
{
    changedCompletedDomains.clear();
    changedInProgressDomain.clear();

    //
    // Changes to Completed - domains that are currently completed but 
    // were not in the completed state in the prev progress.
    // 
    for (auto currentCompletedDomainItr = currentCompleted.begin();
         currentCompletedDomainItr != currentCompleted.end();
         ++currentCompletedDomainItr)
    {
        bool changedToCompleted = true;
        for (auto prevCompletedDomainItr = prevCompleted.begin(); 
             prevCompletedDomainItr != prevCompleted.end(); 
             ++prevCompletedDomainItr)
        {
            if(*prevCompletedDomainItr == *currentCompletedDomainItr)
            {
                changedToCompleted = false;
                break;
            }
        }

        if (changedToCompleted == true)
        {
            changedCompletedDomains.push_back(*currentCompletedDomainItr);
        }
    }

    //
    // new InProgressDomain if any.
    //
    if (!currentInProgress.empty())
    {
        if (currentInProgress != prevInProgress)
        {
            changedInProgressDomain = currentInProgress;
        }
    }
}

void UpgradeHelper::ToPublicUpgradeDomains(
    /* [in] */ ScopedHeap & heap,
    std::wstring const& inProgress,
    std::vector<std::wstring> const& pending,
    std::vector<std::wstring> const& completed,
    /* [out] */ ReferenceArray<FABRIC_UPGRADE_DOMAIN_STATUS_DESCRIPTION> & array)
{
    std::size_t inProgressDomainCount = inProgress.empty() ? 0 : 1;
    std::size_t totalUpgradeDomainCount = inProgressDomainCount + completed.size() + pending.size();

    if (totalUpgradeDomainCount == 0)
    {
        return;
    }

    array = heap.AddArray<FABRIC_UPGRADE_DOMAIN_STATUS_DESCRIPTION>(totalUpgradeDomainCount);
    for (std::size_t ix = 0; ix < totalUpgradeDomainCount; ++ix)
    {
        FABRIC_UPGRADE_DOMAIN_STATUS_DESCRIPTION & description = array.GetRawArray()[ix];
        description.State = FABRIC_UPGRADE_DOMAIN_STATE_INVALID;
    }

    if (inProgressDomainCount > 0)
    {
        FABRIC_UPGRADE_DOMAIN_STATUS_DESCRIPTION & description = array.GetRawArray()[0];

        description.Name = heap.AddString(inProgress);
        description.State = FABRIC_UPGRADE_DOMAIN_STATE_IN_PROGRESS;
    }

    std::size_t startIndex = inProgressDomainCount;
    for (std::size_t ix = startIndex; ix < startIndex + completed.size(); ++ix)
    {
        FABRIC_UPGRADE_DOMAIN_STATUS_DESCRIPTION & description = array.GetRawArray()[ix];

        description.Name = heap.AddString(completed[ix - startIndex]);
        description.State = FABRIC_UPGRADE_DOMAIN_STATE_COMPLETED;
    }

    startIndex = inProgressDomainCount + completed.size();
    for (std::size_t ix = startIndex; ix < startIndex + pending.size(); ++ix)
    {
        FABRIC_UPGRADE_DOMAIN_STATUS_DESCRIPTION & description = array.GetRawArray()[ix];

        description.Name = heap.AddString(pending[ix - startIndex]);
        description.State = FABRIC_UPGRADE_DOMAIN_STATE_PENDING;
    }
}

void UpgradeHelper::ToPublicChangedUpgradeDomains(
    /* [in] */ ScopedHeap & heap,
    std::wstring const& changedInProgressDomain,
    std::vector<std::wstring> const& changedCompletedDomains,
    /* [out] */ ReferenceArray<FABRIC_UPGRADE_DOMAIN_STATUS_DESCRIPTION> & array)
{
    std::size_t totalResultCount = changedInProgressDomain.empty() ? 0 : 1;
    totalResultCount = totalResultCount + changedCompletedDomains.size();

    if (totalResultCount == 0)
    {
        return;
    }
    
    array = heap.AddArray<FABRIC_UPGRADE_DOMAIN_STATUS_DESCRIPTION>(totalResultCount);

    for (std::size_t ix = 0; ix < changedCompletedDomains.size(); ++ix)
    {
        FABRIC_UPGRADE_DOMAIN_STATUS_DESCRIPTION & description = array.GetRawArray()[ix];

        ASSERT_IF(changedCompletedDomains[ix].empty(), "Completed domain cannot be with an empty name");
        description.Name = heap.AddString(changedCompletedDomains[ix]);
        description.State = FABRIC_UPGRADE_DOMAIN_STATE_COMPLETED;
    }

    if (!changedInProgressDomain.empty())
    {
        FABRIC_UPGRADE_DOMAIN_STATUS_DESCRIPTION & description = array.GetRawArray()[totalResultCount - 1];

        description.Name = heap.AddString(changedInProgressDomain);
        description.State = FABRIC_UPGRADE_DOMAIN_STATE_IN_PROGRESS;
    }
}

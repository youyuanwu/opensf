// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.formatting;
import opensf.failover.fm.nodes;

using namespace Common;
using namespace Reliability;
using namespace Reliability::FailoverManagerComponent;

UpgradeDomains::UpgradeDomains(UpgradeDomainSortPolicy::Enum sortPolicy)
    : upgradeDomains_()
    , sortPolicy_(sortPolicy)
    , isStale_(false)
{
}

UpgradeDomains::UpgradeDomains(UpgradeDomains const& other, UpgradeDomainSortPolicy::Enum sortPolicy)
    : upgradeDomains_(other.upgradeDomains_)
    , sortPolicy_(sortPolicy)
    , isStale_(false)
{
    NodeCache::SortUpgradeDomains(sortPolicy_, upgradeDomains_);
}

UpgradeDomains::UpgradeDomains(UpgradeDomains const& other)
    : upgradeDomains_(other.upgradeDomains_)
    , sortPolicy_(other.sortPolicy_)
    , isStale_(false)
{
}

bool UpgradeDomains::Exists(std::wstring const& upgradeDomain) const
{
    return (std::find(upgradeDomains_.begin(), upgradeDomains_.end(), upgradeDomain) != upgradeDomains_.end());
}

void UpgradeDomains::AddUpgradeDomain(std::wstring const& upgradeDomain)
{
    if (!Exists(upgradeDomain))
    {
        upgradeDomains_.push_back(upgradeDomain);
        NodeCache::SortUpgradeDomains(sortPolicy_, upgradeDomains_);
    }
}

void UpgradeDomains::RemoveUpgradeDomain(std::wstring const& upgradeDomain)
{
    if (Exists(upgradeDomain))
    {
        auto it = remove(upgradeDomains_.begin(), upgradeDomains_.end(), upgradeDomain);
        upgradeDomains_.erase(it, upgradeDomains_.end());
        NodeCache::SortUpgradeDomains(sortPolicy_, upgradeDomains_);
    }
}

std::size_t UpgradeDomains::GetUpgradeDomainIndex(std::wstring const& upgradeDomain) const
{
    auto it = std::lower_bound(
        upgradeDomains_.begin(),
        upgradeDomains_.end(),
        upgradeDomain,
        [this](std::wstring const& upgradeDomain1, std::wstring const& upgradeDomain2)
        {
            return NodeCache::CompareUpgradeDomains(sortPolicy_, upgradeDomain1, upgradeDomain2);
        });

    std::size_t upgradeDomainIndex = it - upgradeDomains_.begin();
    return upgradeDomainIndex;
}

std::wstring UpgradeDomains::GetUpgradeDomain(std::size_t upgradeDomainIndex) const
{
    if (upgradeDomainIndex >= upgradeDomains_.size())
    {
        return std::wstring();
    }

    return upgradeDomains_[upgradeDomainIndex];
}

bool UpgradeDomains::IsUpgradeComplete(std::wstring const& currentUpgradeDomain) const
{
    std::size_t currentUpgradeDomainIndex = GetUpgradeDomainIndex(currentUpgradeDomain);
    return (currentUpgradeDomainIndex >= upgradeDomains_.size());
}


bool UpgradeDomains::IsUpgradeComplete(std::size_t upgradeDomainIndex) const
{
    return (upgradeDomainIndex >= upgradeDomains_.size());
}

std::set<std::wstring> UpgradeDomains::GetCompletedUpgradeDomains(std::size_t currentUpgradeDomainIndex) const
{
    std::set<std::wstring> completedUpgradeDomains;
    for (std::size_t i = 0; i < currentUpgradeDomainIndex; i++)
    {
        completedUpgradeDomains.insert(upgradeDomains_[i]);
    }

    return completedUpgradeDomains;
}

void UpgradeDomains::GetProgress(
    std::size_t upgradeDomainIndex,
    /* [out] */ std::vector<std::wstring> & completedUDs,
    /* [out] */ std::vector<std::wstring> & pendingUDs) const
{
    for (std::size_t i = 0; i < upgradeDomainIndex; i++)
    {
        completedUDs.push_back(upgradeDomains_[i]);
    }

    for (std::size_t i = upgradeDomainIndex; i < upgradeDomains_.size(); i++)
    {
        pendingUDs.push_back(upgradeDomains_[i]);
    }
}

void UpgradeDomains::WriteTo(Common::TextWriter & w, Common::FormatOptions const&) const
{
    w.Write(upgradeDomains_);
}

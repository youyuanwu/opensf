// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "ServiceModel/PublicApiList.h"

import std;
import opensf.common.error;
import opensf.common.json;
import opensf.fabrictypes;
import opensf.servicemodel.manifest;

using namespace Common;
using namespace ServiceModel;

ApplicationHealthPolicyMap::ApplicationHealthPolicyMap()
    : map_()
{
}

#if defined(PLATFORM_UNIX)
void ApplicationHealthPolicyMap::Insert(std::wstring & appName, ApplicationHealthPolicy && policy)
{
	map_.insert(std::make_pair<std::wstring&, ApplicationHealthPolicy&&>(appName, std::move(policy)));
}
#else
void ApplicationHealthPolicyMap::Insert(std::wstring const & appName, ApplicationHealthPolicy && policy)

{
    map_.insert(std::make_pair(appName, std::move(policy)));
}
#endif

std::shared_ptr<ApplicationHealthPolicy> ApplicationHealthPolicyMap::GetApplicationHealthPolicy(std::wstring const & applicationName) const
{
    auto iter  = map_.find(applicationName);
    if (iter == map_.end())
    {
        return nullptr;
    }
    else
    {
        return std::make_shared<ApplicationHealthPolicy>(iter->second);
    }
}

bool ApplicationHealthPolicyMap::TryValidate(/* [in][out] */ std::wstring & validationErrorMessage) const
{
    for (auto const & entry : map_)
    {
        if (!entry.second.TryValidate(validationErrorMessage))
        {
            return false;
        }
    }

    return true;
}

bool ApplicationHealthPolicyMap::operator == (ApplicationHealthPolicyMap const & other) const
{
    bool equals = (map_.size() == other.map_.size());
    if (!equals) return equals;

    for (auto const & entry : map_)
    {
        auto itOther = other.map_.find(entry.first);
        if (itOther == other.map_.end())
        {
            return false;
        }

        equals = (entry.second == itOther->second);
        if (!equals) return equals;
    }

    return equals;
}

bool ApplicationHealthPolicyMap::operator != (ApplicationHealthPolicyMap const & other) const
{
    return !(*this == other);
}

std::wstring ApplicationHealthPolicyMap::ToString() const
{
    std::wstring objectString;
    auto error = opensf::serialize_json(const_cast<ApplicationHealthPolicyMap&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return std::wstring();
    }

    return objectString;
}

ErrorCode ApplicationHealthPolicyMap::FromString(std::wstring const & applicationHealthPolicyStr, /* [out] */ ApplicationHealthPolicyMap & ApplicationHealthPolicyMap)
{
    return opensf::deserialize_json(ApplicationHealthPolicyMap, applicationHealthPolicyStr);
}

ErrorCode ApplicationHealthPolicyMap::FromPublicApi(FABRIC_APPLICATION_HEALTH_POLICY_MAP const & publicAppHealthPolicyMap)
{
    return FromPublicApiMap(publicAppHealthPolicyMap, map_);
}

void ApplicationHealthPolicyMap::ToPublicApi(
    /* [in] */ ScopedHeap & heap,
    /* [out] */ FABRIC_APPLICATION_HEALTH_POLICY_MAP & publicAppHealthPolicyMap) const
{
    publicAppHealthPolicyMap.Count = CheckedPublicApiCount(map_.size());

    if (publicAppHealthPolicyMap.Count > 0)
    {
        auto mapItems = heap.AddArray<FABRIC_APPLICATION_HEALTH_POLICY_MAP_ITEM>(publicAppHealthPolicyMap.Count);
        publicAppHealthPolicyMap.Items = mapItems.GetRawArray();

        std::size_t index = 0;
        for (auto const & entry : map_)
        {
            entry.second.ToPublicApiMapItem(heap, entry.first, mapItems[index++]);
        }
    }
    else
    {
        publicAppHealthPolicyMap.Items = nullptr;
    }
}

Common::ErrorCode ApplicationHealthPolicyMap::FromPublicApiMap(
    FABRIC_APPLICATION_HEALTH_POLICY_MAP const & publicAppHealthPolicyMap,
    /* [in][out] */ std::map<std::wstring, ApplicationHealthPolicy> & map)
{
    ErrorCode error(ErrorCodeValue::Success);
    for (std::size_t i = 0; i < publicAppHealthPolicyMap.Count; ++i)
    {
        auto publicApplicationHealthPolicyItem = publicAppHealthPolicyMap.Items[i];
        if (publicApplicationHealthPolicyItem.HealthPolicy == nullptr)
        {
            return ErrorCode(ErrorCodeValue::ArgumentNull);
        }

        NamingUri appName;
        error = NamingUri::TryParse(
            publicApplicationHealthPolicyItem.ApplicationName,
            "ApplicationName",
            appName);
        if (!error.IsSuccess())
        {
            return error;
        }

        ApplicationHealthPolicy healthPolicy;
        error = healthPolicy.FromPublicApi(*publicApplicationHealthPolicyItem.HealthPolicy);
        if (!error.IsSuccess())
        {
            return error;
        }

        map.insert(std::make_pair<std::wstring, ApplicationHealthPolicy>(appName.ToString(), std::move(healthPolicy)));
    }

    return ErrorCode(ErrorCodeValue::Success);
}

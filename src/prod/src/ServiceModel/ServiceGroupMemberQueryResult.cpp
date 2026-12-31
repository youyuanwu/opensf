// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "ServiceModel/PublicApiList.h"

import std;
import opensf.fabrictypes;
import opensf.servicemodel.queryresults;

using namespace Common;
using namespace ServiceModel;

ServiceGroupMemberQueryResult::ServiceGroupMemberQueryResult() :
    serviceName_(),
    serviceGroupMemberDescriptions_()
{
}

ServiceGroupMemberQueryResult::ServiceGroupMemberQueryResult(
    Uri const & serviceName,
    std::vector<CServiceGroupMemberDescription> & serviceGroupMemberDescriptions) :
    serviceName_(serviceName),
    serviceGroupMemberDescriptions_(serviceGroupMemberDescriptions)
{
}

ServiceGroupMemberQueryResult::ServiceGroupMemberQueryResult(ServiceGroupMemberQueryResult && other) :
    serviceName_(std::move(other.serviceName_)),
    serviceGroupMemberDescriptions_(std::move(other.serviceGroupMemberDescriptions_))
{
}

ServiceGroupMemberQueryResult const & ServiceGroupMemberQueryResult::operator = (ServiceGroupMemberQueryResult && other)
{
    if (this != &other)
    {
        serviceName_ = std::move(other.serviceName_);
        serviceGroupMemberDescriptions_ = std::move(other.serviceGroupMemberDescriptions_);
    }

    return *this;
}

void ServiceGroupMemberQueryResult::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_SERVICE_GROUP_MEMBER_QUERY_RESULT_ITEM & publicServiceGroupMemberQueryResult) const
{
    publicServiceGroupMemberQueryResult.ServiceName = heap.AddString(serviceName_.ToString());
    
    auto const length = CheckedPublicApiCount(serviceGroupMemberDescriptions_.size());
    auto publicArray = heap.AddArray<FABRIC_SERVICE_GROUP_MEMBER_MEMBER_QUERY_RESULT_ITEM>(length);

    for (std::size_t i = 0; i < length; ++i)
    {
        publicArray[i].ServiceType = heap.AddString(serviceGroupMemberDescriptions_[i].ServiceType);
        publicArray[i].ServiceName = heap.AddString(serviceGroupMemberDescriptions_[i].ServiceName);
    }

    auto publicServiceGroupMembers = heap.AddItem<FABRIC_SERVICE_GROUP_MEMBER_MEMBER_QUERY_RESULT_LIST>();
    publicServiceGroupMembers->Count = length;
    publicServiceGroupMembers->Items = publicArray.GetRawArray();

    publicServiceGroupMemberQueryResult.Members = publicServiceGroupMembers.GetRawPointer();
}

ServiceGroupMemberQueryResult::~ServiceGroupMemberQueryResult()
{
}

ServiceGroupMemberQueryResult ServiceGroupMemberQueryResult::CreateServiceGroupMemberQueryResult(
    Uri const & serviceName,
    std::vector<CServiceGroupMemberDescription> & cServiceGroupMemberDescriptions)
{
    return ServiceGroupMemberQueryResult(serviceName, cServiceGroupMemberDescriptions);
}

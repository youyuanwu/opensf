// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "ServiceModel/PublicApiList.h"

import std;
import opensf.fabrictypes;
import opensf.servicemodel.queryresults;

using namespace std;
using namespace Common;
using namespace ServiceModel;

ServiceGroupMemberTypeQueryResult::ServiceGroupMemberTypeQueryResult() 
    : serviceGroupMembers_()
    , serviceManifestVersion_()
    , serviceManifestName_()
{
}

ServiceGroupMemberTypeQueryResult::ServiceGroupMemberTypeQueryResult(
    vector<ServiceGroupTypeMemberDescription> const & serviceGroupMemberTypeDescription,
    wstring const & serviceManifestVersion,
    wstring const & serviceManifestName)
    : serviceGroupMembers_(serviceGroupMemberTypeDescription)
    , serviceManifestVersion_(serviceManifestVersion)
    , serviceManifestName_(serviceManifestName)
{
}

void ServiceGroupMemberTypeQueryResult::ToPublicApi(
    /* [in] */ ScopedHeap & heap,
    /* [out] */ FABRIC_SERVICE_GROUP_MEMBER_TYPE_QUERY_RESULT_ITEM & publicServiceGroupMemberTypeQueryResult) const
{
    publicServiceGroupMemberTypeQueryResult.ServiceManifestVersion = heap.AddString(serviceManifestVersion_);

    auto memberList = heap.AddItem<FABRIC_SERVICE_GROUP_TYPE_MEMBER_DESCRIPTION_LIST>();
    ToPublicApiListWithNullableItems(heap, serviceGroupMembers_, *memberList);

    publicServiceGroupMemberTypeQueryResult.ServiceGroupMemberTypeDescription = memberList.GetRawPointer();

    publicServiceGroupMemberTypeQueryResult.ServiceManifestName = heap.AddString(serviceManifestName_);
}

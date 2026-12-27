// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "Common/TraceTaskCodes.h"
#include "Common/macro.h"
#include "ServiceModel/Query/QueryNames.h"
#include "ServiceModel/Query/QueryResourceProperties.h"
#include "QuerySpecificationId.h"

import std;
import opensf.common.tracing;
import opensf.query.specifications;

#include "GetUnplacedReplicaInformationQuerySpecificationHelper.h"

using namespace std;
using namespace Query;
using namespace Common;
using namespace ServiceModel;

bool GetUnplacedReplicaInformationQuerySpecificationHelper::ShouldSendToFMM(ServiceModel::QueryArgumentMap const & queryArgs)
{
    wstring serviceName;

    if (queryArgs.TryGetValue(QueryResourceProperties::Service::ServiceName, serviceName))
    {
        if (serviceName == SystemServiceApplicationNameHelper::PublicFMServiceName)
        {
            return true;
        }
    }
    return false;
}

wstring GetUnplacedReplicaInformationQuerySpecificationHelper::GetSpecificationId(QueryArgumentMap const& queryArgs, QueryNames::Enum const & queryName)
{
    return GetInternalSpecificationId(ShouldSendToFMM(queryArgs), queryName);
}

wstring GetUnplacedReplicaInformationQuerySpecificationHelper::GetInternalSpecificationId(bool sendToFMM, QueryNames::Enum const & queryName)
{
    if (sendToFMM)
    {
        return MAKE_QUERY_SPEC_ID(QueryNames::ToString(queryName), L"/FMM");
    }
    return MAKE_QUERY_SPEC_ID(QueryNames::ToString(queryName), L"/FM");
}

//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#include "Common/SizeEstimationMacros.h"

import std;
import opensf.common.formatting;
import opensf.common.serialization;
import opensf.servicemodel.queryresults;

using namespace Common;
using namespace ServiceModel;

INITIALIZE_SIZE_ESTIMATION(ReplicaInfoResult)
INITIALIZE_SIZE_ESTIMATION(ReplicasByServiceQueryResult)

ReplicasByServiceQueryResult::ReplicasByServiceQueryResult(
    std::wstring const &serviceName,
    std::vector<ReplicaInfoResult> &&replicaInfos)
    : ServiceName(serviceName)
    , ReplicaInfos(std::move(replicaInfos))
{
}

std::wstring ReplicasByServiceQueryResult::CreateContinuationToken() const
{
    return ServiceName;
}

void ReplicasByServiceQueryResult::WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const
{
    w.Write(ToString());
}

std::wstring ReplicasByServiceQueryResult::ToString() const
{
    return wformatString("ServiceName = {0}, ReplicaInfos.size = {1}", ServiceName, ReplicaInfos.size());
}

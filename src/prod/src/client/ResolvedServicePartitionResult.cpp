// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComponentRoot.h"
#include "api/definitions/InterfacePointers.h"
#include "ClientPointers.h"
#include "ServiceModel/naming/NamingTypes.h"
#include "api/definitions/IResolvedServicePartitionResult.h"
#include "ResolvedServicePartitionResult.h"

import std;
import opensf.common.tracing;

using namespace std;
using namespace Common;
using namespace Api;
using namespace ServiceModel;
using namespace Client;
using namespace Reliability;
using namespace Naming;

ResolvedServicePartitionResult::ResolvedServicePartitionResult(
    Naming::ResolvedServicePartitionSPtr &rsp)
    : rsp_(rsp)
{
}

ResolvedServicePartitionResult::ResolvedServicePartitionResult(
    Naming::ResolvedServicePartitionSPtr &&rsp)
    : rsp_(move(rsp))
{
}

ErrorCode ResolvedServicePartitionResult::GetPartition(
    /* [in][out] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_RESOLVED_SERVICE_PARTITION & resolvedServicePartition)
{
    rsp_->ToPublicApi(heap, resolvedServicePartition);
    return ErrorCode::Success();
}

ServiceReplicaSet const& ResolvedServicePartitionResult::GetServiceReplicaSet()
{
    return rsp_->Locations.ServiceReplicaSet;
}

ErrorCode ResolvedServicePartitionResult::CompareVersion(IResolvedServicePartitionResultPtr other, /* [in][out] */ Common::Win32Long *result)
{
    ResolvedServicePartitionResult *otherResult = (ResolvedServicePartitionResult*)(other.get());
    if (otherResult == nullptr)
    {
        return ErrorCodeValue::InvalidArgument;
    }

    return rsp_->CompareVersion(otherResult->ResolvedServicePartition, *result);
}

ErrorCode ResolvedServicePartitionResult::GetFMVersion(/* [in][out] */ std::int64_t *value)
{
    if (value == NULL)
    {
        return ErrorCodeValue::InvalidArgument;
    }

    *value = rsp_->FMVersion;
    return ErrorCode::Success();
}

ErrorCode ResolvedServicePartitionResult::GetGeneration(/* [in][out] */ std::int64_t *value)
{
    if (value == NULL)
    {
        return ErrorCodeValue::InvalidArgument;
    }

    *value = rsp_->Generation.Value;
    return ErrorCode::Success();
}

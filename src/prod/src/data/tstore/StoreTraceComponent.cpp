// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CollectionTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::TStore;
using namespace Common;

ktl::StatusCode StoreTraceComponent::Create(
    /* [in] */ KGuid partitionId,
    /* [in] */ FABRIC_REPLICA_ID replicaId,
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ KAllocator & allocator,
    /* [out] */ SPtr & result)
{
    ktl::StatusCode status;

    SPtr output = _new(STORE_TRACE_COMPONENT_TAG, allocator) StoreTraceComponent(partitionId, replicaId, stateProviderId);

    if (!output)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    status = output->Status();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    result = std::move(output);
    return STATUS_SUCCESS;
}

StoreTraceComponent::StoreTraceComponent(
    /* [in] */ KGuid partitionId,
    /* [in] */ FABRIC_REPLICA_ID replicaId,
    /* [in] */ std::int64_t stateProviderId)
{
    traceTagString_.FromLONGLONG(replicaId);
    traceTagString_.Concat(KStringView(L":"));
    traceTagString_.FromLONGLONG(stateProviderId, true);
    traceTagString_.SetNullTerminator();

    traceTag_ = ToStringLiteral(traceTagString_);

    assertTagString_.FromGUID(partitionId);
    assertTagString_.Concat(KStringView(L":"));
    assertTagString_.FromLONGLONG(replicaId, true);
    assertTagString_.Concat(KStringView(L":"));
    assertTagString_.FromLONGLONG(stateProviderId, true);
    assertTagString_.SetNullTerminator();

    assertTag_ = ToStringLiteral(assertTagString_);

    partitionId_ = Common::Guid(partitionId);
}

StoreTraceComponent::~StoreTraceComponent()
{
}

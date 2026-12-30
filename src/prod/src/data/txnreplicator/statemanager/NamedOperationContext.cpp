// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <ktl.h>
#include "AllocationTags.h"
#include "../common/OperationContext.h"
#include "NamedOperationContext.h"

import std;

using namespace Data::StateManager;
using namespace TxnReplicator;

ktl::StatusCode NamedOperationContext::Create(
    /* [in] */ OperationContext const* operationContext,
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ KAllocator& allocator,
    /* [out] */ SPtr& result) noexcept
{
    result = _new(NAMED_OPERATION_CONTEXT_TAG, allocator) NamedOperationContext(operationContext, stateProviderId);
    if (result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (!ktl::status::succeeded(result->Status()))
    {
        return (SPtr(std::move(result)))->Status();
    }

    return STATUS_SUCCESS;
}

OperationContext::CSPtr NamedOperationContext::get_OperationContext() const
{
    return operationContextCSPtr_;
}

std::int64_t NamedOperationContext::get_StateProviderId() const
{
    return stateProviderId_;
}

NamedOperationContext::NamedOperationContext(
    /* [in] */ OperationContext const* operationContext,
    /* [in] */ std::int64_t stateProviderId)
    : TxnReplicator::OperationContext()
    , operationContextCSPtr_(operationContext)
    , stateProviderId_(stateProviderId)
{
}

NamedOperationContext::~NamedOperationContext()
{
}


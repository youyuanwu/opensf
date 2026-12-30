// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "MetadataTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Common;
using namespace Data::Utilities;
using namespace TxnReplicator;
using namespace Data::StateManager;

ktl::StatusCode OpenParameters::Create(
    /* [in] */ bool completeCheckpoint,
    /* [in] */ bool cleanupRestore,
    /* [in] */ KAllocator& allocator,
    /* [out] */ CSPtr & result) noexcept
{
    result = _new(STATE_MANAGER_TAG, allocator) OpenParameters(completeCheckpoint, cleanupRestore);
    if (result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (ktl::status::succeeded(result->Status()) == false)
    {
        return (CSPtr(std::move(result)))->Status();
    }

    return STATUS_SUCCESS;
}

OpenParameters::OpenParameters(
    /* [in] */ bool completeCheckpoint,
    /* [in] */ bool cleanupRestore) noexcept
    : completeCheckpoint_(completeCheckpoint)
    , cleanupRestore_(cleanupRestore)
{
    ASSERT_IFNOT(
        cleanupRestore == false || completeCheckpoint == false,
        "OpenParameters: CompleteCheckpoint: {0}, CleanupRestore: {1}",
        completeCheckpoint,
        cleanupRestore);
}

OpenParameters::~OpenParameters()
{
}

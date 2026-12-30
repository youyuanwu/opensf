// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CheckpointTypes.h"

import std;
import opensf.common.tracing;

using namespace Data;
using namespace Data::Utilities;
using namespace Data::StateManager;

ktl::StatusCode SerializableMetadataEnumerator::Create(
    /* [in] */ PartitionedReplicaId const & traceId,
    /* [in] */ KBuffer const & readBuffer,
    /* [in] */ KAllocator& allocator,
    /* [out] */ SPtr & result)
{
    result = _new(SERIALIZABLE_METADATA_ENUMERATOR, allocator) SerializableMetadataEnumerator(traceId, readBuffer);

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

SerializableMetadata::CSPtr SerializableMetadataEnumerator::Current()
{
    SerializableMetadata::CSPtr serializableMetadataCSPtr = nullptr;
    ktl::StatusCode status = CheckpointFileAsyncEnumerator::ReadMetadata(
        *PartitionedReplicaIdentifier, 
        itemReader_, 
        GetThisAllocator(),
        serializableMetadataCSPtr);
    THROW_ON_FAILURE(status);

    return serializableMetadataCSPtr;
}

bool SerializableMetadataEnumerator::MoveNext()
{
    return itemReader_.Position < endPos_ ? true : false;
}

SerializableMetadataEnumerator::SerializableMetadataEnumerator(
    /* [in] */ PartitionedReplicaId const & traceId,
    /* [in] */ KBuffer const & readBuffer)
    : PartitionedReplicaTraceComponent(traceId)
    , itemReader_(readBuffer, GetThisAllocator())
    , endPos_(readBuffer.QuerySize() - 1)
{
    if (ktl::status::succeeded(itemReader_.Status()) == false)
    {
        SetConstructorStatus(itemReader_.Status());
        return;
    }
}

SerializableMetadataEnumerator::~SerializableMetadataEnumerator()
{
}

// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "MetadataTypes.h"

import std;
import opensf.common.tracing;

using namespace TxnReplicator;
using namespace Data::StateManager;

const std::uint32_t MetadataOperationData::WriteBufferCount = 1;

ktl::StatusCode MetadataOperationData::Create(
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ KUri const & stateProviderName,
    /* [in] */ ApplyType::Enum applyType,
    /* [in] */ KAllocator & allocator,
    /* [out] */ CSPtr & result)
{
    result = _new(METADATA_OPERATION_DATA_TAG, allocator) MetadataOperationData(
        WriteBufferCount,
        stateProviderId,
        stateProviderName,
        applyType,
        true);
    if (result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (!ktl::status::succeeded(result->Status()))
    {
        return (CSPtr(std::move(result)))->Status();
    }

    return STATUS_SUCCESS;
}

ktl::StatusCode MetadataOperationData::Create(
    /* [in] */ KAllocator & allocator,
    /* [in][optional] */ OperationData const * const operationDataPtr,
    /* [out] */ CSPtr & result)
{
    // State Manager always at least creates OperationData of one buffer to keeps dispatching information.
    ASSERT_IFNOT(operationDataPtr != nullptr,  "Null metadata operation data during create");
    ASSERT_IFNOT(operationDataPtr->BufferCount > 0, "Metadata operation data should have atleast one buffer during create");

    // Deserialize the operationData
    std::uint32_t bufferCount = 0;
    std::int64_t stateProviderId = 0;
    KUri::SPtr stateProviderName;
    ApplyType::Enum applyType;

    Deserialize(allocator, operationDataPtr, bufferCount, stateProviderId, stateProviderName, applyType);

    result = _new(METADATA_OPERATION_DATA_TAG, allocator) MetadataOperationData(
        bufferCount,
        stateProviderId,
        *stateProviderName, 
        applyType,
        false);
    if (result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (!ktl::status::succeeded(result->Status()))
    {
        // null Result while fetching failure status with no extra AddRefs or Releases; should opt very well
        return (CSPtr(std::move(result)))->Status();
    }

    return STATUS_SUCCESS;
}

std::int64_t MetadataOperationData::get_StateProviderId() const
{
    return stateProviderId_;
}

KUri::CSPtr MetadataOperationData::get_StateProviderName() const
{
    return stateProviderNameSPtr_;
}

ApplyType::Enum MetadataOperationData::get_ApplyType() const
{
    return applyType_;
}

void MetadataOperationData::Deserialize(
    /* [in] */ KAllocator & allocator,
    /* [in][optional] */ OperationData const * const operationData,
    /* [out] */ std::uint32_t & bufferCount,
    /* [out] */ std::int64_t & stateProviderId,
    /* [out] */ KUri::SPtr & stateProviderName,
    /* [out] */ ApplyType::Enum & applyType)
{
    std::uint8_t applyTypeByte;

    ASSERT_IFNOT(operationData != nullptr, "Null metadata operation data during deserialization");
    ASSERT_IFNOT(operationData->BufferCount > 0, "Metadata operation data should have atleast one buffer during deserialization");

    KBuffer::CSPtr headerBufferSPtr = (*operationData)[0];
    ASSERT_IFNOT(headerBufferSPtr != nullptr, "Null metadata operation header buffer");

    Utilities::BinaryReader binaryReader(*headerBufferSPtr, allocator);
    binaryReader.Read(bufferCount);
    binaryReader.Read(stateProviderId);
    binaryReader.Read(stateProviderName);
    binaryReader.Read(applyTypeByte);
    applyType = static_cast<ApplyType::Enum>(applyTypeByte);

    // Version 1 of the code only understands Buffer[0] (Header).
    // Hence it ignores the rest of the buffers.
    // Note that Buffer[0] always must exist.
    ASSERT_IFNOT(
        operationData->BufferCount == bufferCount, 
        "Metadata operation buffer count: {0} not equal to actual buffer count: {1}",
        operationData->BufferCount, bufferCount);
}

void MetadataOperationData::Serialize()
{
    Utilities::BinaryWriter binaryWriter(GetThisAllocator());
    binaryWriter.Write(bufferCount_);
    binaryWriter.Write(stateProviderId_);
    binaryWriter.Write(*stateProviderNameSPtr_);
    binaryWriter.Write(static_cast<std::uint8_t>(applyType_));

    Append(*binaryWriter.GetBuffer(0));
}

MetadataOperationData::MetadataOperationData(
    /* [in] */ std::uint32_t bufferCount,
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ KUri const & stateProviderName,
    /* [in] */ ApplyType::Enum applyType,
    /* [in] */ bool primeOperationData)
    : OperationData()
    , bufferCount_(bufferCount)
    , stateProviderId_(stateProviderId)
    , stateProviderNameSPtr_(&stateProviderName)
    , applyType_(applyType)
{
    if (primeOperationData)
    {
        Serialize();
    }
}

MetadataOperationData::~MetadataOperationData()
{
}

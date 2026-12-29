// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "MetadataTypes.h"

import std;
import opensf.common.tracing;

using namespace TxnReplicator;
using namespace Data::StateManager;
using namespace Data::Utilities;

const std::int32_t NamedOperationData::NullUserOperationData = -1;
const std::uint32_t NamedOperationData::NativeContextHeaderSize = sizeof(std::uint32_t) + sizeof(std::uint32_t) + sizeof(std::int64_t);
const std::uint32_t NamedOperationData::ManagedContextHeaderSize = sizeof(std::uint32_t) + sizeof(std::int64_t) + sizeof(bool);
const std::int32_t NamedOperationData::ManagedVersion = 1;
const std::uint32_t NamedOperationData::CurrentWriteMetadataOperationDataCount = 1;

ktl::StatusCode NamedOperationData::Create(
    std::int64_t stateProviderId,
    SerializationMode::Enum serailizationMode,
    KAllocator & allocator,
    OperationData const * const userOperationData,
    CSPtr & result) noexcept
{
    result = _new(NAMED_OPERATION_DATA_TAG, allocator) NamedOperationData(
        CurrentWriteMetadataOperationDataCount, 
        stateProviderId, 
        serailizationMode,
        userOperationData);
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

ktl::StatusCode NamedOperationData::Create(
    KAllocator & allocator,
    OperationData const * const operationDataPtr,
    CSPtr & result) noexcept
{
    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    // State Manager always at least creates OperationData of one buffer to keeps dispatching information.
    ASSERT_IFNOT(operationDataPtr != nullptr, "Null named operation data during create");
    ASSERT_IFNOT(operationDataPtr->BufferCount > 0, "Named operation data should have at least one buffer during create");

    // De-serialize the operationData
    std::uint32_t metadataCount = 0;
    std::int64_t stateProviderId = 0;
    OperationData::CSPtr userOperationData = nullptr;
    status = DeserializeContext(operationDataPtr, allocator, metadataCount, stateProviderId, userOperationData);
    RETURN_ON_FAILURE(status);

    result = _new(NAMED_OPERATION_DATA_TAG, allocator) NamedOperationData(
        metadataCount, 
        stateProviderId, 
        userOperationData.RawPtr());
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

std::int64_t NamedOperationData::get_StateProviderId() const noexcept
{
    return stateProviderId_;
}

OperationData::CSPtr NamedOperationData::get_UserOperationData() const noexcept
{
    return userOperationDataCSPtr_;
}

ktl::StatusCode NamedOperationData::DeserializeContext(
    OperationData const * const operationData,
    KAllocator & allocator,
    std::uint32_t & metadataOperationDataCount,
    std::int64_t & stateProviderId,
    OperationData::CSPtr & userOperationData) noexcept
{
    ASSERT_IFNOT(operationData != nullptr, "Null named operation data during deserialize context");
    ASSERT_IFNOT(operationData->BufferCount > 0, "Named operation data should have at least one buffer during deserialize context");

    // Detect whether this is a managed or native format.
    KBuffer::CSPtr headerBufferSPtr = (*operationData)[operationData->BufferCount - 1];
    ASSERT_IFNOT(headerBufferSPtr != nullptr, "Null named operation header buffer");
    if (headerBufferSPtr->QuerySize() == NativeContextHeaderSize)
    {
        return DeserializeNativeContext(*operationData, allocator, metadataOperationDataCount, stateProviderId, userOperationData);
    }

    return DeserializeManagedContext(*operationData, allocator, metadataOperationDataCount, stateProviderId, userOperationData);
}

ktl::StatusCode NamedOperationData::DeserializeNativeContext(
    OperationData const & operationData,
    KAllocator & allocator,
    std::uint32_t & metadataOperationDataCount,
    std::int64_t & stateProviderId,
    OperationData::CSPtr & userOperationData) noexcept
{
    KBuffer::CSPtr headerBufferSPtr = (operationData)[operationData.BufferCount - 1];
    ASSERT_IFNOT(headerBufferSPtr != nullptr, "Null named operation header buffer");

    ASSERT_IFNOT(
        headerBufferSPtr->QuerySize() == NativeContextHeaderSize,
        "(Native) NamedOperationData header buffer size: {0} not equal to context header size: {1}",
        headerBufferSPtr->QuerySize(), NativeContextHeaderSize);

    std::uint32_t userOperationDataCount;

    // #10156411: BinaryReader is not noexcept.
    // For now this is OK to assume binary reader only fails in OOM scenarios where we except the process to go down.
    BinaryReader binaryReader(*headerBufferSPtr, allocator);
    if (ktl::status::succeeded(binaryReader.Status()) == false)
    {
        userOperationData = nullptr;
        return binaryReader.Status();
    }

    // #10156411: BinaryReader is not noexcept.
    // For now this is OK to assume binary reader only fails in OOM scenarios where we except the process to go down.
    binaryReader.Read(metadataOperationDataCount);
    binaryReader.Read(userOperationDataCount);
    binaryReader.Read(stateProviderId);

    if (userOperationDataCount == -1)
    {
        ASSERT_IFNOT(
            operationData.BufferCount == metadataOperationDataCount,
            "Operation data buffer count: {0} not equal to metadata operation data count: {1}",
            operationData.BufferCount, 
            metadataOperationDataCount);
    }
    else
    {
        ASSERT_IFNOT(
            operationData.BufferCount == metadataOperationDataCount + userOperationDataCount,
            "Operation data buffer count: {0} not equal to metadata+user operation data count: {1}",
            operationData.BufferCount, 
            metadataOperationDataCount + userOperationDataCount);
    }

    if (userOperationDataCount == NullUserOperationData)
    {
        userOperationData = nullptr;
        return STATUS_SUCCESS;
    }

    // #10155818: This operation can throw in OOM cases. 
    // Since this is a fatal case, it is OK to bring down the process.
    userOperationData = OperationData::Create(operationData, 0, userOperationDataCount, allocator);

    return STATUS_SUCCESS;
}

ktl::StatusCode NamedOperationData::DeserializeManagedContext(
    OperationData const & operationData,
    KAllocator & allocator,
    std::uint32_t & metadataOperationDataCount,
    std::int64_t & stateProviderId,
    OperationData::CSPtr & userOperationData) noexcept
{
    KBuffer::CSPtr headerBufferSPtr = (operationData)[operationData.BufferCount - 1];
    ASSERT_IFNOT(headerBufferSPtr != nullptr, "Null named operation header buffer");

    ASSERT_IFNOT(
        headerBufferSPtr->QuerySize() == ManagedContextHeaderSize,
        "(Managed) NamedOperationData header buffer size: {0} not equal to context header size: {1}",
        headerBufferSPtr->QuerySize(), ManagedContextHeaderSize);

    std::int32_t userOperationDataCount = -2;

    // #10156411: BinaryReader is not noexcept.
    // For now this is OK to assume binary reader only fails in OOM scenarios where we except the process to go down.
    BinaryReader binaryReader(*headerBufferSPtr, allocator);
    if (ktl::status::succeeded(binaryReader.Status()) == false)
    {
        userOperationData = nullptr;
        return binaryReader.Status();
    }

    // #10156411: BinaryReader is not noexcept.
    // For now this is OK to assume binary reader only fails in OOM scenarios where we except the process to go down.
    // Serialization Step A: Read Version and set metadataOperationDataCount.
    std::int32_t version = 0;
    binaryReader.Read(version);
    metadataOperationDataCount = 1;

    // Serialization Step B: Read state provider ID
    binaryReader.Read(stateProviderId);

    // Serialization Step C: Read whether state provider
    bool isUserOperationDataNull;
    binaryReader.Read(isUserOperationDataNull);
    if (isUserOperationDataNull)
    {
        userOperationDataCount = NullUserOperationData;
        ASSERT_IFNOT(
            operationData.BufferCount == metadataOperationDataCount,
            "Operation data buffer count: {0} not equal to metadata operation data count: {1}",
            operationData.BufferCount,
            metadataOperationDataCount);

        userOperationData = nullptr;
        return STATUS_SUCCESS;
    }

    userOperationDataCount = operationData.BufferCount - metadataOperationDataCount;

    // #10155818: This operation can throw in OOM cases. 
    // Since this is a fatal case, it is OK to bring down the process.
    userOperationData = OperationData::Create(operationData, 0, userOperationDataCount, allocator);

    return STATUS_SUCCESS;
}

ktl::StatusCode NamedOperationData::Serialize(
    SerializationMode::Enum mode) noexcept
{
    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    if (userOperationDataCSPtr_ != nullptr)
    {
        for (std::uint32_t i = 0; i < userOperationDataCSPtr_->BufferCount; i++)
        {
            KBuffer::CSPtr bufferSPtr = (*userOperationDataCSPtr_)[i];

            // #10155818: This operation can throw in OOM cases. 
            // Since this is a fatal case, it is OK to bring down the process.
            Append(*bufferSPtr);
        }
    }

    OperationData::CSPtr contextSPtr = nullptr;
    if (mode == SerializationMode::Native)
    {
        status = CreateNativeContext(contextSPtr);
    }
    else 
    {
        status = CreateManagedContext(contextSPtr);
    }

    if (ktl::status::succeeded(status) == false)
    {
        return status;
    }

    ASSERT_IFNOT(contextSPtr != nullptr, "Null named operation context during serialize");
    ASSERT_IFNOT(contextSPtr->BufferCount > 0, "Named operation context should have at least one buffer during serialize");

    for (std::uint32_t i = 0; i < contextSPtr->BufferCount; i++)
    {
        KBuffer::CSPtr bufferSPtr = (*contextSPtr)[i];

        // #10155818: This operation can throw in OOM cases. 
        // Since this is a fatal case, it is OK to bring down the process.
        Append(*bufferSPtr);
    }

    return status;
}

ktl::StatusCode NamedOperationData::CreateNativeContext(
    OperationData::CSPtr & result) noexcept
{
    OperationData::SPtr headerOperationDataSPtr = OperationData::Create(GetThisAllocator());

    std::uint32_t operationDataCount = userOperationDataCSPtr_ == nullptr ? -1 : userOperationDataCSPtr_->BufferCount;

    // #10156411: BinaryWriter is not noexcept.
    Utilities::BinaryWriter binaryWriter(GetThisAllocator());
    if (ktl::status::succeeded(binaryWriter.Status()) == false)
    {
        result = nullptr;
        return binaryWriter.Status();
    }

    // #10156411: BinaryWriter is not noexcept.
    // For now, we depend on
    // - Write operation will only fail in OOM scenarios where we excepted the process to go down anyways.
    // MCOSKUN: Order is important for packing.
    binaryWriter.Write(metadataCount_);
    binaryWriter.Write(operationDataCount);
    binaryWriter.Write(stateProviderId_);

    ASSERT_IFNOT(
        binaryWriter.Position == static_cast<std::uint32_t>(NativeContextHeaderSize),
        "Unexpected header size. Expected: {0} Size: {1}",
        NativeContextHeaderSize,
        binaryWriter.Position);

    // #10155818: This operation can throw in OOM cases. 
    // Since this is a fatal case, it is OK to bring down the process.
    headerOperationDataSPtr->Append(*binaryWriter.GetBuffer(0));

    result = headerOperationDataSPtr.RawPtr();

    return STATUS_SUCCESS;
}

ktl::StatusCode NamedOperationData::CreateManagedContext(
    OperationData::CSPtr & result) noexcept
{
    OperationData::SPtr headerOperationDataSPtr = OperationData::Create(GetThisAllocator());

    // #10156411: BinaryWriter is not noexcept.
    // Dependency: Only fail if OOM.
    Utilities::BinaryWriter binaryWriter(GetThisAllocator());
    if (ktl::status::succeeded(binaryWriter.Status()) == false)
    {
        result = nullptr;
        return binaryWriter.Status();
    }

    // #10156411: BinaryWriter is not noexcept.
    // For now, we depend on
    // - Write operation will only fail in OOM scenarios where we excepted the process to go down anyways.
    binaryWriter.Write(ManagedVersion);
    binaryWriter.Write(stateProviderId_);
    binaryWriter.Write(userOperationDataCSPtr_ == nullptr);

    ASSERT_IFNOT(
        binaryWriter.Position == static_cast<std::uint32_t>(ManagedContextHeaderSize),
        "Unexpected header size. Expected: {0} Size: {1}",
        ManagedContextHeaderSize,
        binaryWriter.Position);

    // #10155818: This operation can throw in OOM cases. 
    // For now, we depend on
    // - Append operation will only fail in OOM scenarios where we excepted the process to go down anyways.
    headerOperationDataSPtr->Append(*binaryWriter.GetBuffer(0));

    result = headerOperationDataSPtr.RawPtr();

    return STATUS_SUCCESS;
}

NamedOperationData::NamedOperationData(
    std::uint32_t metadataCount,
    std::int64_t stateProviderId,
    OperationData const * const userOperationData) noexcept
    : OperationData()
    , metadataCount_(metadataCount)
    , stateProviderId_(stateProviderId)
    , userOperationDataCSPtr_(userOperationData)
{
    // In primed (do not serialize)
}

NamedOperationData::NamedOperationData(
    std::uint32_t metadataCount,
    std::int64_t stateProviderId,
    SerializationMode::Enum mode,
    OperationData const * const userOperationData) noexcept
    : OperationData()
    , metadataCount_(metadataCount)
    , stateProviderId_(stateProviderId)
    , userOperationDataCSPtr_(userOperationData)
{
    ktl::StatusCode status = Status();
    if (ktl::status::succeeded(status) == false)
    {
        return;
    }

    status = Serialize(mode);
    SetConstructorStatus(status);
}

NamedOperationData::~NamedOperationData()
{
}

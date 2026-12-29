// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "OperationTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::Utilities;

ULONG32 NULL_OPERATION_DATA_COUNT = UINT32_MAX;

OperationData::OperationData() = default;
OperationData::~OperationData() = default;

OperationData::SPtr OperationData::Create(__in KAllocator & allocator)
{
    OperationData* pointer = _new(OPERATIONDATA_TAG, allocator) OperationData();

    if (!pointer)
    {
        throw Exception(STATUS_INSUFFICIENT_RESOURCES);
    }

    return OperationData::SPtr(pointer);
}

OperationData::CSPtr OperationData::Create(
    std::span<KBuffer::CSPtr const> buffers,
    __in KAllocator & allocator)
{
    KInvariant(buffers.size() < NULL_OPERATION_DATA_COUNT);
    auto result = Create(allocator);
    try { result->buffers_.assign_range(buffers); }
    catch (std::bad_alloc const&) { throw Exception(STATUS_INSUFFICIENT_RESOURCES); }
    return result.RawPtr();
}

OperationData::CSPtr OperationData::Create(
    __in OperationData const& operationData, 
    __in KAllocator& allocator)
{
    return Create(
        operationData, 
        0, 
        operationData.BufferCount, 
        allocator);
}

OperationData::CSPtr OperationData::Create(
    __in OperationData const& operationData, 
    __in ULONG32 startingIndex, 
    __in ULONG32 count, 
    __in KAllocator& allocator)
{
    ASSERT_IFNOT(
        startingIndex <= operationData.BufferCount && count <= operationData.BufferCount - startingIndex,
        "Starting index: {0} + count: {1} should be <= operation data buffer count: {2}",
        startingIndex, count, operationData.BufferCount);

    return Create(std::span(operationData.buffers_).subspan(startingIndex, count), allocator);
}

KBuffer::CSPtr OperationData::IncrementIndexAndGetBuffer(
    __in OperationData const & operationData,
    __inout INT & index)
{
    index += 1;
    return operationData[index];
}

void OperationData::Serialize(
    __inout BinaryWriter & binaryWriter,
    __in_opt OperationData const * const toSerialize,
    __inout OperationData & serializedOutput)
{
    ULONG startPos = binaryWriter.Position;

    if (!toSerialize)
    {
        binaryWriter.Write(NULL_OPERATION_DATA_COUNT);
        KBuffer::SPtr countBuffer = binaryWriter.GetBuffer(startPos);
        serializedOutput.Append(*countBuffer);
        return;
    }

    // Ensure maximum number of buffers is less than the MAXULONG as this is used for encoding an empty buffer
    ASSERT_IFNOT(toSerialize->BufferCount < UINT32_MAX, "Buffer count should be less than MAXULONG");

    binaryWriter.Write(toSerialize->BufferCount);

    KBuffer::SPtr buffer = binaryWriter.GetBuffer(startPos);
    serializedOutput.Append(*buffer);

    for (ULONG i = 0; i < toSerialize->BufferCount; i++)
    {
        ULONG32 size = (*toSerialize)[i]->QuerySize();

        startPos = binaryWriter.Position;
        binaryWriter.Write(size);
        buffer = binaryWriter.GetBuffer(startPos);
        serializedOutput.Append(*buffer);
 
        // NOTE: Include the buffer only if it has some data. Otherwise, V1 replicator fails replication
        if (size > 0)
        {
            serializedOutput.Append(*(*toSerialize)[i]);
        }
    }
}

OperationData::CSPtr OperationData::DeSerialize(
    __in OperationData const & inputData,
    __inout INT & index,
    __in KAllocator & allocator)
{
    auto buffer = IncrementIndexAndGetBuffer(inputData, index);
    BinaryReader reader(*buffer, allocator);

    ULONG32 bufferCount = 0;
    reader.Read(bufferCount);

    if (bufferCount == NULL_OPERATION_DATA_COUNT)
    {
        return nullptr;
    }

    auto result = Create(allocator);
    for (ULONG i = 0; i < bufferCount; i++)
    {
        result->Append(*DeSerializeBytes(inputData, index, allocator));
    }
    return result.RawPtr();
}

OperationData::CSPtr OperationData::DeSerialize(
    __in BinaryReader & binaryReader,
    __in KAllocator & allocator)
{
    ULONG32 bufferCount = 0;

    binaryReader.Read(bufferCount);

    if (bufferCount == NULL_OPERATION_DATA_COUNT)
    {
        return nullptr;
    }

    auto result = Create(allocator);
    for (ULONG i = 0; i < bufferCount; i++)
    {
        result->Append(*DeSerializeBytes(binaryReader, allocator));
    }
    return result.RawPtr();
}

KBuffer::CSPtr OperationData::DeSerializeBytes(
    __in OperationData const & inputData,
    __inout INT & index,
    __in KAllocator & allocator)
{
    auto buffer = IncrementIndexAndGetBuffer(inputData, index);
    BinaryReader reader(*buffer, allocator);

    ULONG32 count = 0;
    reader.Read(count);

    if (count == 0)
    {
        KBuffer::CSPtr returnBuffer;
        KBuffer::SPtr emptyBuffer;

        NTSTATUS status = KBuffer::Create(0, emptyBuffer, allocator);
        if (!ktl::status::succeeded(status))
        {
            throw Exception(status);
        }

        returnBuffer = emptyBuffer.RawPtr();

        return returnBuffer;
    }

    return IncrementIndexAndGetBuffer(inputData, index);
}

KBuffer::CSPtr OperationData::DeSerializeBytes(
    __in BinaryReader & binaryReader,
    __in KAllocator & allocator)
{
    ULONG32 size;
    binaryReader.Read(size);
    
    KBuffer::SPtr buffer = nullptr;

    NTSTATUS status = KBuffer::Create(
        size,
        buffer,
        allocator,
        BINARYREADER_TAG);

    if (!ktl::status::succeeded(status))
    {
        throw Exception(status);
    }

    if(size > 0)
    {
        binaryReader.Read(size, buffer);
    }

    return KBuffer::CSPtr(buffer.RawPtr());
}

LONG64 OperationData::GetOperationSize(
    __in OperationData const & operation)
{
    LONG64 size = 0;
    for (ULONG32 i = 0; i < operation.BufferCount; i++)
    {
        size += operation[i]->QuerySize();
    }

    return size;
}

void OperationData::Append(__in KBuffer const & buffer)
{
    ASSERT_IFNOT(BufferCount + 1 < UINT32_MAX, "Invalid buffer count: {0}", BufferCount);

    try { buffers_.emplace_back(&buffer); }
    catch (std::bad_alloc const&) { throw Exception(STATUS_INSUFFICIENT_RESOURCES); }
}

void OperationData::Append(__in OperationData const & operationData)
{
    ASSERT_IFNOT(
        operationData.BufferCount < UINT32_MAX - BufferCount,
        "Invalid total buffer count: {0}", 
        BufferCount + operationData.BufferCount);

    auto const count = operationData.BufferCount;
    try
    {
        // Keep geometric growth for batches. Re-index the original prefix on self-append.
        for (ULONG32 i = 0; i < count; ++i) { buffers_.push_back(operationData[i]); }
    }
    catch (std::bad_alloc const&) { throw Exception(STATUS_INSUFFICIENT_RESOURCES); }
}

void OperationData::InsertAt0(__in KBuffer const & buffer)
{
    ASSERT_IFNOT(BufferCount + 1 < UINT32_MAX, "Invalid buffer count: {0}", BufferCount);

    try { buffers_.emplace(buffers_.begin(), &buffer); }
    catch (std::bad_alloc const&) { throw Exception(STATUS_INSUFFICIENT_RESOURCES); }
}

bool OperationData::Test_Equals(__in OperationData const & other) const
{
    if (buffers_.size() != other.buffers_.size())
    {
        return false;
    }

    ULONG bufferSize;

    for (ULONG i = 0; i < buffers_.size(); i++)
    {
        bufferSize = buffers_[i]->QuerySize();
        if(bufferSize != other.buffers_[i]->QuerySize())
        {
            return false;
        }

        // NOTE: This is due to a bug in KBuffer which requires the left hand value to be const
        KBuffer::CSPtr currentConstBuffer = buffers_[i];
        KBuffer const & currentBufferRef = *currentConstBuffer;
        KBuffer & currentBuffer = const_cast<KBuffer &>(currentBufferRef);

        if(currentBuffer != *other.buffers_[i])
        {
            return false;
        }
    }

    return true;
}

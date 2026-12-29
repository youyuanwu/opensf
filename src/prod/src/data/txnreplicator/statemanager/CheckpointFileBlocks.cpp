// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CheckpointTypes.h"

import std;
import opensf.common.tracing;

using namespace Data::StateManager;
using namespace Data::Utilities;

NTSTATUS CheckpointFileBlocks::Create(
    std::vector<ULONG32> recordBlockSizes,
    __in KAllocator & allocator,
    __out SPtr& result) noexcept
{
    result = _new(CHECKPOINTFILEBLOCKS_TAG, allocator) CheckpointFileBlocks(std::move(recordBlockSizes));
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

CheckpointFileBlocks::SPtr CheckpointFileBlocks::Read(
    __in BinaryReader & reader, 
    __in BlockHandle const & handle, 
    __in KAllocator & allocator)
{
    if (handle.Size == 0)
    {
        return nullptr;
    }

    reader.Position = static_cast<ULONG>(handle.Offset);

    LONG32 length;
    reader.Read(length);
    std::vector<ULONG32> recordBlockSizes;
    try
    {
        for (LONG32 i = 0; i < length; ++i)
        {
            ULONG32 size;
            reader.Read(size);
            recordBlockSizes.push_back(size);
        }
    }
    catch (std::bad_alloc const&) { throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES); }

    ASSERT_IFNOT(
        reader.Position == static_cast<ULONG>(handle.EndOffset()), 
        "CheckpointFileBlocks: Reader position should be the same as EndOffset specified in the BlockHandle, Position: {0}, EndOffset: {1}.",
        reader.Position,
        handle.EndOffset());

    SPtr blocks;
    NTSTATUS status = Create(std::move(recordBlockSizes), allocator, blocks);
    THROW_ON_FAILURE(status)

    return blocks;
}

void CheckpointFileBlocks::Write(__in BinaryWriter & writer)
{
    writer.Write(static_cast<LONG32>(RecordBlockSizes.size()));
    for (auto size : RecordBlockSizes)
    {
        writer.Write(size);
    }
}

CheckpointFileBlocks::CheckpointFileBlocks(std::vector<ULONG32> recordBlockSizes) noexcept
    : KObject()
    , KShared()
    , RecordBlockSizes(std::move(recordBlockSizes))
{
}

CheckpointFileBlocks::~CheckpointFileBlocks()
{
}

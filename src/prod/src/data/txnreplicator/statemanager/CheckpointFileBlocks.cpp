// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CheckpointTypes.h"

import std;
import opensf.common.tracing;

using namespace Data::StateManager;
using namespace Data::Utilities;

ktl::StatusCode CheckpointFileBlocks::Create(
    /* [in] */ std::vector<std::uint32_t> recordBlockSizes,
    /* [in] */ KAllocator & allocator,
    /* [out] */ SPtr& result) noexcept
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
    /* [in] */ BinaryReader & reader,
    /* [in] */ BlockHandle const & handle,
    /* [in] */ KAllocator & allocator)
{
    if (handle.Size == 0)
    {
        return nullptr;
    }

    reader.Position = static_cast<std::uint32_t>(handle.Offset);

    std::int32_t length;
    reader.Read(length);
    std::vector<std::uint32_t> recordBlockSizes;
    try
    {
        for (std::int32_t i = 0; i < length; ++i)
        {
            std::uint32_t size;
            reader.Read(size);
            recordBlockSizes.push_back(size);
        }
    }
    catch (std::bad_alloc const&) { throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES); }

    ASSERT_IFNOT(
        reader.Position == static_cast<std::uint32_t>(handle.EndOffset()),
        "CheckpointFileBlocks: Reader position should be the same as EndOffset specified in the BlockHandle, Position: {0}, EndOffset: {1}.",
        reader.Position,
        handle.EndOffset());

    SPtr blocks;
    ktl::StatusCode status = Create(std::move(recordBlockSizes), allocator, blocks);
    THROW_ON_FAILURE(status)

    return blocks;
}

void CheckpointFileBlocks::Write(/* [in] */ BinaryWriter & writer)
{
    writer.Write(static_cast<std::int32_t>(RecordBlockSizes.size()));
    for (auto size : RecordBlockSizes)
    {
        writer.Write(size);
    }
}

CheckpointFileBlocks::CheckpointFileBlocks(/* [in] */ std::vector<std::uint32_t> recordBlockSizes) noexcept
    : KObject()
    , KShared()
    , RecordBlockSizes(std::move(recordBlockSizes))
{
}

CheckpointFileBlocks::~CheckpointFileBlocks()
{
}

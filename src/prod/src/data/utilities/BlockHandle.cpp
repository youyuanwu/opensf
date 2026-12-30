// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "FileTypes.h"

import std;

#define BLOCKHANDLE_TAG 'hbFF'

using namespace Data::Utilities;

ktl::StatusCode BlockHandle::Create(
    /* [in] */ std::uint64_t Offset,
    /* [in] */ std::uint64_t Size,
    /* [in] */ KAllocator & allocator,
    /* [out] */ BlockHandle::SPtr& result) noexcept
{
    result = _new(BLOCKHANDLE_TAG, allocator) BlockHandle(Offset, Size);
    if (result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (!ktl::status::succeeded(result->Status()))
    {
        // null Result while fetching failure status with no extra AddRefs or Releases; should opt very well
        return (SPtr(std::move(result)))->Status();
    }

    return STATUS_SUCCESS;
}

BlockHandle::BlockHandle(
    /* [in] */ std::uint64_t Offset,
    /* [in] */ std::uint64_t Size)
    : Offset_(Offset)
    , Size_(Size)
{
}

BlockHandle::~BlockHandle()
{
}

std::uint32_t BlockHandle::SerializedSize()
{
    return sizeof(std::uint64_t) + sizeof(std::uint64_t);
}

std::uint64_t BlockHandle::EndOffset() const
{
    return Offset_ + Size_;
}

BlockHandle::SPtr BlockHandle::Read(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ KAllocator & allocator)
{
    std::uint64_t offset;
    std::uint64_t size;
    binaryReader.Read(offset);
    binaryReader.Read(size);

    BlockHandle::SPtr result;
    ktl::StatusCode status = BlockHandle::Create(offset, size, allocator, result);
    THROW_ON_FAILURE(status);

    return result;
}

void BlockHandle::Write(/* [in] */ BinaryWriter & binaryWriter)
{
    binaryWriter.Write(Offset_);
    binaryWriter.Write(Size_);
}

// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "FileTypes.h"

import std;

#define FILEFOOTER_TAG 'ffFF'

using namespace Data::Utilities;

ktl::StatusCode FileFooter::Create(
    /* [in] */ BlockHandle & propertiesHandle,
    /* [in] */ std::uint32_t version,
    /* [in] */ KAllocator & allocator,
    /* [out] */ FileFooter::SPtr & result) noexcept
{
    result = _new(FILEFOOTER_TAG, allocator) FileFooter(propertiesHandle, version);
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

std::uint32_t FileFooter::SerializedSize()
{
    return BlockHandle::SerializedSize() + sizeof(std::uint32_t);
}

FileFooter::SPtr FileFooter::Read(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ BlockHandle const & handle,
    /* [in] */ KAllocator & allocator)
{
    static_cast<void>(handle);

    BlockHandle::SPtr propertiesHandle = BlockHandle::Read(binaryReader, allocator);
    std::uint32_t version;
    binaryReader.Read(version);

    FileFooter::SPtr result;
    ktl::StatusCode status = FileFooter::Create(*propertiesHandle, version, allocator, result);
    THROW_ON_FAILURE(status);

    return result;
}

void FileFooter::Write(/* [in] */ BinaryWriter & binaryWriter)
{
    PropertiesHandle_->Write(binaryWriter);
    binaryWriter.Write(Version_);
}

FileFooter::FileFooter(
    /* [in] */ BlockHandle & propertiesHandle,
    /* [in] */ std::uint32_t version)
    : PropertiesHandle_(&propertiesHandle)
    , Version_(version)
{
}

FileFooter::~FileFooter()
{
}

// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "MemoryLog.h"
#include "MemoryLogReadStream.h"
#include "AllocationTags.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::Log;
using namespace Data::LoggingReplicator;
using namespace Data::Utilities;

MemoryLog::ReadStream::ReadStream(/* [in] */ MemoryLog & parent)
    : log_(&parent)
    , readPosition_(0)
{
}

MemoryLog::ReadStream::~ReadStream()
{
    Dispose();
}

ktl::StatusCode MemoryLog::ReadStream::Create(
    /* [in] */ MemoryLog& parent,
    /* [in] */ KAllocator& allocator,
    /* [out] */ ReadStream::SPtr & result)
{
    result = _new(MEMORYLOGMANAGER_TAG, allocator) ReadStream(parent);

    if (!result)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> MemoryLog::ReadStream::ReadAsync(
    /* [in] */ KBuffer& Buffer,
    /* [out] */ std::uint32_t& BytesRead,
    /* [in] */ std::uint32_t OffsetIntoBuffer,
    /* [in] */ std::uint32_t Count)
{
    BytesRead = log_->InternalRead(Buffer, readPosition_, OffsetIntoBuffer, Count);
    readPosition_ += BytesRead;
    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> MemoryLog::ReadStream::WriteAsync(
    /* [in] */ KBuffer const & Buffer,
    /* [in] */ std::uint32_t OffsetIntoBuffer,
    /* [in] */ std::uint32_t Count)
{
    co_return STATUS_NOT_IMPLEMENTED;
}

ktl::Awaitable<ktl::StatusCode> MemoryLog::ReadStream::FlushAsync()
{
    co_return STATUS_NOT_IMPLEMENTED;
}

ktl::Awaitable<ktl::StatusCode> MemoryLog::ReadStream::CloseAsync()
{
    Dispose();
    co_return STATUS_SUCCESS;
}

void MemoryLog::ReadStream::Dispose()
{
    log_ = nullptr;
}

// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "LogBufferTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::Log;

Common::StringLiteral const TraceComponent("LogManagerStream");

LogicalLogStream::LogicalLogStream(
    /* [in] */ LogicalLog& parent,
    /* [in] */ std::uint16_t interfaceVersion,
    /* [in] */ std::int32_t sequentialAccessReadSize,
    /* [in] */ std::uint32_t streamArrayIndex,
    /* [in] */ Data::Utilities::PartitionedReplicaId const & prId)
    : KObject()
    , KShared()
    , KWeakRefType<LogicalLogStream>()
    , PartitionedReplicaTraceComponent(prId)
    , parent_(&parent)
    , readContext_()
    , sequentialAccessReadSize_(interfaceVersion >= 1 ? sequentialAccessReadSize : 0)
    , interfaceVersion_(interfaceVersion)
    , streamArrayIndex_(streamArrayIndex)
    , addedToStreamArray_(false)
{
}

LogicalLogStream::~LogicalLogStream()
{
    Cleanup();
}

void LogicalLogStream::Dispose()
{
    Cleanup();
}

void
LogicalLogStream::Cleanup()
{
    if (parent_ != nullptr)
    {
        if (addedToStreamArray_)
        {
            parent_->RemoveLogicalLogStream(*this);
            addedToStreamArray_ = false;
        }
        
        parent_ = nullptr;
    }

    if (readContext_.ReadBuffer != nullptr)
    {
        readContext_.ReadBuffer->Dispose();
        readContext_.ReadBuffer = nullptr;
    }
}

ktl::StatusCode LogicalLogStream::Create(
    /* [in] */ std::uint32_t allocationTag,
    /* [in] */ KAllocator& allocator,
    /* [in] */ LogicalLog& parent,
    /* [in] */ std::uint16_t interfaceVersion,
    /* [in] */ std::int32_t sequentialAccessReadSize,
    /* [in] */ std::uint32_t streamArrayIndex,
    /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
    /* [out] */ LogicalLogStream::SPtr& stream)
{
    ktl::StatusCode status;

    stream = _new(allocationTag, allocator) LogicalLogStream(parent, interfaceVersion, sequentialAccessReadSize, streamArrayIndex, prId);
    if (!stream)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory(0, status, nullptr, 0, 0);

        WriteError(
            TraceComponent,
            "{0} - Create - Failed to allocate LogicalLogStream",
            prId.TraceId);

        return status;
    }

    status = stream->Status();
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - Create - LogicalLogStream constructed with error status. Status: {1}",
            prId.TraceId,
            status);

        return std::move(stream)->Status();
    }

    return STATUS_SUCCESS;
}

void LogicalLogStream::InvalidateReadAhead()
{
    KShared$ApiEntry();

    readContext_.ReadBuffer = nullptr;
}

void LogicalLogStream::SetSequentialAccessReadSize(/* [in] */ std::int32_t sequentialAccessReadSize)
{
    KShared$ApiEntry();

    if (interfaceVersion_ >= 1)
    {
        //
        // Can only use sequential mode when interface is version 1 or higher
        //
        sequentialAccessReadSize_ = sequentialAccessReadSize;
    }
    else
    {
        WriteWarning(
            TraceComponent,
            "{0} - SetSequentialAccessReadSize - ignoring call to SetSequentialAccessReadSize as interface version is < 1. interfaceVersion: {1}",
            TraceId,
            interfaceVersion_);
    }
}

std::int64_t LogicalLogStream::GetLength() const { return parent_->WritePosition; }

Awaitable<ktl::StatusCode> LogicalLogStream::CloseAsync()
{
    KShared$ApiEntry();

    Cleanup();

    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> LogicalLogStream::FlushAsync()
{
    KShared$ApiEntry();

    readContext_.ReadBuffer = nullptr;

    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> LogicalLogStream::ReadAsync(
    /* [in] */ KBuffer& buffer,
    /* [out] */ std::uint32_t& bytesRead,
    /* [in] */ std::uint32_t offsetIntoBuffer,
    /* [in] */ std::uint32_t count)
{
    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_SUCCESS;

    std::int32_t bytesToRead = sequentialAccessReadSize_;
    ReadAsyncResults results;

    status = co_await parent_->InternalReadAsync(
        readContext_,
        buffer,
        offsetIntoBuffer,
        count,
        bytesToRead,
        CancellationToken::None,
        results);

    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            TraceComponent,
            "{0} - ReadAsync - InternalRead failed.  offsetIntoBuffer: {1}, count: {2}, bytesToRead: {3}, status: {4}",
            offsetIntoBuffer,
            count,
            bytesToRead,
            status);

        co_return status;
    }

    readContext_ = results.Context;
    bytesRead = results.TotalDone;
    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> LogicalLogStream::WriteAsync(
    /* [in] */ KBuffer const &,
    /* [in] */ std::uint32_t,
    /* [in] */ std::uint32_t)
{
    KShared$ApiEntry();

    co_return STATUS_NOT_IMPLEMENTED;
}

std::int64_t LogicalLogStream::Seek(
    /* [in] */ std::int64_t offset,
    /* [in] */ Common::SeekOrigin::Enum seekOrigin)
{
    KShared$ApiEntry();

    std::int64_t newReadLocation = -1;

    switch(seekOrigin)
    {
    case Common::SeekOrigin::Begin:
        newReadLocation = offset;
        break;

    case Common::SeekOrigin::End:
        newReadLocation = parent_->WritePosition + offset;
        break;

    case Common::SeekOrigin::Current:
        newReadLocation = readContext_.ReadLocation + offset;
        break;
    default: 
        KInvariant(false);
        break;
    }

    if (readContext_.ReadBuffer != nullptr)
    {
        readContext_.ReadBuffer->Dispose();
        readContext_.ReadBuffer = nullptr;
    }

    if (readContext_.NextReadTask != nullptr)
    {
        readContext_.NextReadTask->InvalidateRead();
    }

    readContext_.ReadLocation = newReadLocation;
    return readContext_.ReadLocation;
}

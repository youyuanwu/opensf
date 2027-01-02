// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "LogicalLogReadTask.h"
import opensf.ktl.trace;

import std;

using namespace ktl;
using namespace Data::Log;

ktl::StatusCode LogicalLogReadTask::Create(
    /* [in] */ std::uint32_t allocationTag,
    /* [in] */ KAllocator& allocator,
    /* [in] */ KtlLogStream& underlyingStream,
    /* [out] */ LogicalLogReadTask::SPtr& readTask)
{
    ktl::StatusCode status;

    readTask = _new(allocationTag, allocator) LogicalLogReadTask(underlyingStream);
    if (!readTask)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory(0, status, nullptr, 0, 0);
        return status;
    }

    status = readTask->Status();
    if (!ktl::status::succeeded(status))
    {
        return std::move(readTask)->Status();
    }

    return STATUS_SUCCESS;
}

FAILABLE
LogicalLogReadTask::LogicalLogReadTask(/* [in] */ KtlLogStream& underlyingStream)
    : underlyingStream_(&underlyingStream),
      isValid_(false),
      endOffset_(-1),
      offset_(-1),
      length_(-1)
{
    AwaitableCompletionSource<ktl::StatusCode>::SPtr readTcs;
    ktl::StatusCode status = AwaitableCompletionSource<ktl::StatusCode>::Create(GetThisAllocator(), GetThisAllocationTag(), readTcs);
    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    readTcs_ = std::move(readTcs);
}

LogicalLogReadTask::~LogicalLogReadTask()
{
}

bool LogicalLogReadTask::IsInRange(/* [in] */ std::int64_t offset) const
{
    return ((offset >= offset_) && (offset <= endOffset_));
}

std::int32_t LogicalLogReadTask::GetLength() const
{
    return length_;
}

std::int64_t LogicalLogReadTask::GetOffset() const
{
    return offset_;
}

bool LogicalLogReadTask::IsValid() const
{
    return isValid_;
}

void LogicalLogReadTask::InvalidateRead()
{
    isValid_ = false;
}

bool LogicalLogReadTask::HandleWriteThrough(/* [in] */ std::int64_t writeOffset, /* [in] */ std::int32_t writeLength)
{
    std::int64_t endOffset = writeOffset + writeLength;

    if ((isValid_) &&
        (IsInRange(writeOffset) || IsInRange(endOffset)))
    {
        isValid_ = false;
    }

    return isValid_;
}

void LogicalLogReadTask::StartRead(/* [in] */ std::int64_t offset, /* [in] */ std::int32_t length)
{
    offset_ = offset;
    length_ = length;
    endOffset_ = offset_ + length_;
    isValid_ = true;

    StartReadInternal();
}

Task LogicalLogReadTask::StartReadInternal()
{
    KCoShared$ApiEntry(); // explicitly keep this alive

    ktl::StatusCode status = STATUS_SUCCESS;
    KtlLogStream::AsyncMultiRecordReadContext::SPtr readContext;

    KIoBuffer::SPtr metadataBuffer;
    const std::uint32_t metadataSize = 4096;
    void* metadataBufferPtr;
    status = KIoBuffer::CreateSimple(metadataSize, metadataBuffer, metadataBufferPtr, GetThisAllocator());
    if (!ktl::status::succeeded(status))
    {
        readTcs_->SetResult(status);
        co_return;
    }

    KIoBuffer::SPtr ioBuffer;
    std::uint32_t paddedBytesToRead = ((length_ + (metadataSize - 1)) / metadataSize) * metadataSize;
    void* ioBufferPtr;
    status = KIoBuffer::CreateSimple(paddedBytesToRead, ioBuffer, ioBufferPtr, GetThisAllocator());
    if (!ktl::status::succeeded(status))
    {
        readTcs_->SetResult(status);
        co_return;
    }

    status = underlyingStream_->CreateAsyncMultiRecordReadContext(readContext);
    if (!ktl::status::succeeded(status))
    {
        readTcs_->SetResult(status);
        co_return;
    }

    status = co_await readContext->ReadAsync(offset_ + 1, *metadataBuffer, *ioBuffer, nullptr);
    if (!ktl::status::succeeded(status))
    {
        readTcs_->SetResult(status);
        co_return;
    }

    results_.ResultingAsn = 0;
    results_.Version = 0;
    results_.ResultingMetadataSize = 0;
    results_.ResultingMetadata = std::move(metadataBuffer);
    results_.ResultingIoPageAlignedBuffer = std::move(ioBuffer);

    readTcs_->SetResult(STATUS_SUCCESS);
    co_return;
}

Awaitable<ktl::StatusCode> LogicalLogReadTask::GetReadResults(/* [out] */ PhysicalLogStreamReadResults& results)
{
    ktl::StatusCode status = co_await readTcs_->GetAwaitable();
    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    results = results_;
    co_return STATUS_SUCCESS;
}

// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "MemoryLog.h"
#include "MemoryLogReadStream.h"
#include "AllocationTags.h"
import opensf.ktl.trace;

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::Log;
using namespace Data::LoggingReplicator;
using namespace Data::Utilities;

std::uint32_t MemoryLog::ChunkSize = 64 * 1024;

MemoryLog::MemoryLog(/* [in] */ Data::Utilities::PartitionedReplicaId const & traceId)
    : head_(0)
    , tail_(0)
    , PartitionedReplicaTraceComponent(traceId)
{
    ktl::StatusCode status = ConcurrentHashTable<std::uint32_t, KBuffer::SPtr>::Create(K_DefaultHashFunction, 32, this->GetThisAllocator(), chunksSPtr_);

    if (!ktl::status::succeeded(status))
    {
        this->SetConstructorStatus(status);
        return;
    }

    KBuffer::SPtr newChunk = nullptr;
    status = KBuffer::Create(static_cast<std::uint32_t>(ChunkSize), newChunk, GetThisAllocator(), MEMORYLOGMANAGER_TAG);

    if (!ktl::status::succeeded(status))
    {
        this->SetConstructorStatus(status);
        return;
    }

    bool added = chunksSPtr_->TryAdd(0, newChunk);
    ASSERT_IFNOT(added, "{0}: Failed to add first chunk", TraceId);
}

MemoryLog::~MemoryLog()
{
}

ktl::StatusCode MemoryLog::Create(
    /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
    /* [in] */ KAllocator& allocator,
    /* [out] */ MemoryLog::SPtr& memoryLogicalLog)
{
    ktl::StatusCode status;
    MemoryLog::SPtr context;

    context = _new(MEMORYLOGMANAGER_TAG, allocator) MemoryLog(traceId);
    if (!context)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory(0, status, nullptr, 0, 0);
        return status;
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    memoryLogicalLog = std::move(context);

    return STATUS_SUCCESS;
}

void MemoryLog::Dispose()
{
    chunksSPtr_ = nullptr;
}

Awaitable<ktl::StatusCode> MemoryLog::CloseAsync(/* [in] */ CancellationToken const &)
{
    co_return STATUS_SUCCESS;
}

void MemoryLog::Abort()
{
    Dispose();
}

bool MemoryLog::GetIsFunctional()
{
    return chunksSPtr_ != nullptr;
}

std::int64_t MemoryLog::GetLength() const
{
    std::uint64_t length = tail_ - head_;
    constexpr auto maxLength = std::numeric_limits<std::int64_t>::max();
    ASSERT_IFNOT(length < maxLength, "{0}: length={0} < {1}", length, maxLength);
    return static_cast<std::int64_t>(length);
}

std::int64_t MemoryLog::GetWritePosition() const
{
    return tail_;
}

std::int64_t MemoryLog::GetReadPosition() const
{
    throw Exception(STATUS_NOT_IMPLEMENTED);
}

std::int64_t MemoryLog::GetHeadTruncationPosition() const
{
    throw Exception(STATUS_NOT_IMPLEMENTED);
}

std::int64_t MemoryLog::GetMaximumBlockSize() const
{
    throw Exception(STATUS_NOT_IMPLEMENTED);
}

std::uint32_t MemoryLog::GetMetadataBlockHeaderSize() const
{
    throw Exception(STATUS_NOT_IMPLEMENTED);
}

std::uint64_t MemoryLog::GetSize() const
{
    std::int64_t length = GetLength();
    return static_cast<std::uint64_t>(length);
}

std::uint64_t MemoryLog::GetSpaceRemaining() const
{
    return std::numeric_limits<std::uint64_t>::max() - GetSize();
}

ktl::StatusCode MemoryLog::CreateReadStream(/* [out] */ ILogicalLogReadStream::SPtr& Stream, /* [in] */ std::int32_t SequentialAccessReadSize)
{
    (void)SequentialAccessReadSize;

    ReadStream::SPtr stream = nullptr;
    ktl::StatusCode status = ReadStream::Create(*this, GetThisAllocator(), stream);

    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    Stream = stream.RawPtr();

    return STATUS_SUCCESS;
}

std::uint32_t MemoryLog::InternalRead(/* [in] */ KBuffer & buffer, /* [in] */ std::uint64_t readPosition, /* [in] */ std::uint32_t offset, /* [in] */ std::uint32_t count)
{
    if (readPosition < head_ || readPosition >= tail_)
    {
        return 0;
    }
    
    std::uint32_t numBytesLeftToRead = count;
    
    // Requesting to read more than we have - read up until tail
    if (readPosition + numBytesLeftToRead > tail_)
    {
        std::uint64_t bytesToRead64 = tail_ - readPosition;
        ASSERT_IFNOT(bytesToRead64 < UINT32_MAX, "Cannot read more than UINT32_MAX bytes at once. Requested={0} bytes", bytesToRead64);
        numBytesLeftToRead = static_cast<std::uint32_t>(bytesToRead64);
    }

    std::uint32_t chunkIndex = static_cast<std::uint32_t>(readPosition / ChunkSize);

    std::uint32_t offsetWithinChunk = readPosition % ChunkSize;

    std::uint32_t bytesRead = numBytesLeftToRead;

    do
    {
        std::uint32_t readSize = (offsetWithinChunk + numBytesLeftToRead) > ChunkSize ? (ChunkSize - offsetWithinChunk) : numBytesLeftToRead;
        CopyToBufferFromChunk(buffer, offset, chunkIndex, offsetWithinChunk, readSize);

        offsetWithinChunk = 0; // Subsequent reads start from the beginning of the chunk
        numBytesLeftToRead -= readSize;
        offset += readSize;
        chunkIndex++;
    } while (numBytesLeftToRead > 0);

    return bytesRead;
}

void MemoryLog::CopyToBufferFromChunk(
    /* [in] */ KBuffer & buffer,
    /* [in] */ std::uint32_t offset,
    /* [in] */ std::uint32_t chunkIndex,
    /* [in] */ std::uint32_t chunkStartPosition,
    /* [in] */ std::uint32_t count)
{
    KBuffer::SPtr chunkBuffer = nullptr;
    bool found = chunksSPtr_->TryGetValue(chunkIndex, chunkBuffer);
    ASSERT_IFNOT(found && chunkBuffer != nullptr, "{0}: Unable to get buffer for chunk at index {1}", TraceId, chunkIndex);

    buffer.CopyFrom(offset, *chunkBuffer, chunkStartPosition, count);
}

void MemoryLog::SetSequentialAccessReadSize(/* [in] */ ILogicalLogReadStream& LogStream, /* [in] */ std::int32_t SequentialAccessReadSize)
{
    (void)LogStream;
    (void)SequentialAccessReadSize;
}

Awaitable<ktl::StatusCode> MemoryLog::ReadAsync(
    /* [out] */ std::int32_t& BytesRead,
    /* [in] */ KBuffer& Buffer,
    /* [in] */ std::uint32_t Offset,
    /* [in] */ std::uint32_t Count,
    /* [in] */ std::uint32_t BytesToRead,
    /* [in] */ CancellationToken const & cancellationToken)
{
    co_return STATUS_NOT_IMPLEMENTED;
}

ktl::StatusCode MemoryLog::SeekForRead(/* [in] */ std::int64_t, /* [in] */ Common::SeekOrigin::Enum)
{
    return STATUS_NOT_IMPLEMENTED;
}

ktl::StatusCode MemoryLog::UpdateTail(/* [in] */ std::uint32_t appendSize)
{
    ktl::StatusCode status = STATUS_SUCCESS;

#if DEBUG
    std::uint64_t chunkEnd = GetChunkEndOffset(tail_);
    ASSERT_IFNOT(appendSize <= tail_ - chunkEnd);
#endif

    tail_ += appendSize;

    if (tail_ % ChunkSize == 0)
    {
        KBuffer::SPtr newChunk = nullptr;
        status = KBuffer::Create(ChunkSize, newChunk, GetThisAllocator(), MEMORYLOGMANAGER_TAG);
        RETURN_ON_FAILURE(status);

        if (newChunk == nullptr)
        {
            return STATUS_INSUFFICIENT_RESOURCES;
        }

        std::uint32_t newChunkIndex = static_cast<std::uint32_t>(tail_ / ChunkSize);
        
        bool added = chunksSPtr_->TryAdd(newChunkIndex, newChunk);
        if (!added)
        {
            status = STATUS_OBJECT_NAME_COLLISION;
        }
    }

    return status;
}

void MemoryLog::CopyFromBufferToTailChunk(/* [in] */ KBuffer const & buffer, /* [in] */ std::uint32_t offset, /* [in] */ std::uint32_t count)
{
    std::uint32_t chunkIndex = static_cast<std::uint32_t>(tail_ / ChunkSize);
    std::uint32_t offsetInChunk = static_cast<std::uint32_t>(tail_ % ChunkSize);

    KBuffer::SPtr chunkBuffer = nullptr;
    bool found = chunksSPtr_->TryGetValue(chunkIndex, chunkBuffer);
    ASSERT_IFNOT(found && chunkBuffer != nullptr, "{0}: Unable to get buffer for chunk at index {1}", TraceId, chunkIndex);

    chunkBuffer->CopyFrom(offsetInChunk, buffer, offset, count);
}

Awaitable<ktl::StatusCode> MemoryLog::AppendAsync(
    /* [in] */ KBuffer const & Buffer,
    /* [in] */ std::int32_t OffsetIntoBuffer,
    /* [in] */ std::uint32_t Count,
    /* [in] */ CancellationToken const & cancellationToken)
{
    ASSERT_IFNOT(OffsetIntoBuffer >= 0, "OfsetIntoBuffer={0} > 0", OffsetIntoBuffer);
    std::uint32_t uOffsetIntoBuffer = static_cast<std::uint32_t>(OffsetIntoBuffer);

    std::uint64_t offsetOfTailChunkEnd = GetChunkEndOffset(tail_);

    std::uint32_t appendSize = std::min(static_cast<std::uint32_t>(offsetOfTailChunkEnd - tail_), Count);

    do
    {
        CopyFromBufferToTailChunk(Buffer, uOffsetIntoBuffer, appendSize);
        ktl::StatusCode status = UpdateTail(appendSize);
        CO_RETURN_ON_FAILURE(status);

        Count -= appendSize;
        uOffsetIntoBuffer += appendSize;
        appendSize = std::min(Count, ChunkSize);
    } while (Count > 0);

    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> MemoryLog::FlushWithMarkerAsync(/* [in] */ CancellationToken const &)
{
    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> MemoryLog::FlushAsync(/* [in] */ CancellationToken const &)
{
    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> MemoryLog::TruncateHead(/* [in] */ std::int64_t StreamOffset)
{
    std::uint64_t uStreamOffset = static_cast<std::uint64_t>(StreamOffset);

    if (uStreamOffset < head_ || uStreamOffset > tail_)
    {
        // TruncateHead is best effort - this could be a duplicate request
        co_return STATUS_SUCCESS;
    }

    std::uint32_t truncateStartChunkIndex = static_cast<std::uint32_t>(head_ / ChunkSize);
    std::uint32_t truncateEndChunkIndex = static_cast<std::uint32_t>(uStreamOffset / ChunkSize);

    ASSERT_IFNOT(truncateStartChunkIndex <= truncateEndChunkIndex, "{0}: Invalid StreamOffset during TruncateHead {1}. Head = {2}, Tail = {3}", TraceId, uStreamOffset, head_, tail_);
    head_ = uStreamOffset;

    if (truncateStartChunkIndex == truncateEndChunkIndex)
    {
        // nothing to clean up as there are no chunks before the current head chunk
        co_return STATUS_SUCCESS;
    }
    
    for (std::uint32_t chunkIndex = truncateStartChunkIndex; chunkIndex < truncateEndChunkIndex; chunkIndex++)
    {
        bool removed = chunksSPtr_->Remove(chunkIndex);
        ASSERT_IFNOT(removed, "{0}: Failed to remove chunk index = {1}", TraceId, chunkIndex);
    }

    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> MemoryLog::TruncateTail(/* [in] */ std::int64_t StreamOffset, /* [in] */ CancellationToken const &)
{
    std::uint64_t uStreamOffset = static_cast<std::uint64_t>(StreamOffset);

    if (uStreamOffset < head_ || uStreamOffset > tail_)
    {
        // TruncateTail is best effort - could be a duplicate request
        co_return STATUS_SUCCESS;
    }

    std::uint32_t truncateStartChunkIndex = static_cast<std::uint32_t>(tail_ / ChunkSize);
    std::uint32_t truncateEndChunkIndex = static_cast<std::uint32_t>(uStreamOffset / ChunkSize);

    ASSERT_IFNOT(truncateStartChunkIndex >= truncateEndChunkIndex, "{0}: Invalid StreamOffset during TruncateHead {1}. Head = {2}, Tail = {3}", TraceId, uStreamOffset, head_, tail_);
    tail_ = uStreamOffset;

    if (truncateStartChunkIndex == truncateEndChunkIndex)
    {
        // nothing to clean up as there are no chunks after the current tail chunk
        co_return STATUS_SUCCESS;
    }

    for (std::uint32_t chunkIndex = truncateStartChunkIndex; chunkIndex > truncateEndChunkIndex; chunkIndex--)
    {
        bool removed = chunksSPtr_->Remove(chunkIndex);
        ASSERT_IFNOT(removed, "{0}: Failed to remove chunk index = {1}", TraceId, chunkIndex);
    }

    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> MemoryLog::WaitCapacityNotificationAsync(/* [in] */ std::uint32_t PercentOfSpaceUsed, /* [in] */ CancellationToken const & cancellationToken)
{
    co_return STATUS_NOT_IMPLEMENTED;
}

Awaitable<ktl::StatusCode> MemoryLog::WaitBufferFullNotificationAsync(/* [in] */ CancellationToken const & cancellationToken)
{
    co_return STATUS_NOT_IMPLEMENTED;
}

Awaitable<ktl::StatusCode> MemoryLog::ConfigureWritesToOnlyDedicatedLogAsync(/* [in] */ CancellationToken const & cancellationToken)
{
    co_return STATUS_NOT_IMPLEMENTED;
}

Awaitable<ktl::StatusCode> MemoryLog::ConfigureWritesToSharedAndDedicatedLogAsync(/* [in] */ CancellationToken const & cancellationToken)
{
    co_return STATUS_NOT_IMPLEMENTED;
}

Awaitable<ktl::StatusCode> MemoryLog::QueryLogUsageAsync(/* [out] */ std::uint32_t& PercentUsage, /* [in] */ CancellationToken const & cancellationToken)
{
    co_return STATUS_NOT_IMPLEMENTED;
}

std::uint64_t MemoryLog::GetChunkEndOffset(std::uint64_t offset)
{
    std::uint64_t quotient = offset / ChunkSize;
    return (quotient + 1) * ChunkSize;
}



// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CheckpointTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::TStore;
using namespace Common;

MemoryBuffer::MemoryBuffer() : 
    isResizable_(true),
    bufferSPtr_(nullptr),
    binaryWriterSPtr_(nullptr),
    position_(0)
{
    ktl::StatusCode status = SharedBinaryWriter::Create(GetThisAllocator(), binaryWriterSPtr_);
    Diagnostics::Validate(status);
}

MemoryBuffer::MemoryBuffer(/* [in] */ std::uint32_t capacity) :
    isResizable_(false), 
    bufferSPtr_(nullptr), 
    binaryWriterSPtr_(nullptr), 
    position_(0)
{
    ktl::StatusCode status = KBuffer::Create(capacity, bufferSPtr_, GetThisAllocator());
    Diagnostics::Validate(status);
}

MemoryBuffer::MemoryBuffer(/* [in] */ KBuffer & buffer) :
    isResizable_(false), 
    bufferSPtr_(&buffer), 
    binaryWriterSPtr_(nullptr), 
    position_(0)
{
}

MemoryBuffer::~MemoryBuffer()
{
}

ktl::StatusCode MemoryBuffer::Create(/* [in] */ KAllocator & allocator, /* [out] */ SPtr & result)
{
    ktl::StatusCode status;

    SPtr output = _new(MEMORY_STREAM_TAG, allocator) MemoryBuffer();

    if (!output)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    status = output->Status();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    result = std::move(output);
    return STATUS_SUCCESS;
}

ktl::StatusCode MemoryBuffer::Create(/* [in] */ std::uint32_t capacity, /* [in] */ KAllocator & allocator, /* [out] */ SPtr & result)
{
    ktl::StatusCode status;

    SPtr output = _new(MEMORY_STREAM_TAG, allocator) MemoryBuffer(capacity);

    if (!output)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    status = output->Status();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    result = std::move(output);
    return STATUS_SUCCESS;
}

ktl::StatusCode MemoryBuffer::Create(/* [in] */ KBuffer & buffer, /* [in] */ KAllocator & allocator, /* [out] */ SPtr & result)
{
    ktl::StatusCode status;

    SPtr output = _new(MEMORY_STREAM_TAG, allocator) MemoryBuffer(buffer);

    if (!output)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    status = output->Status();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    result = std::move(output);
    return STATUS_SUCCESS;
}

ktl::Awaitable<ktl::StatusCode> MemoryBuffer::ReadAsync(
    /* [in] */ KBuffer& buffer,
    /* [out] */ std::uint32_t & bytesRead,
    /* [in] */ std::uint32_t offsetIntoBuffer,
    /* [in] */ std::uint32_t count)
{
    if (isResizable_)
    {
        // TODO: Implement if needed - Writing as necessary and then calling GetBuffer should cover a lot of cases
        co_return STATUS_NOT_IMPLEMENTED;
    }

    KBuffer::SPtr sourceBufferSPtr = bufferSPtr_;
    KBuffer::SPtr targetBufferSPtr = &buffer;

    if (position_ >= sourceBufferSPtr->QuerySize())
    {
        bytesRead = 0;
        co_return STATUS_SUCCESS;
    }

    if (count == 0)
    {
        count = targetBufferSPtr->QuerySize() - offsetIntoBuffer;
    }

    std::uint32_t bytesAbleToRead = sourceBufferSPtr->QuerySize() - position_;

    bytesRead = count < bytesAbleToRead ? count : bytesAbleToRead;

    unsigned char* dstBuffer = (unsigned char *)targetBufferSPtr->GetBuffer();
    unsigned char* srcBuffer = (unsigned char *)sourceBufferSPtr->GetBuffer();
    KMemCpySafe(&dstBuffer[offsetIntoBuffer], bytesRead, &srcBuffer[position_], bytesRead);

    position_ += bytesRead;

    co_return STATUS_SUCCESS;
}

ktl::Awaitable<ktl::StatusCode> MemoryBuffer::WriteAsync(
    /* [in] */ KBuffer const & buffer,
    /* [in] */ std::uint32_t offsetIntoBuffer,
    /* [in] */ std::uint32_t count)
{
    KBuffer::CSPtr sourceBufferCSPtr = &buffer;
    if (count == 0)
    {
        count = sourceBufferCSPtr->QuerySize() - offsetIntoBuffer;
    }

    if (offsetIntoBuffer + count > sourceBufferCSPtr->QuerySize())
    {
        co_return STATUS_BUFFER_TOO_SMALL;
    }

    if (isResizable_)
    {
        KBuffer::SPtr chunkSPtr;
        ktl::StatusCode status = KBuffer::CreateOrCopyFrom(chunkSPtr, *sourceBufferCSPtr, offsetIntoBuffer, count, GetThisAllocator());
        if (!ktl::status::succeeded(status))
        {
            co_return status;
        }
        binaryWriterSPtr_->Write(&*chunkSPtr, count);
        position_ = binaryWriterSPtr_->Position;
    }
    else
    {
        std::uint32_t capacity = bufferSPtr_->QuerySize();
        std::uint32_t endPosition = position_ + count;
        if (endPosition > capacity)
        {
            co_return STATUS_INSUFFICIENT_RESOURCES;
        }

        // Copy from buffer[offset:offset+count] to buffer_[position_:position_+count]
        unsigned char* dstBuffer = (unsigned char *)bufferSPtr_->GetBuffer();
        unsigned char* srcBuffer = (unsigned char *)sourceBufferCSPtr->GetBuffer();
        KMemCpySafe(&dstBuffer[position_], count, &srcBuffer[offsetIntoBuffer], count);

        position_ += count;
    }

    co_return STATUS_SUCCESS;
}

ktl::Awaitable<ktl::StatusCode> MemoryBuffer::WriteAsync(/* [in] */ unsigned char value)
{
    KBuffer::SPtr sourceBufferSPtr;
    ktl::StatusCode status = KBuffer::Create(sizeof(unsigned char), sourceBufferSPtr, GetThisAllocator());
    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    unsigned char* buffer = static_cast<unsigned char *>(sourceBufferSPtr->GetBuffer());
    *buffer = value;
    status = co_await WriteAsync(*sourceBufferSPtr, 0, sizeof(unsigned char));
    co_return status;
}

ktl::Awaitable<ktl::StatusCode> MemoryBuffer::WriteAsync(/* [in] */ std::uint32_t value)
{
    KBuffer::SPtr sourceBufferSPtr;
    ktl::StatusCode status = KBuffer::Create(sizeof(std::uint32_t), sourceBufferSPtr, GetThisAllocator());
    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    std::uint32_t* buffer = static_cast<std::uint32_t *>(sourceBufferSPtr->GetBuffer());
    *buffer = value;
    status = co_await WriteAsync(*sourceBufferSPtr, 0, sizeof(std::uint32_t));
    co_return status;
}

ktl::Awaitable<ktl::StatusCode> MemoryBuffer::FlushAsync()
{
    co_return STATUS_SUCCESS;
}

ktl::Awaitable<ktl::StatusCode> MemoryBuffer::CloseAsync()
{
    co_return STATUS_SUCCESS;
}

std::int64_t MemoryBuffer::GetPosition() const
{
    return position_;
}

void MemoryBuffer::SetPosition(/* [in] */ std::int64_t Position)
{
    position_ = static_cast<std::uint32_t>(Position);
    if (isResizable_)
    {
        binaryWriterSPtr_->Position = position_;
    }
}

std::int64_t MemoryBuffer::GetLength() const
{
    // Note: For a resizable stream, just returns the current position
    return isResizable_ ? binaryWriterSPtr_->Position : bufferSPtr_->QuerySize();
}


KBuffer::SPtr MemoryBuffer::GetBuffer()
{
    return isResizable_ ? binaryWriterSPtr_->GetBuffer(0) : bufferSPtr_;
}

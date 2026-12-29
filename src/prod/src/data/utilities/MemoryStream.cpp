// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "UtilityBase.h"
#include <kstream.h>
#include "MemoryStream.h"

import std;

using namespace Data::Utilities;

#define MEMORY_STREAM_TAG 'tsMM'

ktl::StatusCode MemoryStream::Create(
    KBuffer const& buffer,
    KAllocator& allocator,
    SPtr& result) noexcept
{
    result = _new(MEMORY_STREAM_TAG, allocator) MemoryStream(buffer);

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

ktl::Awaitable<ktl::StatusCode> MemoryStream::CloseAsync()
{
    co_await suspend_never();
    co_return STATUS_SUCCESS;
}

ktl::Awaitable<ktl::StatusCode> MemoryStream::ReadAsync(
    KBuffer& buffer,
    std::uint32_t& bytesRead,
    std::uint32_t offsetIntoBuffer,
    std::uint32_t count)
{
    KShared$ApiEntry();

    std::uint32_t currentPosition = static_cast<std::uint32_t>(position_);
    if (currentPosition + count > buffer_->QuerySize())
    {
        throw ktl::Exception(K_STATUS_OUT_OF_BOUNDS);
    }

    buffer.CopyFrom(offsetIntoBuffer, *buffer_, currentPosition, count);
    bytesRead = count;

    position_ += count;

    co_await suspend_never();
    co_return STATUS_SUCCESS;
}

ktl::Awaitable<ktl::StatusCode> MemoryStream::WriteAsync(
    KBuffer const& Buffer,
    std::uint32_t OffsetIntoBuffer,
    std::uint32_t Count)
{
    static_cast<void>(Buffer);
    static_cast<void>(OffsetIntoBuffer);
    static_cast<void>(Count);

    throw ktl::Exception(STATUS_NOT_IMPLEMENTED);
}

ktl::Awaitable<ktl::StatusCode> MemoryStream::FlushAsync()
{
    throw ktl::Exception(STATUS_NOT_IMPLEMENTED);
}

std::int64_t MemoryStream::GetPosition() const
{
    return position_;
}

void MemoryStream::SetPosition(
    std::int64_t Position)
{
    position_ = Position;
}

std::int64_t MemoryStream::GetLength() const
{
    return static_cast<std::int64_t>(buffer_->QuerySize());
}

MemoryStream::MemoryStream(KBuffer const& buffer) noexcept
    : KObject<MemoryStream>()
    , KShared<MemoryStream>()
    , buffer_(&buffer)
    , position_(0)
{
}

MemoryStream::~MemoryStream()
{
}

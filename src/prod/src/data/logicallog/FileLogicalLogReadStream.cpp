// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "FileLogicalLogReadStream.h"
#include "FileLogicalLog.h"
#include "Common/AssertWF.h"
#include "data/utilities/TraceUtilities.h"
#include <ktrace.h>

using namespace ktl;
using namespace Data::Log;
using namespace Data::Utilities;

//
// FileLogicalLogReadStream
//
FileLogicalLogReadStream::FileLogicalLogReadStream()
{
}

FileLogicalLogReadStream::~FileLogicalLogReadStream()
{
    CODING_ERROR_ASSERT(initialized_ == false);
}

void FileLogicalLogReadStream::Dispose()
{
    DisposeTask();
}

Task FileLogicalLogReadStream::DisposeTask()
{
    KCoShared$ApiEntry(); // explicitly keep this alive
    co_await CloseAsync();
}

ktl::StatusCode FileLogicalLogReadStream::Create(
    FileLogicalLogReadStream::SPtr& readStream,
    KBlockFile& logFile,
    FileLogicalLog& fileLogicalLog,
    ktl::io::KFileStream& underlyingStream,
    KAllocator& allocator,
    std::uint32_t allocationTag)
{
    ktl::StatusCode status;
    FileLogicalLogReadStream::SPtr context;

    context = _new(allocationTag, allocator) FileLogicalLogReadStream(logFile, fileLogicalLog, underlyingStream);
    if (! context)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory(0, status, nullptr, 0, 0);
        return status;      
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return status;
    }

    readStream = std::move(context);

    return STATUS_SUCCESS;
}

FAILABLE
FileLogicalLogReadStream::FileLogicalLogReadStream(
    KBlockFile& logFile,
    FileLogicalLog& fileLogicalLog,
    ktl::io::KFileStream& underlyingStream)
{
    ktl::StatusCode status;
    ReaderWriterAsyncLock::SPtr lock;
    
    status = ReaderWriterAsyncLock::Create(GetThisAllocator(), GetThisAllocationTag(), lock);
    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    apiLock_ = std::move(lock);

    logFile_ = &logFile;
    fileLogicalLog_ = &fileLogicalLog;
    underlyingStream_ = &underlyingStream;
    initialized_ = false;
}

ktl::StatusCode FileLogicalLogReadStream::InvalidateForWrite(
    std::int64_t StreamOffset,
    std::int64_t Length)
{
    CODING_ERROR_ASSERT(apiLock_->IsActiveWriter);

    ktl::StatusCode status;
    
    status = underlyingStream_->InvalidateForWrite(StreamOffset, Length);
    if (! ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "underlyingStream_->InvalidateForWrite", status);
        return status;
    }
    
    return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> FileLogicalLogReadStream::InvalidateForWriteAsync(
    std::int64_t StreamOffset,
    std::int64_t Length)
{
    bool acquired = co_await apiLock_->AcquireWriteLockAsync(defaultLockTimeoutMs_);

    CODING_ERROR_ASSERT(acquired);

    KFinally([&]
    {
        apiLock_->ReleaseWriteLock();
    });

    co_return InvalidateForWrite(StreamOffset, Length);
}

ktl::StatusCode FileLogicalLogReadStream::InvalidateForTruncate(std::int64_t StreamOffset)
{
    CODING_ERROR_ASSERT(apiLock_->IsActiveWriter);

    ktl::StatusCode status;

    status = underlyingStream_->InvalidateForTruncate(StreamOffset);
    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "underlyingStream_->InvalidateForWrite", status);
        return status;
    }

    return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> FileLogicalLogReadStream::InvalidateForTruncateAsync(std::int64_t StreamOffset)
{
    bool acquired = co_await apiLock_->AcquireWriteLockAsync(defaultLockTimeoutMs_);

    CODING_ERROR_ASSERT(acquired);

    KFinally([&]
    {
        apiLock_->ReleaseWriteLock();
    });

    co_return InvalidateForTruncate(StreamOffset);
}

ktl::Awaitable<ktl::StatusCode> FileLogicalLogReadStream::Initialize()
{
    ktl::StatusCode status;
    
    if (!initialized_)
    {
        status = co_await underlyingStream_->OpenAsync(*logFile_);
        if (! ktl::status::succeeded(status))
        {
            KDbgErrorWStatus(PtrToActivityId(this), "underlyingStream_->OpenAsync", status);
            co_return status;
        }     

        initialized_ = true;
    }
    
    co_return STATUS_SUCCESS;
}

//
// KStream interface
//
ktl::Awaitable<ktl::StatusCode> FileLogicalLogReadStream::CloseAsync()
{
    ktl::StatusCode status;

    bool acquired = co_await apiLock_->AcquireWriteLockAsync(defaultLockTimeoutMs_);

    CODING_ERROR_ASSERT(acquired);

    KFinally([&]
    {
        apiLock_->ReleaseWriteLock();
    });

    if (initialized_ == false)
    {
        co_return K_STATUS_API_CLOSED;
    }

    bool expected = false;
    if (closed_.compare_exchange_strong(expected, true))
    {
        fileLogicalLog_->RemoveReadStreamFromList(*this);
        fileLogicalLog_ = nullptr;

        status = co_await underlyingStream_->CloseAsync();
        if (!ktl::status::succeeded(status))
        {
            KDbgErrorWStatus(PtrToActivityId(this), "underlyingStream_->CloseAsync", status);
            co_return status;
        }

        initialized_ = false;
    }

    co_return STATUS_SUCCESS;
}

ktl::Awaitable<ktl::StatusCode> FileLogicalLogReadStream::ReadAsync(
    KBuffer& Buffer,
    std::uint32_t& BytesRead,
    std::uint32_t Offset,
    std::uint32_t Count
)
{
    bool acquired = co_await apiLock_->AcquireWriteLockAsync(defaultLockTimeoutMs_);

    CODING_ERROR_ASSERT(acquired);

    KFinally([&] {apiLock_->ReleaseWriteLock(); });

    ktl::StatusCode status;

    status = co_await Initialize();
    if (! ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "Initialize", status);
        co_return status;
    }
    
    status = co_await underlyingStream_->ReadAsync(Buffer, BytesRead, Offset, Count);
    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "underlyingStream_->ReadAsync", status);
        co_return status;
    }

    co_return STATUS_SUCCESS;
}

ktl::Awaitable<ktl::StatusCode> FileLogicalLogReadStream::WriteAsync(
    KBuffer const & Buffer,
    std::uint32_t Offset,
    std::uint32_t Count
)
{
    bool acquired = co_await apiLock_->AcquireWriteLockAsync(defaultLockTimeoutMs_);

    CODING_ERROR_ASSERT(acquired);

    KFinally([&] {apiLock_->ReleaseWriteLock(); });

    ktl::StatusCode status;

    status = co_await Initialize();
    if (! ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "Initialize", status);
        co_return status;
    }

    status = co_await underlyingStream_->WriteAsync(Buffer, Offset, Count);
    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "underlyingStream_->WriteAsync", status);
        co_return status;
    }

    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> FileLogicalLogReadStream::FlushAsync()
{
    bool acquired = co_await apiLock_->AcquireWriteLockAsync(defaultLockTimeoutMs_);

    CODING_ERROR_ASSERT(acquired);

    KFinally([&] {apiLock_->ReleaseWriteLock(); });

    ktl::StatusCode status;

    status = co_await Initialize();
    if (! ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "Initialize", status);
        co_return status;
    }

    status = co_await underlyingStream_->FlushAsync();
    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "underlyingStream_->FlushAsync", status);
        co_return status;
    }

    co_return status;
}

std::int64_t FileLogicalLogReadStream::GetLength() const
{
    return fileLogicalLog_->GetLength();
}

std::int64_t FileLogicalLogReadStream::GetPosition() const
{
    return underlyingStream_->GetPosition();
}

void FileLogicalLogReadStream::SetPosition(std::int64_t Position)
{
    // Must not be racing with anything.  Can't acquire the lock sync without deadlock.
    CODING_ERROR_ASSERT(!apiLock_->IsActiveWriter);

    underlyingStream_->SetPosition(Position);
}

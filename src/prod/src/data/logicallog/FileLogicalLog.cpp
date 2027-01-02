// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "FileLogicalLog.h"
#include "AllocationTags.h"
#include "Common/AssertWF.h"
#include "data/utilities/TraceUtilities.h"
import opensf.ktl.trace;

import std;

using namespace ktl;
using namespace ktl::io;
using namespace Data::Log;
using namespace Data::Utilities;

const std::uint32_t FileLogicalLog::readStreamListOffset_ = FIELD_OFFSET(FileLogicalLogReadStream, listEntry_);

#define VERIFY_SUCCESS_ASSERT(statusValue, msg) \
    if (!ktl::status::succeeded(statusValue)) \
    { \
        KDbgErrorWStatus(PtrToActivityId(this), msg, statusValue); \
        CODING_ERROR_ASSERT(false); \
    }

#define VERIFY_SUCCESS_RETURN(statusValue, msg) \
    if (!ktl::status::succeeded(statusValue)) \
    { \
        KDbgErrorWStatus(PtrToActivityId(this), msg, statusValue); \
        return statusValue; \
    }

#define VERIFY_SUCCESS_CORETURN(statusValue, msg) \
    if (!ktl::status::succeeded(statusValue)) \
    { \
        KDbgErrorWStatus(PtrToActivityId(this), msg, statusValue); \
        co_return statusValue; \
    }

FAILABLE
FileLogicalLog::FileLogicalLog() 
    : readStreamList_(readStreamListOffset_)
{
    ktl::StatusCode status;
    ReaderWriterAsyncLock::SPtr lock;

    status = ReaderWriterAsyncLock::Create(GetThisAllocator(), GetThisAllocationTag(), lock);
    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "ReaderWriterAsyncLock::Create", status);
        SetConstructorStatus(status);
        return;
    }

    writeStreamLock_ = std::move(lock);
}

FileLogicalLog::~FileLogicalLog()
{
}

ktl::StatusCode FileLogicalLog::Create(
    /* [in] */ KAllocator& allocator,
    /* [out] */ FileLogicalLog::SPtr& fileLogicalLog)
{
    ktl::StatusCode status;
    FileLogicalLog::SPtr context;

    context = _new(FILELOG_TAG, allocator) FileLogicalLog();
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

    fileLogicalLog = std::move(context);

    return STATUS_SUCCESS;
}

// assumption: only called once, does not guard against multiple calls
ktl::Awaitable<ktl::StatusCode> FileLogicalLog::OpenAsync(
    /* [in] */ KWString&  logFileName,
    /* [in] */ CancellationToken const & cancellationToken
    )
{
    ktl::StatusCode status;
    std::int64_t endOfFile = 0;

    status = co_await KBlockFile::CreateSparseFileAsync(logFileName,
                                          false,              // IsWriteThrough
                                          KBlockFile::eOpenAlways,
                                          logFile_,
                                          nullptr,
                                          GetThisAllocator(),
                                          GetThisAllocationTag());
    VERIFY_SUCCESS_CORETURN(status, "CreateSparseFileAsync");

    status = co_await logFile_->GetEndOfFileAsync(endOfFile);
    VERIFY_SUCCESS_CORETURN(status, "GetEndOfFileAsync");

    status = ktl::io::KFileStream::Create(writeStream_, GetThisAllocator(), GetThisAllocationTag());
    VERIFY_SUCCESS_CORETURN(status, "KFileStream::Create");

    status = co_await writeStream_->OpenAsync(*logFile_, cacheSize_, fileExtendSize_, nullptr, nullptr);
    VERIFY_SUCCESS_CORETURN(status, "writeStream_->OpenAsync");

    writeStream_->SetPosition(endOfFile);
    
    lastFlushStreamOffset_ = endOfFile;
    
    co_return STATUS_SUCCESS;
}

// write API, assumes write lock is held.  todo: will not be a write API after removing writestream invalidate
Awaitable<void> FileLogicalLog::InvalidateStreamsForWriteAsync(
    /* [in] */ std::int64_t StreamOffset,
    /* [in] */ std::int64_t Length
    )
{
    ktl::StatusCode status;
    FileLogicalLogReadStream* readStream;
    
    K_LOCK_BLOCK(readStreamListLock_)
    {
        readStream = readStreamList_.PeekHead();
        while (readStream)
        {
            KDbgPrintfInformational("%llu Invalidating read stream %llu StreamOffset: %llu Length: %llu", PtrToActivityId(this), PtrToActivityId(readStream), StreamOffset, Length);
            status = co_await readStream->InvalidateForWriteAsync(StreamOffset, Length);
            VERIFY_SUCCESS_ASSERT(status, "readStream->InvalidateForWriteAsync");
            readStream = readStreamList_.Successor(readStream);
        }
    }

    // todo: remove after we are confident that there is no bug
    CODING_ERROR_ASSERT(writeStreamLock_->IsActiveWriter == true); // assumption: write lock is held

    KDbgPrintfInformational("%llu Invalidating write stream.  StreamOffset: %llu, Length: %llu", PtrToActivityId(this), StreamOffset, Length);
    status = writeStream_->InvalidateForWrite(StreamOffset, Length);
    VERIFY_SUCCESS_ASSERT(status, "writeStream_->InvalidateForWrite");

    co_return;
}

Awaitable<void> FileLogicalLog::InvalidateStreamsForTruncateAsync(
    /* [in] */ std::int64_t StreamOffset
    )
{
    ktl::StatusCode status;
    FileLogicalLogReadStream* readStream;

    K_LOCK_BLOCK(readStreamListLock_)
    {
        readStream = readStreamList_.PeekHead();
        while (readStream)
        {
            KDbgPrintfInformational("%llu Invalidating read stream %llu for truncate.  StreamOffset: %llu", PtrToActivityId(this), PtrToActivityId(readStream), StreamOffset);
            status = co_await readStream->InvalidateForTruncateAsync(StreamOffset);
            VERIFY_SUCCESS_ASSERT(status, "readStream->InvalidateForTruncate");
            readStream = readStreamList_.Successor(readStream);
        }
    }

    CODING_ERROR_ASSERT(writeStreamLock_->IsActiveWriter == true); // assumption: write lock is held

    KDbgPrintfInformational("%llu Invalidating write stream for truncate.  StreamOffset: %llu", PtrToActivityId(this), StreamOffset);
    status = writeStream_->InvalidateForTruncate(StreamOffset);
    VERIFY_SUCCESS_ASSERT(status, "writeStream_->InvalidateForTruncate");

    co_return;
}

void FileLogicalLog::AddReadStreamToList(
    /* [in] */ FileLogicalLogReadStream& ReadStream
    )
{
    FileLogicalLogReadStream::SPtr readStreamSPtr = &ReadStream;

    //
    // Take ref count to account for the read stream being added to the
    // list. The ref count is release when it is removed from the list.
    //
    readStreamSPtr->AddRef();
    K_LOCK_BLOCK(readStreamListLock_)
    {
        readStreamList_.AppendTail(&ReadStream);
    }
}

void FileLogicalLog::RemoveReadStreamFromList(
    /* [in] */ FileLogicalLogReadStream& ReadStream
    )
{
    FileLogicalLogReadStream::SPtr readStreamSPtr = &ReadStream;
    
    K_LOCK_BLOCK(readStreamListLock_)
    {
        readStreamList_.Remove(&ReadStream);
    }

    //
    // Release the ref count taken when the read stream was added to
    // the list.
    //
    readStreamSPtr->Release();
}

//
// ILogicalLog Interface
//
// write API, takes write lock (and closes it)
ktl::Awaitable<ktl::StatusCode> FileLogicalLog::CloseAsync(
    /* [in] */ CancellationToken const & cancellationToken
)
{
    ktl::StatusCode status;

    bool acquired = co_await writeStreamLock_->AcquireWriteLockAsync(defaultLockTimeoutMs_);
    CODING_ERROR_ASSERT(acquired);

    KFinally([&] 
    {
        writeStreamLock_->Close();
        writeStreamLock_->ReleaseWriteLock(); 
    });

    status = co_await InternalFlushWithMarkerAsync();
    VERIFY_SUCCESS_CORETURN(status, "InternalFlushWithMarkerAsync");

    FileLogicalLogReadStream* readStream = nullptr;
    do
    {
        
        K_LOCK_BLOCK(readStreamListLock_)
        {
            readStream = readStreamList_.RemoveHead();
        }

        if (readStream)
        {         
            status = co_await readStream->CloseAsync();
            VERIFY_SUCCESS_CORETURN(status, "readStream->CloseAsync()");
        }
    } while (readStream);

    status = co_await writeStream_->CloseAsync();
    VERIFY_SUCCESS_CORETURN(status, "writeStream->CloseAsync()");
    
    writeStream_ = nullptr;

    logFile_->Close();
    logFile_ = nullptr;
    
    co_return STATUS_SUCCESS;
}

// write API, takes write lock (and closes it)
Task FileLogicalLog::AbortTask()
{
    KCoShared$ApiEntry(); // explicitly keep this alive

    ktl::StatusCode status;

    bool acquired = co_await writeStreamLock_->AcquireWriteLockAsync(defaultLockTimeoutMs_);
    CODING_ERROR_ASSERT(acquired);

    KFinally([&]
    {
        writeStreamLock_->Close();
        writeStreamLock_->ReleaseWriteLock();
    });

    status = co_await InternalFlushWithMarkerAsync();
    if (! ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "AbortTask_InternalFlushWithMarkerAsync", status);
    }

    FileLogicalLogReadStream* readStream = nullptr;
    do
    {
        
        K_LOCK_BLOCK(readStreamListLock_)
        {
            readStream = readStreamList_.RemoveHead();
        }

        if (readStream)
        {
            //
            // Release reference taken when added to list
            //
            KFinally([&] { readStream->Release(); });
            
            status = co_await readStream->CloseAsync();
            if (! ktl::status::succeeded(status))
            {
                KDbgErrorWStatus(PtrToActivityId(this), "readStream->CloseAsync", status);
            }
        }
    } while (readStream);

    status = co_await writeStream_->CloseAsync();

    if (! ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "writeStream->CloseAsync", status);
    }
    
    writeStream_ = nullptr;

    logFile_->Close();
    logFile_ = nullptr;
}

void FileLogicalLog::Abort()
{
    AbortTask();      // CONSIDER: Make Abort() a Task 
}

void FileLogicalLog::Dispose()
{
    Abort();
}

bool FileLogicalLog::GetIsFunctional()
{
    return(true);
}

std::int64_t FileLogicalLog::GetLength() const
{
    //
    // Since the logical log is append only, the length of the log is
    // the same as the next write position
    //
    return(writeStream_->GetPosition());    
}

std::int64_t FileLogicalLog::GetWritePosition() const
{
    return(writeStream_->GetPosition());
}

std::int64_t FileLogicalLog::GetReadPosition() const
{
    // Not Implemented
    return 0;
}

std::int64_t FileLogicalLog::GetHeadTruncationPosition() const
{
    // Not Implemented
    return -1;
}

std::int64_t FileLogicalLog::GetMaximumBlockSize() const
{
    // Not Implemented
    return -1;
}

std::uint32_t FileLogicalLog::GetMetadataBlockHeaderSize() const
{
    // Not Implemented
    return static_cast<std::uint32_t>(-1);
}

std::uint64_t FileLogicalLog::GetSize() const
{
    std::int64_t length = GetLength();
    KInvariant(length >= 0);
    return static_cast<std::uint64_t>(length);
}

std::uint64_t FileLogicalLog::GetSpaceRemaining() const
{
    return std::numeric_limits<std::uint64_t>::max() - GetSize();
}

ktl::StatusCode FileLogicalLog::CreateReadStream(
    /* [out] */ ILogicalLogReadStream::SPtr& Stream,
    /* [in] */ std::int32_t
    )
{
    ktl::StatusCode status;
    ktl::io::KFileStream::SPtr fileStream;
    FileLogicalLogReadStream::SPtr readStream;

    status = ktl::io::KFileStream::Create(fileStream,
                                          GetThisAllocator(),
                                          GetThisAllocationTag());
    VERIFY_SUCCESS_RETURN(status, "KFileStream::Create");

    status = FileLogicalLogReadStream::Create(readStream,
                                              *logFile_,
                                              *this,
                                              *fileStream,
                                              GetThisAllocator(),
                                              GetThisAllocationTag());
    VERIFY_SUCCESS_RETURN(status, "FileLogicalLogReadStream::Create");

    AddReadStreamToList(*readStream);

    Stream = readStream.RawPtr();

    return STATUS_SUCCESS;
}

void FileLogicalLog::SetSequentialAccessReadSize(
    /* [in] */ ILogicalLogReadStream&,
    /* [in] */ std::int32_t
    )
{
    // Not Implemented
}

ktl::Awaitable<ktl::StatusCode> FileLogicalLog::ReadAsync(
    /* [out] */ std::int32_t&,
    /* [in] */ KBuffer&,
    /* [in] */ std::uint32_t,
    /* [in] */ std::uint32_t,
    /* [in] */ std::uint32_t,
    /* [in] */ CancellationToken const &
    )
{
    // Not Implemented
    co_return STATUS_UNSUCCESSFUL;
}

ktl::StatusCode FileLogicalLog::SeekForRead(
    /* [in] */ std::int64_t,
    /* [in] */ Common::SeekOrigin::Enum
    )
{
    // Not Implemented
    return STATUS_UNSUCCESSFUL;
}

// write API, takes write lock
ktl::Awaitable<ktl::StatusCode> FileLogicalLog::AppendAsync(
    /* [in] */ KBuffer const & Buffer,
    /* [in] */ std::int32_t OffsetIntoBuffer,
    /* [in] */ std::uint32_t Count,
    /* [in] */ CancellationToken const &
    )
{
    if (OffsetIntoBuffer < 0)
    {
        co_return STATUS_INVALID_PARAMETER_2;
    }
    
    ktl::StatusCode status;

    bool acquired = co_await writeStreamLock_->AcquireWriteLockAsync(defaultLockTimeoutMs_);
    CODING_ERROR_ASSERT(acquired);

    KFinally([&] {writeStreamLock_->ReleaseWriteLock(); });

    status = co_await writeStream_->WriteAsync(Buffer, OffsetIntoBuffer, Count);
    VERIFY_SUCCESS_CORETURN(status, "writeStream_->WriteAsync");

    co_return STATUS_SUCCESS;
}

// write API, takes write lock
ktl::Awaitable<ktl::StatusCode> FileLogicalLog::FlushAsync(
    /* [in] */ CancellationToken const &
    )
{
    ktl::StatusCode status;

    bool acquired = co_await writeStreamLock_->AcquireWriteLockAsync(defaultLockTimeoutMs_);
    CODING_ERROR_ASSERT(acquired);

    KFinally([&] {writeStreamLock_->ReleaseWriteLock(); });

    status = co_await InternalFlushWithMarkerAsync();
    VERIFY_SUCCESS_CORETURN(status, "FlushAsync_InternalFlushWithMarkerAsync");

    co_return STATUS_SUCCESS;
}

// write API, takes write lock
ktl::Awaitable<ktl::StatusCode> FileLogicalLog::FlushWithMarkerAsync(
    /* [in] */ CancellationToken const &
    )
{
    ktl::StatusCode status;

    bool acquired = co_await writeStreamLock_->AcquireWriteLockAsync(defaultLockTimeoutMs_);
    CODING_ERROR_ASSERT(acquired);

    KFinally([&] {writeStreamLock_->ReleaseWriteLock(); });

    status = co_await InternalFlushWithMarkerAsync();
    VERIFY_SUCCESS_CORETURN(status, "FlushWithMarkerAsync_InternalFlushWithMarkerAsync");
    
    co_return STATUS_SUCCESS;
}

// write API, assumes write lock is held
ktl::Awaitable<ktl::StatusCode> FileLogicalLog::InternalFlushWithMarkerAsync()
{
    ktl::StatusCode status;

    CODING_ERROR_ASSERT(writeStreamLock_->IsActiveWriter == true); // assumption: write lock is held

    // Flush the write stream
    {
        status = co_await writeStream_->FlushAsync();
        if (status == STATUS_INVALID_STATE_TRANSITION)
        {
            // write buffer is invalid, nothing to flush
            // todo: remove after ingesting new kfilestream version, which returns success for this case since it's a no-op
            co_return STATUS_SUCCESS;
        }
        VERIFY_SUCCESS_CORETURN(status, "writeStream_->FlushAsync");
    }

    //
    // Need to invalidate the read streams
    //
    std::int64_t newFlushStreamOffset = writeStream_->GetPosition();
    std::int64_t flushLength = newFlushStreamOffset - lastFlushStreamOffset_;

    if (flushLength != 0)
    {
        co_await InvalidateStreamsForWriteAsync(lastFlushStreamOffset_, flushLength);
    }
    lastFlushStreamOffset_ = newFlushStreamOffset;

    co_return STATUS_SUCCESS;
}

// write API, takes write lock
ktl::Awaitable<ktl::StatusCode> FileLogicalLog::TruncateHead(
    /* [in] */ std::int64_t StreamOffset
    )
{
    ktl::StatusCode status;

    bool acquired = co_await writeStreamLock_->AcquireWriteLockAsync(defaultLockTimeoutMs_);
    CODING_ERROR_ASSERT(acquired);

    KFinally([&] {writeStreamLock_->ReleaseWriteLock(); });

    KDbgPrintfInformational("%llu Flushing as a part of TruncateHead.  StreamOffset: %llu", PtrToActivityId(this), StreamOffset);
    status = co_await InternalFlushWithMarkerAsync();
    VERIFY_SUCCESS_CORETURN(status, "TruncateHead_InternalFlushWithMarkerAsync");
    
    KDbgPrintfInformational("%llu Trimming the file.", PtrToActivityId(this));
    status = co_await logFile_->TrimAsync(0, StreamOffset);
    VERIFY_SUCCESS_CORETURN(status, "TrimAsync");

    co_await InvalidateStreamsForWriteAsync(0, StreamOffset);
    
    co_return status;
}

// write API, takes write lock
ktl::Awaitable<ktl::StatusCode> FileLogicalLog::TruncateTail(
    /* [in] */ std::int64_t StreamOffset,
    /* [in] */ CancellationToken const &
    )
{
    
    ktl::StatusCode status;

    bool acquired = co_await writeStreamLock_->AcquireWriteLockAsync(defaultLockTimeoutMs_);
    CODING_ERROR_ASSERT(acquired);

    KFinally([&] {writeStreamLock_->ReleaseWriteLock(); });

    status = co_await InternalFlushWithMarkerAsync();
    VERIFY_SUCCESS_CORETURN(status, "TruncateTail_InternalFlushWithMarkerAsync");

    std::int64_t eofRoundedToBlock;
    if (StreamOffset % KBlockFile::BlockSize == 0)
    {
        eofRoundedToBlock = StreamOffset;
    }
    else
    {
        eofRoundedToBlock = StreamOffset + (KBlockFile::BlockSize - StreamOffset % KBlockFile::BlockSize);
    }

    status = co_await logFile_->SetFileSizeAsync(eofRoundedToBlock);
    VERIFY_SUCCESS_CORETURN(status, "SetFileSizeAsync");

    status = co_await logFile_->SetEndOfFileAsync(StreamOffset);
    VERIFY_SUCCESS_CORETURN(status, "SetEndOfFileAsync");

    co_await InvalidateStreamsForTruncateAsync(StreamOffset);

    if (StreamOffset < lastFlushStreamOffset_)
    {
        lastFlushStreamOffset_ = StreamOffset;
    }

    writeStream_->SetPosition(StreamOffset);
    
    co_return STATUS_SUCCESS;
}

ktl::Awaitable<ktl::StatusCode> FileLogicalLog::WaitCapacityNotificationAsync(
    /* [in] */ std::uint32_t PercentOfSpaceUsed,
    /* [in] */ CancellationToken const &
    )
{
    // Not Implemented
    co_return STATUS_NOT_IMPLEMENTED;
}

ktl::Awaitable<ktl::StatusCode> FileLogicalLog::WaitBufferFullNotificationAsync(
    /* [in] */ CancellationToken const &
    )
{
    // Not Implemented - CONSIDER: removing this 
    co_return STATUS_NOT_IMPLEMENTED;
}

ktl::Awaitable<ktl::StatusCode> FileLogicalLog::ConfigureWritesToOnlyDedicatedLogAsync(
    /* [in] */ CancellationToken const &
    )
{ 
    // Not Implemented
    co_return STATUS_NOT_IMPLEMENTED;
}

ktl::Awaitable<ktl::StatusCode> FileLogicalLog::ConfigureWritesToSharedAndDedicatedLogAsync(
    /* [in] */ CancellationToken const &
    )
{
    // Not Implemented
    co_return STATUS_NOT_IMPLEMENTED;
}

ktl::Awaitable<ktl::StatusCode> FileLogicalLog::QueryLogUsageAsync(
    /* [out] */ std::uint32_t& PercentUsage, /* [in] */ CancellationToken const &
    )
{
    // Not Implemented
    co_return STATUS_NOT_IMPLEMENTED;
}

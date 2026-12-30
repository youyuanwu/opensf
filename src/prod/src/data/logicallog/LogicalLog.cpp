// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "PhysicalLogTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace ktl::io;
using namespace ktl::kservice;
using namespace Data;
using namespace Data::Log;

Common::StringLiteral const TraceComponent("LogicalLog");

ktl::StatusCode
LogicalLog::Create(
    /* [in] */ std::uint32_t allocationTag,
    /* [in] */ KAllocator& allocator,
    /* [in] */ PhysicalLog& owner,
    /* [in] */ LogManager& manager,
    /* [in] */ std::int64_t owningHandleId,
    /* [in] */ KGuid const & id,
    /* [in] */ KtlLogStream& underlyingStream,
    /* [in] */ Data::Utilities::PartitionedReplicaId const & prId,
    /* [out] */ LogicalLog::SPtr& logicalLog)
{
    ktl::StatusCode status;

    logicalLog = _new(allocationTag, allocator) LogicalLog(
        owner,
        manager,
        owningHandleId,
        id,
        underlyingStream,
        prId);

    if (!logicalLog)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory(0, status, nullptr, 0, 0);

        WriteError(
            TraceComponent,
            "{0} - Create - Failed to allocate LogicalLog",
            prId.TraceId);

        return status;
    }

    status = logicalLog->Status();
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - Create - LogicalLog constructed with error status. Status: {1}",
            prId.TraceId,
            status);

        return std::move(logicalLog)->Status();
    }

    return STATUS_SUCCESS;
}

FAILABLE
LogicalLog::LogicalLog(
    /* [in] */ PhysicalLog& owner,
    /* [in] */ LogManager& manager,
    /* [in] */ std::int64_t owningHandleId,
    /* [in] */ KGuid const & id,
    /* [in] */ KtlLogStream& underlyingStream,
    /* [in] */ Data::Utilities::PartitionedReplicaId const & prId)
    : KAsyncServiceBase()
    , KWeakRefType<LogicalLog>()
    , PartitionedReplicaTraceComponent(prId)
    , ownerId_(owner.Id)
    , manager_(&manager)
    , id_(id)
    , owningHandleId_(owningHandleId)
    , underlyingStream_(&underlyingStream)
    , nextWritePosition_(0)
    , nextOperationNumber_(0)
    , maxBlockSize_(0)
    , headTruncationPoint_(-1)
    , writeBuffer_(nullptr)
    , blockMetadataSize_(underlyingStream.QueryReservedMetadataSize())
    , readContext_()
    , randomGenerator_()
    , openReason_(OpenReason::Invalid)
    , logSize_(0)
    , logSpaceRemaining_(0)
{
    recordOverhead_ = sizeof(KLogicalLogInformation::MetadataBlockHeader) 
        + sizeof(KLogicalLogInformation::StreamBlockHeader)
        + blockMetadataSize_;
}

LogicalLog::~LogicalLog() {}

Awaitable<ktl::StatusCode>
LogicalLog::OpenForCreate(/* [in] */ CancellationToken const &)
{
    co_return co_await OpenAsync(OpenReason::Create);
}

Awaitable<ktl::StatusCode>
LogicalLog::OpenForRecover(/* [in] */ CancellationToken const &)
{
    co_return co_await OpenAsync(OpenReason::Recover);
}

ktl::Awaitable<ktl::StatusCode>
LogicalLog::OpenAsync(/* [in] */ OpenReason openReason)
{
    openReason_ = openReason;

    ktl::StatusCode status;

    OpenAwaiter::SPtr awaiter;
    status = OpenAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this,
        awaiter,
        nullptr,
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - OpenAsync - Failed to create OpenAwaiter. Status {1}",
            TraceId,
            status);

        co_return status;
    }

    status = co_await *awaiter;
    co_return status;
}

void LogicalLog::OnServiceOpen()
{
    SetDeferredCloseBehavior();
    OpenTask();
}

Task LogicalLog::OpenTask()
{
    KCoShared$ApiEntry(); // explicitly keep this alive
    ktl::StatusCode status;

    if (openReason_ == OpenReason::Create)
    {
        status = co_await OnCreateAsync(CancellationToken::None);
    }
    else if (openReason_ == OpenReason::Recover)
    {
        status = co_await OnRecoverAsync(CancellationToken::None);
    }
    else
    {
        status = STATUS_INTERNAL_ERROR;
    }

    if (!ktl::status::succeeded(status))
    {
        CompleteOpen(status);
        co_return;
    }

    status = co_await QueryLogSizeAndSpaceRemainingInternalAsync(
        CancellationToken::None,
        logSize_,
        logSpaceRemaining_);

    CompleteOpen(status);
    co_return;
}

Awaitable<ktl::StatusCode>
LogicalLog::QueryLogStreamRecoveryInfo(
    /* [in] */ CancellationToken const & cancellationToken,
    /* [out] */ KLogicalLogInformation::LogicalLogTailAsnAndHighestOperation& recoveryInfo)
{
    ktl::StatusCode status;

    KtlLogStream::AsyncIoctlContext::SPtr context;
    status = underlyingStream_->CreateAsyncIoctlContext(context);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - QueryLogStreamRecoveryInfo - Failed to allocate Ioctl context. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    std::uint32_t result;
    KBuffer::SPtr outBuf;
    status = co_await context->IoctlAsync(
        KLogicalLogInformation::QueryLogicalLogTailAsnAndHighestOperationControl,
        nullptr,
        result,
        outBuf,
        nullptr);
    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            TraceComponent,
            "{0} - QueryLogStreamRecoveryInfo - Unexpected Ioctl failure. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    KAssert(outBuf != nullptr);
    KInvariant(outBuf->QuerySize() == sizeof(KLogicalLogInformation::LogicalLogTailAsnAndHighestOperation));

    recoveryInfo = *static_cast<KLogicalLogInformation::LogicalLogTailAsnAndHighestOperation*>(outBuf->GetBuffer());
    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode>
LogicalLog::QueryLogStreamReadInformation(
    /* [in] */ CancellationToken const & cancellationToken,
    /* [out] */ KLogicalLogInformation::LogicalLogReadInformation& readInformation)
{
    ktl::StatusCode status;

    KtlLogStream::AsyncIoctlContext::SPtr context;
    status = underlyingStream_->CreateAsyncIoctlContext(context);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - QueryLogStreamReadInformation - Failed to allocate Ioctl context. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    std::uint32_t result;
    KBuffer::SPtr outBuf;
    status = co_await context->IoctlAsync(
        KLogicalLogInformation::QueryLogicalLogReadInformation,
        nullptr,
        result,
        outBuf,
        nullptr);
    if (!ktl::status::succeeded(status))
    {
        WriteInfo(
            TraceComponent,
            "{0} - QueryLogStreamReadInformation - Ioctl failure: assuming driver is older and doesn't support this ioctl, using default. Status: {1}",
            TraceId,
            status);

        //
        // It is likely that the driver is older and doesn't support
        // this IOCTL. In this case default to 1MB
        //
        readInformation.MaximumReadRecordSize = 1024 * 1024;
        co_return STATUS_SUCCESS;
    }

    KAssert(outBuf != nullptr);
    KInvariant(outBuf->QuerySize() == sizeof(KLogicalLogInformation::LogicalLogReadInformation));

    readInformation = *static_cast<KLogicalLogInformation::LogicalLogReadInformation*>(outBuf->GetBuffer());
    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode>
LogicalLog::QueryDriverBuildInformation(
    /* [in] */ CancellationToken const & cancellationToken,
    /* [out] */ KLogicalLogInformation::CurrentBuildInformation& buildInformation)
{
    ktl::StatusCode status;

    KtlLogStream::AsyncIoctlContext::SPtr context;
    status = underlyingStream_->CreateAsyncIoctlContext(context);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - QueryDriverBuildInformation - Failed to allocate Ioctl context. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    std::uint32_t result;
    KBuffer::SPtr outBuf;
    status = co_await context->IoctlAsync(
        KLogicalLogInformation::QueryCurrentBuildInformation,
        nullptr,
        result,
        outBuf,
        nullptr);
    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            TraceComponent,
            "{0} - QueryDriverBuildInformation - Unexpected Ioctl failure.  Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    KAssert(outBuf != nullptr);
    KInvariant(outBuf->QuerySize() == sizeof(KLogicalLogInformation::CurrentBuildInformation));

    buildInformation = *static_cast<KLogicalLogInformation::CurrentBuildInformation*>(outBuf->GetBuffer());
    co_return STATUS_SUCCESS;
}


// lifted from KPhysicallog com interop
//
// Interface version 1 adds MultiRecordRead apis
//
const std::uint16_t InterfaceVersion = 1;

// lifted from KPhysicallog com interop
void
LogicalLog::QueryUserBuildInformation(
    /* [out] */ std::uint32_t& buildNumber,
    /* [out] */ bool& isFreeBuild)
{
    buildNumber = (InterfaceVersion << 16) + KLogicalLogInformation::CurrentBuildInformation::ProductBuild;
#if DBG
    isFreeBuild = false;
#else
    isFreeBuild = true;
#endif
}

Awaitable<ktl::StatusCode>
LogicalLog::VerifyUserAndDriverBuildMatch()
{
    ktl::StatusCode status;
    KLogicalLogInformation::CurrentBuildInformation driverBuildInfo;
    std::uint32_t userBuildNumber;
    std::uint32_t driverBuildNumber;
    bool userIsFreeBuild;

    status = co_await QueryDriverBuildInformation(CancellationToken::None, driverBuildInfo);
    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            TraceComponent,
            "{0} - VerifyUserAndDriverBuildMatch - Unexpected QueryDriverBuildInformation failure. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    driverBuildNumber = driverBuildInfo.BuildNumber;
    bool const driverIsFreeBuild = driverBuildInfo.IsFreeBuild != 0;

    QueryUserBuildInformation(userBuildNumber, userIsFreeBuild);

    //
    // Separate user build number into high 16 bits and low 16 bits.  High 16 bits is the interface version
    // between managed and native code. Low 16 bits is the build number from the build
    //

    interfaceVersion_ = (std::uint16_t)(userBuildNumber >> 16);
    userBuildNumber = userBuildNumber & 0x0000ffff;

    //
    // Build number cannot be checked in production as the WHQL signed ktllogger driver is 
    // always from an earlier build
    //

    WriteInfo(
        TraceComponent,
        "{0} - VerifyUserAndDriverBuildMatch - User/Driver build number mismatch. User: {1} {2}, Driver {3} {4}",
        TraceId,
        userBuildNumber,
        (userIsFreeBuild == 0) ? "CHK" : "FRE",
        driverBuildNumber,
        (driverIsFreeBuild == 0) ? "CHK" : "FRE");

    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode>
LogicalLog::OnCreateAsync(/* [in] */ CancellationToken const & cancellationToken)
{
    ktl::StatusCode status = STATUS_SUCCESS;

    status = co_await VerifyUserAndDriverBuildMatch();
    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            TraceComponent,
            "{0} - OnCreateAsync - Unexpected VerifyUserAndDriverBuildMatch failure. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    KLogicalLogInformation::LogicalLogTailAsnAndHighestOperation currentState;
    status = co_await QueryLogStreamRecoveryInfo(cancellationToken, currentState);
    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            TraceComponent,
            "{0} - OnCreateAsync - Unexpected QueryLogStreamRecoveryInfo failure. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    KLogicalLogInformation::LogicalLogReadInformation readInfo;
    status = co_await QueryLogStreamReadInformation(cancellationToken, readInfo);
    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            TraceComponent,
            "{0} - OnCreateAsync - Unexpected QueryLogStreamReadInformation failure. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    maximumReadRecordSize_ = readInfo.MaximumReadRecordSize;

    maxBlockSize_ = currentState.MaximumBlockSize;
    nextOperationNumber_ = 1;
    nextWritePosition_ = 0;
    headTruncationPoint_ = -1;

    if (writeBuffer_ != nullptr)
    {
        writeBuffer_->Dispose();
        writeBuffer_ = nullptr;
    }

    status = LogicalLogBuffer::CreateWriteBuffer(
        GetThisAllocationTag(),
        GetThisAllocator(),
        blockMetadataSize_,
        maxBlockSize_,
        nextWritePosition_,
        nextOperationNumber_,
        id_,
        *PartitionedReplicaIdentifier,
        writeBuffer_);

    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - OnCreateAsync - Failed to create write buffer. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode>
LogicalLog::OnRecoverAsync(/* [in] */ CancellationToken const & cancellationToken)
{
    ktl::StatusCode status = STATUS_SUCCESS;

    status = co_await VerifyUserAndDriverBuildMatch();
    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            TraceComponent,
            "{0} - OnRecoverAsync - Unexpected VerifyUserAndDriverBuildMatch failure. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    nextWritePosition_ = -1;
    nextOperationNumber_ = -1;
    headTruncationPoint_ = -1;

    KLogicalLogInformation::LogicalLogTailAsnAndHighestOperation currentState;
    status = co_await QueryLogStreamRecoveryInfo(cancellationToken, currentState);
    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            TraceComponent,
            "{0} - OnRecoverAsync - Unexpected QueryLogStreamRecoveryInfo failure. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    KLogicalLogInformation::LogicalLogReadInformation readInfo;
    status = co_await QueryLogStreamReadInformation(cancellationToken, readInfo);
    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            TraceComponent,
            "{0} - OnRecoverAsync - Unexpected QueryLogStreamReadInformation failure. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    maximumReadRecordSize_ = readInfo.MaximumReadRecordSize;

    if (currentState.HighestOperationCount == 0)
    {
        // Special case of a recovered empty log
        KInvariant(currentState.TailAsn == 1);

        currentState.RecoveredLogicalLogHeader.HeadTruncationPoint = static_cast<std::uint64_t>(-1);
    }

    // todo?: safe casts?
    nextOperationNumber_ = static_cast<std::int64_t>(currentState.HighestOperationCount) + 1;
    nextWritePosition_ = static_cast<std::int64_t>(currentState.TailAsn - 1);
    maxBlockSize_ = currentState.MaximumBlockSize;
    headTruncationPoint_ = currentState.RecoveredLogicalLogHeader.HeadTruncationPoint;

    if (writeBuffer_ != nullptr)
    {
        writeBuffer_->Dispose();
        writeBuffer_ = nullptr;
    }

    status = LogicalLogBuffer::CreateWriteBuffer(
        GetThisAllocationTag(),
        GetThisAllocator(),
        blockMetadataSize_,
        maxBlockSize_,
        nextWritePosition_,
        nextOperationNumber_,
        id_,
        *PartitionedReplicaIdentifier,
        writeBuffer_);

    co_return STATUS_SUCCESS;
}

ktl::StatusCode
LogicalLog::CreateAndAddLogicalLogStream(
    /* [in] */ std::int32_t sequentialAccessReadSize,
    /* [out] */ LogicalLogStream::SPtr& stream)
{
    ktl::StatusCode status = STATUS_SUCCESS;

    stream = nullptr;

    K_LOCK_BLOCK(streamsLock_)
    {
        std::uint32_t length = static_cast<std::uint32_t>(streams_.size());
        for (std::uint32_t i = 0; i < length; i++)
        {
            if (streams_[i] == nullptr)
            {
                status = LogicalLogStream::Create(
                    GetThisAllocationTag(),
                    GetThisAllocator(),
                    *this,
                    interfaceVersion_,
                    sequentialAccessReadSize,
                    i,
                    *PartitionedReplicaIdentifier,
                    stream);
                if (!ktl::status::succeeded(status))
                {
                    WriteError(
                        TraceComponent,
                        "{0} - CreateAndAddLogicalLogStream - Failed to create LogicalLogStream (insert). Status: {1}, InterfaceVersion: {2}, SequentialAccessReadSize: {3}, index: {4}",
                        TraceId,
                        status,
                        interfaceVersion_,
                        sequentialAccessReadSize,
                        i);

                    KAssert(stream == nullptr);
                    break;
                }

                streams_[i] = stream->GetWeakRef();
                stream->addedToStreamArray_ = true;

                break; // break out of for loop
            }
        }

        // Tried to create/add in an open slot, but failed
        if (!ktl::status::succeeded(status))
        {
            KAssert(stream == nullptr);
            break; // break out of lock block
        }

        // Successfully created/added in an open slot
        if (stream != nullptr)
        {
            KAssert(stream->addedToStreamArray_ == true);
            break; // break out of lock block
        }

        // no open slots in the array, so append
        status = LogicalLogStream::Create(
            GetThisAllocationTag(),
            GetThisAllocator(),
            *this,
            interfaceVersion_,
            sequentialAccessReadSize,
            length,
            *PartitionedReplicaIdentifier,
            stream);
        if (!ktl::status::succeeded(status))
        {
            WriteError(
                TraceComponent,
                "{0} - CreateAndAddLogicalLogStream - Failed to create LogicalLogStream (append). Status: {1}, InterfaceVersion: {2}, SequentialAccessReadSize: {3}, index: {4}",
                TraceId,
                status,
                interfaceVersion_,
                sequentialAccessReadSize,
                length);

            KAssert(stream == nullptr);
            break; // break out of lock block
        }

        try { streams_.push_back(stream->GetWeakRef()); }
        catch (std::bad_alloc const&)
        {
            status = STATUS_INSUFFICIENT_RESOURCES;
            WriteError(
                TraceComponent,
                "{0} - CreateAndAddLogicalLogStream - Failed to append LogicalLogStream. Status: {1}",
                TraceId,
                status);

            stream = nullptr;
            break; // break out of lock block
        }
        stream->addedToStreamArray_ = true;
    }

    if (!ktl::status::succeeded(status))
    {
        KAssert(stream == nullptr);
        return status;
    }

    KAssert(stream != nullptr);
    KAssert(stream->addedToStreamArray_ == true);
    return STATUS_SUCCESS;
}

void
LogicalLog::RemoveLogicalLogStream(/* [in] */ LogicalLogStream const & stream)
{
    K_LOCK_BLOCK(streamsLock_)
    {
        KInvariant(streams_[stream.streamArrayIndex_] != nullptr);
        streams_[stream.streamArrayIndex_] = nullptr;
    }
}

void
LogicalLog::InvalidateAllReads()
{
    K_LOCK_BLOCK(readTasksLock_)
    {
        for (auto const& task : readTasks_)
        {
            task->InvalidateRead();
        }
    }

    K_LOCK_BLOCK(streamsLock_)
    {
        for (auto const& weak : streams_)
        {
            if (weak != nullptr)
            {
                LogicalLogStream::SPtr stream = weak->TryGetTarget();
                if (stream != nullptr)
                {
                    stream->InvalidateReadAhead();
                }
            }
        }
    }
}

ktl::StatusCode
LogicalLog::StartBackgroundRead(
    /* [in] */ std::int64_t offset,
    /* [in] */ std::int32_t length,
    /* [out] */ LogicalLogReadTask::SPtr& readTask)
{
    ktl::StatusCode status;
    LogicalLogReadTask::SPtr task;

    status = LogicalLogReadTask::Create(
        GetThisAllocationTag(),
        GetThisAllocator(),
        *underlyingStream_,
        task);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - StartBackgroundRead - Failed to create LogicalLogReadTask. Status: {1}",
            TraceId,
            status);

        return status;
    }
    
    // todo?: track background reads with activities
    task->StartRead(offset, length);
    
    K_LOCK_BLOCK(readTasksLock_)
    {
        try { readTasks_.push_back(task); }
        catch (std::bad_alloc const&) { status = STATUS_INSUFFICIENT_RESOURCES; }
    }

    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - StartBackgroundRead - Failed to append LogicalLogReadTask. Status: {1}",
            TraceId,
            status);

        task->InvalidateRead(); // todo?: do I need to do this?
        return status;
    }

    readTask = std::move(task);
    return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> LogicalLog::GetReadResultsAsync(
    /* [in] */ LogicalLogReadTask& readTask,
    /* [out] */ PhysicalLogStreamReadResults& results)
{
    LogicalLogReadTask::SPtr readTaskSPtr = &readTask;

    K_LOCK_BLOCK(readTasksLock_)
    {
        std::erase_if(readTasks_, [&](auto const& task) { return task.RawPtr() == &readTask; });
    }
    // todo: take an argument which says whether or not the task has already been removed (e.g. during close)

    co_return co_await readTaskSPtr->GetReadResults(results);
}

Awaitable<ktl::StatusCode> LogicalLog::InternalReadAsync(
    /* [in] */ LogicalLogReadContext& readContext,
    /* [in][out] */ KBuffer& buffer,
    /* [in] */ std::int32_t offset,
    /* [in] */ std::int32_t count,
    /* [in] */ std::int32_t bytesToRead,
    /* [in] */ CancellationToken const & cancellationToken,
    /* [out] */ ReadAsyncResults& readAsyncResults)
{
    KCoService$ApiEntry(true);

    ktl::StatusCode status;

    //
    // We allow up to 3 attempts to read our record from the logical log.
    // - First could be that the current buffer is right at the end and so the first read
    //   will return zero since there is no data in the buffer
    // - Second could be the read from the logger fails due to a transient truncation of the shared log
    //   See TFS 5044108.
    // - Third attempt should succeed, if not then there is a bug and so we assert
    //
    const std::int32_t zeroBytesReadLimit = 3;
    std::int32_t zeroBytesReadCount = 0;

    LogicalLogBuffer::SPtr readBuffer = readContext_.ReadBuffer;
    const std::int64_t readLocation = readContext_.ReadLocation;

    bool startNextRead = false;
    bool isNextRead;
    std::int64_t readOffset;
    ReadAsyncResults results;
    results.TotalDone = 0;
    results.Context = readContext;

    if ((results.Context.ReadLocation < headTruncationPoint_)
        || (results.Context.ReadLocation >= nextWritePosition_))
    {
        // attempt to start a read in non-existing space

        // Trace this as 'info' since it is considered success.
        WriteInfo(
            TraceComponent,
            "{0} - InternalReadAsync - Read in a nonexistant space. location: {1}, HeadTruncation: {2}, NextWritePosition: {3}",
            TraceId,
            readLocation,
            headTruncationPoint_,
            nextWritePosition_);

        readAsyncResults = std::move(results);
        co_return STATUS_SUCCESS;
    }

    std::int64_t todo = std::min(nextWritePosition_ - results.Context.ReadLocation, static_cast<std::int64_t>(count)); // NOTE: Can go negative when read cursor is beyond EOS

    while (todo > 0)
    {
        isNextRead = false;
        if (results.Context.ReadBuffer == nullptr)
        {
            PhysicalLogStreamReadResults r;

            Common::Stopwatch sw;

            if ((interfaceVersion_ == 0) || (bytesToRead == 0))
            {
                WriteInfo(
                    TraceComponent,
                    "{0} - InternalReadAsync - legacy read. count: {1}, readLocation: {2}",
                    TraceId,
                    count,
                    results.Context.ReadLocation);

                sw.Start();

                KtlLogStream::AsyncReadContext::SPtr context;
                status = underlyingStream_->CreateAsyncReadContext(context);  // todo?: reuse
                if (!ktl::status::succeeded(status))
                {
                    WriteError(
                        TraceComponent,
                        "{0} - InternalReadAsync - failed to allocate async read context.  Status: {1}",
                        TraceId,
                        status);

                    co_return status;
                }

                status = co_await context->ReadContainingAsync(
                    results.Context.ReadLocation + 1,
                    &r.ResultingAsn,
                    &r.Version,
                    r.ResultingMetadataSize,
                    r.ResultingMetadata,
                    r.ResultingIoPageAlignedBuffer,
                    nullptr);
                if (!ktl::status::succeeded(status))
                {
                    WriteWarning(
                        TraceComponent,
                        "{0} - InternalReadAsync - legacy read failed. count: {1}, readLocation: {2}, status: {3}",
                        TraceId,
                        count,
                        results.Context.ReadLocation,
                        status);
                    
                    co_return status;
                }
                readOffset = results.Context.ReadLocation;
            }
            else
            {
                // Try0
                {
                    WriteInfo(
                        TraceComponent,
                        "{0} - InternalReadAsync - MultiRecordRead. count: {1}, bytesToRead: {2}, readLocation: {3}",
                        TraceId,
                        count,
                        bytesToRead,
                        results.Context.ReadLocation);

                    sw.Start();

                    // Try1
                    {
                        //
                        // See if the read can be satisfied by the _NextReadBuffer
                        //
                        LogicalLogReadTask::SPtr readTask;
                        std::int64_t offsetToRead = results.Context.ReadLocation;

                        if (results.Context.NextReadTask != nullptr)
                        {
                            if (results.Context.NextReadTask->IsValid() && results.Context.NextReadTask->IsInRange(offsetToRead))
                            {
                                readTask = results.Context.NextReadTask;
                            }
                            else
                            {
                                //
                                // The readahead is not valid since it was either invalidated by a truncate or the read is out 
                                // of range. Abandon the read and clean it up before moving forward.
                                //
                                WriteInfo(
                                    TraceComponent,
                                    "{0} - InternalReadAsync - abandon read ahead. offset: {1}, length: {2}",
                                    TraceId,
                                    results.Context.NextReadTask->Offset,
                                    results.Context.NextReadTask->Length);

                                // CONSIDER: Why do we need to await here ? Can't we do this on another thread somehow ?

                                status = co_await GetReadResultsAsync(*results.Context.NextReadTask, r);

                                if (!ktl::status::succeeded(status))
                                {
                                    //
                                    // We never care if a next read fails
                                    //
                                    WriteInfo(
                                        TraceComponent,
                                        "{0} - InternalReadAsync - background read task failure. offset: {1}, length: {2}, status: {3}",
                                        TraceId,
                                        results.Context.NextReadTask->Offset,
                                        results.Context.NextReadTask->Length,
                                        status);
                                }
                                results.Context.NextReadTask = nullptr;
                            }
                            results.Context.NextReadTask = nullptr;
                        }

                        if (readTask == nullptr)
                        {
                            //
                            // Since the next read doesn't have data we need then we need to do the read right now
                            //
                            status = StartBackgroundRead(offsetToRead, bytesToRead, readTask);
                            if (!ktl::status::succeeded(status))
                            {
                                WriteWarning(
                                    TraceComponent,
                                    "{0} - InternalReadAsync - failed to start background read. offsetToRead: {1}, bytesToRead: {2}, status: {3}",
                                    TraceId,
                                    offsetToRead,
                                    bytesToRead,
                                    status);

                                goto Catch1;
                            }
                        }
                        else
                        {
                            isNextRead = true;
                        }

                        status = co_await GetReadResultsAsync(*readTask, r);
                        if (!ktl::status::succeeded(status))
                        {
                            WriteWarning(
                                TraceComponent,
                                "{0} - InternalReadAsync - failed to get read results. Status: {1}",
                                TraceId,
                                status);

                            goto Catch1;
                        }

                        readOffset = readTask->GetOffset();

                        startNextRead = true;
                        goto EndCatch1;
                    }
                    Catch1:
                    {
                        KAssert(!ktl::status::succeeded(status));
                        if (!isNextRead)
                        {
                            //
                            // If this was a foreground read then we want to pass the exception back to the caller as
                            // the read was invalid.
                            //
                            WriteWarning(
                                TraceComponent,
                                "{0} - InternalReadAsync - Multirecord read failed. count: {1}, bytesToRead: {2}, readLocation: {3}, status: {4}",
                                TraceId,
                                count,
                                bytesToRead,
                                results.Context.ReadLocation,
                                status);

                            goto Catch0;
                        }
                        else
                        {
                            //
                            // Otherwise if this was next read then we don't care if it fails, we will just try again
                            //
                            WriteInfo(
                                TraceComponent,
                                "{0} - InternalReadAsync - Multirecord read failed. count: {1}, bytesToRead: {2}, readLocation: {3}, status: {4}",
                                TraceId,
                                count,
                                bytesToRead,
                                results.Context.ReadLocation,
                                status);

                            continue;     // while (todo > 0);
                        }
                    }
                EndCatch1:
                    goto EndCatch0;
                }
            Catch0:
                {
                    // todo: figure out what status I need to check for which corresponds to FabricException with a ComException inside?
                    //catch (System.Fabric.FabricException ex)
                    //{
                    //    if (ex.InnerException is System.Runtime.InteropServices.COMException)
                    //    {
                    //        AppTrace.TraceSource.WriteWarning(
                    //            TraceType,
                    //            "InternalReadAsync: ComInteropException, assuming downlevel driver {0}",
                    //            ex.ToString()
                    //            );
                    //        this._InterfaceVersion = 0;
                    //        continue;  // while(todo > 0)
                    //    }

                    //    throw;
                    //}

                    co_return status;
                }
            }
            EndCatch0:
            
            sw.Stop();

            WriteInfo(
                TraceComponent,
                "{0} - InternalReadAsync - Read completed. elapsedMilliseconds: {1}, count: {2}, bytesToRead: {3}, readLocation: {4}",
                TraceId,
                sw.ElapsedMilliseconds,
                count,
                bytesToRead,
                results.Context.ReadLocation);

            KAssert(r.ResultingMetadata != nullptr);
            KAssert(r.ResultingIoPageAlignedBuffer != nullptr);
            status = LogicalLogBuffer::CreateReadBuffer(
                GetThisAllocationTag(),
                GetThisAllocator(),
                blockMetadataSize_,
                readOffset,
                *r.ResultingMetadata,
                *r.ResultingIoPageAlignedBuffer,
                *PartitionedReplicaIdentifier,
                results.Context.ReadBuffer);
            if (!ktl::status::succeeded(status))
            {
                WriteError(
                    TraceComponent,
                    "{0} - InternalReadAsync - Failed to create read buffer. BlockMetadataSize: {1}, ReadOffset: {2}, Status: {3}",
                    TraceId,
                    blockMetadataSize_,
                    readOffset,
                    status);

                co_return status;
            }

            std::uint32_t leftToRead = results.Context.ReadBuffer->SizeLeftToRead;

            if ((isNextRead) &&
                ((results.Context.ReadLocation < readOffset) ||
                    (results.Context.ReadLocation >= (readOffset + leftToRead))))
            {
                //
                // Ensure that our read ahead actually contains the data we want. It is possible that
                // the read ahead will return a shorter record than we asked for and although we think 
                // it might be in the read ahead, it actually is not
                //
                results.Context.ReadBuffer->Dispose();
                results.Context.ReadBuffer = nullptr;

                WriteWarning(
                    TraceComponent,
                    "{0} - InternalReadAsync - read ahead is a short record. readOffset: {1}, leftToRead: {2}, readLocation: {3}",
                    TraceId,
                    readOffset,
                    leftToRead,
                    results.Context.ReadLocation);

                continue;  // while(todo > 0)
            }

            if (startNextRead)
            {
                //
                // Prime to read following record
                //
                std::int64_t offsetToNextRead = readOffset + results.Context.ReadBuffer->SizeLeftToRead;

                status = StartBackgroundRead(offsetToNextRead, bytesToRead, results.Context.NextReadTask);
                if (!ktl::status::succeeded(status))
                {
                    WriteWarning(
                        TraceComponent,
                        "{0} - InternalReadAsync - failed to start background read. offsetToNextRead: {1}, bytesToRead: {2}, status: {3}",
                        TraceId,
                        offsetToNextRead,
                        bytesToRead,
                        status);

                    co_return status;
                }
            }
        }

        std::uint32_t done;
        KInvariant(todo >= 0 && todo <= UINT32_MAX);
        status = results.Context.ReadBuffer->Get(
            static_cast<std::uint8_t*>(buffer.GetBuffer()),
            done,
            offset,
            static_cast<std::uint32_t>(todo));
        if (!ktl::status::succeeded(status))
        {
            WriteError(
                TraceComponent,
                "{0} - InternalReadAsync - failed to read data from readbuffer. done: {1}, offset: {2}, todo: {3}, status: {4}",
                TraceId,
                done,
                offset,
                todo,
                status);

            co_return status;
        }

        if (done == 0)
        {
            zeroBytesReadCount++;
            if (zeroBytesReadCount == zeroBytesReadLimit)
            {
                WriteInfo(
                    TraceComponent,
                    "{0} - InternalReadAsync - MultiRecordRead too many retries. count: {1}, bytesToRead: {2}, todo: {3}, readLocation: {4}",
                    TraceId,
                    count,
                    bytesToRead,
                    todo,
                    results.Context.ReadLocation);

                co_return STATUS_IO_DEVICE_ERROR; //todo?: better status
            }
        }
        else
        {
            zeroBytesReadCount = 0;
        }

        todo -= done;
        offset += done;
        results.Context.ReadLocation += done;
        results.TotalDone += done;

        if (todo > 0)
        {
            results.Context.ReadBuffer->Dispose();
            results.Context.ReadBuffer = nullptr;
        }
    }

    readAsyncResults = std::move(results);
    co_return STATUS_SUCCESS;
}

void LogicalLog::Dispose()
{
    Abort();
}

void LogicalLog::Abort()
{
    AbortTask();
}

Task LogicalLog::AbortTask()
{
    KCoShared$ApiEntry(); // explicitly keep this alive

    if (IsOpen())
    {
        ktl::StatusCode status = co_await CloseAsync(CancellationToken::None);
        if (!ktl::status::succeeded(status))
        {
            if (status == STATUS_UNSUCCESSFUL && !IsOpen())
            {
                // This likely means that the logicallog was already closed when CloseAsync was initiated.
                WriteInfo(
                    TraceComponent,
                    "{0} - AbortTask - CloseAsync failed during abort (likely already closed). Status: {1}",
                    TraceId,
                    status);
            }
            else
            {
                WriteWarning(
                    TraceComponent,
                    "{0} - AbortTask - CloseAsync failed during abort. Status: {1}",
                    TraceId,
                    status);
            }
        }
    }
}

Awaitable<ktl::StatusCode>
LogicalLog::CloseAsync(/* [in] */ CancellationToken const & cancellationToken)
{
    if (!IsOpen())
    {
        co_return STATUS_SUCCESS;  // matches semantic from managed code
    }

    ktl::StatusCode status;

    CloseAwaiter::SPtr awaiter;
    status = CloseAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this,
        awaiter,
        nullptr,
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - CloseAsync - failed to create CloseAwaiter. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    status = co_await *awaiter;
    co_return status;
}

void LogicalLog::OnServiceClose()
{
    CloseTask();
}

Task LogicalLog::CloseTask()
{
    KCoShared$ApiEntry(); // explicitly keep this alive

    ktl::StatusCode status = STATUS_SUCCESS;
    bool drainingReadTasks = true;
    while (drainingReadTasks)
    {
        LogicalLogReadTask::SPtr readTask;

        K_LOCK_BLOCK(readTasksLock_)
        {
            if (!readTasks_.empty())
            {
                readTask = std::move(readTasks_.back());
                readTasks_.pop_back();
            }
        }

        if (readTask == nullptr)
        {
            drainingReadTasks = false;
            break;
        }

        PhysicalLogStreamReadResults readResults;

        status = co_await GetReadResultsAsync(*readTask, readResults);
        if (!ktl::status::succeeded(status))
        {
            if (status == STATUS_NOT_FOUND)
            {
                WriteInfo(
                    TraceComponent,
                    "{0} - CloseTask - background read task failure (not found). Offset: {1}, Length: {2}, Status: {3}",
                    TraceId,
                    readTask->Offset,
                    readTask->Length,
                    status);
            }
            else
            {
                WriteWarning(
                    TraceComponent,
                    "{0} - CloseTask - background read task failure. Offset: {1}, Length: {2}, Status: {3}",
                    TraceId,
                    readTask->Offset,
                    readTask->Length,
                    status);
            }
        }
    }

    // todo?: fully move to activity model (e.g. background reads use an activity, and are drained in OnDeferredClose)
    // All operations were represented by an activity, so they have all been drained already

    status = co_await manager_->OnLogicalLogClose(
        *PartitionedReplicaIdentifier,
        *this,
        CancellationToken::None);

    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            TraceComponent,
            "{0} - CloseTask - OnLogicalLogClose failure. Status: {1}",
            TraceId,
            status);
    }

    manager_ = nullptr;
    underlyingStream_ = nullptr;

    CompleteClose(status);
}

ktl::StatusCode
LogicalLog::CreateReadStream(
    /* [out] */ ILogicalLogReadStream::SPtr& stream,
    /* [in] */ std::int32_t sequentialAccessReadSize)
{
    KService$ApiEntry(true);

    LogicalLogStream::SPtr newStream;
    ktl::StatusCode status;

    status = CreateAndAddLogicalLogStream(sequentialAccessReadSize, newStream);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - CreateReadStream - failed to create and add logical log stream. sequentialAccessReadSize: {1}, Status: {2}",
            TraceId,
            sequentialAccessReadSize,
            status);

        return status;
    }

    stream = ILogicalLogReadStream::SPtr(newStream.RawPtr());
    return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode>
LogicalLog::ReadAsync(
    /* [out] */ std::int32_t& bytesRead,
    /* [in] */ KBuffer& buffer,
    /* [in] */ std::uint32_t offset,
    /* [in] */ std::uint32_t count,
    /* [in] */ std::uint32_t bytesToRead,
    /* [in] */ CancellationToken const & cancellationToken)
{
    KCoService$ApiEntry(true);
    
    ktl::StatusCode status;
    ReadAsyncResults results;

    // workaround the compiler oom bug
    auto& tmpBuffer = buffer;
    auto& tmpOffset = offset;
    auto& tmpCount = count;

    status = co_await InternalReadAsync(
        readContext_,
        tmpBuffer,
        tmpOffset,
        tmpCount,
        bytesToRead,
        cancellationToken,
        results);

    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            TraceComponent,
            "{0} - ReadAsync - read failed. Offset: {1}, Count: {2}, bytesToRead: {3}, status: {4}",
            TraceId,
            tmpOffset,
            tmpCount,
            bytesToRead,
            status);

        co_return status;
    }

    readContext_ = results.Context;

    bytesRead = results.TotalDone;
    co_return STATUS_SUCCESS;
}

ktl::StatusCode
LogicalLog::SeekForRead(
    /* [in] */ std::int64_t offset,
    /* [in] */ Common::SeekOrigin::Enum origin)
{
    KService$ApiEntry(true);

    ktl::StatusCode status;
    std::int64_t newReadLocation = -1;

    switch (origin)
    {
        case Common::SeekOrigin::Enum::Begin:
            newReadLocation = offset;
            break;

        case Common::SeekOrigin::Enum::End:
            newReadLocation = nextWritePosition_ + offset;
            break;

        case Common::SeekOrigin::Enum::Current:
            newReadLocation = readContext_.ReadLocation + offset;
            break;
    }

    // Check read buffer (if there is one) to see if we can reposition within that buffer
    // 
    if (readContext_.ReadBuffer != nullptr)
    {
        bool intersects;
        status = readContext_.ReadBuffer->Intersects(intersects, newReadLocation);
        if (!ktl::status::succeeded(status))
        {
            WriteError(
                TraceComponent,
                "{0} - SeekForRead - failed to check buffer intersection. offset: {1}, origin: {2}, newReadLocation: {3}, status: {4}",
                TraceId,
                offset,
                (int)origin,
                newReadLocation,
                status);

            return status;
        }

        if (intersects)
        {
            status = readContext_.ReadBuffer->SetPosition(newReadLocation - readContext_.ReadBuffer->BasePosition);
            if (!ktl::status::succeeded(status))
            {
                WriteError(
                    TraceComponent,
                    "{0} - SeekForRead - failed to set buffer position. offset: {1}, origin: {2}, newReadLocation: {3}, basePosition: {4}, status: {5}",
                    TraceId,
                    offset,
                    (int)origin,
                    newReadLocation,
                    readContext_.ReadBuffer->BasePosition,
                    status);

                return status;
            }
        }
        else
        {
            // TODO: Work out Reuse() for read approach
            if (readContext_.ReadBuffer != nullptr) // todo: why is this being checked again???
            {
                readContext_.ReadBuffer->Dispose();
                readContext_.ReadBuffer = nullptr;
            }
        }
    }

    readContext_.ReadLocation = newReadLocation;
    return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode>
LogicalLog::AppendAsync(
    /* [in] */ KBuffer const & buffer,
    /* [in] */ std::int32_t offset,
    /* [in] */ std::uint32_t count,
    /* [in] */ CancellationToken const & cancellationToken)
{
    KCoService$ApiEntry(true);

    ktl::StatusCode status;
    std::int32_t originalCount = count;

    while (count > 0)
    {
        std::uint32_t bytesWritten;
        status = writeBuffer_->Put(bytesWritten, static_cast<std::uint8_t const *>(buffer.GetBuffer()), offset, count);
        if (!ktl::status::succeeded(status))
        {
            WriteError(
                TraceComponent,
                "{0} - AppendAsync - Failed to put into writebuffer. originalCount: {1}, offset: {2}, count: {3}, status: {4}",
                TraceId,
                originalCount,
                offset,
                count,
                status);

            co_return status;
        }

        count -= bytesWritten;
        offset += bytesWritten;
        nextWritePosition_ += bytesWritten;

        if (count > 0)
        {
            //
            // No need to make a barrier here as if the buffer is just completely full then count == 0 and
            // this code path isn't executed. Flush will happen by replicator just after this.
            //
            status = co_await InternalFlushAsync(false, cancellationToken);
            if (!ktl::status::succeeded(status))
            {
                WriteError(
                    TraceComponent,
                    "{0} - AppendAsync - InternalFlushAsync failed. Status: {1}",
                    TraceId,
                    status);

                co_return status;
            }
        }
    }

    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode>
LogicalLog::DelayBeforeFlush(/* [in] */ CancellationToken const &)
{
    // todo: implement
    co_return STATUS_NOT_IMPLEMENTED;
}

Awaitable<ktl::StatusCode>
LogicalLog::InternalFlushAsync(
    /* [in] */ bool isBarrier,
    /* [in] */ CancellationToken const & cancellationToken)
{
    bool expected = false;
    if (internalFlushInProgress_.compare_exchange_strong(expected, true))
    {
        KInvariant(!writeBuffer_->IsSealed);

        ktl::StatusCode status;

        KIoBuffer::SPtr mdBuffer;
        std::uint32_t mdBufferSize;
        KIoBuffer::SPtr pageAlignedBuffer;
        std::int64_t sizeOfUserDataSealed;
        std::int64_t asnOfRecord; // todo: why is this longlong instead of ulonglong?
        std::int64_t opOfRecord; // todo: why is this longlong instead of ulonglong?

        // todo: co_await DelayBeforeFlush

        status = writeBuffer_->SealForWrite(
            headTruncationPoint_,
            isBarrier,
            mdBuffer,
            mdBufferSize,
            pageAlignedBuffer,
            sizeOfUserDataSealed,
            asnOfRecord,
            opOfRecord);

        if (!ktl::status::succeeded(status))
        {
            WriteError(
                TraceComponent,
                "{0} - InternalFlushAsync - failed to seal write buffer. headTruncationPoint_: {1}, isBarrier: {2}, mdBufferSize: {3},  sizeOfUserDataSealed: {4}, asnOfRecord: {5}, opOfrecord: {6}, status: {7}",
                TraceId,
                headTruncationPoint_,
                isBarrier,
                mdBufferSize,
                sizeOfUserDataSealed,
                asnOfRecord,
                opOfRecord,
                status);

            co_return status;
        }

        if (sizeOfUserDataSealed > 0)
        {
            nextOperationNumber_++;

            {
                KtlLogStream::AsyncWriteContext::SPtr context;
                status = underlyingStream_->CreateAsyncWriteContext(context);
                if (!ktl::status::succeeded(status))
                {
                    WriteError(
                        "{0} - InternalFlushAsync - failed to create write context. status: {1}",
                        TraceId,
                        status);

                    co_return status;
                }

                status = co_await context->WriteAsync(
                    asnOfRecord,
                    opOfRecord,
                    mdBufferSize,
                    mdBuffer,
                    pageAlignedBuffer,
                    0, // todo: figure out what reservation to pass
                    logSize_,
                    logSpaceRemaining_,
                    nullptr);

                if (!ktl::status::succeeded(status))
                {
                    WriteWarning(
                        "{0} - InternalFlushAsync - write failed. asnOfRecord: {1}, opOfRecord: {2}, mdBufferSize: {3}, status: {4}",
                        TraceId,
                        asnOfRecord,
                        opOfRecord,
                        mdBufferSize,
                        status);

                    co_return status;
                }
            }
        }

        if (writeBuffer_ != nullptr)
        {
            writeBuffer_->Dispose();
            writeBuffer_ = nullptr;
        }

        // TODO: Come up with a better reuse approach; unseal/reuse if sizeOfUserDataSealed == 0
        // Switch to new output buffer home at next location in stream (asn) and op (version) space 

        status = LogicalLogBuffer::CreateWriteBuffer(
            GetThisAllocationTag(),
            GetThisAllocator(),
            blockMetadataSize_,
            maxBlockSize_,
            nextWritePosition_,
            nextOperationNumber_,
            id_,
            *PartitionedReplicaIdentifier,
            writeBuffer_);

        if (!ktl::status::succeeded(status))
        {
            WriteError(
                TraceComponent,
                "{0} - InternalFlushAsync - failed to create write buffer. blockMetadataSize: {1}, maxBlockSize: {2}, nextWritePosition: {3}, nextOperationNumber: {4}, id: {5}, status: {6}",
                TraceId,
                blockMetadataSize_,
                maxBlockSize_,
                nextWritePosition_,
                nextOperationNumber_,
                Common::Guid(id_),
                status);

            co_return status;
        }

        KInvariant(!writeBuffer_->IsSealed);

        internalFlushInProgress_.store(false);
    }
    else
    {
        WriteInfo(
            TraceComponent,
            "{0} - InternalFlushAsync - flush ignored since flush is in progress.",
            TraceId);
    }

    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode>
LogicalLog::FlushAsync(/* [in] */ CancellationToken const & cancellationToken)
{
    KCoService$ApiEntry(true);

    co_return co_await InternalFlushAsync(false, cancellationToken);
}

Awaitable<ktl::StatusCode>
LogicalLog::FlushWithMarkerAsync(/* [in] */ CancellationToken const & cancellationToken)
{
    KCoService$ApiEntry(true);

    co_return co_await InternalFlushAsync(true, cancellationToken);
}

ktl::Awaitable<ktl::StatusCode>
LogicalLog::TruncateHead(/* [in] */ std::int64_t headTruncationPoint)
{
    KCoService$ApiEntry(true);

    WriteInfo(
        TraceComponent,
        "{0} - TruncateHead - headTruncationPoint_: {1}, nextWritePosition: {2}, headTruncationPoint: {3}",
        TraceId,
        headTruncationPoint_,
        nextWritePosition_,
        headTruncationPoint);

    ktl::StatusCode status;

    KAssert(headTruncationPoint <= nextWritePosition_);
    if (headTruncationPoint_ < headTruncationPoint)
    {
        KtlLogStream::AsyncTruncateContext::SPtr context;
        status = underlyingStream_->CreateAsyncTruncateContext(context);
        if (!ktl::status::succeeded(status))
        {
            WriteError(
                TraceComponent,
                "{0} - TruncateHead - Failed to create truncate context. status: {1}",
                TraceId,
                status);

            co_return status;
        }

        context->Truncate(headTruncationPoint + 1, headTruncationPoint + 1);
        headTruncationPoint_ = headTruncationPoint;
    }

    co_return STATUS_SUCCESS;
}

// todo: prevent from racing or assert if races occur
// todo: add async to function name
Awaitable<ktl::StatusCode>
LogicalLog::TruncateTail(
    /* [in] */ std::int64_t streamOffset,
    /* [in] */ CancellationToken const & cancellationToken)
{
    KCoService$ApiEntry(true);

    ktl::StatusCode status;

    WriteInfo(
        TraceComponent,
        "{0} - TruncateTail - headTruncationPoint_: {1}, nextWritePosition_: {2}, streamOffset: {3}",
        TraceId,
        headTruncationPoint_,
        nextWritePosition_,
        streamOffset);

    if ((streamOffset >= nextWritePosition_) || (streamOffset < 0))
    {
        WriteWarning(
            TraceComponent,
            "{0} - TruncateTail - Rejecting TruncateTail. offset {1} above nextWritePosition {2}",
            TraceId,
            streamOffset,
            nextWritePosition_);

        co_return STATUS_INVALID_PARAMETER_1;
    }
    else if (streamOffset <= headTruncationPoint_)
    {
        WriteWarning(
            TraceComponent,
            "{0} - TruncateTail - Rejecting TruncateTail. offset {1} below nextWritePosition {2}",
            TraceId,
            streamOffset,
            nextWritePosition_);

        co_return STATUS_INVALID_PARAMETER_1;
    }

    status = co_await InternalFlushAsync(false, cancellationToken);
    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            TraceComponent,
            "{0} - TruncateTail - InternalFlushAsync failed. status: {1}",
            TraceId,
            status);

        co_return status;
    }

    LogicalLogBuffer::SPtr nullWriteBuffer;
    status = LogicalLogBuffer::CreateWriteBuffer(
        GetThisAllocationTag(),
        GetThisAllocator(),
        blockMetadataSize_,
        maxBlockSize_,
        streamOffset,
        nextOperationNumber_,
        id_,
        *PartitionedReplicaIdentifier,
        nullWriteBuffer);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - TruncateTail - failed to create write buffer. blockMetadataSize: {1}, maxBlockSize: {2}, streamOffset: {3}, nextOperationNumber: {4}, id: {5}, status: {6}",
            TraceId,
            blockMetadataSize_,
            maxBlockSize_,
            streamOffset,
            nextOperationNumber_,
            Common::Guid(id_),
            status);

        co_return status;
    }

    nextOperationNumber_++;

    KIoBuffer::SPtr mdBuffer;
    std::uint32_t mdBufferSize;
    KIoBuffer::SPtr pageAlignedBuffer;
    std::int64_t sizeOfUserDataSealed;
    std::int64_t asnOfRecord;
    std::int64_t opOfRecord;

    status = nullWriteBuffer->SealForWrite(
        headTruncationPoint_,
        true, // TruncateTail records must have barrier
        mdBuffer,
        mdBufferSize,
        pageAlignedBuffer,
        sizeOfUserDataSealed,
        asnOfRecord,
        opOfRecord);

    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - TruncateTail - failed to seal write buffer. headTruncationPoint: {1}, mdBufferSize: {2}, sizeOfUserDataSealed: {3}, asnOfRecord: {4}, opOfRecord: {5}, status: {6}",
            TraceId,
            headTruncationPoint_,
            mdBufferSize,
            sizeOfUserDataSealed,
            asnOfRecord,
            opOfRecord,
            status);

        co_return status;
    }

    KtlLogStream::AsyncWriteContext::SPtr context;
    status = underlyingStream_->CreateAsyncWriteContext(context);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            "{0} - TruncateTail - failed to create write context. status: {1}",
            TraceId,
            status);

        co_return status;
    }

    status = co_await context->WriteAsync(
        asnOfRecord,
        opOfRecord,
        mdBufferSize,
        mdBuffer,
        pageAlignedBuffer,
        0, // todo: figure out what reservation to pass
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            "{0} - TruncateTail - write failed. asnOfRecord: {1}, opOfRecord: {2}, mdBufferSize: {3}, status: {4}",
            TraceId,
            asnOfRecord,
            opOfRecord,
            mdBufferSize,
            status);

        co_return status;
    }

    nextWritePosition_ = streamOffset;

    //
    // Rebuild a new write buffer at the correct opNumber and asn
    //
    if (writeBuffer_ != nullptr)
    {
        writeBuffer_->Dispose();
        writeBuffer_ = nullptr;
    }

    status = LogicalLogBuffer::CreateWriteBuffer(
        GetThisAllocationTag(),
        GetThisAllocator(),
        blockMetadataSize_,
        maxBlockSize_,
        nextWritePosition_,
        nextOperationNumber_,
        id_,
        *PartitionedReplicaIdentifier,
        writeBuffer_);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - TruncateTail - failed to create write buffer. blockMetadataSize: {1}, maxBlockSize: {2}, nextWritePosition: {3}, nextOperationNumber: {4}, id: {5}, status: {6}",
            TraceId,
            blockMetadataSize_,
            maxBlockSize_,
            nextWritePosition_,
            nextOperationNumber_,
            Common::Guid(id_),
            status);

        co_return status;
    }

    if (readContext_.ReadBuffer != nullptr)
    {
        readContext_.ReadBuffer->Dispose();
        readContext_.ReadBuffer = nullptr;
    }

    InvalidateAllReads();

    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode>
LogicalLog::WaitCapacityNotificationAsync(
    /* [in] */ std::uint32_t,
    /* [in] */ CancellationToken const &)
{
    // todo: implement
    co_return STATUS_NOT_IMPLEMENTED;
}

Awaitable<ktl::StatusCode>
LogicalLog::ConfigureWritesToOnlyDedicatedLogAsync(/* [in] */ CancellationToken const &)
{
    KCoService$ApiEntry(true);

    ktl::StatusCode status;
    KtlLogStream::AsyncIoctlContext::SPtr context;

    status = underlyingStream_->CreateAsyncIoctlContext(context);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - ConfigureWritesToOnlyDedicatedLogAsync - Failed to allocate ioctl context. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    std::uint32_t result;
    KBuffer::SPtr outBuf;
    status = co_await context->IoctlAsync(
        KLogicalLogInformation::WriteOnlyToDedicatedLog,
        nullptr,
        result,
        outBuf,
        nullptr);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - ConfigureWritesToOnlyDedicatedLogAsync - Ioctl failed. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    KAssert(outBuf == nullptr);

    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode>
LogicalLog::ConfigureWritesToSharedAndDedicatedLogAsync(/* [in] */ CancellationToken const &)
{
    KCoService$ApiEntry(true);

    ktl::StatusCode status;
    KtlLogStream::AsyncIoctlContext::SPtr context;

    status = underlyingStream_->CreateAsyncIoctlContext(context);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - ConfigureWritesToSharedAndDedicatedLogAsync - Failed to allocate ioctl context. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    std::uint32_t result;
    KBuffer::SPtr outBuf;
    status = co_await context->IoctlAsync(
        KLogicalLogInformation::WriteToSharedAndDedicatedLog,
        nullptr,
        result,
        outBuf,
        nullptr);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - ConfigureWritesToSharedAndDedicatedLogAsync - Ioctl failed. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    KAssert(outBuf == nullptr);

    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode>
LogicalLog::QueryLogStreamUsageInternalAsync(
    /* [in] */ CancellationToken const &,
    /* [out] */ KLogicalLogInformation::CurrentLogUsageInformation& streamUsageInformation)
{
    // todo: I think there is a bug in the managed code, where EndOperation was called without a corresponding StartOperation

    ktl::StatusCode status;

    KtlLogStream::AsyncIoctlContext::SPtr context;
    status = underlyingStream_->CreateAsyncIoctlContext(context);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - QueryLogStreamUsageInternalAsync - Failed to allocate ioctl context. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    std::uint32_t result;
    KBuffer::SPtr outBuf;
    status = co_await context->IoctlAsync(
        KLogicalLogInformation::QueryCurrentLogUsageInformation,
        nullptr,
        result,
        outBuf,
        nullptr);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - QueryLogStreamUsageInternalAsync - Ioctl failed. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    KAssert(outBuf != nullptr);
    KInvariant(outBuf->QuerySize() == sizeof(KLogicalLogInformation::CurrentLogUsageInformation));

    streamUsageInformation = *static_cast<KLogicalLogInformation::CurrentLogUsageInformation*>(outBuf->GetBuffer());
    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode>
LogicalLog::QueryLogUsageAsync(
    /* [out] */ std::uint32_t& percentUsage,
    /* [in] */ CancellationToken const & cancellationToken)
{
    KCoService$ApiEntry(true);

    KLogicalLogInformation::CurrentLogUsageInformation info;

    ktl::StatusCode status = co_await QueryLogStreamUsageInternalAsync(cancellationToken, info);
    if (!ktl::status::succeeded(status))
    {
        WriteWarning(
            TraceComponent,
            "{0} - QueryLogUsageAsync - QueryLogStreamUsageInternalAsync failed. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    percentUsage = info.PercentageLogUsage;
    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode>
LogicalLog::QueryLogSizeAndSpaceRemainingInternalAsync(
    /* [in] */ ktl::CancellationToken const & cancellationToken,
    /* [out] */ std::uint64_t& logSize,
    /* [out] */ std::uint64_t& spaceRemaining)
{
    ktl::StatusCode status;
    KLogicalLogInformation::LogSizeAndSpaceRemaining* info;

    KtlLogStream::AsyncIoctlContext::SPtr context;
    status = underlyingStream_->CreateAsyncIoctlContext(context);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - QueryLogSizeAndSpaceRemainingInternalAsync - Failed to allocate ioctl context. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    std::uint32_t result;
    KBuffer::SPtr outBuf;
    status = co_await context->IoctlAsync(
        KLogicalLogInformation::QueryLogSizeAndSpaceRemaining,
        nullptr,
        result,
        outBuf,
        nullptr);
    if (!ktl::status::succeeded(status))
    {
        WriteError(
            TraceComponent,
            "{0} - QueryLogSizeAndSpaceRemainingInternalAsync - Ioctl failed. Status: {1}",
            TraceId,
            status);

        co_return status;
    }

    KAssert(outBuf != nullptr);
    KInvariant(outBuf->QuerySize() == sizeof(KLogicalLogInformation::LogSizeAndSpaceRemaining));

    info = static_cast<KLogicalLogInformation::LogSizeAndSpaceRemaining*>(outBuf->GetBuffer());
    logSize = info->LogSize;
    spaceRemaining = info->SpaceRemaining;
    
    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode>
LogicalLog::WaitBufferFullNotificationAsync(/* [in] */ CancellationToken const & cancellationToken)
{
    co_return STATUS_NOT_IMPLEMENTED;
}

void
LogicalLog::SetSequentialAccessReadSize(/* [in] */ ILogicalLogReadStream& logStream, /* [in] */ std::int32_t sequentialAccessReadSize)
{
    // dynamic_cast yields null for failed ptr casts
    LogicalLogStream* streamPtr = dynamic_cast<LogicalLogStream*>(&logStream);
    KInvariant(streamPtr != nullptr);

    streamPtr->SetSequentialAccessReadSize(sequentialAccessReadSize);
}

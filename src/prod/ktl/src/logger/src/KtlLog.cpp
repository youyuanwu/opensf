/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    RvdLog.cpp

    Description:
      RvdLog implementation.

    History:
      PengLi/richhas        22-Oct-2010         Initial version.

--*/

module;
#include <cstddef>

module opensf.ktl.physical_log.internal;
import std;

#pragma prefast(push)
#pragma prefast(disable: 28167, "DevDiv:422165: Prefast not recognizing c++ dtor being called")

//** RvdLog base class ctor and dtor.
//
extern "C++" RvdLog::RvdLog() = default;
extern "C++" RvdLog::~RvdLog() = default;

//** RvdLogManagerImp::RvdOnDiskLog Implementation
RvdLogManagerImp::RvdOnDiskLog::RvdOnDiskLog(
    /* [in] */ RvdLogManagerImp* const LogManager,
    /* [in] */ KGuid& DiskId,
    /* [in] */ RvdLogId& LogId,
    /* [in] */ std::wstring&& FullyQualifiedLogName)
    :   _LogManager(LogManager),
        _DiskId(DiskId),
        _LogId(LogId),
        _IsOpen(false),
        _IsLogFailed(false),
        _CheckPointStream(nullptr),
        _LastUsedLogStreamInfoIx(0),
        _CountOfOutstandingWrites(0),
        _IncomingStreamWriteOpQueueRefCount(false),
        _CompletingStreamWriteLsnOrderedGateDispatched(false),
        _DebugDisableAutoCheckpointing(false),
        _DebugDisableTruncateCheckpointing(false),
        _DebugDisableAssertOnLogFull(true),
        _FullyQualifiedLogName(std::move(FullyQualifiedLogName)),
        _DebugDisableHighestCompletedLsnUpdates(false),
        _ShutdownEvent(nullptr)
{
    ktl::StatusCode status = ktl::status::success;

    // Start the incoming stream write queue - orders in records in LSN space
    if (ktl::status::succeeded(status))
    {
        _IncomingStreamWriteDequeueCallback = KAsyncContextBase::CompletionCallback(this, &RvdOnDiskLog::IncomingStreamWriteDequeueCallback);
        status = AsyncWriteStreamQueue::Create(
            KTL_TAG_LOGGER,
            GetThisAllocator(),
            offsetof(RvdLogStreamImp::WriteQueueEntry, Links),
            _IncomingStreamWriteOpQueue);

        if (ktl::status::succeeded(status))
        {
            status = _IncomingStreamWriteOpQueue->Activate(nullptr, nullptr);
            if (ktl::status::succeeded(status))
            {
                // Start the pump on _IncomingStreamWriteOpQueue. This pump will receive
                // incomplete stream write ops as queued entries - cause them to be processed
                // in order thru IncomingStreamWriteDequeueCallback().

                status = _IncomingStreamWriteOpQueue->CreateDequeueOperation(_IncomingStreamWriteDequeueOp);
                if (ktl::status::succeeded(status))
                {
                    _IncomingStreamWriteDequeueOp->StartDequeue(nullptr, _IncomingStreamWriteDequeueCallback);
                }
            }
        }
    }

    // Start the WriteCompletionGate pump - completes stream writes in LSN order
    if (ktl::status::succeeded(status))
    {
        _CompletingStreamWriteLsnOrderedGateCallback = KAsyncContextBase::CompletionCallback(
            this, 
            &RvdOnDiskLog::CompletingStreamWriteLsnOrderedGateCallback);

        status = AsyncWriteStreamGate::Create(
            KTL_TAG_LOGGER,
            GetThisAllocator(),
            offsetof(RvdLogStreamImp::WriteQueueEntry, Links),
            _CompletingStreamWriteLsnOrderedGate);


        if (ktl::status::succeeded(status))
        {
            // NOTE: In the case of log mount (recovery) ActivateGate::SetNextOrderedItemValue() is called 
            //       with next highest LSN to be written.
            status = _CompletingStreamWriteLsnOrderedGate->ActivateGate(RvdLogLsn::Min(), nullptr, nullptr);
            if (ktl::status::succeeded(status))
            {
                // Start the pump on _CompletingStreamWriteLsnOrderedGate. This pump will receive
                // completed stream write ops in LSN sequence - they will be processed thru
                // CompletingStreamWriteLsnOrderedGateCallback().
                KSharedPtr<AsyncWriteStreamGate::OrderedDequeueOperation> completingStreamWriteOps;
                status = _CompletingStreamWriteLsnOrderedGate->CreateOrderedDequeueOperation(completingStreamWriteOps);
                if (ktl::status::succeeded(status))
                {
                    completingStreamWriteOps->StartDequeue(nullptr, _CompletingStreamWriteLsnOrderedGateCallback);
                }
            }
        }
    }

    // Allocate empty KBuffer and KIoBuffer to be used by WriteStream logic
    if (ktl::status::succeeded(status))
    {
        status = KBuffer::Create(0, _EmptyBuffer, GetThisAllocator(), KTL_TAG_LOGGER);
        if (ktl::status::succeeded(status))
        {
            status = KIoBuffer::CreateEmpty(_EmptyIoBuffer, GetThisAllocator(), KTL_TAG_LOGGER);
        }
    }

    if (!ktl::status::succeeded(status))
    {
        if (_IncomingStreamWriteOpQueue != nullptr)
        {
            _IncomingStreamWriteOpQueue->Deactivate();
            _IncomingStreamWriteOpQueue.Reset();
        }

        if (_CompletingStreamWriteLsnOrderedGate != nullptr)
        {
            _CompletingStreamWriteLsnOrderedGate->DeactivateGate();
            _CompletingStreamWriteLsnOrderedGate.Reset();
        }

        RvdLog::SetConstructorStatus(status);
        return;
    }
}

ktl::StatusCode
RvdLogManagerImp::RvdOnDiskLog::CompleteActivation(/* [in] */ RvdLogConfig& Config)
{
    ktl::Invariant(_LogStreamInfoArray.size() == 0, "_LogStreamInfoArray.size() == 0");       // Only allow calling CompleteActivation() once

    _Config.Set(Config);
    _MaxCheckPointLogRecordSize = RvdLogPhysicalCheckpointRecord::ComputeMaxSizeOnDisk(_Config);
    _FreeLogStreamInfoCount = _Config.GetMaxNumberOfStreams();

    try { _LogStreamInfoArray.resize(_Config.GetMaxNumberOfStreams()); }
    catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
    for (auto& stream : _LogStreamInfoArray)
    {
        stream.LogStreamId = RvdDiskLogConstants::FreeStreamInfoStreamId();
    }

    auto status = KQuotaGate::Create(KTL_TAG_LOGGER, GetThisAllocator(), _StreamWriteQuotaGate);
    if (!ktl::status::succeeded(status)) { return status; }
    status = _StreamWriteQuotaGate->Activate(_Config.GetMaxQueuedWriteDepth(), nullptr, nullptr);
    if (!ktl::status::succeeded(status)) { _StreamWriteQuotaGate = nullptr; }
    return status;
}


RvdLogManagerImp::RvdOnDiskLog::~RvdOnDiskLog()
{
    // Stop the pumps - shutsdown in an async manner - but the only reason
    // this instance should be dtor'ing is because no Stream (and indirectly
    // their ops) have a ref to this instance. Meaning that there should not
    // by any activity in _IncomingStreamWriteOpQueue or _CompletingStreamWriteLsnOrderedGate.
    if (_IncomingStreamWriteOpQueue != nullptr)
    {
        _IncomingStreamWriteOpQueue->Deactivate();
    }

    if (_CompletingStreamWriteLsnOrderedGate != nullptr)
    {
        _CompletingStreamWriteLsnOrderedGate->DeactivateGate();
    }

    if (_StreamWriteQuotaGate != nullptr)
    {
        _StreamWriteQuotaGate->Deactivate();
        _StreamWriteQuotaGate.Reset();
    }

    LogStreamDescriptor* topStream;
    while ((topStream = _Streams.RemoveHead()) != nullptr)
    {
        if (topStream == _CheckPointStream)
        {
            // Special case for the _CheckPointStream
            ktl::DebugAssert([&] { return topStream->State != LogStreamDescriptor::OpenState::Deleting; });
            topStream->State = LogStreamDescriptor::OpenState::Closed;
            topStream->WRef.Reset();        // might as well clean up wref while we're here
            _CheckPointStream = nullptr;
        }

        ktl::DebugAssert([&] { return topStream->State == LogStreamDescriptor::OpenState::Closed; });
        _delete(topStream);
    }

    _LogManager->DiskLogDestructed();

    if (_BlockDevice)
    {
        _BlockDevice->Close();
    }
    
    if (_ShutdownEvent != nullptr)
    {
        KDbgCheckpointWData((KActivityId)(_LogId.Get().Data1), "SetEventForRvdLog", ktl::status::success,
                            (std::uint64_t)0,
                            (std::uint64_t)this,
                            (std::uint64_t)0,
                            (std::uint64_t)0);
        _ShutdownEvent->SetEvent();
        _ShutdownEvent = nullptr;
    }
}

ktl::StatusCode
RvdLogManagerImp::RvdOnDiskLog::QueryLogType(/* [out] */ std::wstring& LogType)
{
    auto end = std::find(std::begin(_LogType), std::end(_LogType), L'\0');
    try { LogType.assign(_LogType, end); }
    catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
    return ktl::status::success;
}
    
void
RvdLogManagerImp::RvdOnDiskLog::QueryLogId(/* [out] */ KGuid& DiskId, /* [out] */ RvdLogId& LogId)
{
    DiskId = _DiskId;
    LogId = _LogId;
}
    
void
RvdLogManagerImp::RvdOnDiskLog::QuerySpaceInformation(
    /* [out][optional] */ std::uint64_t* const TotalSpace,
    /* [out][optional] */ std::uint64_t* const FreeSpace)
{
    if (TotalSpace != nullptr)
    {
        *TotalSpace = _LogFileLsnSpace;
    }
    if (FreeSpace != nullptr)
    {
        *FreeSpace = _LogFileFreeSpace;
    }
}

std::uint64_t
RvdLogManagerImp::RvdOnDiskLog::QueryReservedSpace()
{
    return(2 * QueryMaxRecordSize());
}


void
RvdLogManagerImp::RvdOnDiskLog::QueryLsnRangeInformation(
    /* [out] */ std::int64_t& LowestLsn,
    /* [out] */ std::int64_t& HighestLsn,
    /* [out] */ RvdLogStreamId& LowestLsnStreamId
    )
{
    KGuid guidNull(0x00000000,0x0000,0x0000,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00);
    
    LowestLsn = RvdLogLsn::Max().Get();
    HighestLsn = _NextLsnToWrite.Get();
    LowestLsnStreamId = guidNull;   

    //
    // Search all of the active streams for the lowest lsn in the log
    // so that its stream id can be returned.
    //
    {
        std::lock_guard guard(_ThisLock);
        LogStreamDescriptor* sDesc = _Streams.PeekHead();
        while (sDesc != nullptr)
        {                 
            if ((sDesc->State != LogStreamDescriptor::OpenState::Deleting) &&
                (! (sDesc->Info.IsEmptyStream())) &&    // not empty
                (! (sDesc->Info.LogStreamType == RvdDiskLogConstants::CheckpointStreamType())))
            {
                if (sDesc->Info.LowestLsn < LowestLsn)
                {
                    LowestLsn = sDesc->Info.LowestLsn.Get();
                    LowestLsnStreamId = sDesc->Info.LogStreamId;
                }

            }
            sDesc = _Streams.Successor(sDesc);
        }
    }
}

    
void
RvdLogManagerImp::RvdOnDiskLog::QueryCacheSize(
    /* [out][optional] */ std::int64_t* const ReadCacheSizeLimit,
    /* [out][optional] */ std::int64_t* const ReadCacheUsage)
{
    // BUG, richhas, xxxxx, FINISH
    if (ReadCacheSizeLimit != nullptr)
    {
        *ReadCacheSizeLimit = 0;
    }
    if (ReadCacheUsage != nullptr)
    {
        *ReadCacheUsage = 0;
    }
}
    
void
RvdLogManagerImp::RvdOnDiskLog::SetCacheSize(/* [in] */ std::int64_t CacheSizeLimit)
{
    static_cast<void>(CacheSizeLimit);
    
    // BUG, richhas, xxxxx, FINISH
}

std::uint32_t
RvdLogManagerImp::RvdOnDiskLog::UnsafeAllocateStreamInfo()
//
// Returns: UINT32_MAX if no free items in _LogStreamInfoArray
{
    //  The array, _LogStreamInfoArray, is kept in a form so that it can be written directly to
    //  the log during a physical cp (see SnapSafeCopyOfStreamsTable()). To accomplish this we
    //  keep current a highest element used index (_LastUsedLogStreamInfoIx) such that the set
    //  _LogStreamInfoArray(0.._LastUsedLogStreamInfoIx) will contain all stream descriptors that
    //  are not marked as free (FreeStreamInfoStreamId). This set will contain a combination of
    //  entries that are being used, about to be used (InvalidLogStreamId), or free entries.
    //
    //  This routine attempts to allocate the lowest free entry and re-computes the current
    //  _LastUsedLogStreamInfoIx value. An allocated is marked with a stream id of 
    //  InvalidLogStreamId.
    //
    std::uint32_t       result = std::numeric_limits<std::uint32_t>::max();

    ktl::DebugAssert([&] { return _Config.GetMaxNumberOfStreams() == _LogStreamInfoArray.size(); });
    _LastUsedLogStreamInfoIx = _LogStreamInfoArray.size();

    for (std::uint32_t ix = 0; ix < _LogStreamInfoArray.size(); ix++)
    {
        if (_LogStreamInfoArray[ix].LogStreamId == RvdDiskLogConstants::FreeStreamInfoStreamId())
        {
            if (result == std::numeric_limits<std::uint32_t>::max())
            {
                // Allocate 1st free slot
                ktl::DebugAssert([&] { return _FreeLogStreamInfoCount > 0; });
                _FreeLogStreamInfoCount--;
                _LogStreamInfoArray[ix].LogStreamId = RvdDiskLogConstants::InvalidLogStreamId();
                result = ix;

                // Set of allocated streams contains at least [ix]
                _LastUsedLogStreamInfoIx = ix;
            }
        }
        else
        {
            // Not a free slot... Remember [ix] in the set of allocated streams
            _LastUsedLogStreamInfoIx = ix;
        }
    }

    return result;
}

void
RvdLogManagerImp::RvdOnDiskLog::UnsafeDeallocateStreamInfo(/* [in][out] */ RvdLogStreamInformation& EntryToFree)
{
    ktl::DebugAssert([&] { return _Config.GetMaxNumberOfStreams() == _LogStreamInfoArray.size(); });
    ktl::DebugAssert([&] { return _FreeLogStreamInfoCount < _LogStreamInfoArray.size(); });

    auto siIndexToFree = static_cast<std::size_t>(&EntryToFree - _LogStreamInfoArray.data());
    ktl::DebugAssert([&] { return siIndexToFree < _LogStreamInfoArray.size(); });
    ktl::DebugAssert([&] { return siIndexToFree <= _LastUsedLogStreamInfoIx; });

    EntryToFree.LogStreamId = RvdDiskLogConstants::FreeStreamInfoStreamId();
    _FreeLogStreamInfoCount++;

    if ((_LastUsedLogStreamInfoIx == siIndexToFree) && 
        (_FreeLogStreamInfoCount != _LogStreamInfoArray.size()))
    {
        // If freeing the highest used entry and not an empty table, recompute _LastUsedLogStreamInfoIx
#pragma warning(disable:4127)   // C4127: conditional expression is constant
        while (true)
        {
            if (_LogStreamInfoArray[siIndexToFree].LogStreamId != RvdDiskLogConstants::FreeStreamInfoStreamId())
            {
                _LastUsedLogStreamInfoIx = (std::uint32_t)siIndexToFree;
                return;
            }

            ktl::DebugAssert([&] { return siIndexToFree > 0; });
            siIndexToFree--;
        }
    }
}
    
std::uint32_t
RvdLogManagerImp::RvdOnDiskLog::SnapSafeCopyOfStreamsTable(/* [out] */ RvdLogStreamInformation* DestLocation)
//
// Parameters:
//      DestLocation -> RvdLogStreamInformation[_LogStreamInfoArray.size()]
//
// Returns: 
//      Number of entires stored @DestLocation
//
{
    ktl::DebugAssert([&] { return _Config.GetMaxNumberOfStreams() == _LogStreamInfoArray.size(); });
    std::uint32_t       result = 0;

    {
        std::lock_guard guard(_ThisLock);
        result = _LogStreamInfoArray.size() - _FreeLogStreamInfoCount;
        if (result > 0)
        {
            result = _LastUsedLogStreamInfoIx + 1;
            ktl::Invariant(result <= _LogStreamInfoArray.size(), "result <= _LogStreamInfoArray.size()");
            std::uninitialized_copy_n(_LogStreamInfoArray.data(), result, DestLocation);
        }
    }

    return result;
}

ktl::StatusCode
RvdLogManagerImp::RvdOnDiskLog::FindOrCreateStream(
    /* [in] */ bool const MustCreate,
    /* [in] */ const RvdLogStreamId& LogStreamId,
    /* [in] */ const RvdLogStreamType& LogStreamType,
    /* [out] */ KSharedPtr<RvdLogStreamImp>& ResultStream,
    /* [out] */ LogStreamDescriptor*& ResultStreamInfo)
//
//  Common logic for maintaining _Streams for stream open, create, and delete Async Contexts
//
//  Parameters:
//      MustCreate      - TRUE if a Create is being done - there must not be existing interest in the
//                        subject stream.
//      LogStreamId     - Unique ID of the stream being accessed
//      LogStreamType   - The type of stream when MustCreate == TRUE
//      ResultStream    - On STATUS_SUCCESS this SPtr will contain a ref to the underlying RvdLogStreamImp
//                        for stream LogStreamId.
//      ResultStreamInfo- If STATUS_SUCCESS *ResultStreamInfo the LogStreamDescriptor instance related 
//                        to ResultStream
//
//  Returns: 
//      STATUS_SUCCESS:                 A ref counted RvdLogStreamImp* is returned via ResultStream
//      STATUS_INSUFFICIENT_RESOURCES:  RvdLogStreamImp could not be allocated - out of memory
//      STATUS_OBJECT_NAME_COLLISION:   Attempt to Create an existing log stream that is already open
//      STATUS_OBJECT_NAME_NOT_FOUND:   Attempt to Open/Delete a non-existing stream
//
{
    // BUG, richhas, xxxxx, finish adding RvdLogStreamType support

    ResultStream.Reset();
    ResultStreamInfo = nullptr;
    
    RvdLogStreamImp::SPtr   streamObject;
    ktl::StatusCode                status = ktl::status::success;
    LogStreamDescriptor*    streamPtr = nullptr;
    bool streamDescWasCreated = false;

    {
        std::lock_guard guard(_ThisLock);
        // Try to find an existing log object.
        streamPtr = _Streams.PeekHead();
        while (streamPtr != nullptr)
        {
            if ((streamPtr->WRef) && !streamPtr->WRef->IsAlive() && (streamPtr !=_CheckPointStream))
            {
                // Clean up stranded wrefs as we go
                streamPtr->WRef.Reset();
                ktl::DebugAssert([&] { return streamPtr->State != LogStreamDescriptor::OpenState::Opened; });
            }

            if (streamPtr->Info.LogStreamId == LogStreamId)
            {
                break;
            }

            streamPtr = _Streams.Successor(streamPtr);      // for the whole list
        }

        if (streamPtr != nullptr)
        {
            // Have matching Stream instance
            if (MustCreate)
            {
                // Trying to create an existing stream
                return ktl::status::object_name_collision;
            }

            if (streamPtr->State == LogStreamDescriptor::OpenState::Deleting)
            {
                // Once a stream is in this state, it will never leave that
                // state - indicate delete pending
                return ktl::status::delete_pending;
            }

            if (streamPtr->WRef)
            {
                // Attempt to gain access to wref'd API object
                streamObject = streamPtr->WRef->TryGetTarget();
            }
        }
        else
        {
            if (!MustCreate)
            {
                // Attempt to open non-existing stream
                return ktl::status::object_name_not_found;
            }

            // New stream being created
            LogStreamDescriptor*     newStream;
            status = UnsafeAllocateLogStreamDescriptor(LogStreamId, LogStreamType, newStream);
            if (!ktl::status::succeeded(status))
            {
                return status;
            }

            _Streams.AppendTail(newStream, &LogStreamDescriptor::Links);
            streamPtr = newStream;
            streamDescWasCreated = true;
        }

        if (!streamObject)
        {
            // Create new stream API object
            streamPtr->SerialNumber++;
            streamObject = new (KTL_TAG_LOGGER, GetThisAllocator()) RvdLogStreamImp(*this, *streamPtr, streamPtr->SerialNumber);

            if (!streamObject)
            {
                status = ktl::status::insufficient_resources;
            }
            else
            {
                status = streamObject->Status();
            }
            if (!ktl::status::succeeded(status))
            {
                if (streamDescWasCreated)
                {
                    UnsafeDeallocateStreamInfo(streamPtr->Info);
                    _Streams.Remove(streamPtr);
                    _delete(streamPtr);
                    streamPtr = nullptr;
                }

                return status;
            }

            streamPtr->WRef = streamObject->GetWeakRef();
        }
    }

    ResultStream = std::move(streamObject);
    ResultStreamInfo = streamPtr;
    return ktl::status::success;
}

ktl::StatusCode
RvdLogManagerImp::RvdOnDiskLog::UnsafeAllocateLogStreamDescriptor(
    /* [in] */ const RvdLogStreamId& LogStreamId,
    /* [in] */ const RvdLogStreamType& LogStreamType,
    /* [out] */ LogStreamDescriptor*& Result)
{
    ktl::StatusCode        status = ktl::status::success;

    Result = nullptr;
    std::uint32_t allocatedStreamInfo = UnsafeAllocateStreamInfo();
    if (allocatedStreamInfo == std::numeric_limits<std::uint32_t>::max())
    {
        return ktl::status::insufficient_resources;
    }

    LogStreamDescriptor*     newStream = new (KTL_TAG_LOGGER, GetThisAllocator())
                                            LogStreamDescriptor(
                                                GetThisAllocator(), 
                                                _LogStreamInfoArray[allocatedStreamInfo]);
    if (newStream == nullptr)
    {
        UnsafeDeallocateStreamInfo(_LogStreamInfoArray[allocatedStreamInfo]);
        return ktl::status::insufficient_resources;
    }

    if (LogStreamId != RvdDiskLogConstants::CheckpointStreamId())
    {
        // Pre-allocate a write op for this stream's checkpoint records
        status = RvdLogStreamImp::AsyncWriteStream::CreateCheckpointRecordAsyncWriteContext(
            GetThisAllocator(),
            *this,
            *newStream,
            newStream->CheckPointRecordWriteOp);

        if (ktl::status::succeeded(status))
        {
            status = RvdLogStreamImp::AsyncWriteStream::CreateTruncationAsyncWriteContext(
                GetThisAllocator(),
                *this,
                *newStream,
                newStream->StreamTruncateWriteOp);
        }

        if (ktl::status::succeeded(status))
        {
            status = KInstrumentedComponent::Create(newStream->_InstrumentedComponent,
                                                  GetThisAllocator(),
                                                  GetThisAllocationTag());
            if (ktl::status::succeeded(status))
            {
                //
                // Configure InstrumentedComponent
                //
                status = newStream->_InstrumentedComponent->SetComponentName(LogContainerText,
                                                                             _LogId.Get(),
                                                                             LogStreamId.Get());
                newStream->_InstrumentedComponent->SetReportFrequency(KInstrumentedComponent::DefaultReportFrequency);
            }
        }       
    }

    if (!ktl::status::succeeded(status))
    {
        UnsafeDeallocateStreamInfo(_LogStreamInfoArray[allocatedStreamInfo]);
        _delete(newStream);
        return status;
    }

    // Init on disk stream info
    newStream->Info.LogStreamId = LogStreamId;
    newStream->Info.LogStreamType = LogStreamType;
    newStream->Info.HighestLsn = RvdLogLsn::Null();
    newStream->Info.LowestLsn = RvdLogLsn::Null();
    newStream->Info.NextLsn = RvdLogLsn::Null();
    Result = newStream;

    return ktl::status::success;
}

ktl::StatusCode
RvdLogManagerImp::RvdOnDiskLog::PopulateLogState(/* [in] */ LogState::SPtr& State)
{
    {
        std::lock_guard guard(_ThisLock);
        ktl::DebugAssert([&] { return _Streams.IsEmpty(); });
        ktl::DebugAssert([&] { return !_IsOpen; });
        ktl::DebugAssert([&] { return State->_NumberOfStreams != 0; });

        ktl::StatusCode status = CompleteActivation(State->_Config);
        if (!ktl::status::succeeded(status))
        {
            return status;
        }
        
        _LogFileMinFreeSpace = _Config.GetMinFreeSpace();
        KMemCpySafe(&_LogSignature[0], sizeof(_LogSignature), &State->_LogSignature[0], RvdLogRecordHeader::LogSignatureSize);
        _LogFileSize = State->_LogFileSize;
        _LogFileLsnSpace = State->_LogFileLsnSpace;
        _MaxCheckPointLogRecordSize = State->_MaxCheckPointLogRecordSize;
        _LogFileFreeSpace = State->_LogFileFreeSpace;
        _LogFileReservedSpace = 0;
        _LowestLsn = State->_LowestLsn;
        _NextLsnToWrite = State->_NextLsnToWrite;
        _HighestCompletedLsn = State->_HighestCompletedLsn;
        _CompletingStreamWriteLsnOrderedGate->SetNextOrderedItemValue(_NextLsnToWrite);
        KMemCpySafe(&_LogType, sizeof(_LogType), &State->_LogType, RvdLogManager::AsyncCreateLog::MaxLogTypeLength*sizeof(wchar_t));

        for (std::uint32_t ix = 0; ix < State->_NumberOfStreams; ix++)
        {
            // copy info
            LogStreamDescriptor*     newStream;
            status = UnsafeAllocateLogStreamDescriptor(
                State->_StreamDescs[ix]._Info.LogStreamId, 
                State->_StreamDescs[ix]._Info.LogStreamType, 
                newStream);

            if (!ktl::status::succeeded(status))
            {
                return status;
            }

            newStream->Info.HighestLsn = State->_StreamDescs[ix]._Info.HighestLsn;
            newStream->Info.LowestLsn = State->_StreamDescs[ix]._Info.LowestLsn;
            newStream->Info.NextLsn = State->_StreamDescs[ix]._Info.NextLsn;

            if (newStream->Info.LogStreamId == RvdDiskLogConstants::CheckpointStreamId())
            {
                _CheckPointStream = newStream;
            }

            _Streams.AppendTail(newStream, &LogStreamDescriptor::Links);
        }
    }

    ktl::Invariant(_CheckPointStream != nullptr, "_CheckPointStream != nullptr");
    return ktl::status::success;
}

void
RvdLogManagerImp::RvdOnDiskLog::ComputeUnusedFileRanges(
    /* [out] */ std::uint64_t& FromRange1,
    /* [out] */ std::uint64_t& ToRange1,
    /* [out] */ std::uint64_t& FromRange2,
    /* [out] */ std::uint64_t& ToRange2
)
{
    std::uint64_t i = 0;
    std::uint64_t lowestLsn;
    std::uint64_t startOffset;
    RvdLogLsn endPlusProtected;
    std::uint64_t endOffset;
    
    //
    // _LowestLsn may be short of a block boundary so in this case we bump it 
    // up to be on the next block boundary.
    //
    std::uint64_t blockSize = RvdDiskLogConstants::BlockSize;
    lowestLsn = (_LowestLsn.Get() + (blockSize-1)) & ~(blockSize-1);

    //
    // Used space is between lowestLsn and _NextLsnToWrite
    //

    //
    // Since recovery will search the region of chaos at the end of the
    // log, we never want to trim more than MaxQueuedWriteDepth or else
    // the recovery code may not work. In the case where less than
    // MaxQueuedWriteDepth has been written then we want to do no
    // trimming at all.
    //
    std::uint64_t minimumKeepSize = _Config.GetMaxQueuedWriteDepth();
    std::uint64_t keepSize = _NextLsnToWrite.Get() - lowestLsn;
    std::uint64_t nextLsnToWrite = _NextLsnToWrite.Get();

    if (nextLsnToWrite <= minimumKeepSize)
    {
        KDbgCheckpointWDataInformational(_LogId.Get().Data1, "Trim lowkeep", ktl::status::success, _LowestLsn.Get(), _NextLsnToWrite.Get(), minimumKeepSize, lowestLsn);
        FromRange1 = 0;
        ToRange1 = 0;

        FromRange2 = 0;
        ToRange2 = 0;
        i = 1;
        return;
    }
    
    if (keepSize < minimumKeepSize)
    {
        lowestLsn = nextLsnToWrite - minimumKeepSize;
        KDbgCheckpointWDataInformational(_LogId.Get().Data1, "Trim minkeep", ktl::status::success, _LowestLsn.Get(), _NextLsnToWrite.Get(), minimumKeepSize, lowestLsn);
    }
    

    //
    // Convert to file addresses
    //
    startOffset = (lowestLsn == 0) ? ToFileAddress(lowestLsn) : ToFileAddress(lowestLsn - 1) + 1;
    endPlusProtected = _NextLsnToWrite;
    endOffset = ToFileAddress(endPlusProtected.Get() - 1) + 1;
    

    
    if (startOffset == endOffset)
    {
        //
        // The whole log is full. No trimming
        //
        FromRange1 = 0;
        ToRange1 = 0;

        FromRange2 = 0;
        ToRange2 = 0;
        i = 1;
    }
    else if (startOffset < endOffset)
    {
        std::uint64_t fileAddress0 = ToFileAddress(0);
        if (startOffset == fileAddress0)
        {
            //
            // Free space is in one segment at the end of the log
            //
            FromRange1 = endOffset;
            ToRange1 = ToFileAddress(_LogFileLsnSpace - 1) + 1;

            FromRange2 = 0;
            ToRange2 = 0;
            i = 4;
        }
        else 
        {
            //
            // Free space is in 2 chunks
            //
            FromRange1 = fileAddress0;
            ToRange1 = startOffset;

            FromRange2 = endOffset;
            ToRange2 = ToFileAddress(_LogFileLsnSpace - 1) + 1;
            i = 2;
        }
    }
    else if (startOffset > endOffset)
    {
        //
        // Free space is in a single chunk
        //
        FromRange1 = endOffset;
        ToRange1 = startOffset;

        FromRange2 = 0;
        ToRange2 = 0;
        i = 3;
    }

    KDbgCheckpointWDataInformational(_LogId.Get().Data1, "Trim locatio", ktl::status::success, _LowestLsn.Get(), _NextLsnToWrite.Get(), lowestLsn, _LogFileLsnSpace);
    KDbgCheckpointWDataInformational(_LogId.Get().Data1, "Trim data   ", ktl::status::success, startOffset, endOffset, i, 0);
    KDbgCheckpointWDataInformational(_LogId.Get().Data1, "Trim offsets", ktl::status::success, FromRange1, ToRange1, FromRange2, ToRange2);
}



RvdLogLsn
RvdLogManagerImp::RvdOnDiskLog::ComputeLowestUsedLsn()
//
// Return the LSN for the lowest used location in the log's LSN-space.
// All streams that are not being deleted an not emtpy are considered. 
{
    RvdLogLsn   minLsnUsed = RvdLogLsn::Max();

    {
        std::lock_guard guard(_ThisLock);
        LogStreamDescriptor* sDesc = _Streams.PeekHead();
        while (sDesc != nullptr)
        {
            if ((sDesc->State != LogStreamDescriptor::OpenState::Deleting) &&
                (! (sDesc->Info.IsEmptyStream())) &&    // not empty
                (! (sDesc->Info.LogStreamType == RvdDiskLogConstants::CheckpointStreamType())) &&
                (sDesc->Info.LowestLsn < minLsnUsed))
            {
                // For each non-deleting and non-empty stream, capture lsn interesting lsn
                minLsnUsed = sDesc->Info.LowestLsn;
            }
            sDesc = _Streams.Successor(sDesc);
        }
    }

    // Return either the min lsn still used across all existing streams OR all streams are
    // empty and thus the log as a whole is empty
    return (minLsnUsed == RvdLogLsn::Max()) ? _NextLsnToWrite : minLsnUsed;
}

ktl::StatusCode
RvdLogManagerImp::RvdOnDiskLog::StartDeleteStream(
    /* [in] */ RvdLogStreamId& LogStreamId,
    /* [out] */ KSharedPtr<RvdLogStreamImp>& ResultStreamSPtr,
    /* [out] */ LogStreamDescriptor*& ResultStreamDesc)
//
// Returns:
//      STATUS_DELETE_PENDING           - Delete is already pending
//      STATUS_OBJECT_NAME_NOT_FOUND    - Attempting to start deletion on a non existing stream
//      STATUS_SUCCESS                  - Stream id is valid:
//          ResultStreamSPtr == null        - State has been set to Deleting - deletion can 
//                                            occur now. ResultStream is safe because State
//                                            has been set to Deleting.
//          ResultStreamSPtr != null        - ResultStream-> LogStreamDescriptor which is protected because the
//                                            ResultStreamSPtr is keeping a ref on the underlying
//                                            RvdLogStreamImp - deletion can continue after the
//                                            OpenCloseDeleteLock is acquired and State proven
//                                            to not be Deleting at that point.
//          ResultStream                    - Points to the LogStreamDescriptor entry in _Streams list for LogStreamId
{
again:
    ResultStreamSPtr.Reset();
    ResultStreamDesc = nullptr;

    {
        std::lock_guard guard(_ThisLock);
        LogStreamDescriptor* streamPtr = _Streams.PeekHead();

        while (streamPtr != nullptr)
        {
            if (streamPtr->Info.LogStreamId == LogStreamId)
            {
                if (streamPtr->State == LogStreamDescriptor::OpenState::Deleting)
                {
                    return ktl::status::delete_pending;
                }
                
                if (streamPtr->WRef)
                {
                    ResultStreamSPtr = streamPtr->WRef->TryGetTarget();
                }

                if (!ResultStreamSPtr)
                {
                    // There's no RvdLogStreamImp and therefore there can't be any open/close ops
                    // in flight as they both must go thru FindOrCreateStream() which will either
                    // have created an underlying RvdLogStreamImp or returned an error. The other
                    // impication is that OpenCloseDeleteLock is not held - State can just be set 
                    // to Deleting - blocking all other open/create activity on this Stream id 
                    // until the current delete op completes and *streamPtr is removed at the end 
                    // of that process.
                    if (streamPtr->State != LogStreamDescriptor::OpenState::Closed)
                    {
                        //
                        // This handles a rare race condition where
                        // close is racing with delete. The close is in
                        // process within the destructor for
                        // RvdLogStreamImp but waiting on the
                        // _ThisLock which is held by this routine.
                        // Delete cannot proceed until the
                        // streamPtr->State is Closed. Let go of the
                        // lock and then retry. It is expected that
                        // releasing the lock will allow the destructor
                        // to run and streamPtr->State to become Closed.
                        goto again;
                    }
                    
                    streamPtr->State = LogStreamDescriptor::OpenState::Deleting;
                }

                ResultStreamDesc = streamPtr;       // ResultStream is safe
                return ktl::status::success;
            }

            streamPtr = _Streams.Successor(streamPtr);
        }
    }

    return ktl::status::object_name_not_found;
}

void
RvdLogManagerImp::RvdOnDiskLog::FinishDeleteStream(/* [in] */ LogStreamDescriptor* const LogStreamDescriptor)
//
// Called by AsyncDeleteLogStream as its last act after having done all of the actual
// stream deletion work. 
{
    {
        std::lock_guard guard(_ThisLock);
        ktl::DebugAssert([&] { return LogStreamDescriptor->State == LogStreamDescriptor::OpenState::Deleting; });
        UnsafeDeallocateStreamInfo(LogStreamDescriptor->Info);
        _Streams.Remove(LogStreamDescriptor);
        _delete(LogStreamDescriptor);
    }
}

void
RvdLogManagerImp::RvdOnDiskLog::StreamClosed(
    /* [in] */ LogStreamDescriptor& LogStreamDescriptor,
    /* [in] */ std::uint32_t StreamImpInstanceId)
//
// Called by Stream Imp dtor as its last act - only called if there's not a delayed delete 
// of *LogStreamInfo occuring. The underyling Stream object may or may not exist at this point,
// but may have been re-opened (racing) while dtor'ing is occuring on a non-deleted stream. 
{
    {
        std::lock_guard guard(_ThisLock);
        if (LogStreamDescriptor.SerialNumber == StreamImpInstanceId)
        {
            // Special case: The internal checkpoint stream is never closed once it is opened by the
            //               Log level Open(Mount)/Create logic
            if (LogStreamDescriptor.Info.LogStreamId != RvdDiskLogConstants::CheckpointStreamId())
            {
                ktl::Invariant(LogStreamDescriptor.State != LogStreamDescriptor::OpenState::Deleting,
                    "LogStreamDescriptor.State != LogStreamDescriptor::OpenState::Deleting");

                // Put back the state as if ctor'd
                RvdLogAsn               defaultAsn;
                RvdLogLsn               defaultLsn;

                LogStreamDescriptor.MaxAsnWritten = defaultAsn;
                LogStreamDescriptor.TruncationPoint = defaultAsn;
                LogStreamDescriptor.HighestLsn = defaultLsn;
                LogStreamDescriptor.LastCheckPointLsn = defaultLsn;
                LogStreamDescriptor.LsnTruncationPointForStream = defaultLsn;

                LogStreamDescriptor.AsnIndex.Clear();
                LogStreamDescriptor.LsnIndex.Clear();

                LogStreamDescriptor.WRef.Reset();        // might as well clean up wref while we're here
                
                // Stream object for this stream id still exists and is logically
                // ref'ing the calling dtor'ing streamimp obj
                LogStreamDescriptor.State = LogStreamDescriptor::OpenState::Closed;

            }
        }
    }
}

ktl::StatusCode
RvdLogManagerImp::RvdOnDiskLog::EnqueueStreamWriteOp(/* [in] */ RvdLogStreamImp::AsyncWriteStream& WriteOpToEnqueue)
{
    return _IncomingStreamWriteOpQueue->Enqueue(WriteOpToEnqueue._WriteQueueEntry);
    // Continued @ IncomingStreamWriteDequeueCallback()
}

void
RvdLogManagerImp::RvdOnDiskLog::IncomingStreamWriteDequeueCallback(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& CompletingSubOp)
//
// Continued from EnqueueStreamWriteOp()
{
    static_cast<void>(ParentAsync);
    
    if (ktl::status::succeeded(CompletingSubOp.Status()))
    {
        AsyncWriteStreamQueue::DequeueOperation* dequeuedOp;
        dequeuedOp = static_cast<AsyncWriteStreamQueue::DequeueOperation*>(&CompletingSubOp);
        ktl::DebugAssert([&] { return dequeuedOp == _IncomingStreamWriteDequeueOp.RawPtr(); });

        // Allow the dequeued write op to continued 
        ktl::DebugAssert([&] { return !_IncomingStreamWriteOpQueueRefCount; });
        _IncomingStreamWriteOpQueueRefCount = true;
        ktl::StatusCode status = dequeuedOp->GetDequeuedItem().Owner->ContinueRecordWrite();

        if (!ktl::status::succeeded(status))
        {
            // Fatal strcuture or write failure - Disable all further LOG file writes
            _IsLogFailed = true;
            KDbgCheckpoint(0, "Log File Failed");
        }

        std::int32_t        refCount = --_IncomingStreamWriteOpQueueRefCount;
        ktl::Invariant(refCount >= false, "refCount >= false");
        if (refCount == false)
        {
            // Allow rx of next stream write op
            dequeuedOp->Reuse();
            dequeuedOp->StartDequeue(nullptr, _IncomingStreamWriteDequeueCallback);
        }
    }
    else
    {
        KDbgCheckpoint(1, "Pump being stopped");
    }
}

void
RvdLogManagerImp::RvdOnDiskLog::SuspendIncomingStreamWriteDequeuing()
{
    ++_IncomingStreamWriteOpQueueRefCount;
}

void
RvdLogManagerImp::RvdOnDiskLog::ResumeIncomingStreamWriteDequeuing()
{
    std::int32_t        refCount = --_IncomingStreamWriteOpQueueRefCount;
    ktl::Invariant(refCount >= false, "refCount >= false");
    if (refCount == false)
    {
        // Allow rx of next stream write op
        _IncomingStreamWriteDequeueOp->Reuse();
        _IncomingStreamWriteDequeueOp->StartDequeue(nullptr, _IncomingStreamWriteDequeueCallback);
    }
}

ktl::StatusCode
RvdLogManagerImp::RvdOnDiskLog::EnqueueCompletedStreamWriteOp(/* [in] */ RvdLogStreamImp::AsyncWriteStream& WriteOpToEnqueue)
{
    return _CompletingStreamWriteLsnOrderedGate->EnqueueOrdered(WriteOpToEnqueue._WriteQueueEntry);
    // Continued @ CompletingStreamWriteLsnOrderedGateCallback()
}

void
RvdLogManagerImp::RvdOnDiskLog::CompletingStreamWriteLsnOrderedGateCallback(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& CompletingSubOp)
//
// Continued from EnqueueCompletedStreamWriteOp()
{
    static_cast<void>(ParentAsync);
    
    if (ktl::status::succeeded(CompletingSubOp.Status()))
    {
        AsyncWriteStreamGate::OrderedDequeueOperation* dequeuedOp;
        dequeuedOp = static_cast<AsyncWriteStreamGate::OrderedDequeueOperation*>(&CompletingSubOp);

        // Allow the dequeued write op to continued 
        ktl::DebugAssert([&] { return !_CompletingStreamWriteLsnOrderedGateDispatched; });
        _CompletingStreamWriteLsnOrderedGateDispatched = true;
        ktl::StatusCode status = dequeuedOp->GetDequeuedItem().Owner->ContinueRecordWriteCompletion();
        _CompletingStreamWriteLsnOrderedGateDispatched = false;
        if (!ktl::status::succeeded(status))
        {
            // Fatal strcuture or write failure - Disable all further LOG file writes
            _IsLogFailed = true;
            KDbgCheckpoint(0, "Log File Failed");
        }

        // Allow rx of next stream write op
        dequeuedOp->Reuse();
        dequeuedOp->StartDequeue(nullptr, _CompletingStreamWriteLsnOrderedGateCallback);
    }
    else
    {
        KDbgCheckpoint(1, "Pump being stopped");
    }
}

ktl::StatusCode
RvdLogManagerImp::RvdOnDiskLog::SetShutdownEvent(/* [in][optional] */ KAsyncEvent* const EventToSignal)
{
    {
        std::lock_guard guard(_ThisLock);
        if ((_ShutdownEvent != nullptr) && (EventToSignal != nullptr))
        {
            return ktl::status::object_name_collision;
        }

        _ShutdownEvent = EventToSignal;
    }

    return ktl::status::success;
}


//** Test support methods
bool
RvdLogManagerImp::RvdOnDiskLog::IsStreamIdValid(/* [in] */ RvdLogStreamId StreamId)
{
    {
        std::lock_guard guard(_ThisLock);
        LogStreamDescriptor* streamPtr = _Streams.PeekHead();

        while (streamPtr != nullptr)
        {
            if (streamPtr->Info.LogStreamId == StreamId)
            {
                return true;
            }

            streamPtr = _Streams.Successor(streamPtr);
        }
    }

    return false;
}

bool
RvdLogManagerImp::RvdOnDiskLog::GetStreamState(
    /* [in] */ RvdLogStreamId StreamId,
    /* [out][optional] */ bool* const IsOpen,
    /* [out][optional] */ bool* const IsClosed,
    /* [out][optional] */ bool* const IsDeleted)
{
    if (IsOpen != nullptr)
    {
        *IsOpen = false;
    }
    if (IsClosed != nullptr)
    {
        *IsClosed = false;
    }
    if (IsDeleted != nullptr)
    {
        *IsDeleted = false;
    }

    {
        std::lock_guard guard(_ThisLock);
        LogStreamDescriptor* streamPtr = _Streams.PeekHead();

        while (streamPtr != nullptr)
        {
            if (streamPtr->Info.LogStreamId == StreamId)
            {
                switch (streamPtr->State)
                {
                    case LogStreamDescriptor::OpenState::Closed:
                        if (IsClosed != nullptr)
                        {
                            *IsClosed = true;
                        }
                        break;

                    case LogStreamDescriptor::OpenState::Opened:
                        if (IsOpen != nullptr)
                        {
                            *IsOpen = true;
                        }
                        break;

                    case LogStreamDescriptor::OpenState::Deleting:
                        if (IsDeleted != nullptr)
                        {
                            *IsDeleted = true;
                        }
                        break;
                }
                return (true);
            }

            streamPtr = _Streams.Successor(streamPtr);
        }
    }

    return false;
}

bool
RvdLogManagerImp::RvdOnDiskLog::IsLogFlushed()
{
    return _CountOfOutstandingWrites == 0;
}

 std::uint32_t
RvdLogManagerImp::RvdOnDiskLog::GetNumberOfStreams()
 {
     std::uint32_t          result = 0;

    {
        std::lock_guard guard(_ThisLock);
        result = _Streams.Count();
    }

    return result;
 }

std::uint32_t
RvdLogManagerImp::RvdOnDiskLog::GetStreams(/* [in] */ std::uint32_t MaxResults, /* [in] */ RvdLogStreamId* Streams)
{
    std::uint32_t               todo = 0;

    {
        std::lock_guard guard(_ThisLock);
        todo = std::min(MaxResults, _Streams.Count());
        LogStreamDescriptor*        nextDesc = _Streams.PeekHead();

        for (std::uint32_t ix = 0; ix < todo; ix++)
        {
            *Streams = nextDesc->Info.LogStreamId;
            Streams++;
            nextDesc = _Streams.Successor(nextDesc);
        }
    }

    return todo;
}

void
RvdLogManagerImp::RvdOnDiskLog::GetPhysicalExtent(/* [out] */ std::int64_t& Lowest, /* [out] */ std::int64_t& NextLsn)
{
    Lowest = _LowestLsn.Get();
    NextLsn = _NextLsnToWrite.Get();
}

std::uint64_t
RvdLogManagerImp::RvdOnDiskLog::RemainingLsnSpaceToEOF()
{
    return _LogFileLsnSpace - (ToFileAddress(_NextLsnToWrite) - RvdDiskLogConstants::BlockSize);
}

ktl::StatusCode
RvdLogManagerImp::RvdOnDiskLog::UnsafeSnapLogState(
    /* [out] */ LogState::SPtr& Result,
    /* [in] */ std::uint32_t const AllocationTag,
    /* [in] */ KAllocator& Allocator)
{
    LogState::SPtr      result;
    Result.Reset();

    ktl::StatusCode    status = LogState::Create(AllocationTag, Allocator, result);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }
    else
    {
        std::uint32_t           numberOfStreams = _Streams.Count();

        try { result->_StreamDescs = std::vector<LogState::StreamDescriptor>(numberOfStreams); }
        catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }

        KMemCpySafe(
            &result->_LogSignature[0], 
            sizeof(result->_LogSignature), 
            &_LogSignature[0], 
            RvdLogRecordHeader::LogSignatureSize);

        result->_LogFileSize = _LogFileSize;
        result->_LogFileLsnSpace = _LogFileLsnSpace;
        result->_MaxCheckPointLogRecordSize = _MaxCheckPointLogRecordSize;
        result->_LogFileFreeSpace = _LogFileFreeSpace;
        result->_LowestLsn = _LowestLsn;
        result->_NextLsnToWrite = _NextLsnToWrite;
        result->_HighestCompletedLsn = _HighestCompletedLsn;
        result->_NumberOfStreams = numberOfStreams;

        LogStreamDescriptor*    currentSDesc = _Streams.PeekHead();
        
        for (std::uint32_t ix = 0; ix < numberOfStreams; ix++)
        {
            ktl::DebugAssert([&] { return currentSDesc != nullptr; });

            LogState::StreamDescriptor& dDesc = result->_StreamDescs[ix];
            LogStreamDescriptor&        sDesc = *currentSDesc;
            bool isCheckpointStream = false;

            dDesc._Info = sDesc.Info;
            dDesc._TruncationPoint = sDesc.TruncationPoint.Get();
            if (sDesc.Info.LogStreamId == RvdDiskLogConstants::CheckpointStreamId())
            {
                result->_HighestCheckpointLsn = sDesc.Info.HighestLsn;
                isCheckpointStream = true;
            }

            // Copy sDesc._AsnIndex contents -> dDesc._AsnIndex
            dDesc._AsnIndex = new (AllocationTag, Allocator) RvdAsnIndex(Allocator);
            if (dDesc._AsnIndex == nullptr)
            {
                status = ktl::status::insufficient_resources;
                break;
            }

            status = dDesc._AsnIndex->Status();
            if (!ktl::status::succeeded(status))
            {
                break;
            }

            if (!isCheckpointStream)
            {
                ktl::DebugAssert([&] { return sDesc.AsnIndex.Validate(); });
                for (RvdAsnIndexEntry::SPtr asnEntry = std::move(sDesc.AsnIndex.UnsafeFirst());
                     asnEntry != nullptr; 
                     asnEntry = std::move(sDesc.AsnIndex.UnsafeNext(asnEntry)))
                {
                    ktl::Invariant(asnEntry->GetDisposition() == RvdLogStream::RecordDisposition::eDispositionPersisted,
                        "asnEntry->GetDisposition() == RvdLogStream::RecordDisposition::eDispositionPersisted");

                    RvdAsnIndexEntry::SPtr          resultEntry;
                    RvdAsnIndexEntry::SavedState    entryState;
                    bool previousIndexEntryWasStored;
                    RvdAsnIndexEntry::SPtr          newEntry = new (AllocationTag, Allocator) RvdAsnIndexEntry(
                        asnEntry->GetAsn(),
                        asnEntry->GetVersion(),
                        asnEntry->GetIoBufferSizeHint(),
                        asnEntry->GetDisposition(),
                        asnEntry->GetLsn());
                
                    if (newEntry == nullptr)
                    {
                        status = ktl::status::insufficient_resources;
                        break;
                    }

                    newEntry->SetLowestLsnOfHigherASNs(asnEntry->GetLowestLsnOfHigherASNs());

                    std::uint64_t dontCare;
                    status = dDesc._AsnIndex->AddOrUpdate(newEntry, resultEntry, entryState, previousIndexEntryWasStored, dontCare);
                    if (!ktl::status::succeeded(status))
                    {
                        break;
                    }
                }

                if (!ktl::status::succeeded(status))
                {
                    break;
                }
            }

            // Copy sDesc._LsnIndex contents -> dDesc._LsnIndex
            dDesc._LsnIndex = new (AllocationTag, Allocator) RvdLogLsnEntryTracker(Allocator);
            if (dDesc._LsnIndex == nullptr)
            {
                status = ktl::status::insufficient_resources;
                break;
            }

            if (!isCheckpointStream)
            {
                std::uint32_t       numberOfLsnEntries = sDesc.LsnIndex.QueryNumberOfRecords();
                for (std::uint32_t ix1 = 0; ix1 < numberOfLsnEntries; ix1++)
                {
                    RvdLogLsn       lsn;
                    std::uint32_t           headerAndMetadataSize;
                    std::uint32_t           ioBufferSize;

                    status = sDesc.LsnIndex.QueryRecord(ix1, lsn, &headerAndMetadataSize, &ioBufferSize);
                    if (!ktl::status::succeeded(status))
                    {
                        break;
                    }

                    status = dDesc._LsnIndex->AddHigherLsnRecord(lsn, headerAndMetadataSize, ioBufferSize);
                    if (!ktl::status::succeeded(status))
                    {
                        break;
                    }
                }

                if (!ktl::status::succeeded(status))
                {
                    break;
                }
            }

            currentSDesc = _Streams.Successor(currentSDesc);
        }

        ktl::DebugAssert([&] { return currentSDesc == nullptr; });
    }

    if (!ktl::status::succeeded(status))
    {
        result = nullptr;
    }

    Result = result;
    return status;
}
    
std::uint64_t
RvdLogManagerImp::RvdOnDiskLog::GetQuotaGateState()
{
    return _StreamWriteQuotaGate->GetFreeQuanta();
}

#pragma prefast(pop)

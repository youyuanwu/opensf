// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#ifdef UNIFY
#define UPASSTHROUGH 1
#endif

#define VERBOSE 1

#include "KtlLogShimKernel.h"
#include <chrono>
#include <thread>

//
// CoalesceRecords
//
const std::uint32_t OverlayStream::CoalesceRecords::_CoalescingLinkageOffset = FIELD_OFFSET(OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext,
                                                                                    _CoalescingListEntry);

const std::uint32_t OverlayStream::CoalesceRecords::_FlushingRecordsLinkageOffset = FIELD_OFFSET(OverlayStream::CoalesceRecords::AsyncFlushingRecordsContext,
                                                                                    _FlushingListEntry);

//
// AsyncReadContext
//
void
OverlayStream::CoalesceRecords::AsyncReadContextCoalesce::OnCompleted(
)
{
    if (_RequestRefAcquired)
    {
        _OverlayStream->ReleaseRequestRef();
        _RequestRefAcquired = false;
    }
}

void
OverlayStream::CoalesceRecords::AsyncReadContextCoalesce::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayStream::CoalesceRecords::AsyncReadContextCoalesce::OperationCompletion);

    switch (_State)
    {
        case Initial:
        {
            std::uint64_t version;

            Status = _CoalesceRecords->FindDataInFlushingRecords(_RecordAsn, _ReadType, version, *_MetaDataBuffer, *_IoBuffer);
            if (ktl::status::succeeded(Status))
            {
                if (_ActualRecordAsn != NULL)
                {
                    *_ActualRecordAsn = _RecordAsn;
                }

                if (_Version != NULL)
                {
                    *_Version = version;
                }

            } else {
                if (Status == STATUS_NOT_FOUND)
                {
                    KDbgCheckpointWDataInformational(_OverlayStream->GetActivityId(), 
                        "OverlayStream::CoalesceRecords::AsyncReadContextCoalesce::FSMContinue", Status, _State, (std::uint64_t)this, _RecordAsn.Get(), _ReadType);
                } else {
                    KTraceFailedAsyncRequest(Status, this, _RecordAsn.Get(), _ReadType);
                }
            }

            Complete(Status);
            break;
        }

        default:
        {
            KInvariant(false);
        }
    }    
}

void
OverlayStream::CoalesceRecords::AsyncReadContextCoalesce::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _RecordAsn.Get());
}

void
OverlayStream::CoalesceRecords::AsyncReadContextCoalesce::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{
    ktl::StatusCode status = Async.Status();

    FSMContinue(status); 
}

void
OverlayStream::CoalesceRecords::AsyncReadContextCoalesce::OnStart(
    )
{
    KInvariant(_State == Initial);

    _RequestRefAcquired = false;
    
    ktl::StatusCode status = _OverlayStream->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }
    _RequestRefAcquired = true;

    //
    // Do not go directly to the FSMContinue() but instead wait on this
    // event that always set. The reason for this is to force the async
    // into the OverlayStream apartment. In this way it will never run
    // in parallel with an Append or Flush. By doing this we know it is
    // safe to look at the currently coalescing record without a lock.
    //
    KAsyncContextBase::CompletionCallback completion(this, &OverlayStream::CoalesceRecords::AsyncReadContextCoalesce::OperationCompletion);
    _WaitContext->StartWaitUntilSet(_OverlayStream.RawPtr(),
                                    completion);
}

void
OverlayStream::CoalesceRecords::AsyncReadContextCoalesce::StartRead(
    /* [in] */ RvdLogAsn,
    /* [out][optional] */ std::uint64_t* const ,
    /* [out] */ KBuffer::SPtr& ,
    /* [out] */ KIoBuffer::SPtr& ,
    /* [in][optional] */ KAsyncContextBase* const ,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback )
{
    KInvariant(false);
}

void
OverlayStream::CoalesceRecords::AsyncReadContextCoalesce::StartRead(
    /* [in] */ RvdLogAsn ,
    /* [in] */ RvdLogStream::AsyncReadContext::ReadType ,
    /* [out][optional] */ RvdLogAsn* const ,
    /* [out][optional] */ std::uint64_t* const ,
    /* [out] */ KBuffer::SPtr& ,
    /* [out] */ KIoBuffer::SPtr& ,
    /* [in][optional] */ KAsyncContextBase* const ,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback )
{
    KInvariant(false);
}

void
OverlayStream::CoalesceRecords::AsyncReadContextCoalesce::StartRead(
    /* [in] */ RvdLogAsn RecordAsn,
    /* [in] */ RvdLogStream::AsyncReadContext::ReadType Type,
    /* [out][optional] */ RvdLogAsn* const ActualRecordAsn,
    /* [out][optional] */ std::uint64_t* const Version,
    /* [out] */ KBuffer::SPtr& MetaDataBuffer,
    /* [out] */ KIoBuffer::SPtr& IoBuffer,
    // ParentAsync is always OverlayStream object to ensure proper ordering
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _State = Initial;
    
    if (ActualRecordAsn != NULL)
    {
        *ActualRecordAsn = RvdLogAsn::Null();
    }

    if (Version != NULL)
    {
        *Version = 0;
    }

    MetaDataBuffer = nullptr;
    IoBuffer = nullptr;
    
    _ReadType = Type;
    _RecordAsn = RecordAsn;
    _ActualRecordAsn = ActualRecordAsn;
    _Version = Version;
    _MetaDataBuffer = &MetaDataBuffer;
    _IoBuffer = &IoBuffer;  
    
    Start(_OverlayStream.RawPtr(), CallbackPtr);
}

OverlayStream::CoalesceRecords::AsyncReadContextCoalesce::~AsyncReadContextCoalesce()
{
}

void
OverlayStream::CoalesceRecords::AsyncReadContextCoalesce::OnReuse(
    )
{
    _WaitContext->Reuse();
}

OverlayStream::CoalesceRecords::AsyncReadContextCoalesce::AsyncReadContextCoalesce(
    /* [in] */ OverlayStream& OS,
    /* [in] */ CoalesceRecords& CR
    )
{
    ktl::StatusCode status;

    status = CR._AlwaysSetEvent.CreateWaitContext(GetThisAllocationTag(), GetThisAllocator(), _WaitContext);
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }
    
    _OverlayStream = &OS;
    _CoalesceRecords = &CR;
    
}

ktl::StatusCode
OverlayStream::CoalesceRecords::CreateAsyncReadContext(
    /* [out] */ AsyncReadContextCoalesce::SPtr& Context
    )
{
    ktl::StatusCode status;
    OverlayStream::CoalesceRecords::AsyncReadContextCoalesce::SPtr context;

    Context = nullptr;

    status = _OverlayStream->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    KFinally([&] { _OverlayStream->ReleaseRequestRef(); });
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncReadContextCoalesce(*_OverlayStream, *this);
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( GetActivityId(), status, this, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}


//
// AsyncAppendOrFlushContext
//
void
OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::CompleteRequest(
    /* [in] */ ktl::StatusCode Status
    )
{
    Complete(Status);
}

void
OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::OnCompleted(
)
{
    _DestagingWriteContext = nullptr;
    
    _RecordMetadataBuffer = nullptr;
    _RecordIoBuffer = nullptr;
    _LLSource.Clear();

    if (_CoalesceIoBuffer)
    {
        _ThrottledAllocator->FreeKIoBuffer(GetActivityId(), _CoalesceIoBuffer->QuerySize());
    }
    _CoalesceIoBuffer = nullptr;

    if (_RequestRefAcquired)
    {
        _OverlayStream->ReleaseRequestRef();
        _RequestRefAcquired = false;
    }
}

void
OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::AppendFSMContinue(
    /* [in] */ ktl::StatusCode Status
)
{
    OverlayStream::CoalesceRecords::AsyncFlushingRecordsContext::SPtr flushingRecordsContext = _CoalesceRecords->GetFlushingRecordsContext();
            
    KAsyncContextBase::CompletionCallback completion(this, &OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::OperationCompletion);

    //
    // FSM is entered only when it is this async's turn to run. All
    // asyncs (Append and Flush) run within the same apartment and so
    // only one can be active at one time. Furthermore, asyncs are not
    // dispatched to their FSM until all asyncs that were received
    // previously have finished their work. In the case of AppendAsync
    // this is completing the copying of data into the coalescing
    // record; this may or may not cause the async to be completed. In
    // the case where the async isn't completed (due to the fact that
    // the coalescing record has not yet been flushed) the async will
    // be placed on the _CoalescingWrite list. When that coalescing
    // record is flushed then the async is completed. The functionality
    // for only allowing one async to run to finish at a time is
    // implemented by use of an AsyncEvent and keeping the waiting
    // asyncs on the _WaitingCoalescingWrite list. See OnStart() method
    // for this implementation.
    //

#ifdef UDRIVER
    KDbgCheckpointWData(GetActivityId(), "AppendFSMContinue", Status,
        (std::uint64_t)_AppendState,
        (std::uint64_t)this,
        (std::uint64_t)_LLSource.GetStreamBlockHeader() ? _LLSource.GetStreamBlockHeader()->StreamOffset : 0,
        (std::uint64_t)_LLSource.GetStreamBlockHeader() ? _LLSource.GetStreamBlockHeader()->HighestOperationId : 0);
#endif
    
    KInvariant((_AppendState == AppendState::AppendWritingDirectly) || (_CoalesceRecords->IsCurrentlyExecuting(*this)));

    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _AppendState, 0);
        // Fall through and let the individual states handle errors
    }

    switch (_AppendState)
    {
        case AppendState::AppendInitial:
        {
            //
            // Move the reservation from AppendContext into the CoalesceRecord. Reservation will be relieved when the
            // CoalesceRecord containing this data is actually flushed.
            //          
            _CoalesceRecords->AddReserveToUse(_ReserveToUse);

            //
            // Prepare the source record for copy
            //
            std::uint32_t coreLoggerOffset = _DedicatedLogContainer->QueryUserRecordSystemMetadataOverhead();
            _LLSource.Initialize(coreLoggerOffset, coreLoggerOffset, *_RecordMetadataBuffer, _RecordIoBuffer.RawPtr());
            Status = _LLSource.InitializeExisting(false);

            if (! ktl::status::succeeded(Status))
            {
                //
                // This async has an error, complete it and kick off next one
                //
                KTraceFailedAsyncRequest(Status, this, _AppendState, 0);

                //
                // Reserve has been given to the _CoalesceRecords which will use it up on the next flush
                //
                _ReserveToUse = 0;

                //
                // Start the next operation and fail this one
                //
                _CoalesceRecords->RemoveWriteFromWaitingList(*this);
                _CoalesceRecords->StartNextWrite();
                Complete(Status);
                return;
            }
            _LLSource.InitializeSourceForCopy();

#ifdef UDRIVER
            KDbgCheckpointWData(GetActivityId(), "OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::FSMContinue AcceptRecord", Status,
                (std::uint64_t)(((std::uint32_t)_ForceFlush * 0x100000000) + _LLSource.GetDataSize()),
                (std::uint64_t)this,
                (std::uint64_t)_LLSource.GetStreamBlockHeader()->StreamOffset,
                (std::uint64_t)_LLSource.GetStreamBlockHeader()->HighestOperationId);

            KDbgCheckpointWData(GetActivityId(), "OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::FSMContinue CoalesceState", Status,
                (std::uint64_t)_CoalesceRecords->GetDestinationDataSize(),
                (std::uint64_t)this,
                (std::uint64_t)_CoalesceRecords->GetDestinationStreamBlockHeader() ? _CoalesceRecords->GetDestinationStreamBlockHeader()->StreamOffset : 0,
                (std::uint64_t)_CoalesceRecords->GetDestinationStreamBlockHeader() ? _CoalesceRecords->GetDestinationStreamBlockHeader()->HighestOperationId : 0);
#endif
            
            _KIoBufferAllocationOffset = 0;

            if (_ForceFlush &&
                ((! flushingRecordsContext) ||
                 (flushingRecordsContext->IsCoalesceWritesEmpty())))
            {
                //
                // If the write is one where it should be force flushed and there is nothing being coalesced
                // then it is easiest to skip to just writing this record directly. Take back the reserve so it can 
                // be used on the direct write and free up any memory allocated from the pool
                //
                _CoalesceRecords->SubtractReserveToUse(_ReserveToUse);

                _AppendState = AppendState::AppendPerformDirectWrite;
                goto PerformDirectWrite;
            }

            //
            // Reserve has been given to the coalesce record
            //
            _ReserveToUse = 0;

            _AppendState = AppendState::AppendCopyRecordData;
            // Fall through
        }

        case AppendState::AppendCopyRecordData:
        {
 CopyRecordData:
            if (! _CoalesceRecords->_MetadataBufferX) 
            {
                //
                // Initialize new CoaleceRecords buffers if needed. This allocates the metadata buffer
                // but not any Io buffers.
                //
                KInvariant(! flushingRecordsContext);

                Status = _CoalesceRecords->Initialize();

                if (! ktl::status::succeeded(Status))
                {
                    //
                    // If we hit an error then fail the async and start the next one
                    //
                    KTraceFailedAsyncRequest(Status, this, _AppendState, 0);
                    _CoalesceRecords->RemoveWriteFromWaitingList(*this);
                    _CoalesceRecords->StartNextWrite();
                    Complete(Status);
                    return;
                }

                flushingRecordsContext = _CoalesceRecords->GetFlushingRecordsContext();
            }

            //
            // Update destination and verify source headers
            //
            KLogicalLogInformation::StreamBlockHeader* sourceStreamBlockHeader = _LLSource.GetStreamBlockHeader();
            KLogicalLogInformation::StreamBlockHeader* destinationStreamBlockHeader = _CoalesceRecords->GetDestinationStreamBlockHeader();

#ifdef UDRIVER
            KDbgCheckpointWData(GetActivityId(),
                                "OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::FSMContinue CoalesceState2", Status,
                                (std::uint64_t)_LLSource.GetDataConsumed(),
                                (std::uint64_t)this,
                                (std::uint64_t)destinationStreamBlockHeader ? destinationStreamBlockHeader->StreamOffset : 0,
                                (std::uint64_t)destinationStreamBlockHeader ? destinationStreamBlockHeader->HighestOperationId : 0);
#endif
            if (destinationStreamBlockHeader->StreamOffset == 0)
            {
                //
                // For first record setup the stream offset in the coalesced record header
                //
                _CoalesceRecords->UpdateDestinationHeaderInformation(sourceStreamBlockHeader->StreamOffset + _LLSource.GetDataConsumed(),
                                                                     sourceStreamBlockHeader->HighestOperationId,
                                                                     sourceStreamBlockHeader->HeadTruncationPoint);
            }
            else
            {
                //
                // For subsequent records, verify that the stream offsets are contiguous and that the 
                // operation id is increasing sequentially
                //
                std::uint64_t nextStreamOffset = destinationStreamBlockHeader->StreamOffset +
                                             _CoalesceRecords->GetDestinationDataSize();

                if (nextStreamOffset != sourceStreamBlockHeader->StreamOffset)
                {
                    //
                    // If we hit an error then fail the flushing and current asyncs and start the next one
                    //
                    KTraceFailedAsyncRequest(Status, this, nextStreamOffset, _LLSource.GetStreamBlockHeader()->StreamOffset);
                    flushingRecordsContext->CompleteFlushingAsyncs(Status);
                    flushingRecordsContext = nullptr;
                    _CoalesceRecords->ResetFlushingRecordsContext();                    
                    _CoalesceRecords->ClearDestination();

                    _CoalesceRecords->RemoveWriteFromWaitingList(*this);
                    _CoalesceRecords->StartNextWrite();
                    Complete(Status);
                    return;
                }

                if ((destinationStreamBlockHeader->HighestOperationId + 1) != sourceStreamBlockHeader->HighestOperationId)
                {
                    //
                    // If we hit an error then fail the flushing and current asyncs and start the next one
                    //
                    KTraceFailedAsyncRequest(Status, this, destinationStreamBlockHeader->HighestOperationId + 1,
                                             sourceStreamBlockHeader->HighestOperationId);
                    flushingRecordsContext->CompleteFlushingAsyncs(Status);
                    flushingRecordsContext = nullptr;
                    _CoalesceRecords->ResetFlushingRecordsContext();                    
                    _CoalesceRecords->ClearDestination();

                    _CoalesceRecords->RemoveWriteFromWaitingList(*this);
                    _CoalesceRecords->StartNextWrite();
                    Complete(Status);
                    return;
                }
            }

#ifdef UDRIVER
            KDbgCheckpointWData(GetActivityId(),
                                "OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::FSMContinue CoalesceState3", Status,
                                (std::uint64_t)_CoalesceRecords->GetDestinationDataSize(),
                                (std::uint64_t)this,
                                (std::uint64_t)destinationStreamBlockHeader ? destinationStreamBlockHeader->StreamOffset : 0,
                                (std::uint64_t)destinationStreamBlockHeader ? destinationStreamBlockHeader->HighestOperationId : 0);

            KDbgCheckpointWData(GetActivityId(),
                                "OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::FSMContinue UpdateCoalesceRecord", Status,
                                (std::uint64_t)_CoalesceRecords->GetDestinationDataSize(),
                                (std::uint64_t)this,
                                (std::uint64_t)destinationStreamBlockHeader->StreamOffset,
                                (std::uint64_t)destinationStreamBlockHeader->HighestOperationId);
#endif

            //
            // Assign part of _CoalesceIoBuffer to _CoalesceRecords so that we can build the coalesce buffers
            //
            std::uint32_t sizeToAssign;
            std::uint32_t ioBufferSpaceLeftInDestination = _CoalesceRecords->GetDestinationFullRecordSpaceLeft();

            if (_CoalesceIoBuffer)
            {
                if (_LLSource.GetDataLeftInSource() > _CoalesceRecords->GetSpaceLeftInDestination())
                {
                    //
                    // There is not enough room in the destination for
                    // the whole record so move ownership of the buffer
                    // from the AppendAsync into the CoalesceBuffer
                    //
                    if (_LLSource.GetDataLeftInSource() <= ioBufferSpaceLeftInDestination)
                    {
                        //
                        // Source record would completely fit into destination buffer so assign the whole _CoalesceIoBuffer
                        // to the _CoalesceBuffer
                        //
                        sizeToAssign = _CoalesceIoBuffer->QuerySize() - _KIoBufferAllocationOffset;
                        if (sizeToAssign > ioBufferSpaceLeftInDestination)
                        {
                            sizeToAssign = ioBufferSpaceLeftInDestination;
                        }
                        KInvariant((sizeToAssign + _CoalesceRecords->GetSpaceLeftInDestination()) >= _LLSource.GetDataLeftInSource());
                    } 
                    else 
                    {
                        //
                        // Source record will not completely fit into destination and so we need to break up the
                        // allocation into part for this coalesce record and then part for next coalesce record
                        //
                        sizeToAssign = ioBufferSpaceLeftInDestination;
                    }

#ifdef UDRIVER
                    KDbgCheckpointWData(GetActivityId(),
                        "ExtendIoBuffer", Status,
                        (std::uint64_t)_CoalesceRecords->GetIoBufferOffsetInDestination(),
                        (std::uint64_t)this,
                        (std::uint64_t)_KIoBufferAllocationOffset,
                        (std::uint64_t)sizeToAssign);
#endif

                    Status = _CoalesceRecords->ExtendDestinationIoBuffer(*_CoalesceIoBuffer,
                                                                         _KIoBufferAllocationOffset,
                                                                         sizeToAssign);
                    if (! ktl::status::succeeded(Status))
                    {
                        KTraceFailedAsyncRequest(Status, this, _KIoBufferAllocationOffset, sizeToAssign);
                        flushingRecordsContext->CompleteFlushingAsyncs(Status);
                        flushingRecordsContext = nullptr;
                        _CoalesceRecords->ResetFlushingRecordsContext();                    
                        _CoalesceRecords->ClearDestination();

                        _CoalesceRecords->RemoveWriteFromWaitingList(*this);
                        _CoalesceRecords->StartNextWrite();
                        Complete(Status);
                        return;
                    }

                    _KIoBufferAllocationOffset += sizeToAssign;
                } else {
                    //
                    // Since the entire record can be accomodated in
                    // the CoalesceBuffer then there is no need to use
                    // the buffer passed.
                    //
                    _ThrottledAllocator->FreeKIoBuffer(GetActivityId(), _CoalesceIoBuffer->QuerySize());
                    _CoalesceIoBuffer = nullptr;
                }
            }
            //
            // Copy from source to destination. Note that the
            // destination buffer may be full if the incoming buffer
            // exactly fits to the 4K boundary even if the buffer is
            // not at the maximum record size. This is fine as we still
            // write a record with no wasted space.
            //
            bool isDestinationFull = _CoalesceRecords->DestinationCopyFrom(_LLSource);

            //
            // The coalescing buffer is full or the incoming buffer is empty or both
            //
            bool isRecordEmpty = (_LLSource.GetDataLeftInSource() == 0);

            //
            // We may want to force an early flush if we are under
            // pressure (shared log usage or memory) and we won't waste
            // too many bytes on disk.
            //
            // TODO: make _MaxBytesPaddingWhenUnderPressure a config
            // value
            bool flushEarly = (_OverlayStream->IsUnderPressureToFlush() &&
                                  (_CoalesceRecords->GetSpaceLeftInDestination() < _MaxBytesPaddingWhenUnderPressure));

            bool isThisFlushing = isDestinationFull ||
                                     _ForceFlush ||
                                     flushEarly;

            if (isRecordEmpty)
            {
                //
                // The incoming record has been completely consumed, update the coalesced record to use the 
                // highest operation id and latest head truncation point
                //
                destinationStreamBlockHeader->HighestOperationId = sourceStreamBlockHeader->HighestOperationId;
                destinationStreamBlockHeader->HeadTruncationPoint = sourceStreamBlockHeader->HeadTruncationPoint;
                if (_LLSource.GetRecordMarkerPlusOne() != 0)
                {
                    std::uint32_t coalescedRecordMarkerPlusOne =
                        (std::uint32_t)((_LLSource.GetStreamOffset() + _LLSource.GetDataSize()) -
                                _CoalesceRecords->GetDestinationStreamOffset()) + 1;
                    _CoalesceRecords->SetRecordMarkerPlusOne(coalescedRecordMarkerPlusOne);

                }
            }

            if (isThisFlushing)
            {
                //
                // Coalescing record is full or record written with
                // force flush flag set so initiate flush
                //
                _AppendState = AppendState::AppendFlushInProgress;

                Status = _CoalesceRecords->PrepareRecordForWrite();
                if (! ktl::status::succeeded(Status))
                {
                    //
                    // There was an error getting the coalesce buffer ready, fail this and all async flushing
                    //
                    KTraceFailedAsyncRequest(Status, this, _AppendState, 0);
                    flushingRecordsContext->CompleteFlushingAsyncs(Status);
                    flushingRecordsContext = nullptr;
                    _CoalesceRecords->ResetFlushingRecordsContext();                    
                    _CoalesceRecords->ClearDestination();

                    _CoalesceRecords->RemoveWriteFromWaitingList(*this);
                    _CoalesceRecords->StartNextWrite();

                    Complete(Status);
                    return;
                }

                //
                // Compute the amount of reservation that will be needed for the data that has not been moved into the
                // coalesce record. 
                //
                std::uint64_t reserveToSave;

                reserveToSave = KLoggerUtilities::RoundUpTo4K(_LLSource.GetDataLeftInSource());
                KInvariant(reserveToSave <= _CoalesceRecords->GetReserveToUse());

                _ReserveBeingUsed = _CoalesceRecords->GetReserveToUse() - reserveToSave;

                if (isRecordEmpty)
                {
                    //
                    // If we are done with this record then add to the list of records
                    //
                    _LLSource.Clear();
                    _CoalesceRecords->RemoveWriteFromWaitingList(*this);
                    _DestagingWriteContext->SetOrResetTruncateOnCompletion(false);
                    flushingRecordsContext->AppendCoalescingWrite(this);
                }

                //
                // Flush the records being coalesced. This runs in an independent apartment and provides
                // no completion notification back to the AppendAsync.
                // Take a copy of _CoalesceRecords since after flush
                // below the this pointer may no longer be valid as
                // this will be completed asynchronous to the routine.
                //
                CoalesceRecords::SPtr coalesceRecords = _CoalesceRecords;

                coalesceRecords->SubtractReserveToUse(_ReserveBeingUsed);

                KDbgCheckpointWDataInformational(GetActivityId(),
                                    "OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext Flush", Status,
                                    (std::uint64_t)(((_ForceFlush ? 1 : 0) + (flushEarly ? 2 : 0)) * 0x100000000) +
                                                destinationStreamBlockHeader->DataSize,
                                    (std::uint64_t)this,
                                    (std::uint64_t)destinationStreamBlockHeader->StreamOffset,
                                    (std::uint64_t)destinationStreamBlockHeader->HighestOperationId);

                coalesceRecords->InsertCurrentFlushingRecordsContext();
                flushingRecordsContext->StartFlushRecords(_ReserveBeingUsed,
                                                          NULL,
                                                          NULL);

                //
                // NOTE: if isRecordEmpty then this pointer is not valid
                //

                flushingRecordsContext = nullptr;

                coalesceRecords->ClearDestination();

                //
                // Clear the record being flushed from the _CoalesceRecord so a new one can be started while
                // the write is in progress
                //
                coalesceRecords->Clear();

                if (isRecordEmpty)
                {
                    //
                    // If we are done with this record then we can go ahead and start next
                    //
                    coalesceRecords->StartNextWrite();


                    // !!!!! Did not free _RecordIoBuffer !!!!!
                    
                    return;
                }
                else
                {
                    //
                    // Otherwise there is more data to be harvested from the record so start copying it into the next buffer. 
                    //
                    goto CopyRecordData;
                }
            }
            else 
            {
                KInvariant(isRecordEmpty);

                //
                // This async has finished its work and will be waiting for it to be flushed. Move from the waiting list
                // to the Coalescing list and then start the next async. Finally restart the periodic flush timer.
                //
                _AppendState = AppendState::AppendWaitForFlush;
                _RecordMetadataBuffer = nullptr;
                _RecordIoBuffer = nullptr;

                _LLSource.Clear();
                _CoalesceRecords->RemoveWriteFromWaitingList(*this);
                _DestagingWriteContext->SetOrResetTruncateOnCompletion(false);
                flushingRecordsContext->AppendCoalescingWrite(this);

                _CoalesceRecords->StartNextWrite();
                _CoalesceRecords->RestartPeriodicTimer();
            }

            break;
        }

        case AppendState::AppendFlushInProgress:
        {
            //
            // Should never get here
            //
            KInvariant(false);
            break;
        }

        case AppendState::AppendPerformDirectWrite:
        {
            //
            // In this case the write had the ForceFlush flag set and there was nothing to be coalesced. So just
            // need to pass through the write
            //
PerformDirectWrite:
            _AppendState = AppendState::AppendWritingDirectly;

            //
            // Since the record is being written directly we do not need the buffer
            //
            if (_CoalesceIoBuffer)
            {
                _ThrottledAllocator->FreeKIoBuffer(GetActivityId(), _CoalesceIoBuffer->QuerySize());
                _CoalesceIoBuffer = nullptr;
            }

            // !!!!! Does not free _RecordIoBuffer !!!!!
            
            //
            // Include this on the Independent Write list in case we
            // get a read while this is outstanding
            //            
            _CoalesceRecords->RemoveWriteFromWaitingList(*this);
            _CoalesceRecords->AddWriteToIndependentList(*this);
            
            _DedicatedWrite->StartReservedWrite(
                _ReserveToUse,
                _LLSource.GetStreamOffset(),
                _LLSource.GetVersion(),
                _RecordMetadataBuffer,
                _RecordIoBuffer,
                this,
                completion);

            _CoalesceRecords->StartNextWrite();

            break;
        }

        case AppendState::AppendWritingDirectly:
        {
            _CoalesceRecords->RemoveWriteFromIndependentList(*this);
            Complete(Status);
            return;
        }

        default:
        {
            KInvariant(false);
        }
    }
}

void
OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::FlushFSMContinue(
    /* [in] */ ktl::StatusCode Status
)
{
    OverlayStream::CoalesceRecords::AsyncFlushingRecordsContext::SPtr flushingRecordsContext = _CoalesceRecords->GetFlushingRecordsContext();
    
    KAsyncContextBase::CompletionCallback completion(this, &OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::OperationCompletion);

    //
    // FSM is entered only when it is this async's turn to run. All
    // asyncs (Append and Flush) run within the same apartment and so
    // only one can be active at one time. Furthermore, asyncs are not
    // dispatched to their FSM until all asyncs that were received
    // previously have finished their work. In the case of the
    // FlushAsync, this is when any coalesce record is fully flushed.
    // The functionality for only allowing one async to run to finish at a time is
    // implemented by use of an AsyncEvent and keeping the waiting
    // asyncs on the _WaitingCoalescingWrite list. See OnStart() method
    // for this implementation.
    //
    
    KInvariant(_CoalesceRecords->IsCurrentlyExecuting(*this));

    KDbgCheckpointWDataInformational(GetActivityId(),
                        "OverlayStream::CoalesceRecords::AsyncFlushContext::FSMContinue", Status,
                        (std::uint64_t)_FlushState,
                        (std::uint64_t)this,
                        (std::uint64_t)_CoalesceRecords->GetDestinationStreamBlockHeader() ? _CoalesceRecords->GetDestinationStreamBlockHeader()->StreamOffset : 0,
                        (std::uint64_t)_CoalesceRecords->GetDestinationStreamBlockHeader() ? _CoalesceRecords->GetDestinationStreamBlockHeader()->HighestOperationId : 0);
    
    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _FlushState, _CoalesceRecords->GetReserveToUse());
    }

    switch (_FlushState)
    {
        case FlushState::FlushInitial:
        {
            //
            // If closing then flush can only occur when all records
            // are processed and no more are waiting.
            //
            if ((! flushingRecordsContext) ||
                (flushingRecordsContext->IsCoalesceWritesEmpty()))
            {
                if (_IsClosing)
                {
                    KInvariant(_CoalesceRecords->GetWaitingCoalescingWritesCount() == 1);
                
                    if (_CoalesceRecords->GetReserveToUse() > 0)
                    {
                        //
                        // If there is any extra reservation held then it needs to be released
                        //
                        _FlushState = FlushState::FlushWaitForReservationRelease;

                        _CoalesceRecords->SetReserveToUse(0);
                        _DedicatedReservation->StartUpdateReservation(-1 * _CoalesceRecords->GetReserveToUse(),
                                                                     _OverlayStream.RawPtr(),
                                                                     completion);

                        return;
                    }
                }
                
                //
                // Nothing to flush and no reservation held
                //
                _CoalesceRecords->RemoveWriteFromWaitingList(*this);
                _CoalesceRecords->StartNextWrite();
               
                Complete(STATUS_SUCCESS);
                return;
            }

            //
            // Flush anything being coalesced so far and use up all reservation held
            //
            _FlushState = FlushState::FlushWaitForFlush;

            Status = _CoalesceRecords->PrepareRecordForWrite();
            if (! ktl::status::succeeded(Status))
            {                
                KTraceFailedAsyncRequest(Status, this, _FlushState, 0);

                flushingRecordsContext->CompleteFlushingAsyncs(Status);
                flushingRecordsContext = nullptr;
                _CoalesceRecords->ResetFlushingRecordsContext();
                _CoalesceRecords->ClearDestination();
                
                _CoalesceRecords->RemoveWriteFromWaitingList(*this);
                _CoalesceRecords->StartNextWrite();
                
                Complete(Status);
                return;
            }

#ifdef UDRIVER
            KDbgCheckpointWData(GetActivityId(),
                                "OverlayStream::CoalesceRecords::AsyncFlushContext::FSMContinue PerformWrite", Status,
                                (std::uint64_t)_CoalesceRecords->GetReserveToUse(),
                                (std::uint64_t)this,
                                (std::uint64_t)_CoalesceRecords->GetDestinationStreamBlockHeader()->StreamOffset,
                                (std::uint64_t)_CoalesceRecords->GetDestinationStreamBlockHeader()->HighestOperationId);
#endif
            _CoalesceRecords->RemoveWriteFromWaitingList(*this);
            flushingRecordsContext->AppendCoalescingWrite(this);

            //
            // Flush the records being coalesced. This runs in an independent apartment and provides
            // no completion notification back to the AppendAsync. 
            //
            CoalesceRecords::SPtr coalesceRecords = _CoalesceRecords;

            coalesceRecords->SetReserveToUse(0);

            coalesceRecords->InsertCurrentFlushingRecordsContext();
            flushingRecordsContext->StartFlushRecords(coalesceRecords->GetReserveToUse(),
                                                      NULL,
                                                      NULL);
            //
            // NOTE: this ptr is no longer be valid as it was added to
            //       _CoalescingWrites list and may be completed
            //

            flushingRecordsContext = nullptr;
            coalesceRecords->ClearDestination();

            coalesceRecords->Clear();

            coalesceRecords->StartNextWrite();
            return;
        }

        case FlushState::FlushWaitForFlush:
        {
            //
            // Should never get here
            //
            KInvariant(false);
        }

        case FlushState::FlushWaitForReservationRelease:
        {
            // CONSIDER: What to do if release reserve fails ?

            _CoalesceRecords->RemoveWriteFromWaitingList(*this);
            _CoalesceRecords->StartNextWrite();
            Complete(Status);
            return;
        }


        default:
        {
            KInvariant(false);
        }
    }
}

void
OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::OnCancel(
)
{
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
)
{
    ktl::StatusCode status = Async.Status();

    if (_AppendState == Unassigned)
    {
        FlushFSMContinue(status);
    }
    else
    {
        AppendFSMContinue(status);
    }
}

void
OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::WaitToRunContext(
    )
{
    KAsyncContextBase::CompletionCallback completion(this,
                                                     &OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::OperationCompletion);

    //
    // First thing is to add this async to the waiting list and then wait until it is time for it to run. The
    // requirement is that these Asyncs must run to completion in order, that is, if async A is running and
    // in the middle of flushing to disk, async B should not sneak in while disk write in progress. To enforce this,
    // each async will add itself to the _WaitingCoalescingWrites list and wait on the event
    // emedded in async. If the list was empty AddWriteToWaitingList will set the event right away. If the list
    // is not empty then there is another async running and so this async will wait for its turn.
    //
    // CONSIDER: We could use a more fancy data structure which would reorder
    //           writes that are out of order and allow out of order writes
    //
    _CoalesceRecords->AddWriteToWaitingList(*this);

    //
    // Only set event after adding to waiting list since we do not want
    // shared write to completed until the record is placed on the list
    // and thus can be read
    //
    if (_DestagingWriteContext)
    {
        _DestagingWriteContext->SetDedicatedCoalescedEvent();
    }
    
    _WaitContext->StartWaitUntilSet(_OverlayStream.RawPtr(),
                                    completion);
}

void
OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::OnStart(
    )
{
    ktl::StatusCode status = STATUS_SUCCESS;

    KInvariant((_AppendState == AppendState::AppendInitial) || (_FlushState == FlushState::FlushInitial));
    _RequestRefAcquired = false;
    KFinally([&] {
        if (! ktl::status::succeeded(status))
        {
            if (_DestagingWriteContext)
            {
                _DestagingWriteContext->SetDedicatedCoalescedEvent();
            }
            Complete(status);
        }
    });

    if (IsAppendContext())
    {
        //
        // Prepare the source record for copy
        //
        std::uint32_t coreLoggerOffset = _DedicatedLogContainer->QueryUserRecordSystemMetadataOverhead();
        _LLSource.Initialize(coreLoggerOffset, coreLoggerOffset, *_RecordMetadataBuffer, _RecordIoBuffer.RawPtr());
        status = _LLSource.InitializeExisting(false);

        if (! ktl::status::succeeded(status))
        {
            //
            // This async has an error, complete it and kick off next one
            //
            KTraceFailedAsyncRequest(status, this, _AppendState, 0);
            return;
        }
        _LLSource.InitializeSourceForCopy();
    }   
    
    if ((_AppendState == AppendState::AppendInitial) || ((_FlushState == FlushState::FlushInitial) && (! _IsClosing)))
    {
        if (_CoalesceRecords->IsClosing())
        {
            //
            // Do not accept any new operations once the stream is being flushed for closing
            //
            status = STATUS_OBJECT_NO_LONGER_EXISTS;
            KTraceFailedAsyncRequest(status, this, 0, 0);
            return;
        }
        
        status = _OverlayStream->TryAcquireRequestRef();
        if (! ktl::status::succeeded(status))
        {
            return;
        }
        _RequestRefAcquired = true;
    }
    
    WaitToRunContext();
}


void
OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::StartAppend(
    /* [in] */ KBuffer& RecordMetadataBuffer,
    /* [in] */ KIoBuffer& RecordIoBuffer,
    /* [in] */ std::uint64_t ReserveToUse,
    /* [in] */ bool ForceFlush,
    /* [in][optional] */ KIoBuffer* CoalesceIoBuffer,
    /* [in] */ AsyncDestagingWriteContextOverlay& DestagingWriteContext,
    // ParentAsync is always OverlayStream object to ensure proper ordering
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _AppendState = AppendState::AppendInitial;
    _FlushState = FlushState::FlushUnassigned;

    _RecordMetadataBuffer = &RecordMetadataBuffer;
    _RecordIoBuffer = &RecordIoBuffer;
    _ReserveToUse = ReserveToUse;
    _CoalesceIoBuffer = CoalesceIoBuffer;
    _DestagingWriteContext = &DestagingWriteContext;
    if (_OverlayStream->IsDisableCoalescing())
    {
        _ForceFlush = true;
    }
    else 
    {
        _ForceFlush = ForceFlush;
    }

    Start(_OverlayStream.RawPtr(), CallbackPtr);
}

void
OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::StartFlush(
    /* [in] */ bool IsClosing,
    // ParentAsync is always OverlayStream object to ensure proper ordering
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _FlushState = FlushState::FlushInitial;
    _AppendState = AppendState::AppendUnassigned;

    _IsClosing = IsClosing;
    Start(_OverlayStream.RawPtr(), CallbackPtr);
}


OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::~AsyncAppendOrFlushContext()
{
}

void
OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::OnReuse(
)
{
    _AppendState = AppendState::AppendUnassigned;
    _FlushState = FlushState::FlushUnassigned;
    
    _DedicatedWrite->Reuse();
    _DedicatedReservation->Reuse();
    _WaitContext->Reuse();

    _DestagingWriteContext = nullptr;
}

OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::AsyncAppendOrFlushContext(
    /* [in] */ OverlayStream& OS,
    /* [in] */ CoalesceRecords& CR,
    /* [in] */ RvdLog& DedicatedLogContainer,
    /* [in] */ RvdLogStream& DedicatedLogStream,
    /* [in] */ ThrottledKIoBufferAllocator& ThrottledAllocator
    ) :
        _OverlayStream(&OS),
        _CoalesceRecords(&CR),
        _DedicatedLogContainer(&DedicatedLogContainer),
        _DedicatedLogStream(&DedicatedLogStream),
        _ThrottledAllocator(&ThrottledAllocator),
        _AsyncEvent(false,    // IsManualReset
                    false)    // Initial state

{
    ktl::StatusCode status;

    status = _DedicatedLogStream->CreateAsyncWriteContext(_DedicatedWrite);
    if (! ktl::status::succeeded(status))
    {
        KTraceOutOfMemory(GetActivityId(), status, this, 0, 0);
        SetConstructorStatus(status);
        return;
    }
    
    status = _DedicatedLogStream->CreateUpdateReservationContext(_DedicatedReservation);
    if (! ktl::status::succeeded(status))
    {
        KTraceOutOfMemory(GetActivityId(), status, this, 0, 0);
        SetConstructorStatus(status);
    }

    status = _AsyncEvent.CreateWaitContext(GetThisAllocationTag(), GetThisAllocator(), _WaitContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceOutOfMemory(GetActivityId(), status, this, 0, 0);
        SetConstructorStatus(status);
        return;
    }

    _AppendState = AppendState::AppendUnassigned;
    _FlushState = FlushState::FlushUnassigned;
   
    _ReserveToUse = 0;
    _IsClosing = false;
}

ktl::StatusCode
OverlayStream::CoalesceRecords::CreateAsyncAppendOrFlushContext(
    /* [out] */ AsyncAppendOrFlushContext::SPtr& Context
)
{
    ktl::StatusCode status;
    OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::SPtr context;

    Context = nullptr;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncAppendOrFlushContext(*_OverlayStream,
                                                                                         *this,
                                                                                         *_DedicatedLogContainer,
                                                                                         *_DedicatedLogStream,
                                                                                         *_ThrottledAllocator);
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory(_OverlayStream->GetActivityId(), status, 0, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = std::move(context);

    return(STATUS_SUCCESS);
}


std::uint32_t OverlayStream::CoalesceRecords::ComputeIoBufferNeeded(
    /* [in] */ std::uint32_t RecordDataSize
)
{
    std::uint32_t ioBufferNeeded = 0;

    //
    // Round up to the extent size
    //
    ioBufferNeeded = ((RecordDataSize) +
                        (ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::_AllocationExtentSize-1)) &
                        (~(ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::_AllocationExtentSize-1));
    
    return(ioBufferNeeded);
}

#if defined(UDRIVER) || defined(UPASSTHROUGH)
void
OverlayStream::CoalesceRecords::ForcePeriodicFlush(
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    //
    // Make sure periodic flush is manually disabled
    //
    KInvariant(_PeriodicFlushInProgress == -1);

    _PeriodicFlushContext->Reuse();
    _PeriodicFlushContext->StartFlush(false, CallbackPtr);
}
#endif

void
OverlayStream::CoalesceRecords::StartPeriodicFlush()
{
    ktl::StatusCode status;

    //
    // Take service activity to represent the outstanding periodic
    // flush. It is released when the flush completes.
    //
    status = _OverlayStream->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        //
        // If this fails then we are closing
        //
        KTraceFailedAsyncRequest(status, _OverlayStream.RawPtr(), (std::uint64_t)this, 0);
        return;
    }   
    
    KAsyncContextBase::CompletionCallback periodicFlushCompletion(this,
                                                                  &OverlayStream::CoalesceRecords::PeriodicFlushCompletion);
    
    std::int32_t flushInProgress = 0;
    if (_PeriodicFlushInProgress.compare_exchange_strong(flushInProgress, 1))
    {
        //
        // Only one periodic flush should be in progress at one time
        //
        _PeriodicFlushContext->Reuse();         
        _PeriodicFlushContext->StartFlush(false, periodicFlushCompletion);
    } else {
        //
        // Since there is currently a periodic flush in progress,
        // we cannot kick off another one. So set the flag to
        // indicate that when the current periodic flush completes,
        // that it needs to turn around and perform another flush
        //
        KDbgCheckpointWDataInformational(_OverlayStream->GetActivityId(),
            "Delayed Periodic Flush", STATUS_SUCCESS,
            (std::uint64_t)flushInProgress,
            (std::uint64_t)this,
            (std::uint64_t)0,
            (std::uint64_t)0);

        ++_PeriodicFlushOnCompletion;

        //
        // Release activity taken in StartPeriodicFlush()
        //
        _OverlayStream->ReleaseRequestRef();    
    }
}

void
OverlayStream::CoalesceRecords::PeriodicFlushCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{       
    //
    // On exit, release ref take in StartPeriodicFlush()
    //
    KFinally([&] { _OverlayStream->ReleaseRequestRef();  });
    ktl::StatusCode status = Async.Status();
    
    if (! ktl::status::succeeded(status))
    {
        //
        // If this fails then keep going
        //
        KTraceFailedAsyncRequest(status, _OverlayStream.RawPtr(), (std::uint64_t)this, _PeriodicFlushOnCompletion.load());
    }
    
    KInvariant(_PeriodicFlushInProgress == 1);
    _PeriodicFlushInProgress = 0;

    std::int32_t flushOnCompletion;
    flushOnCompletion = _PeriodicFlushOnCompletion.exchange(0);
    if (flushOnCompletion != 0)     
    {
        //
        // There was a new periodic flush needed while the just
        // completed periodic flush was in progress. Kick off a new
        // periodic flush.      
        //
        KDbgCheckpointWDataInformational(_OverlayStream->GetActivityId(),
                            "OverlayStream::CoalesceRecords::PeriodicFlushCompletion FlushOnCompletion", STATUS_SUCCESS,
                            (std::uint64_t)flushOnCompletion,
                            (std::uint64_t)this,
                            (std::uint64_t)0,
                            (std::uint64_t)0);
        StartPeriodicFlush();
    }          
}

void
OverlayStream::CoalesceRecords::PeriodicTimerCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
)
{
    ktl::StatusCode status = Async.Status();
    OverlayStream::SPtr overlayStream = (OverlayStream*)ParentAsync;

    //
    // See if the OverlayStream is closing or not. If closing or closed
    // then there is nothing to do here
    //
    ktl::StatusCode acquireStatus = overlayStream->TryAcquireRequestRef();
    if (! ktl::status::succeeded(acquireStatus))
    {
        KDbgCheckpointWDataInformational(overlayStream->GetActivityId(),
                            "OverlayStream::CoalesceRecords::PeriodicTimerCompletion timer die", acquireStatus,
                            (std::uint64_t)overlayStream.RawPtr(),
                            (std::uint64_t)this,
                            (std::uint64_t)0,
                            (std::uint64_t)0);
        return;
    }
    KFinally([&] { overlayStream->ReleaseRequestRef(); });
            
    //
    // NOTE: Timer completion should only run in the OverlayStream
    //       apartment.
    KAsyncContextBase::CompletionCallback periodicTimerCompletion(this,
                                            &OverlayStream::CoalesceRecords::PeriodicTimerCompletion);
    
    _IsFlushTimerActive = false;
    
    if (_IsClosing)
    {
        //
        // If stream is closing then don't bother with periodic flush
        //
        KDbgCheckpointWData(_OverlayStream->GetActivityId(),
                            "PeriodicTimer Closing", status,
                            (std::uint64_t)_PeriodicFlushCounter,
                            (std::uint64_t)_OverlayStream->GetPeriodicFlushTimeInSec(),
                            (std::uint64_t)0,
                            (std::uint64_t)0);
        return;
    }

    if (status == STATUS_CANCELLED)
    {
        //
        // If the timer was cancelled it was likely because the
        // periodic timer needed to be reset.
        //
        if (_RestartPeriodicFlushTimer)
        {
            //
            // Restart timer if need be
            //
            _IsFlushTimerActive = true;
            _RestartPeriodicFlushTimer = false;
            _PeriodicFlushCounter = 0;
#ifdef UDRIVER
            KDbgCheckpointWData(_OverlayStream->GetActivityId(),
                                "restart timer from cancel", STATUS_SUCCESS,
                                (std::uint64_t)_PeriodicFlushCounter,
                                (std::uint64_t)_OverlayStream->GetPeriodicFlushTimeInSec(),
                                (std::uint64_t)0,
                                (std::uint64_t)0);
#endif
            _FlushTimer->Reuse();
            _FlushTimer->StartTimer(_OverlayStream->GetPeriodicTimerIntervalInSec() * 1000,
                                    _OverlayStream.RawPtr(), periodicTimerCompletion);
        } else {
            KTraceCancelCalled(NULL, false, false, (std::uint64_t)this);
        }
        return;
    }

#if defined(UDRIVER) || defined(UPASSTHROUGH)
    if (_OverlayStream->GetPeriodicTimerTestDelayInSec() != 0) 
    {
        //
        // Test helper KtlPhysicalLogTest::OverlayLogTests::PeriodicTimerCloseRaceTest
        //
        std::this_thread::sleep_for(std::chrono::seconds(_OverlayStream->GetPeriodicTimerTestDelayInSec()));
    }
#endif
    
    //
    // Our periodic flush timer has fired, if it is time to flush or
    // the system is under memory pressure then force the flush
    //
    _PeriodicFlushCounter += _OverlayStream->GetPeriodicTimerIntervalInSec();

    bool isUnderPressure = _OverlayStream->IsUnderPressureToFlush();

#ifdef UDRIVER
    KDbgCheckpointWData(_OverlayStream->GetActivityId(),
                        "flushornot", STATUS_SUCCESS,
                        (std::uint64_t)_PeriodicFlushCounter,
                        (std::uint64_t)_OverlayStream->GetPeriodicFlushTimeInSec(),
                        (std::uint64_t)isUnderPressure,
                        (std::uint64_t)0);
#endif
    
    if ((isUnderPressure) || (_PeriodicFlushCounter >= _OverlayStream->GetPeriodicFlushTimeInSec()))
    {
        KDbgCheckpointWDataInformational(_OverlayStream->GetActivityId(),
                            "OverlayStream::CoalesceRecords::PeriodicTimerCompletion Flush", status,
                            (std::uint64_t)isUnderPressure,
                            (std::uint64_t)this,
                            (std::uint64_t)_PeriodicFlushCounter,
                            (std::uint64_t)_OverlayStream->GetPeriodicFlushTimeInSec());
        StartPeriodicFlush();
    } else {
#ifdef UDRIVER
        KDbgCheckpointWData(_OverlayStream->GetActivityId(),
                            "restart timer since not time", STATUS_SUCCESS,
                            (std::uint64_t)_PeriodicFlushCounter,
                            (std::uint64_t)_OverlayStream->GetPeriodicFlushTimeInSec(),
                            (std::uint64_t)0,
                            (std::uint64_t)0);
#endif
        _IsFlushTimerActive = true;
        _RestartPeriodicFlushTimer = false;
        _FlushTimer->Reuse();
        _FlushTimer->StartTimer(_OverlayStream->GetPeriodicTimerIntervalInSec() * 1000,
                                _OverlayStream.RawPtr(), periodicTimerCompletion);
    }
}

void
OverlayStream::CoalesceRecords::RestartPeriodicTimer(
)
{
    //
    // This routine assumes that it is called from within the
    // CoalescingRecords apartment and thus does not need to worry
    // about taking any locks
    //
    KAsyncContextBase::CompletionCallback periodicTimerCompletion(this,
                                                                  &OverlayStream::CoalesceRecords::PeriodicTimerCompletion);
    if (!_IsClosing)
    {
        _PeriodicFlushCounter = 0;
        if (!_IsFlushTimerActive)
        {
            //
            // If the timer is not running then start it up
            //
            _IsFlushTimerActive = true;
            _RestartPeriodicFlushTimer = false;
            
#ifdef UDRIVER
            KDbgCheckpointWData(_OverlayStream->GetActivityId(),
                                             "restart timer", STATUS_SUCCESS,
                                             (std::uint64_t)_PeriodicFlushCounter,
                                             (std::uint64_t)_OverlayStream->GetPeriodicFlushTimeInSec(),
                                             (std::uint64_t)0,
                                             (std::uint64_t)0);
#endif
            _FlushTimer->Reuse();
            _FlushTimer->StartTimer(_OverlayStream->GetPeriodicTimerIntervalInSec() * 1000,
                                    _OverlayStream.RawPtr(), periodicTimerCompletion);
        } else {
            //
            // Try to reset the timer
            //
#ifdef UDRIVER
            KDbgCheckpointWData(_OverlayStream->GetActivityId(),
                                "reset timer", STATUS_SUCCESS,
                                (std::uint64_t)this,
                                (std::uint64_t)_OverlayStream->GetPeriodicFlushTimeInSec(),
                                (std::uint64_t)_PeriodicFlushCounter,
                                (std::uint64_t)0);
#endif
            if (! _FlushTimer->ResetTimer(_OverlayStream->GetPeriodicTimerIntervalInSec() * 1000))
            {
                //
                // if for some reason the timer is still active but the
                // timer can't be reset then try to cancel and restart
                //
                KDbgCheckpointWDataInformational(_OverlayStream->GetActivityId(),
                                                 "cant restart timer", STATUS_SUCCESS,
                                                 (std::uint64_t)_PeriodicFlushCounter,
                                                 (std::uint64_t)_OverlayStream->GetPeriodicFlushTimeInSec(),
                                                 (std::uint64_t)0,
                                                 (std::uint64_t)0);
                _RestartPeriodicFlushTimer = true;
                _FlushTimer->Cancel();
            }
        }
    }
}

//
// AsyncFlushAllRecordsForClose
//
void
OverlayStream::CoalesceRecords::AsyncFlushAllRecordsForClose::OnCompleted(
)
{
    if (_RequestRefAcquired)
    {
        _OverlayStream->ReleaseRequestRef();
        _RequestRefAcquired = false;
    }
}

void
OverlayStream::CoalesceRecords::AsyncFlushAllRecordsForClose::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayStream::CoalesceRecords::AsyncFlushAllRecordsForClose::OperationCompletion);

    KDbgCheckpointWDataInformational(_OverlayStream->GetActivityId(), 
        "OverlayStream::CoalesceRecords::AsyncFlushAllRecordsForClose::FSMContinue", Status, _State, (std::uint64_t)this, 0, 0);

    switch (_State)
    {
        case Initial:
        {
            //
            // Set the flag that the stream is being closed and so no more
            // records will be accepted for coalescing. This flush should be
            // the very last append or flush async
            //
            KInvariant(! _CoalesceRecords->IsClosing());
            _CoalesceRecords->SetIsClosing();

            _CoalesceRecords->CancelFlushTimer();

            // CONSIDER:  Wait for timer to actually finish

            _State = PerformFinalFlush;
            _CoalesceRecords->StartFinalFlush(completion);
            
            break;
        }

        case PerformFinalFlush:
        {
            //
            // At this point the final flush has been sent to the
            // dedicated log but the corresponding write may not have been finished yet. We
            // need to wait here for all of the writes outstanding to
            // the dedicated log be flushed to disk before proceeding with the close
            //
            KDbgCheckpointWDataInformational(_OverlayStream->GetActivityId(), 
                "OverlayStream::CoalesceRecords::AsyncFlushAllRecordsForClose::FSMContinue",
                                             Status, _State, (std::uint64_t)this, _CoalesceRecords->FlushingRecordsCount(), 0);

            _CoalesceRecords->RemoveAllFailedFlushingRecordsContext();
            if (_CoalesceRecords->IsFlushingRecordsEmpty())
            {
                Complete(STATUS_SUCCESS);
                return;
            }

            //
            // Wait for all writes to complete
            //
            _State = WaitForFlushingRecords;
            _FlushingRecordsWait->StartWaitUntilSet(_OverlayStream.RawPtr(),
                                                    completion);
            break;
        }

        case WaitForFlushingRecords:
        {
            Complete(STATUS_SUCCESS);
            break;
        }

        default:
        {
            KInvariant(false);
        }
    }    
}

void
OverlayStream::CoalesceRecords::AsyncFlushAllRecordsForClose::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayStream::CoalesceRecords::AsyncFlushAllRecordsForClose::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{
    ktl::StatusCode status = Async.Status();

    FSMContinue(status); 
}

void
OverlayStream::CoalesceRecords::AsyncFlushAllRecordsForClose::OnStart(
    )
{
    _State = Initial;

    _RequestRefAcquired = false;
    
    ktl::StatusCode status = _OverlayStream->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }
    _RequestRefAcquired = true;

    FSMContinue(STATUS_SUCCESS);
}

OverlayStream::CoalesceRecords::AsyncFlushAllRecordsForClose::~AsyncFlushAllRecordsForClose()
{
}

void
OverlayStream::CoalesceRecords::AsyncFlushAllRecordsForClose::OnReuse(
    )
{
    KInvariant(false);
}

OverlayStream::CoalesceRecords::AsyncFlushAllRecordsForClose::AsyncFlushAllRecordsForClose(
    /* [in] */ OverlayStream& OS,
    /* [in] */ CoalesceRecords& CR
    )
{
    ktl::StatusCode status;

    _OverlayStream = &OS;
    _CoalesceRecords = &CR;

    status = _CoalesceRecords->CreateFlushingRecordsWaitContext(_FlushingRecordsWait);
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }
}

ktl::StatusCode
OverlayStream::CoalesceRecords::CreateAsyncFlushAllRecordsForClose(
    /* [out] */ AsyncFlushAllRecordsForClose::SPtr& Context
    )
{
    ktl::StatusCode status;
    OverlayStream::CoalesceRecords::AsyncFlushAllRecordsForClose::SPtr context;

    Context = nullptr;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncFlushAllRecordsForClose(*_OverlayStream, *this);
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( GetActivityId(), status, this, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

void
OverlayStream::CoalesceRecords::FlushAllRecordsForClose(
    // ParentAsync is always OverlayStream object to ensure proper ordering
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    KDbgCheckpointWDataInformational(_OverlayStream->GetActivityId(),
                        "OverlayStream::CoalesceRecords::FlushAllRecordsForClose", STATUS_SUCCESS,
                        (std::uint64_t)_IsClosing,
                        (std::uint64_t)this,
                        (std::uint64_t)_WaitingCoalescingWrites.Count(),
                        (std::uint64_t)_FlushingRecordsContext ? _FlushingRecordsContext->CoalescingWriteCount() : 0);

    _FlushAllRecordsForClose->Start(_OverlayStream.RawPtr(), CallbackPtr);
    _FlushAllRecordsForClose = nullptr;
}

void OverlayStream::CoalesceRecords::AddWriteToWaitingList(
    /* [in] */ OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext& AppendContext
    )
{
    OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::SPtr appendContext = &AppendContext;
    bool startContextNow;

    K_LOCK_BLOCK(_ListLock)
    {
        //
        // If the list is curently empty then we should proceed with
        // processing
        //
        startContextNow = _WaitingCoalescingWrites.IsEmpty();

        //
        // Add this context to the end of the list. Take a ref to account
        // for being on the list; it is removed when taken off the list
        //
        appendContext->AddRef();
        _WaitingCoalescingWrites.AppendTail(&AppendContext);

        if (startContextNow)
        {
            //
            // Wakeup the current async
            //
            _LastExecuting = _CurrentlyExecuting;
            _CurrentlyExecuting = appendContext.RawPtr();
            appendContext->SetAsyncEvent();
        }
    }
}

void OverlayStream::CoalesceRecords::RemoveWriteFromWaitingList(
    /* [in] */ OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext& AppendContext
    )
{
    OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::SPtr appendContext = &AppendContext;

    K_LOCK_BLOCK(_ListLock)
    {
        OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext* p;
        p = _WaitingCoalescingWrites.Remove(&AppendContext);
        KInvariant(p != NULL);
    }

    //
    // Take away refcount added when placed on list
    //
    appendContext->Release();
}


void OverlayStream::CoalesceRecords::AddWriteToIndependentList(
    /* [in] */ OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext& AppendContext
    )
{
    K_LOCK_BLOCK(_ListLock)
    {
        //
        // Add this context to the end of the list. Take a ref to account
        // for being on the list; it is removed when taken off the list
        //
        AppendContext.AddRef();
        _IndependentWrites.AppendTail(&AppendContext);
    }
}

void OverlayStream::CoalesceRecords::RemoveWriteFromIndependentList(
    /* [in] */ OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext& AppendContext
    )
{
    K_LOCK_BLOCK(_ListLock)
    {
        OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext* p;
        p = _IndependentWrites.Remove(&AppendContext);
        KInvariant(p != NULL);
    }

    //
    // Take away refcount added when placed on list
    //
    AppendContext.Release();
}


void OverlayStream::CoalesceRecords::StartNextWrite(
    )
{
    OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::SPtr appendContext;
    
    K_LOCK_BLOCK(_ListLock)
    {
        _LastExecuting = _CurrentlyExecuting;
        appendContext = _WaitingCoalescingWrites.PeekHead();
        if (appendContext)
        {
            _CurrentlyExecuting = appendContext.RawPtr();
            //
            // Wake up the next write async on the stack
            //
            appendContext->SetAsyncEvent();
        }
        else
        {
            _CurrentlyExecuting = (OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext*) - 1;
        }
    }
}


ktl::StatusCode OverlayStream::CoalesceRecords::PrepareRecordForWrite(
    )
{
    //
    // This routine assumes that it is called from within the
    // CoalescingRecords apartment and thus does not need to worry
    // about taking any locks
    //

    //
    // See if the IoBuffer needs to be trimmed - I don't think this is ever the case
    //
    _LLDestination.TrimIoBufferToSizeNeeded();
    _IoBufferX = _LLDestination.GetIoBuffer();

    _LLDestination.UpdateValidationInformation();

    return(STATUS_SUCCESS);
}

ktl::StatusCode OverlayStream::CoalesceRecords::Initialize(
)
{
    ktl::StatusCode status;
    KBuffer::SPtr metadataBuffer;
    KIoBuffer::SPtr ioBuffer;
    CoalesceRecords::AsyncFlushingRecordsContext::SPtr flushingRecordsContext;

    //
    // This routine assumes that it is called from within the
    // CoalescingRecords apartment and thus does not need to worry
    // about taking any locks
    //
    KInvariant(_MetadataBufferX == nullptr);
    KInvariant(_IoBufferX == nullptr);

    status = CreateAsyncFlushingRecordsContext(flushingRecordsContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceOutOfMemory(_OverlayStream->GetActivityId(), status, this, 0, 0);
        return(status);
    }

    std::uint32_t coreLoggerOffset = _DedicatedLogContainer->QueryUserRecordSystemMetadataOverhead();

    std::uint32_t result;
    if (__builtin_sub_overflow(_MetadataBufferSize, coreLoggerOffset, &result))
    {
        KInvariant(false);
        return STATUS_INTEGER_OVERFLOW;
    }
    status = KBuffer::Create(result, metadataBuffer, GetThisAllocator(), GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        KTraceOutOfMemory(_OverlayStream->GetActivityId(), status, this, _MetadataBufferSize, 0);
        return(status);
    }

    status = KIoBuffer::CreateEmpty(ioBuffer, GetThisAllocator(), GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        KTraceOutOfMemory(_OverlayStream->GetActivityId(), status, this, _MetadataBufferSize, 0);
        return(status);
    }

    _MetadataBufferX = metadataBuffer;
    _IoBufferX = ioBuffer;
    _FlushingRecordsContext = flushingRecordsContext;

    _LLDestination.Initialize(coreLoggerOffset, 0, *_MetadataBufferX, _IoBufferX.RawPtr());
    _LLDestination.InitializeHeadersForNewRecord(_OverlayStream->GetStreamId(), 0, 0, 0, 0);
    _LLDestination.InitializeDestinationForCopy();

    return(STATUS_SUCCESS);
}

void
OverlayStream::CoalesceRecords::Clear()
{
    //
    // This routine assumes that it is called from within the
    // CoalescingRecords apartment and thus does not need to worry
    // about taking any locks
    //
    _MetadataBufferX = nullptr;
    _IoBufferX = nullptr;

    _OffsetToDataLocation = 0;
}

OverlayStream::CoalesceRecords::~CoalesceRecords()
{
    KInvariant(_FlushingRecords.IsEmpty());
    KInvariant(_IndependentWrites.IsEmpty());
}

OverlayStream::CoalesceRecords::CoalesceRecords(
    /* [in] */ OverlayStream& OS,
    /* [in] */ RvdLog& DedicatedLogContainer,
    /* [in] */ RvdLogStream& DedicatedLogStream,
    /* [in] */ ThrottledKIoBufferAllocator& ThrottledAllocator,
    /* [in] */ KActivityId ActivityId,
    /* [in] */ std::uint32_t IoBufferSize,
    /* [in] */ std::uint32_t MetadataBufferSize,
    /* [in] */ std::uint32_t ReservedMetadataSize
    ) :
    _WaitingCoalescingWrites(_CoalescingLinkageOffset),
    _IndependentWrites(_CoalescingLinkageOffset),
    _FlushingRecords(_FlushingRecordsLinkageOffset),
    _FlushingRecordsFlushed(true, false),
    _AlwaysSetEvent(true, true)
{
    ktl::StatusCode status;

    _OverlayStream = &OS;
    _ActivityId = ActivityId;
    _DedicatedLogContainer = &DedicatedLogContainer;
    _DedicatedLogStream = &DedicatedLogStream;
    _ThrottledAllocator = &ThrottledAllocator;
    _MetadataBufferSize = MetadataBufferSize;
    _ReservedMetadataSize = ReservedMetadataSize;
    _ReserveToUse = 0;
    _IsClosing = false;

    _CurrentlyExecuting = NULL;

    _FlushingRecordsContext = nullptr;
    _FailedFlushingRecordCount = 0;

    _RestartPeriodicFlushTimer = false;
    _IsFlushTimerActive = false;
    _PeriodicFlushCounter = 0;

    //
    // Max record size also includes the metadata size so subtract it
    // here. Also the core logger wants to reserve 1/4 of the record space for
    // checkpoint records so remove that as well.
    //
    _MaxCoreLoggerRecordSize = 3 * (IoBufferSize / 4);
    _MaxCoreLoggerRecordSize -= (2 * KLogicalLogInformation::FixedMetadataSize);
    
    Clear();

    status = CreateAsyncAppendOrFlushContext(_CloseFlushContext);
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    status = CreateAsyncAppendOrFlushContext(_PeriodicFlushContext);
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    status = CreateAsyncFlushAllRecordsForClose(_FlushAllRecordsForClose);
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }
    
    _PeriodicFlushOnCompletion = 0;
    _PeriodicFlushInProgress = 0;
    status = KTimer::Create(_FlushTimer, GetThisAllocator(), GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }
}

ktl::StatusCode
OverlayStream::CreateCoalesceRecords(
    /* [out] */ CoalesceRecords::SPtr& Context,
    /* [in] */ std::uint32_t IoBufferSize,
    /* [in] */ std::uint32_t MetadataBufferSize,
    /* [in] */ std::uint32_t ReservedMetadataSize
    )
{
    ktl::StatusCode status;
    OverlayStream::CoalesceRecords::SPtr context;

    Context = nullptr;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) CoalesceRecords(*this,
                                                                               *_DedicatedLogContainer,
                                                                               *_DedicatedLogStream,
                                                                               *_ThrottledAllocator,
                                                                               GetActivityId(),
                                                                               IoBufferSize, 
                                                                               MetadataBufferSize, 
                                                                               ReservedMetadataSize);
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory(GetActivityId(), status, _DedicatedLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = std::move(context);

    return(STATUS_SUCCESS);
}

void
OverlayStream::CoalesceRecords::AsyncFlushingRecordsContext::OnCompleted(
    )
{
    KInvariant(_CoalescingWrites.IsEmpty());

    _CoalesceRecords->RemoveFlushingRecordsContext(Status(), *this);
    
    _IoBuffer = nullptr;
    _MetadataBuffer = nullptr;

    if (_RequestRefAcquired)
    {
        _OverlayStream->ReleaseRequestRef();
        _RequestRefAcquired = false;
    }    
}

void
OverlayStream::CoalesceRecords::AsyncFlushingRecordsContext::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayStream::CoalesceRecords::AsyncFlushingRecordsContext::OperationCompletion);
        
    KDbgCheckpointWDataInformational(_OverlayStream->GetActivityId(),
                        "OverlayStream::CoalesceRecords::AsyncFlushingRecordsContext::FSMContinue", Status,
                        (std::uint64_t)_State,
                        (std::uint64_t)this,
                        (std::uint64_t)_StreamOffset,
                        (std::uint64_t)((_CoalescingWrites.Count() * 0x100000000) + GetDataSize()));

    switch (_State)
    {
        case Initial:
        {
            //
            // Write record to disk
            //
            _State = Flushing;

            _DedicatedWrite->Reuse();

            _DedicatedWrite->StartReservedWrite(
                _ReserveToUse,
                _StreamOffset,
                _HighestOperationId,
                _MetadataBuffer,
                _IoBuffer,
                NULL,
                completion);
            break;
        }
        
        case Flushing:
        {
            //
            // Complete with whatever status we got
            //
            if (! ktl::status::succeeded(Status))
            {
                _CoalesceRecords->AddReserveToUse(_ReserveToUse);
            }
            
            CompleteFlushingAsyncs(Status);
            Complete(Status);
            return;
        }
        
        default:
        {
            KInvariant(false);
        }
    }    
}

void
OverlayStream::CoalesceRecords::AsyncFlushingRecordsContext::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayStream::CoalesceRecords::AsyncFlushingRecordsContext::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{
    ktl::StatusCode status = Async.Status();

    FSMContinue(status); 
}

void
OverlayStream::CoalesceRecords::AsyncFlushingRecordsContext::OnStart(
    )
{
    KInvariant(_State == Initial);
    
    _RequestRefAcquired = false;

    ktl::StatusCode status = _OverlayStream->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        CompleteFlushingAsyncs(status);
        Complete(status);
        return;
    }

    _RequestRefAcquired = true;

    FSMContinue(STATUS_SUCCESS);   
}

void
OverlayStream::CoalesceRecords::AsyncFlushingRecordsContext::StartFlushRecords(
    /* [in] */ std::uint64_t ReserveToUse,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _State = Initial;

    _ReserveToUse = ReserveToUse;
        
    Start(ParentAsyncContext, CallbackPtr);
}

void
OverlayStream::CoalesceRecords::AsyncFlushingRecordsContext::OnReuse(
    )
{
    _DedicatedWrite->Reuse();
}

OverlayStream::CoalesceRecords::AsyncFlushingRecordsContext::AsyncFlushingRecordsContext(
    /* [in] */ OverlayStream& OS,
    /* [in] */ OverlayStream::CoalesceRecords& CR,
    /* [in] */ RvdLogStream& DedicatedLogStream
    ) :
    _OverlayStream(&OS),
    _CoalesceRecords(&CR),
    _DedicatedLogStream(&DedicatedLogStream),
    _CoalescingWrites(OverlayStream::CoalesceRecords::_CoalescingLinkageOffset)
{
    ktl::StatusCode status;
    
    status = _DedicatedLogStream->CreateAsyncWriteContext(_DedicatedWrite);
    if (! ktl::status::succeeded(status))
    {
        KTraceOutOfMemory(OS.GetActivityId(), status, this, 0, 0);
        SetConstructorStatus(status);
        return;
    }
}

OverlayStream::CoalesceRecords::AsyncFlushingRecordsContext::~AsyncFlushingRecordsContext()
{
}

void OverlayStream::CoalesceRecords::AsyncFlushingRecordsContext::CompleteFlushingAsyncs(
    /* [in] */ ktl::StatusCode Status
    )
{
    OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::SPtr appendContext;

    //
    // Find the last append async in the list, this is the one that
    // should truncate
    //
    appendContext = _CoalescingWrites.PeekTail();
    while ((appendContext != nullptr) && (appendContext->IsFlushContext()))
    {
        appendContext = _CoalescingWrites.Predecessor(appendContext.RawPtr());
    }
    
    if (appendContext)
    {
        appendContext->_DestagingWriteContext->SetOrResetTruncateOnCompletion(true);
    }
    
    while (!_CoalescingWrites.IsEmpty())
    {
        appendContext = _CoalescingWrites.RemoveHead();
        appendContext->CompleteRequest(Status);
    }
}

ktl::StatusCode OverlayStream::CoalesceRecords::CreateAsyncFlushingRecordsContext(
    /* [out] */ AsyncFlushingRecordsContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    AsyncFlushingRecordsContext::SPtr context;

    Context = nullptr;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncFlushingRecordsContext(*_OverlayStream, *this, *_DedicatedLogStream);
    if (!context)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory(_OverlayStream->GetActivityId(), status, 0, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = std::move(context);

    return(STATUS_SUCCESS);
}

void OverlayStream::CoalesceRecords::InsertCurrentFlushingRecordsContext()
{
    AsyncFlushingRecordsContext::SPtr flushingRecordsContext = GetFlushingRecordsContext();

    KLogicalLogInformation::StreamBlockHeader* streamBlockHeader = GetDestinationStreamBlockHeader();
    flushingRecordsContext->_StreamOffset = streamBlockHeader->StreamOffset;
    flushingRecordsContext->_DataSize = streamBlockHeader->DataSize;
    flushingRecordsContext->_HighestOperationId = streamBlockHeader->HighestOperationId;
    flushingRecordsContext->_MetadataBuffer = _MetadataBufferX;
    flushingRecordsContext->_IoBuffer = _IoBufferX;    

    flushingRecordsContext->AddRef();

    K_LOCK_BLOCK(_FRListLock)
    {
        _FlushingRecords.AppendTail(flushingRecordsContext.RawPtr());
    }
    
    ResetFlushingRecordsContext();              
}

void OverlayStream::CoalesceRecords::RemoveFlushingRecordsContext(
    /* [in] */ ktl::StatusCode ,
    /* [in] */ AsyncFlushingRecordsContext& FlushingRecordsContext
    )
{
    OverlayStream::CoalesceRecords::AsyncFlushingRecordsContext* p;
    K_LOCK_BLOCK(_FRListLock)
    {
        if (ktl::status::succeeded(FlushingRecordsContext.Status()))
        {
            p =_FlushingRecords.Remove(&FlushingRecordsContext);
            KInvariant(p != NULL);
            FlushingRecordsContext.Release();
        } else {
            _FailedFlushingRecordCount++;
        }
    }

    //
    // When closing and flushing records list is empty then fire
    // an event that FlushAllRecordsForClose waits
    //
    if (_IsClosing)
    {
        _FlushingRecordsFlushed.SetEvent();
    }
}

void OverlayStream::CoalesceRecords::RemoveAllFailedFlushingRecordsContext(
    )
{
    AsyncFlushingRecordsContext* flushingRecordsContext;
    AsyncFlushingRecordsContext* nextFlushingRecordsContext;
    
    K_LOCK_BLOCK(_FRListLock)
    {
        if (_FailedFlushingRecordCount > 0)
        {
            flushingRecordsContext = _FlushingRecords.PeekHead();
            while ((flushingRecordsContext != NULL) && (_FailedFlushingRecordCount > 0))
            {
                nextFlushingRecordsContext = _FlushingRecords.Successor(flushingRecordsContext);
                if (! ktl::status::succeeded(flushingRecordsContext->Status()))
                {
                    _FlushingRecords.Remove(flushingRecordsContext);
                    flushingRecordsContext->Release();
                    _FailedFlushingRecordCount--;
                }
                flushingRecordsContext = nextFlushingRecordsContext;
            }
        }
    }
    
    KInvariant(_FailedFlushingRecordCount == 0);
}


ktl::StatusCode OverlayStream::CoalesceRecords::FindDataInFlushingRecords(
    /* [in][out] */ RvdLogAsn& RecordAsn,
    /* [in] */ RvdLogStream::AsyncReadContext::ReadType Type,
    /* [out] */ std::uint64_t& Version,
    /* [out] */ KBuffer::SPtr& MetaDataBuffer,
    /* [out] */ KIoBuffer::SPtr& IoBuffer
    )
{
    ktl::StatusCode status;
    OverlayStream::CoalesceRecords::AsyncFlushingRecordsContext::SPtr flushingRecordsContext;
    AsyncAppendOrFlushContext::SPtr independentWriteContext;
    AsyncAppendOrFlushContext::SPtr waitingWriteContext;
    const std::uint32_t lastBlockSize = 0x1000;

    KInvariant((Type == RvdLogStream::AsyncReadContext::ReadExactRecord) ||
               (Type == RvdLogStream::AsyncReadContext::ReadContainingRecord));
    
    flushingRecordsContext = nullptr;
    status = STATUS_NOT_FOUND;

    //
    // First check the currently coalescing buffer and harvest the
    // record being built if it matches the one we want.
    //
    flushingRecordsContext = GetFlushingRecordsContext();
    if ((flushingRecordsContext) && (!flushingRecordsContext->IsCoalesceWritesEmpty()))
    {
        KLogicalLogInformation::StreamBlockHeader* streamBlockHeader = GetDestinationStreamBlockHeader();

        if ( ((Type == RvdLogStream::AsyncReadContext::ReadExactRecord) &&
              (RecordAsn == streamBlockHeader->StreamOffset)) ||
             ((Type == RvdLogStream::AsyncReadContext::ReadContainingRecord) &&
              ((RecordAsn >= streamBlockHeader->StreamOffset) &&
               (RecordAsn < (streamBlockHeader->StreamOffset + _LLDestination.GetDataSize())))) )
        {
            //
            // To return the currently coalescing records, we need to
            // copy the metadata and the last 4K of the IO buffer since
            // writes after this point will change the data. We are
            // able to use the IO buffer up to the last 4K since we
            // know that will not change.
            //
            std::uint8_t* oldMetadataBuffer = _LLDestination.GetMetadataBuffer();
            std::uint32_t oldMetadataSize = _LLDestination.GetMetadataBufferSize();
            KBuffer::SPtr metadataBuffer;
            status = KBuffer::Create(oldMetadataSize, metadataBuffer, GetThisAllocator(), GetThisAllocationTag());
            if (! ktl::status::succeeded(status))
            {
                KTraceOutOfMemory(_OverlayStream->GetActivityId(), status, this, oldMetadataSize, RecordAsn.Get());
                return(status);
            }

            KMemCpySafe(metadataBuffer->GetBuffer(), metadataBuffer->QuerySize(), 
                        oldMetadataBuffer, oldMetadataSize);


            KIoBuffer::SPtr ioBuffer;
            KIoBufferElement::SPtr lastBufferElement;
            void* lastBufferElementPtr;

            status = KIoBuffer::CreateEmpty(ioBuffer, GetThisAllocator(), GetThisAllocationTag());
            if (! ktl::status::succeeded(status))
            {
                KTraceOutOfMemory(_OverlayStream->GetActivityId(), status, this, sizeof(KIoBuffer), RecordAsn.Get());
                return(status);
            }

            std::uint32_t trimmedIoBufferSize = _LLDestination.GetTrimmedIoBufferSize();

            if (trimmedIoBufferSize > 0)
            {                   
                KIoBuffer::SPtr oldIoBuffer;
                oldIoBuffer = _LLDestination.GetIoBuffer();

                status = KIoBufferElement::CreateNew(lastBlockSize, lastBufferElement, lastBufferElementPtr, GetThisAllocator(), GetThisAllocationTag());
                if (! ktl::status::succeeded(status))
                {
                    KTraceOutOfMemory(_OverlayStream->GetActivityId(), status, this, lastBlockSize, RecordAsn.Get());
                    return(status);
                }

                if (trimmedIoBufferSize > lastBlockSize)
                {
                    status = ioBuffer->AddIoBufferReference(*oldIoBuffer, 0, (trimmedIoBufferSize - lastBlockSize), GetThisAllocationTag());
                    if (! ktl::status::succeeded(status))
                    {
                        KTraceFailedAsyncRequest(status, _OverlayStream.RawPtr(), RecordAsn.Get(), 0);
                        return(status);
                    }
                }

                bool b;
                b = KIoBufferStream::CopyFrom(*oldIoBuffer, (trimmedIoBufferSize - lastBlockSize), lastBlockSize, lastBufferElementPtr);
                KInvariant(b);

                status = ioBuffer->AddIoBufferElementReference(*lastBufferElement, 0, lastBlockSize, GetThisAllocationTag());
                if (! ktl::status::succeeded(status))
                {
                    KTraceFailedAsyncRequest(status, _OverlayStream.RawPtr(), RecordAsn.Get(), 0);
                    return(status);
                }

            }

            //
            // Seal the record
            //
            KLogicalLogInformation::MetadataBlockHeader* metadataHeader;
            std::uint32_t dataSizeRead;
            std::uint32_t ioDataOffset;

            status = KLogicalLogInformation::FindLogicalLogHeadersWithCoreLoggerOffset(metadataBuffer,
                _DedicatedLogContainer->QueryUserRecordSystemMetadataOverhead(),
                *ioBuffer,
                sizeof(KtlLogVerify::KtlMetadataHeader),
                metadataHeader,
                streamBlockHeader,
                dataSizeRead,
                ioDataOffset);

            KInvariant(ktl::status::succeeded(status));


            LLRecordObject llCopy;

            llCopy.Initialize(_LLDestination.GetHeaderSkipOffset(), _LLDestination.GetHeaderSkipOffset(),
                              metadataBuffer->GetBuffer(), metadataBuffer->QuerySize(), ioBuffer.RawPtr());
            llCopy.InitializeExisting(false);
            llCopy.SetCoreLoggerOverhead(0);  // This converts the LLRecord from a 'read' record to a 'write' record
            llCopy.SetDataSize(_LLDestination.GetDataSize());
            llCopy.UpdateValidationInformation();

            RecordAsn = streamBlockHeader->StreamOffset;
            Version = streamBlockHeader->HighestOperationId;
            MetaDataBuffer = std::move(metadataBuffer);
            IoBuffer = std::move(ioBuffer);
            return(STATUS_SUCCESS);             
        }
    }
    
    K_LOCK_BLOCK(_FRListLock)
    {
        //
        // See if the data is in one of the coalesced data buffers
        //
        flushingRecordsContext = _FlushingRecords.PeekHead();
        while (flushingRecordsContext)
        {
            if ( ((Type == RvdLogStream::AsyncReadContext::ReadExactRecord) &&
                  (RecordAsn == flushingRecordsContext->GetStreamOffset())) ||
                 ((Type == RvdLogStream::AsyncReadContext::ReadContainingRecord) &&
                  ((RecordAsn >= flushingRecordsContext->GetStreamOffset()) &&
                   (RecordAsn < (flushingRecordsContext->GetStreamOffset() + flushingRecordsContext->GetDataSize())))) )
            {
                //
                // Since we are pointing at a context that is already queued for write then we
                // know it will not change. So we take copies of the metadata and IoBuffers. 
                //
                RecordAsn = flushingRecordsContext->GetStreamOffset();
                Version = flushingRecordsContext->GetHighestOperationId();

#ifdef UPASSTHROUGH
                //
                // For inproc logger, make a copy of the IoBuffer since
                // the logical log will call Clear() on it. This is not
                // needed in the case of the KDRIVER or UDRIVER since a
                // copy is made when crossing the user/kernel boundary.
                //
                status = flushingRecordsContext->GetIoBuffer()->CreateAlias(IoBuffer);
                if (! ktl::status::succeeded(status))
                {
                    return(status);
                }               
#else
                IoBuffer = flushingRecordsContext->GetIoBuffer();
#endif              
                MetaDataBuffer = flushingRecordsContext->GetMetadataBuffer();
                
                return(STATUS_SUCCESS);
            }
            flushingRecordsContext = _FlushingRecords.Successor(flushingRecordsContext.RawPtr());
        }
    }

    K_LOCK_BLOCK(_ListLock)
    {
        //
        // If not then see if it is in any of the records that were
        // independently written outside of the coalesce buffers
        //
        independentWriteContext = _IndependentWrites.PeekHead();
        while (independentWriteContext)
        {
            if ( ((Type == RvdLogStream::AsyncReadContext::ReadExactRecord) &&
                  (RecordAsn == independentWriteContext->GetStreamOffset())) ||
                 ((Type == RvdLogStream::AsyncReadContext::ReadContainingRecord) &&
                  ((RecordAsn >= independentWriteContext->GetStreamOffset()) &&
                   (RecordAsn < (independentWriteContext->GetStreamOffset() + independentWriteContext->GetDataSize())))) )
            {
                //
                // Since we are pointing at a context that is already queued for write then we
                // know it will not change. So we take copies of the metadata and IoBuffers. 
                //
                KDbgCheckpointWDataInformational(_OverlayStream->GetActivityId(),
                                    "CoalesceRecords::FindDataInFlushingRecords IndependentWrite", STATUS_SUCCESS,
                                    (std::uint64_t)RecordAsn.Get(),
                                    (std::uint64_t)this,
                                    (std::uint64_t)0,
                                    (std::uint64_t)0);

                RecordAsn = independentWriteContext->GetStreamOffset();
                Version = independentWriteContext->GetVersion();

#ifdef UPASSTHROUGH
                //
                // For inproc logger, make a copy of the IoBuffer since
                // the logical log will call Clear() on it. This is not
                // needed in the case of the KDRIVER or UDRIVER since a
                // copy is made when crossing the user/kernel boundary.
                //
                status = independentWriteContext->GetIoBuffer()->CreateAlias(IoBuffer);
                if (! ktl::status::succeeded(status))
                {
                    return(status);
                }               
#else
                IoBuffer = independentWriteContext->GetIoBuffer();
#endif              
                MetaDataBuffer = independentWriteContext->GetMetadataBuffer();
                
                return(STATUS_SUCCESS);
            }
            
            independentWriteContext = _IndependentWrites.Successor(independentWriteContext.RawPtr());
        }

        //
        // Finally check the waiting requests list
        //
        waitingWriteContext = _WaitingCoalescingWrites.PeekHead();
        while (waitingWriteContext)
        {
            //
            // Only consider those contexts that are writes and not flushes
            //
            if (waitingWriteContext->IsAppendContext())
            {           
                if ( ((Type == RvdLogStream::AsyncReadContext::ReadExactRecord) &&
                      (RecordAsn == waitingWriteContext->GetStreamOffset())) ||
                     ((Type == RvdLogStream::AsyncReadContext::ReadContainingRecord) &&
                      ((RecordAsn >= waitingWriteContext->GetStreamOffset()) &&
                       (RecordAsn < (waitingWriteContext->GetStreamOffset() + waitingWriteContext->GetDataSize())))) )
                {
                    //
                    // Since we are pointing at a context that is already queued for write then we
                    // know it will not change. So we take copies of the metadata and IoBuffers. 
                    //
                    KDbgCheckpointWDataInformational(_OverlayStream->GetActivityId(),
                                        "CoalesceRecords::FindDataInFlushingRecords WaitingWrite", STATUS_SUCCESS,
                                        (std::uint64_t)RecordAsn.Get(),
                                        (std::uint64_t)this,
                                        (std::uint64_t)0,
                                        (std::uint64_t)0);

                    RecordAsn = waitingWriteContext->GetStreamOffset();
                    Version = waitingWriteContext->GetVersion();
#ifdef UPASSTHROUGH
                    //
                    // For inproc logger, make a copy of the IoBuffer since
                    // the logical log will call Clear() on it. This is not
                    // needed in the case of the KDRIVER or UDRIVER since a
                    // copy is made when crossing the user/kernel boundary.
                    //
                    status = waitingWriteContext->GetIoBuffer()->CreateAlias(IoBuffer);
                    if (! ktl::status::succeeded(status))
                    {
                        return(status);
                    }               
#else
                    IoBuffer = waitingWriteContext->GetIoBuffer();
#endif              
                    
                    MetaDataBuffer = waitingWriteContext->GetMetadataBuffer();
                    return(STATUS_SUCCESS);
                }
            }
            
            waitingWriteContext = _WaitingCoalescingWrites.Successor(waitingWriteContext.RawPtr());
        }       
    }
    
    return(STATUS_NOT_FOUND);
}

// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#ifdef UNIFY
#define UPASSTHROUGH 1
#endif

#include "KtlLogShimKernel.h"

import std;

//
// Create Log Stream
//
void
OverlayLog::AsyncCreateLogStreamContextOverlay::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    ServiceWrapper::DeactivateQueueCallback completion(this, &OverlayLog::AsyncCreateLogStreamContextOverlay::QueueDeactivated);
    
    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;

    if ((! ktl::status::succeeded(Status)) && (_OSRefCountTaken))
    {
        bool freed;
        
        if (_QueueActivated)
        {
            _FinalStatus = Status;
            _QueueActivated = false;
            _State = DeactivateQueue;
            _OverlayStreamFS->DeactivateQueue(completion);
            return;
        }
        
        freed = _OverlayLog->_StreamsTable.ReleaseOverlayStream(*_OverlayStreamFS);

        //
        // The overlay stream free service should have been removed
        // from the list if this finishes unsuccessfully
        //
        KInvariant(freed);
    }
    
    if (_OwnSyncEvent)
    {
        _OverlayStreamFS->ResetSyncEvent();
        _OwnSyncEvent = false;
    }

    _OverlayStreamFS = nullptr;
    _FSCreateOperation = nullptr;
    _FSOpenOperation = nullptr;
    _Path = nullptr;
    _SingleAccessWaitContext = nullptr;
    
    _OverlayLog->ReleaseRequestRef();
    
    Complete(Status);
}

void
OverlayLog::AsyncCreateLogStreamContextOverlay::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayLog::AsyncCreateLogStreamContextOverlay::OperationCompletion);

    KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(_LogStreamId),
                        "AsyncCreateLogStreamContextOverlay", Status,
                        (std::uint64_t)_State,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);
        
    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        DoComplete(Status);
        return;
    }
    
    
    switch (_State)
    {
        case Initial:
        {
            bool created;
            
            //
            // First step is to create the entry in the global streams
            // table for the new stream and then kick off its creation.
            // This will create the stream data structures on disk.
            //
            Status = _OverlayLog->_StreamsTable.CreateOrGetOverlayStream(false,    // Read Only
                                                                         _LogStreamId,
                                                                         _DiskId,
                                                                         _Path.RawPtr(),
                                                                         _MaxRecordSize,
                                                                         _StreamSize,
                                                                         _StreamMetadataSize,
                                                                         _OverlayStreamFS,
                                                                         created);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            _OSRefCountTaken = true;
            
            if (! created)
            {
                //
                // There is already a stream that has been created with
                // the same id.
                //
                Status = STATUS_SHARING_VIOLATION;
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            _QueueActivated = true;

            _FSCreateOperation = _new(GetThisAllocationTag(), GetThisAllocator())
                                    OverlayStreamFreeService::OperationCreate(*_OverlayStreamFS,
                                                                            *_OverlayLog->_BaseLogManager,
                                                                            *_OverlayLog->_BaseLogContainer,
                                                                            _DiskId,
                                                                            _Path.RawPtr(),
                                                                            _Alias.RawPtr(),
                                                                            _Flags,
                                                                            _LogStreamType,
                                                                            *_OverlayLog->_LCMBInfo);
            if (! _FSCreateOperation)
            {
                Status = STATUS_INSUFFICIENT_RESOURCES;
                KTraceOutOfMemory( 0, STATUS_INSUFFICIENT_RESOURCES, 0, 0, 0);
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            Status = _FSCreateOperation->Status();            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            ServiceWrapper::GlobalContext::SPtr globalContext;
            Status = ServiceWrapper::GlobalContext::Create(_LogStreamId.Get(),
                                                           GetThisAllocator(),
                                                           GetThisAllocationTag(),
                                                           globalContext);
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }
            
            _FSCreateOperation->SetGlobalContext(up_cast<KAsyncGlobalContext, ServiceWrapper::GlobalContext>(globalContext));
            
            
            Status = _OverlayStreamFS->CreateSyncWaitContext(_SingleAccessWaitContext); 
            if (! ktl::status::succeeded(Status))
            {
                KTraceOutOfMemory(0, Status, this, _State, _OverlayLog);
                DoComplete(Status);
                return;
            }

            //
            // Synchronize with Delete and Open
            //
            _State = SyncStreamAccess;
            _SingleAccessWaitContext->StartWaitUntilSet(this, completion);
            return;
        }

        case SyncStreamAccess:
        {
            _OwnSyncEvent = true;

            _State = CreateOverlayStream;

            _FSCreateOperation->StartCreateOperation(this,
                                                     completion);
            break;
        }

        case CreateOverlayStream:
        {
            //
            // Now that the stream data structures are created on disk,
            // open them up
            //            
            _State = OpenOverlayStream;

            _FSOpenOperation = _new(GetThisAllocationTag(), GetThisAllocator())
                                             OverlayStreamFreeService::OperationOpen(*_OverlayStreamFS,
                                                                                     *_OverlayLog,
                                                                                     *_OverlayLog->_BaseLogManager,
                                                                                     *_OverlayLog->_BaseLogContainer,
                                                                                     *_OverlayLog->_LCMBInfo); 
                                                                                     
            if (! _FSOpenOperation)
            {
                Status = STATUS_INSUFFICIENT_RESOURCES;
                KTraceOutOfMemory( 0, STATUS_INSUFFICIENT_RESOURCES, 0, 0, 0);
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            Status = _FSOpenOperation->Status();            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }
            
            ServiceWrapper::GlobalContext::SPtr globalContext;
            Status = ServiceWrapper::GlobalContext::Create(_LogStreamId.Get(),
                                                           GetThisAllocator(),
                                                           GetThisAllocationTag(),
                                                           globalContext);
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }
            
            _FSOpenOperation->SetGlobalContext(up_cast<KAsyncGlobalContext, ServiceWrapper::GlobalContext>(globalContext));
            _FSOpenOperation->StartOpenOperation(this,
                                                 completion);           
            break;
        }

        case OpenOverlayStream:
        {
            //
            // If there is an alias then add it to the table
            //
            if (_Alias)
            {
                Status = _OverlayLog->AddOrUpdateAlias(*_Alias,
                                                       _LogStreamId);
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    DoComplete(Status);
                    return;
                }
            }
                        
            //
            // All done
            //
            *_ResultLogStreamPtr = _OverlayStreamFS->GetOverlayStream();
            DoComplete(STATUS_SUCCESS);
            break;
        }

        case DeactivateQueue:
        {
            DoComplete(_FinalStatus);
            break;
        }
        
        default:
        {
            KInvariant(false);
        }
    }    
}

void
OverlayLog::AsyncCreateLogStreamContextOverlay::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    FSMContinue(status); 
}

void
OverlayLog::AsyncCreateLogStreamContextOverlay::QueueDeactivated(
    /* [in] */ ServiceWrapper& Service
    )
{
    static_cast<void>(Service);
    
    FSMContinue(STATUS_SUCCESS);
}

void
OverlayLog::AsyncCreateLogStreamContextOverlay::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayLog::AsyncCreateLogStreamContextOverlay::OnStart(
    )
{
    KInvariant(_State == Initial);

    ktl::StatusCode status = _OverlayLog->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }

    _OSRefCountTaken = false;
    _QueueActivated = false;
    _OwnSyncEvent = false;
    
    FSMContinue(STATUS_SUCCESS);   
}

void
OverlayLog::AsyncCreateLogStreamContextOverlay::StartCreateLogStream(
    /* [in] */ const RvdLogStreamId& LogStreamId,
    /* [in] */ const RvdLogStreamType& LogStreamType,
    /* [in] */ KGuid& DiskId,
    /* [in][optional] */ KString const * const Path,
    /* [in] */ std::uint32_t MaxRecordSize,
    /* [in] */ std::int64_t StreamSize,
    /* [in] */ std::uint32_t StreamMetadataSize,
    /* [in][optional] */ KString const * const Alias,
    /* [in] */ std::uint32_t Flags,
    /* [out] */ OverlayStream::SPtr& LogStream,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _State = Initial;
    
    _LogStreamId = LogStreamId;
    _LogStreamType = LogStreamType;
    _DiskId = DiskId;
    _Path = Path;
    _MaxRecordSize = MaxRecordSize;
    _StreamSize = StreamSize;
    _StreamMetadataSize = StreamMetadataSize;
    _ResultLogStreamPtr = &LogStream;
    _Alias = Alias;
    _Flags = Flags;

    Start(ParentAsyncContext, CallbackPtr);
}

void
OverlayLog::AsyncCreateLogStreamContextOverlay::StartCreateLogStream(
    /* [in] */ const RvdLogStreamId& LogStreamId,
    /* [in] */ const RvdLogStreamType& LogStreamType,
    /* [out] */ RvdLogStream::SPtr& LogStream,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    static_cast<void>(LogStreamId);
    static_cast<void>(LogStreamType);
    static_cast<void>(LogStream);
    static_cast<void>(ParentAsyncContext);
    static_cast<void>(CallbackPtr);
    
    //
    // OverlayStream should be created and not RvdLogStream
    //
    KInvariant(false);
}

OverlayLogBase::AsyncCreateLogStreamContext::AsyncCreateLogStreamContext()
{
}

OverlayLogBase::AsyncCreateLogStreamContext::~AsyncCreateLogStreamContext()
{
}

OverlayLog::AsyncCreateLogStreamContextOverlay::~AsyncCreateLogStreamContextOverlay()
{
}

void
OverlayLog::AsyncCreateLogStreamContextOverlay::OnReuse(
    )
{
}

OverlayLog::AsyncCreateLogStreamContextOverlay::AsyncCreateLogStreamContextOverlay(
    /* [in] */ OverlayLog& OContainer
    ) 
{
    _OverlayLog = &OContainer;
}

ktl::StatusCode
OverlayLog::CreateAsyncCreateLogStreamContext(
    /* [out] */ AsyncCreateLogStreamContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    OverlayLog::AsyncCreateLogStreamContextOverlay::SPtr context;

    status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    KFinally([&] { ReleaseRequestRef(); });
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncCreateLogStreamContextOverlay(*this);
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogContainer.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

//
// Delete Log Stream
//
void
OverlayLog::AsyncDeleteLogStreamContextOverlay::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;

    if (_OSRefCountTaken)
    {
        _OverlayLog->_StreamsTable.ReleaseOverlayStream(*_OverlayStreamFS);
    }

    if (_OwnSyncEvent)
    {
        _OverlayStreamFS->ResetSyncEvent();
        _OwnSyncEvent = false;
    }

    _FSDeleteOperation = nullptr;
    _OverlayStreamFS = nullptr;
    _SingleAccessWaitContext = nullptr;

    _OverlayLog->ReleaseRequestRef();

    Complete(Status);
}

void
OverlayLog::AsyncDeleteLogStreamContextOverlay::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayLog::AsyncDeleteLogStreamContextOverlay::OperationCompletion);

    KDbgCheckpointWDataInformational(0, "AsyncDeleteLogStreamContextOverlay", Status,
                        (std::uint64_t)_State,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);
        
    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        DoComplete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {
            Status = _OverlayLog->_StreamsTable.FindOverlayStream(_LogStreamId,
                                                                  _OverlayStreamFS);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            _OSRefCountTaken = true;

            _FSDeleteOperation = _new(GetThisAllocationTag(), GetThisAllocator())
                                    OverlayStreamFreeService::OperationDelete(*_OverlayStreamFS,
                                                                            *_OverlayLog->_BaseLogManager,
                                                                            *_OverlayLog->_BaseLogContainer,
                                                                            *_OverlayLog->_LCMBInfo);
            
            if (! _FSDeleteOperation)
            {
                Status = STATUS_INSUFFICIENT_RESOURCES;
                KTraceOutOfMemory( 0, STATUS_INSUFFICIENT_RESOURCES, 0, 0, 0);
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            Status = _FSDeleteOperation->Status();            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            ServiceWrapper::GlobalContext::SPtr globalContext;
            Status = ServiceWrapper::GlobalContext::Create(_LogStreamId.Get(),
                                                           GetThisAllocator(),
                                                           GetThisAllocationTag(),
                                                           globalContext);
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }
            
            _FSDeleteOperation->SetGlobalContext(up_cast<KAsyncGlobalContext, ServiceWrapper::GlobalContext>(globalContext));
            

            Status = _OverlayStreamFS->CreateSyncWaitContext(_SingleAccessWaitContext); 
            if (! ktl::status::succeeded(Status))
            {
                KTraceOutOfMemory(0, Status, this, _State, _OverlayLog);
                DoComplete(Status);
                return;
            }

            //
            // Synchronize with Create and Open
            //
            _State = SyncStreamAccess;
            _SingleAccessWaitContext->StartWaitUntilSet(this, completion);
            return;
        }

        case SyncStreamAccess:
        {
            _OwnSyncEvent = true;
            _State = DeleteOnDisk;

            _FSDeleteOperation->StartDeleteOperation(this,
                                                     completion);         
            
            break;
        }

        case DeleteOnDisk:
        {
            _State = ShutdownQueue;

            //
            // Remove any alias for this stream
            //
            Status = _OverlayLog->RemoveAliasByStreamId(_LogStreamId);


            if (! ktl::status::succeeded(Status))
            {
                //
                // StreamId not found
                //
                KTraceFailedAsyncRequest(Status, this, _State, 0);
            }
            
            
            ServiceWrapper::DeactivateQueueCallback queueDeactivated(this,
                                                                &OverlayLog::AsyncDeleteLogStreamContextOverlay::QueueDeactivated);           
            _OverlayStreamFS->DeactivateQueue(queueDeactivated);
            
            break;
        }

        case ShutdownQueue:
        {
            //
            // Release refcount for creation of the stream
            //
            _OverlayLog->_StreamsTable.ReleaseOverlayStream(*_OverlayStreamFS);
            DoComplete(STATUS_SUCCESS);
            break;
        }

        default:
        {
            KInvariant(false);
        }
    }    
}

void
OverlayLog::AsyncDeleteLogStreamContextOverlay::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    FSMContinue(status); 
}

void
OverlayLog::AsyncDeleteLogStreamContextOverlay::QueueDeactivated(
    /* [in] */ ServiceWrapper& Service
    )
{
    static_cast<void>(Service);
    FSMContinue(STATUS_SUCCESS); 
}

void
OverlayLog::AsyncDeleteLogStreamContextOverlay::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayLog::AsyncDeleteLogStreamContextOverlay::OnStart(
    )
{
    KInvariant(_State == Initial);

    ktl::StatusCode status = _OverlayLog->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }

    _OSRefCountTaken = false;
    _OwnSyncEvent = false;
    
    FSMContinue(STATUS_SUCCESS);   
}

void
OverlayLog::AsyncDeleteLogStreamContextOverlay::StartDeleteLogStream(
    /* [in] */ const RvdLogStreamId& LogStreamId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _State = Initial;
    
    _LogStreamId = LogStreamId;

    Start(ParentAsyncContext, CallbackPtr);
}

OverlayLogBase::AsyncDeleteLogStreamContext::~AsyncDeleteLogStreamContext()
{
}

OverlayLogBase::AsyncDeleteLogStreamContext::AsyncDeleteLogStreamContext()
{
}

OverlayLog::AsyncDeleteLogStreamContextOverlay::~AsyncDeleteLogStreamContextOverlay()
{
}

void
OverlayLog::AsyncDeleteLogStreamContextOverlay::OnReuse(
    )
{
}

OverlayLog::AsyncDeleteLogStreamContextOverlay::AsyncDeleteLogStreamContextOverlay(
    /* [in] */ OverlayLog& OC
    )
{
    _OverlayLog = &OC;
}

ktl::StatusCode
OverlayLog::CreateAsyncDeleteLogStreamContext(
    /* [out] */ AsyncDeleteLogStreamContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    OverlayLog::AsyncDeleteLogStreamContextOverlay::SPtr context;

    status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    KFinally([&] { ReleaseRequestRef(); });
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncDeleteLogStreamContextOverlay(*this);
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogContainer.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

//
// Open Log Stream
//
void
OverlayLog::AsyncOpenLogStreamContextOverlay::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;

    if (_OSRefCountTaken)
    {
        bool freed;
        
        freed = _OverlayLog->_StreamsTable.ReleaseOverlayStream(*_OverlayStreamFS);

    }
    
    if (_OwnSyncEvent)
    {
        _OverlayStreamFS->ResetSyncEvent();
        _OwnSyncEvent = false;
    }

    _FSOpenOperation = nullptr;
    _OverlayStreamFS = nullptr;
    _SingleAccessWaitContext = nullptr;
        
    _OverlayLog->ReleaseRequestRef();
    
    Complete(Status);
}

void
OverlayLog::AsyncOpenLogStreamContextOverlay::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayLog::AsyncOpenLogStreamContextOverlay::OperationCompletion);

    KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(_LogStreamId),
                        "AsyncOpenLogStreamContextOverlay", Status,
                        (std::uint64_t)_State,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);
        
    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        DoComplete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {            
            Status = _OverlayLog->_StreamsTable.FindOverlayStream(_LogStreamId,
                                                                  _OverlayStreamFS);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            _OSRefCountTaken = true;

            _FSOpenOperation = _new(GetThisAllocationTag(), GetThisAllocator())
                                    OverlayStreamFreeService::OperationOpen(*_OverlayStreamFS,
                                                                            *_OverlayLog,
                                                                            *_OverlayLog->_BaseLogManager,
                                                                            *_OverlayLog->_BaseLogContainer,
                                                                            *_OverlayLog->_LCMBInfo); 
            if (! _FSOpenOperation)
            {
                Status = STATUS_INSUFFICIENT_RESOURCES;
                KTraceOutOfMemory( 0, STATUS_INSUFFICIENT_RESOURCES, 0, 0, 0);
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            Status = _FSOpenOperation->Status();            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            ServiceWrapper::GlobalContext::SPtr globalContext;
            Status = ServiceWrapper::GlobalContext::Create(_LogStreamId.Get(),
                                                           GetThisAllocator(),
                                                           GetThisAllocationTag(),
                                                           globalContext);
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }
            
            _FSOpenOperation->SetGlobalContext(up_cast<KAsyncGlobalContext, ServiceWrapper::GlobalContext>(globalContext));
            
            
            Status = _OverlayStreamFS->CreateSyncWaitContext(_SingleAccessWaitContext); 
            if (! ktl::status::succeeded(Status))
            {
                KTraceOutOfMemory(0, Status, this, _State, _OverlayLog);
                DoComplete(Status);
                return;
            }

            //
            // Synchronize with Create and Delete
            //
            _State = SyncStreamAccess;
            _SingleAccessWaitContext->StartWaitUntilSet(this, completion);
            return;
        }

        case SyncStreamAccess:
        {
            _OwnSyncEvent = true;

            _State = OpenUp;
            
            _FSOpenOperation->StartOpenOperation(this,
                                                 completion);         
            
            break;
        }

        case OpenUp:
        {
            *_ResultLogStreamPtr = _OverlayStreamFS->GetOverlayStream();
            DoComplete(STATUS_SUCCESS);
            break;
        }

        default:
        {
            KInvariant(false);
        }
    }    
}

void
OverlayLog::AsyncOpenLogStreamContextOverlay::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayLog::AsyncOpenLogStreamContextOverlay::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    FSMContinue(status); 
}

void
OverlayLog::AsyncOpenLogStreamContextOverlay::OnStart(
    )
{
    KInvariant(_State == Initial);

    ktl::StatusCode status = _OverlayLog->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }

    _OwnSyncEvent = false;
    
    FSMContinue(STATUS_SUCCESS);   
}

void
OverlayLog::AsyncOpenLogStreamContextOverlay::StartOpenLogStream(
    /* [in] */ const RvdLogStreamId& LogStreamId,
    /* [out] */ OverlayStream::SPtr& LogStream,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _State = Initial;

    _OSRefCountTaken = false;
    _LogStreamId = LogStreamId;
    _ResultLogStreamPtr = &LogStream;

    Start(ParentAsyncContext, CallbackPtr);
}

void
OverlayLog::AsyncOpenLogStreamContextOverlay::StartOpenLogStream(
    /* [in] */ const RvdLogStreamId& LogStreamId,
    /* [out] */ RvdLogStream::SPtr& LogStream,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    static_cast<void>(LogStreamId);
    static_cast<void>(LogStream);
    static_cast<void>(ParentAsyncContext);
    static_cast<void>(CallbackPtr);
    
    //
    // OverlayStream should be opened not RvdLogStream
    //
    KInvariant(false);
}

OverlayLogBase::AsyncOpenLogStreamContext::AsyncOpenLogStreamContext()
{
}

OverlayLogBase::AsyncOpenLogStreamContext::~AsyncOpenLogStreamContext()
{
}

OverlayLog::AsyncOpenLogStreamContextOverlay::~AsyncOpenLogStreamContextOverlay()
{
}

void
OverlayLog::AsyncOpenLogStreamContextOverlay::OnReuse(
    )
{
}

OverlayLog::AsyncOpenLogStreamContextOverlay::AsyncOpenLogStreamContextOverlay(
    /* [in] */ OverlayLog& OContainer
    )
{
    _OverlayLog = &OContainer;
}

ktl::StatusCode
OverlayLog::CreateAsyncOpenLogStreamContext(
    /* [out] */ AsyncOpenLogStreamContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    OverlayLog::AsyncOpenLogStreamContextOverlay::SPtr context;

    status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    KFinally([&] { ReleaseRequestRef(); });
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncOpenLogStreamContextOverlay(*this);
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogContainer.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}


//
// Close Log Stream
//
void
OverlayLog::AsyncCloseLogStreamContextOverlay::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;

    if (_OSRefCountTaken)
    {
        _OverlayLog->_StreamsTable.ReleaseOverlayStream(*_OverlayStreamFS);
    }
    
    _FSOperation = nullptr;
    _OverlayStreamFS = nullptr;
    _OverlayStream = nullptr;
        
    _OverlayLog->ReleaseRequestRef();
    
    Complete(Status);
}

void
OverlayLog::AsyncCloseLogStreamContextOverlay::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayLog::AsyncCloseLogStreamContextOverlay::OperationCompletion);

    KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(_OverlayStream->GetStreamId()),
                                     "OverlayLog::AsyncCloseLogStreamContextOverlay", Status,
                                      (std::uint64_t)_State,
                                      (std::uint64_t)this,
                                      (std::uint64_t)0,
                                      (std::uint64_t)0);
        
    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        DoComplete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {
            _State = CloseStream;

            Status = _OverlayLog->_StreamsTable.FindOverlayStream(_OverlayStream->GetStreamId(),
                                                                                          _OverlayStreamFS);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }
            _OSRefCountTaken = true;

            Status = ServiceWrapper::Operation::Create(_FSOperation,
                                                     *(static_cast<ServiceWrapper*>(_OverlayStreamFS.RawPtr())),
                                                     GetThisAllocator(),
                                                     GetThisAllocationTag());
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            ServiceWrapper::GlobalContext::SPtr globalContext;
            Status = ServiceWrapper::GlobalContext::Create(_OverlayStream->GetStreamId().Get(),
                                                           GetThisAllocator(),
                                                           GetThisAllocationTag(),
                                                           globalContext);
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }
            
            _FSOperation->SetGlobalContext(up_cast<KAsyncGlobalContext, ServiceWrapper::GlobalContext>(globalContext));
            
            _FSOperation->StartCloseOperation(_OverlayStream.RawPtr(),
                                              this,
                                              completion);         
            
            break;
        }

    
        case CloseStream:
        {
            DoComplete(STATUS_SUCCESS);
            break;
        }

        default:
        {
            KInvariant(false);
        }
    }    
}

void
OverlayLog::AsyncCloseLogStreamContextOverlay::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayLog::AsyncCloseLogStreamContextOverlay::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    FSMContinue(status); 
}

void
OverlayLog::AsyncCloseLogStreamContextOverlay::OnStart(
    )
{
    KInvariant(_State == Initial);

    ktl::StatusCode status = _OverlayLog->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }

    _OSRefCountTaken = false;
    
    FSMContinue(STATUS_SUCCESS);   
}

void
OverlayLog::AsyncCloseLogStreamContextOverlay::StartCloseLogStream(
    /* [in] */ const OverlayStream::SPtr& OS,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _State = Initial;

    _OverlayStream = OS;

    Start(ParentAsyncContext, CallbackPtr);
}

OverlayLog::AsyncCloseLogStreamContextOverlay::~AsyncCloseLogStreamContextOverlay()
{
}

void
OverlayLog::AsyncCloseLogStreamContextOverlay::OnReuse(
    )
{
}

OverlayLog::AsyncCloseLogStreamContextOverlay::AsyncCloseLogStreamContextOverlay(
    /* [in] */ OverlayLog& OContainer
    )
{
    _OverlayLog = &OContainer;
}

ktl::StatusCode
OverlayLog::CreateAsyncCloseLogStreamContext(
    /* [out] */ AsyncCloseLogStreamContextOverlay::SPtr& Context
    )
{
    ktl::StatusCode status;
    OverlayLog::AsyncCloseLogStreamContextOverlay::SPtr context;

    status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    KFinally([&] { ReleaseRequestRef(); });
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncCloseLogStreamContextOverlay(*this);
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogContainer.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}


//
// EnumerateStreams
//
void
OverlayLog::AsyncEnumerateStreamsContextOverlay::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;
        
    _OverlayLog->ReleaseRequestRef();
    
    Complete(Status);
}

void
OverlayLog::AsyncEnumerateStreamsContextOverlay::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayLog::AsyncEnumerateStreamsContextOverlay::OperationCompletion);

    KDbgCheckpointWData(0,
                        "OverlayLog::AsyncEnumerateStreamsContextOverlay", Status,
                        (std::uint64_t)_State,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);
        
    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        DoComplete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {
            std::uint32_t resultCount, streamCount;
            RvdLogStreamId* streamIds;
            static opensf::guid const checkpointStreamGuid = {0xc9dc46e5, 0xb669, 0x4a25, {0xa9, 0xe2, 0xd, 0xff, 0x3d, 0x95, 0xc1, 0x63}};
            RvdLogStreamId checkpointStreamId(checkpointStreamGuid);

            do
            {
                streamCount = _OverlayLog->GetNumberOfStreams();

                _LogStreamIds->Clear();
                Status = _LogStreamIds->Reserve(streamCount);
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    DoComplete(Status);
                    return;                 
                }               

                std::uint8_t* p;
                std::uint32_t sizeNeeded = streamCount * sizeof(RvdLogStreamId);
                p = _new(GetThisAllocationTag(), GetThisAllocator()) std::uint8_t[sizeNeeded];
                streamIds = (RvdLogStreamId*)p;
                if (streamIds == NULL)
                {
                    Status = STATUS_INSUFFICIENT_RESOURCES;
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    DoComplete(Status);
                    return;                 
                }

                resultCount = _OverlayLog->GetStreams(streamCount, streamIds);
                if (resultCount <= streamCount)
                {
                    for (std::uint32_t i = 0; i < resultCount; i++)
                    {
                        if (streamIds[i] != checkpointStreamId)
                        {
                            Status = _LogStreamIds->Append(streamIds[i]);
                            if (! ktl::status::succeeded(Status))
                            {
                                _delete(streamIds);
                                streamIds = NULL;
                                KTraceFailedAsyncRequest(Status, this, _State, 0);
                                DoComplete(Status);
                                return;                 
                            }
                        }
                    }
                }
                
                _delete(streamIds);
                streamIds = NULL;               
            } while (resultCount > streamCount);
            
            DoComplete(STATUS_SUCCESS);
            break;
        }

        default:
        {
            KInvariant(false);
        }
    }    
}

void
OverlayLog::AsyncEnumerateStreamsContextOverlay::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayLog::AsyncEnumerateStreamsContextOverlay::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    FSMContinue(status); 
}

void
OverlayLog::AsyncEnumerateStreamsContextOverlay::OnStart(
    )
{
    KAssert(_State == Initial);

    ktl::StatusCode status = _OverlayLog->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }

    FSMContinue(STATUS_SUCCESS);   
}

void
OverlayLog::AsyncEnumerateStreamsContextOverlay::StartEnumerateStreams(
    /* [out] */ KArray<KtlLogStreamId>& LogStreamIds,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _State = Initial;

    _LogStreamIds = &LogStreamIds;
    
    Start(ParentAsyncContext, CallbackPtr);
}

OverlayLog::AsyncEnumerateStreamsContextOverlay::~AsyncEnumerateStreamsContextOverlay()
{
}

void
OverlayLog::AsyncEnumerateStreamsContextOverlay::OnReuse(
    )
{
}

OverlayLog::AsyncEnumerateStreamsContextOverlay::AsyncEnumerateStreamsContextOverlay(
    /* [in] */ OverlayLog& OContainer
    )
{
    _OverlayLog = &OContainer;
}

ktl::StatusCode
OverlayLog::CreateAsyncEnumerateStreamsContext(
    /* [out] */ AsyncEnumerateStreamsContextOverlay::SPtr& Context
    )
{
    ktl::StatusCode status;
    OverlayLog::AsyncEnumerateStreamsContextOverlay::SPtr context;

    status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    KFinally([&] { ReleaseRequestRef(); });
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncEnumerateStreamsContextOverlay(*this);
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogContainer.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

//
// Random APIs
//

ktl::StatusCode
OverlayLog::QueryLogType(/* [out] */ std::wstring& LogType)
{
    auto status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status)) { return status; }
    KFinally([&] { ReleaseRequestRef(); });
    return _BaseLogContainer->QueryLogType(LogType);
}

void
OverlayLog::QueryLogId(/* [out] */ KGuid& DiskId, /* [out] */ RvdLogId& LogId)
{
    ktl::StatusCode status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        KInvariant(false);
        return;
    }
    
    _BaseLogContainer->QueryLogId(DiskId,
                                 LogId);
}

void
OverlayLog::QuerySpaceInformation(
    /* [out][optional] */ std::uint64_t* const TotalSpace,
    /* [out][optional] */ std::uint64_t* const FreeSpace)
{
    ktl::StatusCode status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        KInvariant(false);
        return;
    }
    
    // TODO: De-Staging ?
    _BaseLogContainer->QuerySpaceInformation(TotalSpace,
                                             FreeSpace);
}

std::uint64_t
OverlayLog::QueryReservedSpace()
{
    ktl::StatusCode status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        KInvariant(false);
        return(0);
    }
    
    // TODO: De-Staging ?
    return(_BaseLogContainer->QueryReservedSpace());
}

std::uint64_t
OverlayLog::QueryCurrentReservation()
{
    ktl::StatusCode status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        KInvariant(false);
        return(0);
    }
    
    // TODO: De-Staging ?
    return(_BaseLogContainer->QueryCurrentReservation());
}

void
OverlayLog::QueryCacheSize(/* [out][optional] */ std::int64_t* const ReadCacheSizeLimit, /* [out][optional] */ std::int64_t* const ReadCacheUsage)
{
    ktl::StatusCode status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        KInvariant(false);
        return;
    }
    
    _BaseLogContainer->QueryCacheSize(ReadCacheSizeLimit,
                                     ReadCacheUsage);
}

void
OverlayLog::SetCacheSize(/* [in] */ std::int64_t CacheSizeLimit)
{
    ktl::StatusCode status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        KInvariant(false);
        return;
    }
    
    // TODO: De-Staging ?
    _BaseLogContainer->SetCacheSize(CacheSizeLimit);
}


//** Test support API
bool
OverlayLog::IsStreamIdValid(/* [in] */ RvdLogStreamId StreamId)
{
    // TODO: De-Staging ?
    return(_BaseLogContainer->IsStreamIdValid(StreamId));
}

bool
OverlayLog::GetStreamState(
    /* [in] */ RvdLogStreamId StreamId,
    /* [out][optional] */ bool * const IsOpen,
    /* [out][optional] */ bool * const IsClosed,
    /* [out][optional] */ bool * const IsDeleted)
{
    // TODO: De-Staging ?
    return(_BaseLogContainer->GetStreamState(StreamId, IsOpen, IsClosed, IsDeleted));
}

bool
OverlayLog::IsLogFlushed()
{
    // TODO: De-Staging ?
    return(_BaseLogContainer->IsLogFlushed());
}

std::uint32_t
OverlayLog::GetNumberOfStreams()
{
    return(_BaseLogContainer->GetNumberOfStreams());
}

std::uint32_t
OverlayLog::GetStreams(/* [in] */ std::uint32_t MaxResults, /* [in] */ RvdLogStreamId* Streams)
{
    return(_BaseLogContainer->GetStreams(MaxResults, Streams));
}

ktl::StatusCode
OverlayLog::SetShutdownEvent(
    /* [in][optional] */ KAsyncEvent* const EventToSignal
    )
{
    static_cast<void>(EventToSignal);
    
    //
    // This is used between the overlay and core logger only
    //
    KInvariant(false);
    return(STATUS_UNSUCCESSFUL);
}
        
std::uint32_t
OverlayLog::QueryMaxAllowedStreams()
{
    return(_BaseLogContainer->QueryMaxAllowedStreams());
}

std::uint32_t
OverlayLog::QueryMaxRecordSize()
{
    return(_BaseLogContainer->QueryMaxRecordSize());
}

std::uint32_t
OverlayLog::QueryMaxUserRecordSize() 
{
    return _BaseLogContainer->QueryMaxUserRecordSize();
}

std::uint32_t
OverlayLog::QueryUserRecordSystemMetadataOverhead() 
{
    return _BaseLogContainer->QueryUserRecordSystemMetadataOverhead();
}

void
OverlayLog::QueryLsnRangeInformation(
    /* [out] */ std::int64_t& LowestLsn,
    /* [out] */ std::int64_t& HighestLsn,
    /* [out] */ RvdLogStreamId& LowestLsnStreamId
    )
{
    return _BaseLogContainer->QueryLsnRangeInformation(LowestLsn, HighestLsn, LowestLsnStreamId);
}


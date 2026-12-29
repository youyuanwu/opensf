// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#ifdef UNIFY
#define UPASSTHROUGH 1
#endif

#include "KtlLogShimKernel.h"

//
// Create Log Stream
//
VOID
OverlayLog::AsyncCreateLogStreamContextOverlay::DoComplete(
    NTSTATUS Status
    )
{
    ServiceWrapper::DeactivateQueueCallback completion(this, &OverlayLog::AsyncCreateLogStreamContextOverlay::QueueDeactivated);
    
    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;

    if ((! ktl::status::succeeded(Status)) && (_OSRefCountTaken))
    {
        BOOLEAN freed;
        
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

VOID
OverlayLog::AsyncCreateLogStreamContextOverlay::FSMContinue(
    NTSTATUS Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayLog::AsyncCreateLogStreamContextOverlay::OperationCompletion);

    KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(_LogStreamId),
                        "AsyncCreateLogStreamContextOverlay", Status,
                        (ULONGLONG)_State,
                        (ULONGLONG)this,
                        (ULONGLONG)0,
                        (ULONGLONG)0);                                
        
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
            BOOLEAN created;
            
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

VOID
OverlayLog::AsyncCreateLogStreamContextOverlay::OperationCompletion(
    KAsyncContextBase* const ParentAsync,
    KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    NTSTATUS status = Async.Status();

    FSMContinue(status); 
}

VOID 
OverlayLog::AsyncCreateLogStreamContextOverlay::QueueDeactivated(
    ServiceWrapper& Service
    )
{
    static_cast<void>(Service);
    
    FSMContinue(STATUS_SUCCESS);
}

VOID
OverlayLog::AsyncCreateLogStreamContextOverlay::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

VOID
OverlayLog::AsyncCreateLogStreamContextOverlay::OnStart(
    )
{
    KInvariant(_State == Initial);

    NTSTATUS status = _OverlayLog->TryAcquireRequestRef();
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

VOID
OverlayLog::AsyncCreateLogStreamContextOverlay::StartCreateLogStream(
    const RvdLogStreamId& LogStreamId,
    const RvdLogStreamType& LogStreamType,
    KGuid& DiskId,
    KString const * const Path,
    ULONG MaxRecordSize,
    LONGLONG StreamSize,
    ULONG StreamMetadataSize,
    KString const * const Alias,
    DWORD Flags,
    OverlayStream::SPtr& LogStream,
    KAsyncContextBase* const ParentAsyncContext,
    KAsyncContextBase::CompletionCallback CallbackPtr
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

VOID
OverlayLog::AsyncCreateLogStreamContextOverlay::StartCreateLogStream(
    const RvdLogStreamId& LogStreamId,
    const RvdLogStreamType& LogStreamType,
    RvdLogStream::SPtr& LogStream,
    KAsyncContextBase* const ParentAsyncContext,
    KAsyncContextBase::CompletionCallback CallbackPtr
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

VOID
OverlayLog::AsyncCreateLogStreamContextOverlay::OnReuse(
    )
{
}

OverlayLog::AsyncCreateLogStreamContextOverlay::AsyncCreateLogStreamContextOverlay(
    OverlayLog& OContainer
    ) 
{
    _OverlayLog = &OContainer;
}

NTSTATUS
OverlayLog::CreateAsyncCreateLogStreamContext(
    AsyncCreateLogStreamContext::SPtr& Context
    )
{
    NTSTATUS status;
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
VOID
OverlayLog::AsyncDeleteLogStreamContextOverlay::DoComplete(
    NTSTATUS Status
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

VOID
OverlayLog::AsyncDeleteLogStreamContextOverlay::FSMContinue(
    NTSTATUS Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayLog::AsyncDeleteLogStreamContextOverlay::OperationCompletion);

    KDbgCheckpointWDataInformational(0, "AsyncDeleteLogStreamContextOverlay", Status,
                        (ULONGLONG)_State,
                        (ULONGLONG)this,
                        (ULONGLONG)0,
                        (ULONGLONG)0);                                
        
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

VOID
OverlayLog::AsyncDeleteLogStreamContextOverlay::OperationCompletion(
    KAsyncContextBase* const ParentAsync,
    KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    NTSTATUS status = Async.Status();

    FSMContinue(status); 
}

VOID
OverlayLog::AsyncDeleteLogStreamContextOverlay::QueueDeactivated(
    ServiceWrapper& Service
    )
{
    static_cast<void>(Service);
    FSMContinue(STATUS_SUCCESS); 
}

VOID
OverlayLog::AsyncDeleteLogStreamContextOverlay::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

VOID
OverlayLog::AsyncDeleteLogStreamContextOverlay::OnStart(
    )
{
    KInvariant(_State == Initial);

    NTSTATUS status = _OverlayLog->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }

    _OSRefCountTaken = false;
    _OwnSyncEvent = false;
    
    FSMContinue(STATUS_SUCCESS);   
}

VOID
OverlayLog::AsyncDeleteLogStreamContextOverlay::StartDeleteLogStream(
    const RvdLogStreamId& LogStreamId,
    KAsyncContextBase* const ParentAsyncContext,
    KAsyncContextBase::CompletionCallback CallbackPtr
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

VOID
OverlayLog::AsyncDeleteLogStreamContextOverlay::OnReuse(
    )
{
}

OverlayLog::AsyncDeleteLogStreamContextOverlay::AsyncDeleteLogStreamContextOverlay(
    OverlayLog& OC
    )
{
    _OverlayLog = &OC;
}

NTSTATUS
OverlayLog::CreateAsyncDeleteLogStreamContext(
    AsyncDeleteLogStreamContext::SPtr& Context
    )
{
    NTSTATUS status;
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
VOID
OverlayLog::AsyncOpenLogStreamContextOverlay::DoComplete(
    NTSTATUS Status
    )
{
    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;

    if (_OSRefCountTaken)
    {
        BOOLEAN freed;
        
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

VOID
OverlayLog::AsyncOpenLogStreamContextOverlay::FSMContinue(
    NTSTATUS Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayLog::AsyncOpenLogStreamContextOverlay::OperationCompletion);

    KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(_LogStreamId),
                        "AsyncOpenLogStreamContextOverlay", Status,
                        (ULONGLONG)_State,
                        (ULONGLONG)this,
                        (ULONGLONG)0,
                        (ULONGLONG)0);                                
        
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

VOID
OverlayLog::AsyncOpenLogStreamContextOverlay::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

VOID
OverlayLog::AsyncOpenLogStreamContextOverlay::OperationCompletion(
    KAsyncContextBase* const ParentAsync,
    KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    NTSTATUS status = Async.Status();

    FSMContinue(status); 
}

VOID
OverlayLog::AsyncOpenLogStreamContextOverlay::OnStart(
    )
{
    KInvariant(_State == Initial);

    NTSTATUS status = _OverlayLog->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }

    _OwnSyncEvent = false;
    
    FSMContinue(STATUS_SUCCESS);   
}

VOID
OverlayLog::AsyncOpenLogStreamContextOverlay::StartOpenLogStream(
    const RvdLogStreamId& LogStreamId,
    OverlayStream::SPtr& LogStream,
    KAsyncContextBase* const ParentAsyncContext,
    KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _State = Initial;

    _OSRefCountTaken = false;
    _LogStreamId = LogStreamId;
    _ResultLogStreamPtr = &LogStream;

    Start(ParentAsyncContext, CallbackPtr);
}

VOID
OverlayLog::AsyncOpenLogStreamContextOverlay::StartOpenLogStream(
    const RvdLogStreamId& LogStreamId,
    RvdLogStream::SPtr& LogStream,
    KAsyncContextBase* const ParentAsyncContext,
    KAsyncContextBase::CompletionCallback CallbackPtr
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

VOID
OverlayLog::AsyncOpenLogStreamContextOverlay::OnReuse(
    )
{
}

OverlayLog::AsyncOpenLogStreamContextOverlay::AsyncOpenLogStreamContextOverlay(
    OverlayLog& OContainer
    )
{
    _OverlayLog = &OContainer;
}

NTSTATUS
OverlayLog::CreateAsyncOpenLogStreamContext(
    AsyncOpenLogStreamContext::SPtr& Context
    )
{
    NTSTATUS status;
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
VOID
OverlayLog::AsyncCloseLogStreamContextOverlay::DoComplete(
    NTSTATUS Status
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

VOID
OverlayLog::AsyncCloseLogStreamContextOverlay::FSMContinue(
    NTSTATUS Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayLog::AsyncCloseLogStreamContextOverlay::OperationCompletion);

    KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(_OverlayStream->GetStreamId()),
                                     "OverlayLog::AsyncCloseLogStreamContextOverlay", Status,
                                      (ULONGLONG)_State,
                                      (ULONGLONG)this,
                                      (ULONGLONG)0,
                                      (ULONGLONG)0);                                
        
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

VOID
OverlayLog::AsyncCloseLogStreamContextOverlay::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

VOID
OverlayLog::AsyncCloseLogStreamContextOverlay::OperationCompletion(
    KAsyncContextBase* const ParentAsync,
    KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    NTSTATUS status = Async.Status();

    FSMContinue(status); 
}

VOID
OverlayLog::AsyncCloseLogStreamContextOverlay::OnStart(
    )
{
    KInvariant(_State == Initial);

    NTSTATUS status = _OverlayLog->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }

    _OSRefCountTaken = false;
    
    FSMContinue(STATUS_SUCCESS);   
}

VOID
OverlayLog::AsyncCloseLogStreamContextOverlay::StartCloseLogStream(
    const OverlayStream::SPtr& OS,
    KAsyncContextBase* const ParentAsyncContext,
    KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _State = Initial;

    _OverlayStream = OS;

    Start(ParentAsyncContext, CallbackPtr);
}

OverlayLog::AsyncCloseLogStreamContextOverlay::~AsyncCloseLogStreamContextOverlay()
{
}

VOID
OverlayLog::AsyncCloseLogStreamContextOverlay::OnReuse(
    )
{
}

OverlayLog::AsyncCloseLogStreamContextOverlay::AsyncCloseLogStreamContextOverlay(
    OverlayLog& OContainer
    )
{
    _OverlayLog = &OContainer;
}

NTSTATUS
OverlayLog::CreateAsyncCloseLogStreamContext(
    AsyncCloseLogStreamContextOverlay::SPtr& Context
    )
{
    NTSTATUS status;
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
VOID
OverlayLog::AsyncEnumerateStreamsContextOverlay::DoComplete(
    NTSTATUS Status
    )
{
    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;
        
    _OverlayLog->ReleaseRequestRef();
    
    Complete(Status);
}

VOID
OverlayLog::AsyncEnumerateStreamsContextOverlay::FSMContinue(
    NTSTATUS Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayLog::AsyncEnumerateStreamsContextOverlay::OperationCompletion);

    KDbgCheckpointWData(0,
                        "OverlayLog::AsyncEnumerateStreamsContextOverlay", Status,
                        (ULONGLONG)_State,
                        (ULONGLONG)this,
                        (ULONGLONG)0,
                        (ULONGLONG)0);                                
        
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
            ULONG resultCount, streamCount;
            RvdLogStreamId* streamIds;
            static GUID const checkpointStreamGuid = {0xc9dc46e5, 0xb669, 0x4a25, {0xa9, 0xe2, 0xd, 0xff, 0x3d, 0x95, 0xc1, 0x63}};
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

                PUCHAR p;
                ULONG sizeNeeded = streamCount * sizeof(RvdLogStreamId);
                p = _new(GetThisAllocationTag(), GetThisAllocator()) UCHAR[sizeNeeded];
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
                    for (ULONG i = 0; i < resultCount; i++)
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

VOID
OverlayLog::AsyncEnumerateStreamsContextOverlay::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

VOID
OverlayLog::AsyncEnumerateStreamsContextOverlay::OperationCompletion(
    KAsyncContextBase* const ParentAsync,
    KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    NTSTATUS status = Async.Status();

    FSMContinue(status); 
}

VOID
OverlayLog::AsyncEnumerateStreamsContextOverlay::OnStart(
    )
{
    KAssert(_State == Initial);

    NTSTATUS status = _OverlayLog->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }

    FSMContinue(STATUS_SUCCESS);   
}

VOID
OverlayLog::AsyncEnumerateStreamsContextOverlay::StartEnumerateStreams(
    KArray<KtlLogStreamId>& LogStreamIds,
    KAsyncContextBase* const ParentAsyncContext,
    KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _State = Initial;

    _LogStreamIds = &LogStreamIds;
    
    Start(ParentAsyncContext, CallbackPtr);
}

OverlayLog::AsyncEnumerateStreamsContextOverlay::~AsyncEnumerateStreamsContextOverlay()
{
}

VOID
OverlayLog::AsyncEnumerateStreamsContextOverlay::OnReuse(
    )
{
}

OverlayLog::AsyncEnumerateStreamsContextOverlay::AsyncEnumerateStreamsContextOverlay(
    OverlayLog& OContainer
    )
{
    _OverlayLog = &OContainer;
}

NTSTATUS
OverlayLog::CreateAsyncEnumerateStreamsContext(
    AsyncEnumerateStreamsContextOverlay::SPtr& Context
    )
{
    NTSTATUS status;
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

NTSTATUS
OverlayLog::QueryLogType(std::wstring& LogType)
{
    auto status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status)) { return status; }
    KFinally([&] { ReleaseRequestRef(); });
    return _BaseLogContainer->QueryLogType(LogType);
}

VOID
OverlayLog::QueryLogId(KGuid& DiskId, RvdLogId& LogId)
{
    NTSTATUS status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        KInvariant(false);
        return;
    }
    
    _BaseLogContainer->QueryLogId(DiskId,
                                 LogId);
}

VOID
OverlayLog::QuerySpaceInformation(
    ULONGLONG* const TotalSpace,
    ULONGLONG* const FreeSpace)
{
    NTSTATUS status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        KInvariant(false);
        return;
    }
    
    // TODO: De-Staging ?
    _BaseLogContainer->QuerySpaceInformation(TotalSpace,
                                             FreeSpace);
}

ULONGLONG
OverlayLog::QueryReservedSpace()
{
    NTSTATUS status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        KInvariant(false);
        return(0);
    }
    
    // TODO: De-Staging ?
    return(_BaseLogContainer->QueryReservedSpace());
}

ULONGLONG
OverlayLog::QueryCurrentReservation()
{
    NTSTATUS status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        KInvariant(false);
        return(0);
    }
    
    // TODO: De-Staging ?
    return(_BaseLogContainer->QueryCurrentReservation());
}

VOID
OverlayLog::QueryCacheSize(LONGLONG* const ReadCacheSizeLimit, LONGLONG* const ReadCacheUsage)
{
    NTSTATUS status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        KInvariant(false);
        return;
    }
    
    _BaseLogContainer->QueryCacheSize(ReadCacheSizeLimit,
                                     ReadCacheUsage);
}

VOID
OverlayLog::SetCacheSize(LONGLONG CacheSizeLimit)
{
    NTSTATUS status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        KInvariant(false);
        return;
    }
    
    // TODO: De-Staging ?
    _BaseLogContainer->SetCacheSize(CacheSizeLimit);
}


//** Test support API
BOOLEAN
OverlayLog::IsStreamIdValid(RvdLogStreamId StreamId)
{
    // TODO: De-Staging ?
    return(_BaseLogContainer->IsStreamIdValid(StreamId));
}

BOOLEAN
OverlayLog::GetStreamState(
    RvdLogStreamId StreamId,
    BOOLEAN * const IsOpen,
    BOOLEAN * const IsClosed,
    BOOLEAN * const IsDeleted)
{
    // TODO: De-Staging ?
    return(_BaseLogContainer->GetStreamState(StreamId, IsOpen, IsClosed, IsDeleted));
}

BOOLEAN
OverlayLog::IsLogFlushed()
{
    // TODO: De-Staging ?
    return(_BaseLogContainer->IsLogFlushed());
}

ULONG
OverlayLog::GetNumberOfStreams()
{
    return(_BaseLogContainer->GetNumberOfStreams());
}

ULONG
OverlayLog::GetStreams(ULONG MaxResults, RvdLogStreamId* Streams)
{
    return(_BaseLogContainer->GetStreams(MaxResults, Streams));
}

NTSTATUS
OverlayLog::SetShutdownEvent(
    KAsyncEvent* const EventToSignal
    )
{
    static_cast<void>(EventToSignal);
    
    //
    // This is used between the overlay and core logger only
    //
    KInvariant(false);
    return(STATUS_UNSUCCESSFUL);
}
        
ULONG
OverlayLog::QueryMaxAllowedStreams()
{
    return(_BaseLogContainer->QueryMaxAllowedStreams());
}

ULONG
OverlayLog::QueryMaxRecordSize()
{
    return(_BaseLogContainer->QueryMaxRecordSize());
}

ULONG 
OverlayLog::QueryMaxUserRecordSize() 
{
    return _BaseLogContainer->QueryMaxUserRecordSize();
}

ULONG 
OverlayLog::QueryUserRecordSystemMetadataOverhead() 
{
    return _BaseLogContainer->QueryUserRecordSystemMetadataOverhead();
}

VOID
OverlayLog::QueryLsnRangeInformation(
    LONGLONG& LowestLsn,
    LONGLONG& HighestLsn,
    RvdLogStreamId& LowestLsnStreamId
    )
{
    return _BaseLogContainer->QueryLsnRangeInformation(LowestLsn, HighestLsn, LowestLsnStreamId);
}


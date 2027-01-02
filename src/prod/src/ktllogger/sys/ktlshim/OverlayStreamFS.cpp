// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module opensf.ktl.logger.shim;
import std;
import opensf.ktl.trace;

OverlayStreamFreeService::OverlayStreamFreeService(
    /* [in] */ KtlLogStreamId& StreamId,
    /* [in] */ KGuid DiskId,
    /* [in][optional] */ KString const * const Path,
    /* [in] */ std::uint32_t MaxRecordSize,
    /* [in] */ std::int64_t StreamSize,
    /* [in] */ std::uint32_t StreamMetadataSize
    ) : ServiceWrapper(&OverlayStream::CreateUnderlyingService),
        _StreamId(StreamId),
        _DiskId(DiskId),
        _Path(Path),
        _OnListCount(0),
        _LCMBEntryIndex((std::uint32_t)-1),
        _MaxRecordSize(MaxRecordSize),
        _StreamSize(StreamSize),
        _StreamMetadataSize(StreamMetadataSize),
        _SingleAccessEvent(false, true)              // Auto reset, initially signalled
{
}

OverlayStreamFreeService::~OverlayStreamFreeService()
{
}

void
OverlayStreamFreeService::IncrementOnListCount(
    )
{
    ++_OnListCount;
}
        
bool
OverlayStreamFreeService::DecrementOnListCount(
)
{
    std::uint32_t count;

    count = --_OnListCount;

    return(count == 0);
}

//
// Service OperationClose support
//
void
OverlayStreamFreeService::OpenToCloseTransitionCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{    
    ktl::StatusCode status = Async.Status();
    ServiceWrapper::Operation* op = _CloseOp;
    
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, op, 0, 0);

        //
        // If the final flush fails then we don't want to fail the
        // close
        //
        status = ktl::status::success;
    }
        
    ServiceWrapper::OpenToCloseTransitionWorker(status, *op, _CloseCompletion);
}

ktl::StatusCode OverlayStreamFreeService::OpenToCloseTransitionWorker(
    /* [in] */ ktl::StatusCode,
    /* [in] */ ServiceWrapper::Operation& Op,
    /* [in] */ KAsyncServiceBase::CloseCompletionCallback CloseCompletion
    )
{
    ktl::StatusCode status;

    _CloseOp = &Op;
    _CloseCompletion = CloseCompletion;

    OverlayStream::SPtr overlayStream = down_cast<OverlayStream>(GetUnderlyingService());
    OverlayStream::CoalesceRecords::SPtr coalesceRecords = overlayStream->GetCoalesceRecords();

    if (coalesceRecords)
    {        
        KAsyncContextBase::CompletionCallback completion(this, &OverlayStreamFreeService::OpenToCloseTransitionCompletion);
        coalesceRecords->FlushAllRecordsForClose(completion);
        status = ktl::status::pending;
    } else {
        status = ServiceWrapper::OpenToCloseTransitionWorker(ktl::status::success, Op, _CloseCompletion);
    }
    
    return(status);
}

//
// Initialize a brand new shared log stream
//
void
OverlayStreamFreeService::AsyncInitializeStreamContext::OnCompleted(
    )
{
    _State = ktl::status::succeeded(Status()) ? Completed : CompletedWithError;
    _LogManager = nullptr;
    _SharedLog = nullptr;
    _DedMBInfo = nullptr;

    _DedicatedLogStream = nullptr;
    if (_DedicatedLogContainer)
    {
        _DedicatedLogContainer->SetShutdownEvent(nullptr);
        _DedicatedLogContainer = nullptr;
    }
    _CreateLogContext = nullptr;
    _CreateStreamContext = nullptr;
    
    _SharedLogStream = nullptr;
    _LCMBInfo = nullptr;
    _AddEntryContext = nullptr;
    _UpdateEntryContext = nullptr;
    _Path = nullptr;
}

ktl::StatusCode
OverlayStreamFreeService::CreateSyncWaitContext(
    /* [out] */ KAsyncEvent::WaitContext::SPtr& WaitContext
    )
{
    ktl::StatusCode status;

    status = _SingleAccessEvent.CreateWaitContext(GetThisAllocationTag(), GetThisAllocator(), WaitContext); 
    return(status);
}

void
OverlayStreamFreeService::ResetSyncEvent(
    )
{
    _SingleAccessEvent.SetEvent();
}

void
OverlayStreamFreeService::AsyncInitializeStreamContext::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayStreamFreeService::AsyncInitializeStreamContext::OperationCompletion);

    KDbgCheckpointWData(GetActivityId(), "AsyncInitializeStreamContext", Status,
                        (std::uint64_t)_State,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);

    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        Complete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {
            KGuid diskId;
            KtlLogContainerId sharedLogId;

            //
            // First step is to allocate all of the resources needed
            // including shared metadata access, log container and log
            // stream creation asyncs
            //
            _State = AllocateResources;
            
            _SharedLog->QueryLogId(diskId, sharedLogId);
            
            Status = DedicatedLCMBInfoAccess::Create(_DedMBInfo,
                                                  _DiskId,
                                                  _Path ? std::optional(_Path->AsView()) : std::nullopt,
                                                  _ContainerId,
                                                  _StreamMetadataSize,
                                                  GetThisAllocator(),
                                                  GetThisAllocationTag());
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                Complete(Status);
                return;
            }
            
            Status = _LCMBInfo->CreateAsyncAddEntryContext(_AddEntryContext);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                Complete(Status);
                return;
            }

            Status = _LCMBInfo->CreateAsyncUpdateEntryContext(_UpdateEntryContext);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                Complete(Status);
                return;
            }

            Status = _LogManager->CreateAsyncCreateLogContext(_CreateLogContext);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                Complete(Status);
                return;
            }
            
            Status = _SharedLog->CreateAsyncCreateLogStreamContext(_CreateStreamContext);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                Complete(Status);
                return;
            }

            // AsyncCreateLogStreamContext for dedicated container will
            // be allocated later after dedicated container is created
            
            //
            // Next step is to add an entry in the shared metadata
            // associated with the shared log container.
            //
            _State = UpdateSharedMetadata;
            _AddEntryContext->StartAddEntry(_StreamId,
                                           _StreamMetadataSize,
                                           _MaxRecordSize,
                                           _StreamSize,
                                           SharedLCMBInfoAccess::FlagCreating,
                                           _Path.RawPtr(),
                                           _Alias.RawPtr(),
                                           &_LCMBEntryIndex,
                                           this,
                                           completion);
            
            break;
        }

        case UpdateSharedMetadata:
        {
            _State = CreateSharedStream;

            ktl::Invariant(_LCMBEntryIndex != (std::uint32_t)-1, "_LCMBEntryIndex != (std::uint32_t)-1");

            _CreateStreamContext->StartCreateLogStream(_StreamId,
                                                       _LogStreamType,
                                                       _SharedLogStream,
                                                       this,
                                                       completion);
            
            break;
        }

        case CreateSharedStream:
        {
            _State = CreateDedicatedContainer;

            if (_Path)
            {
                _CreateLogContext->StartCreateLog(_Path->AsView(),
                                                  _ContainerId,
                                                  _OS->_DedicatedLogContainerType,
                                                  _StreamSize + DedicatedContainerSizeFudgeFactor(_StreamSize),
                                                  _OS->_DedicatedLogContainerStreamCount,
                                                  _OS->_MaxRecordSize,
                                                  _Flags,
                                                  _DedicatedLogContainer,
                                                  this,
                                                  completion);
            } else {
                _CreateLogContext->StartCreateLog(_DiskId,
                                                  _ContainerId,
                                                  _OS->_DedicatedLogContainerType,
                                                  _StreamSize + DedicatedContainerSizeFudgeFactor(_StreamSize),
                                                  _OS->_DedicatedLogContainerStreamCount,
                                                  _OS->_MaxRecordSize,
                                                  _Flags,
                                                  _DedicatedLogContainer,
                                                  this,
                                                  completion);
            }
            break;
        }

        case CreateDedicatedContainer:
        {
            KBuffer::SPtr securityDescriptor = nullptr;

            //
            // Set shutdown event on the dedicated log container. It will fire
            // when the container is completely shutdown in the
            // destructor.
            //
            Status = _DedicatedLogContainer->SetShutdownEvent(&_DedicatedLogShutdownEvent);
            ktl::Invariant(ktl::status::succeeded(Status), "ktl::status::succeeded(Status)");
            
            _State = CreatedDedicatedMetadata;

            _DedMBInfo->StartInitializeMetadataBlock(securityDescriptor,
                                                     this,
                                                     completion);
            
            break;
        }

        case CreatedDedicatedMetadata:
        {
            _State = CreateDedicatedStream;

            _CreateStreamContext = nullptr;

            Status = _DedicatedLogContainer->CreateAsyncCreateLogStreamContext(_CreateStreamContext);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                Complete(Status);
                return;
            }           

            _CreateStreamContext->StartCreateLogStream(_StreamId,
                                                       _LogStreamType,
                                                       _DedicatedLogStream,
                                                       this,
                                                       completion);
                        
            break;
        }

        case CreateDedicatedStream:
        {
            _State = MarkStreamCreated;

            _UpdateEntryContext->StartUpdateEntry(_StreamId,
                                                 nullptr,          // DedicatedContainerPath
                                                 nullptr,          // Alias
                                                 SharedLCMBInfoAccess::FlagCreated,
                                                 false,         // RemoveEntry
                                                 _LCMBEntryIndex,
                                                 this,
                                                 completion);

            break;
        }

        case MarkStreamCreated:
        {
            _OS->SetLCMBEntryIndex(_LCMBEntryIndex);

            _State = WaitForDedicatedContainerClose;
            _CreateLogContext = nullptr;
            _CreateStreamContext = nullptr;
            _DedicatedLogStream = nullptr;
            _DedicatedLogContainer = nullptr;
            _DedicatedLogShutdownWait->StartWaitUntilSet(this,
                                                         completion);
            break;
        }

        case WaitForDedicatedContainerClose:
        {

            Complete(ktl::status::success);
            return;
        }
        
        default:
        {
            ktl::Invariant(false, "false");
        }
    }    
}

void
OverlayStreamFreeService::AsyncInitializeStreamContext::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{   
    ktl::StatusCode status = Async.Status();

    FSMContinue(status);
}

void
OverlayStreamFreeService::AsyncInitializeStreamContext::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayStreamFreeService::AsyncInitializeStreamContext::OnStart(
    )
{
    ktl::Invariant(_State == Initial, "_State == Initial");
    
    FSMContinue(ktl::status::success);
}

void
OverlayStreamFreeService::AsyncInitializeStreamContext::StartInitializeStream(
    /* [in] */ RvdLogManager& LogManager,
    /* [in] */ RvdLog& SharedLog,
    /* [in] */ SharedLCMBInfoAccess& LCMBInfo,
    /* [in] */ KGuid& DiskId,
    /* [in][optional] */ KString const * const Path,
    /* [in] */ const RvdLogStreamType LogStreamType,
    /* [in] */ KtlLogStreamId& StreamId,
    /* [in] */ std::uint32_t MaxRecordSize,
    /* [in] */ std::int64_t StreamSize,
    /* [in] */ std::uint32_t StreamMetadataSize,
    /* [in][optional] */ KString const * const Alias,
    /* [in] */ std::uint32_t Flags,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _State = Initial;

    _LogManager = &LogManager;
    _SharedLog = &SharedLog;
    _LCMBInfo = &LCMBInfo;
    _DiskId = DiskId;
    _StreamId = StreamId;
    _LogStreamType = LogStreamType;
    _ContainerId = *((KtlLogContainerId*)(&_StreamId));
    _MaxRecordSize = MaxRecordSize;
    _StreamSize = StreamSize;
    _StreamMetadataSize = StreamMetadataSize;
    _Alias = Alias;
    _Path = Path;
    _Flags = Flags;
    
    Start(ParentAsyncContext, CallbackPtr);
}

OverlayStreamFreeService::AsyncInitializeStreamContext::~AsyncInitializeStreamContext()
{
}

void
OverlayStreamFreeService::AsyncInitializeStreamContext::OnReuse(
    )
{
    _DedicatedLogShutdownEvent.ResetEvent();
    _DedicatedLogShutdownWait->Reuse();
}

OverlayStreamFreeService::AsyncInitializeStreamContext::AsyncInitializeStreamContext(
    /* [in] */ OverlayStreamFreeService& OS
    )
{
    ktl::StatusCode status;

    //
    // Allocate a waiter for the base container close event
    //
    status = _DedicatedLogShutdownEvent.CreateWaitContext(GetThisAllocationTag(),
                                                          GetThisAllocator(),
                                                          _DedicatedLogShutdownWait);
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    _OS = &OS;
}

ktl::StatusCode
OverlayStreamFreeService::CreateAsyncInitializeStreamContext(
    /* [out] */ AsyncInitializeStreamContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    OverlayStreamFreeService::AsyncInitializeStreamContext::SPtr context;

    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncInitializeStreamContext(*this);
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, context.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

//
// Service Operation Create
//
void
OverlayStreamFreeService::OperationCreateCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    ktl::StatusCode status = Async.Status();
    ServiceWrapper::Operation* op = (ServiceWrapper::Operation*)ParentAsync;
    OverlayStreamFreeService::OperationCreate* operationCreate = (OverlayStreamFreeService::OperationCreate*)(op);
    
    if (! ktl::status::succeeded(status))
    {
        KDbgCheckpointWData(0, "OverlayStreamFreeService::OperationCreateCompletion", status,
                            (std::uint64_t)op,
                            (std::uint64_t)this,
                            (std::uint64_t)0,
                            (std::uint64_t)0);
    }

    operationCreate->_InitializeStreamContext = nullptr;
    op->CompleteOpAndStartNext(status);
}

void
OverlayStreamFreeService::OnOperationCreate(
    /* [in] */ ServiceWrapper::Operation& Op
    )
{
    ktl::StatusCode status;
    OverlayStreamFreeService::OperationCreate* operationCreate;
    AsyncInitializeStreamContext::SPtr context;

    operationCreate = (OverlayStreamFreeService::OperationCreate*)(&Op);
    
    status = CreateAsyncInitializeStreamContext(operationCreate->_InitializeStreamContext);

    if (ktl::status::succeeded(status))
    {
        KAsyncContextBase::CompletionCallback completion(this, &OverlayStreamFreeService::OperationCreateCompletion);
        operationCreate->_InitializeStreamContext->StartInitializeStream(*operationCreate->_BaseLogManager,
                                                        *operationCreate->_BaseSharedLog,
                                                        *operationCreate->_LCMBInfo,
                                                        operationCreate->_DiskId,
                                                        operationCreate->_Path.RawPtr(),
                                                        operationCreate->_LogStreamType,
                                                        _StreamId,
                                                        _MaxRecordSize,
                                                        _StreamSize,
                                                        _StreamMetadataSize,
                                                        operationCreate->_Alias.RawPtr(),
                                                        operationCreate->_Flags,
                                                        &Op,
                                                        completion);
    } else {
        //
        // We need to fail the create back to the original caller
        //
        Op.CompleteOpAndStartNext(status);
    }
}

OverlayStreamFreeService::OperationCreate::~OperationCreate()
{
}

OverlayStreamFreeService::OperationCreate::OperationCreate(
    /* [in] */ OverlayStreamFreeService& OS,
    /* [in] */ RvdLogManager& BaseLogManager,
    /* [in] */ RvdLog& BaseSharedLog,
    /* [in] */ KGuid& DiskId,
    /* [in][optional] */ KString const * const Path,
    /* [in][optional] */ KString const * const Alias,
    /* [in] */ std::uint32_t Flags,
    /* [in] */ const RvdLogStreamType LogStreamType,
    /* [in] */ SharedLCMBInfoAccess& LCMBInfo
   ) :  ServiceWrapper::Operation(static_cast<ServiceWrapper&>(OS)),
        _BaseLogManager(&BaseLogManager),
        _BaseSharedLog(&BaseSharedLog),
        _LCMBInfo(&LCMBInfo),
        _DiskId(DiskId),
        _Path(Path),
        _Alias(Alias),
        _Flags(Flags),
        _LogStreamType(LogStreamType)
{
}

//
// Open
//

OverlayStreamFreeService::OperationOpen::~OperationOpen()
{
}

OverlayStreamFreeService::OperationOpen::OperationOpen(
    /* [in] */ OverlayStreamFreeService& OS,
    /* [in] */ OverlayLog& OverlayLog,
    /* [in] */ RvdLogManager& BaseLogManager,
    /* [in] */ RvdLog& BaseSharedLog,
    /* [in] */ SharedLCMBInfoAccess& LCMBInfo
   ) :  ServiceWrapper::Operation(static_cast<ServiceWrapper&>(OS)),
        _OverlayLog(&OverlayLog),
        _BaseLogManager(&BaseLogManager),
        _BaseSharedLog(&BaseSharedLog),
        _LCMBInfo(&LCMBInfo)
{
}

//
// Delete
//
void
OverlayStreamFreeService::AsyncDeleteStreamContext::OnCompleted(
    )
{
    _State = ktl::status::succeeded(Status()) ? Completed : CompletedWithError;
    _LogManager = nullptr;
    _SharedLog = nullptr;
    _LCMBInfo = nullptr;
    _DedMBInfo = nullptr;
    _DeleteStreamContext = nullptr;
    _DeleteLogContext = nullptr;
    _UpdateEntryContext = nullptr;
    _Path = nullptr;
}

void
OverlayStreamFreeService::AsyncDeleteStreamContext::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayStreamFreeService::AsyncDeleteStreamContext::OperationCompletion);

    KDbgCheckpointWDataInformational((KActivityId)_StreamId.Get().Data1, "AsyncDeleteStreamContext", Status,
                        (std::uint64_t)_State,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);
        
    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        if ((Status != ktl::status::object_name_not_found) && (Status != ktl::status::object_path_not_found))
        {
            Complete(Status);
            return;
        }

        //
        // Allow delete to continue if files or directories expected do
        // not exist
        //
    }
    
    switch (_State)
    {
        case Initial:
        {
            _State = AllocateResources;

            Status = _LogManager->CreateAsyncDeleteLogContext(_DeleteLogContext);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                Complete(Status);
                return;
            }

            if (_SharedLog)
            {
                Status = _SharedLog->CreateAsyncDeleteLogStreamContext(_DeleteStreamContext);
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    Complete(Status);
                    return;
                }
            } else {
                //
                // We go through this codepath when a log container is
                // being deleted. In this case there is not a base
                // RvdLog pointer available however it doesn't matter
                // if the stream within the log container is not
                // deleted as the whole container is going away. We do
                // need to delete the dedicated container and metadata
                // however
                //
                _DeleteStreamContext = nullptr;
            }

            if (_LCMBInfo)
            {
                Status = _LCMBInfo->CreateAsyncUpdateEntryContext(_UpdateEntryContext);
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    Complete(Status);
                    return;
                }
            } else {                
                _UpdateEntryContext = nullptr;
            }
            
            Status = DedicatedLCMBInfoAccess::Create(_DedMBInfo,
                                                     _DiskId,
                                                     _Path ? std::optional(_Path->AsView()) : std::nullopt,
                                                     _ContainerId,
                                                     _StreamMetadataSize,
                                                     GetThisAllocator(),
                                                     GetThisAllocationTag());
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                Complete(Status);
                return;
            }

            //
            // Now that all contexts are allocated, mark the shared
            // metadata as the being deleted
            //
            _State = UpdateSharedMetadata1;
            
            if (_UpdateEntryContext)
            {
                _UpdateEntryContext->StartUpdateEntry(_StreamId,
                                                     nullptr,           // DedicatedContainerPath
                                                     nullptr,           // Alias
                                                     SharedLCMBInfoAccess::FlagDeleting,
                                                     false,          // RemoveEntry
                                                     _LCMBEntryIndex,
                                                     this,
                                                     completion);
            
                break;
            } else {
                // fall through
            }
            
        }

        case UpdateSharedMetadata1:
        {
            //
            // Next, delete the dedicated metadata file. Skip ahead if
            // we don't need to delete the shared stream
            //
            _State = _DeleteStreamContext ? DeleteDedMBInfo : DeleteSharedStream;
            
            _DedMBInfo->StartCleanupMetadataBlock(this,
                                                  completion);
            break;
        }

        case DeleteDedMBInfo:
        {
            _State = DeleteSharedStream;

            ktl::Invariant(static_cast<bool>(_DeleteStreamContext), "_DeleteStreamContext");
            _DeleteStreamContext->StartDeleteLogStream(_StreamId,
                                                       this,
                                                       completion);
            break;
        }

        case DeleteSharedStream:
        {
            _State = DeleteDedicatedContainer;
            if (_Path)
            {
                _DeleteLogContext->StartDeleteLog(_Path->AsView(),
                                                  this,
                                                  completion);
            } else {
                _DeleteLogContext->StartDeleteLog(_DiskId,
                                                  _ContainerId,
                                                  this,
                                                  completion);
            }
            break;
        }

        case DeleteDedicatedContainer:
        {
            _State = UpdateSharedMetadata2;

            if (_UpdateEntryContext)
            {
                _UpdateEntryContext->Reuse();
                _UpdateEntryContext->StartUpdateEntry(_StreamId,
                                                     nullptr,           // DedicatedContainerPath
                                                     nullptr,           // Alias
                                                     SharedLCMBInfoAccess::FlagDeleted,
                                                     true,           // RemoveEntry
                                                     _LCMBEntryIndex,
                                                     this,
                                                     completion);
            
                break;
            } else {
                // fall through
            }
        }

        case UpdateSharedMetadata2:
        {
            Complete(ktl::status::success);
            return;
        }

        default:
        {
            ktl::Invariant(false, "false");
        }
    }    
}

void
OverlayStreamFreeService::AsyncDeleteStreamContext::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{    
    ktl::StatusCode status = Async.Status();

    FSMContinue(status); 
}

void
OverlayStreamFreeService::AsyncDeleteStreamContext::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayStreamFreeService::AsyncDeleteStreamContext::OnStart(
    )
{
    ktl::Invariant(_State == Initial, "_State == Initial");

    FSMContinue(ktl::status::success);
}

void
OverlayStreamFreeService::AsyncDeleteStreamContext::StartDeleteStream(
    /* [in] */ RvdLogManager& LogManager,
    /* [in][optional] */ RvdLog* const SharedLog,
    /* [in][optional] */ SharedLCMBInfoAccess* const LCMBInfo,
    /* [in] */ KGuid& DiskId,
    /* [in][optional] */ KString const * const Path,
    /* [in] */ KtlLogStreamId& StreamId,
    /* [in] */ std::uint32_t LCMBEntryIndex,
    /* [in] */ std::uint32_t StreamMetadataSize,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _State = Initial;

    _LogManager = &LogManager;
    _SharedLog = SharedLog;
    _LCMBInfo = LCMBInfo;
    _DiskId = DiskId;
    _Path = Path;
    _StreamId = StreamId;
    _ContainerId = *((KtlLogContainerId*)(&_StreamId));
    _LCMBEntryIndex = LCMBEntryIndex;
    _StreamMetadataSize = StreamMetadataSize;
    
    Start(ParentAsyncContext, CallbackPtr);
}

OverlayStreamFreeService::AsyncDeleteStreamContext::~AsyncDeleteStreamContext()
{
}

void
OverlayStreamFreeService::AsyncDeleteStreamContext::OnReuse(
    )
{
}

OverlayStreamFreeService::AsyncDeleteStreamContext::AsyncDeleteStreamContext(
    )
{
}

ktl::StatusCode
OverlayStreamFreeService::CreateAsyncDeleteStreamContext(
    /* [out] */ AsyncDeleteStreamContext::SPtr& Context,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    ktl::StatusCode status;
    OverlayStreamFreeService::AsyncDeleteStreamContext::SPtr context;

    context = new (AllocationTag, Allocator) AsyncDeleteStreamContext();
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, context.RawPtr(), AllocationTag, 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

//
// Operation Delete
//
void
OverlayStreamFreeService::OperationDeleteCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    ktl::StatusCode status = Async.Status();
    ServiceWrapper::Operation* op = (ServiceWrapper::Operation*)ParentAsync;
    
    if (! ktl::status::succeeded(status))
    {
        KDbgCheckpointWData(0, "OverlayStreamFreeService::OperationDeleteCompletion", status,
                            (std::uint64_t)op,
                            (std::uint64_t)this,
                            (std::uint64_t)0,
                            (std::uint64_t)0);
    }
    
    op->CompleteOpAndStartNext(status);
}

void
OverlayStreamFreeService::OnOperationDelete(
    /* [in] */ ServiceWrapper::Operation& Op
    )
{
    ktl::StatusCode status;
    OverlayStreamFreeService::OperationDelete* operationDelete;
    AsyncDeleteStreamContext::SPtr context;
    std::uint32_t lcmbEntryIndex = GetLCMBEntryIndex();

    if (lcmbEntryIndex == (std::uint32_t)-1)
    {
        //
        // We need to fail the delete back to the original caller
        //
        status = ktl::status::object_name_not_found;
        Op.CompleteOpAndStartNext(status);
        return;
    }

    operationDelete = (OverlayStreamFreeService::OperationDelete*)(&Op);
    
    status = CreateAsyncDeleteStreamContext(context,
                                            GetThisAllocator(),
                                            GetThisAllocationTag()
                                           );

    if (ktl::status::succeeded(status))
    {
        KAsyncContextBase::CompletionCallback completion(this, &OverlayStreamFreeService::OperationDeleteCompletion);
        context->StartDeleteStream(*operationDelete->_BaseLogManager,
                                   operationDelete->_BaseSharedLog.RawPtr(),
                                   operationDelete->_LCMBInfo.RawPtr(),
                                   _DiskId,
                                   _Path.RawPtr(),
                                   _StreamId,
                                   lcmbEntryIndex,
                                   _StreamMetadataSize,
                                   &Op,
                                   completion);
    } else {
        //
        // We need to fail the delete back to the original caller
        //
        Op.CompleteOpAndStartNext(status);
    }
}

OverlayStreamFreeService::OperationDelete::~OperationDelete()
{
}

OverlayStreamFreeService::OperationDelete::OperationDelete(
    /* [in] */ OverlayStreamFreeService& OS,
    /* [in] */ RvdLogManager& BaseLogManager,
    /* [in] */ RvdLog& BaseSharedLog,
    /* [in] */ SharedLCMBInfoAccess& LCMBInfo
   ) :  ServiceWrapper::Operation(static_cast<ServiceWrapper&>(OS)),
        _BaseLogManager(&BaseLogManager),
        _BaseSharedLog(&BaseSharedLog),
        _LCMBInfo(&LCMBInfo)
{
}

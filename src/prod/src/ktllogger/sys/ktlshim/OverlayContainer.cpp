// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module opensf.ktl.logger.shim;
import std;
import opensf.ktl.trace;
import opensf.ktl.volume;

OverlayLogFreeService::~OverlayLogFreeService()
{
}

OverlayLogFreeService::OverlayLogFreeService(
    /* [in] */ OverlayManager& OM,
    /* [in] */ RvdLogManager& BaseLogManager,
    /* [in] */ KGuid DiskId,
    /* [in] */ KtlLogContainerId ContainerId
) : ServiceWrapper(&OverlayLog::CreateUnderlyingService),
    _OverlayManager(OM),
    _BaseLogManager(&BaseLogManager),
    _DiskId(DiskId),
    _ContainerId(ContainerId),
    _OnListCount(0)
{
}

void
OverlayLogFreeService::IncrementOnListCount(
    )
{
    ++_OnListCount;
}
        
bool
OverlayLogFreeService::DecrementOnListCount(
)
{
    std::uint32_t count;

    count = --_OnListCount;

    return(count == 0);
}

//
// Initialize a brand new shared log container
//
void
OverlayLogFreeService::AsyncInitializeContainerContext::OnCompleted(
    )
{
    ktl::StatusCode status;
    
    _State = ktl::status::succeeded(Status()) ? Completed : CompletedWithError;
    _BaseLogManager = nullptr;
    _LCMBInfo = nullptr;
    _CreateLogContext = nullptr;
    _Path = nullptr;

    if (_BaseLogContainer)
    {
        status = _BaseLogContainer->SetShutdownEvent(nullptr);
        ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");
        _BaseLogContainer = nullptr;
    }
}

void
OverlayLogFreeService::AsyncInitializeContainerContext::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayLogFreeService::AsyncInitializeContainerContext::OperationCompletion);

    KDbgCheckpointWDataInformational(GetActivityId(), "AsyncInitializeContainerContext", Status,
                        (std::uint64_t)_State,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);

    if ((Status == ktl::status::access_denied) &&
        ((_State == MarkContainerReadyMetadata) || (_State == MarkContainerReady)))
    {
        //
        // If one of the renames fail with STATUS_ACCESS_DENIED then
        // remap to a more accurate error.
        //
        Status = ktl::status::object_name_collision;
    }
          
    if ((! ktl::status::succeeded(Status)) && (_State != DeleteTempContainer) && (_State != DeleteTempMBInfo))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        Complete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {
            _PathTemp.clear();
            if (_Path)
            {
                try { _PathTemp.assign(_Path->AsView()).append(L".temp"); }
                catch (const std::bad_alloc&)
                {
                    _State = CompletedWithError;
                    Complete(ktl::status::insufficient_resources);
                    return;
                }
            }

            //
            // Gather up resources needed such as the CreateLog context
            //
            Status = _BaseLogManager->CreateAsyncCreateLogContext(_CreateLogContext);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                _State = CompletedWithError;
                Complete(Status);
                return;
            }

            //
            // Also get a context to access the LCMB
            //
            Status = SharedLCMBInfoAccess::Create(_LCMBInfo,
                                                  _DiskId,
                                                  _PathTemp.empty() ? std::nullopt : std::optional(std::wstring_view(_PathTemp)),
                                                  _ContainerId,
                                                  _MaxNumberStreams,
                                                  GetThisAllocator(),
                                                  GetThisAllocationTag());
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                _State = CompletedWithError;
                Complete(Status);
                return;
            }

            if (!_PathTemp.empty())
            {
                //
                // Delete any old temporary log container files
                //
                _State = KTL_LOG_METADATA_IS_STREAM ? DeleteTempMBInfo : DeleteTempContainer;
                Status = KVolumeNamespace::DeleteFileOrDirectory(_PathTemp, GetThisAllocator(), completion);
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    _State = CompletedWithError;
                    Complete(Status);
                    return;
                }

                break;
            } else {
                //
                // No temporaries, advance state
                //
                _State = DeleteTempMBInfo;
                goto DeleteTempMBInfo;
            }
        }

        case DeleteTempContainer:
        {
            //
            // Delete any old temporary log container files
            //
            std::wstring fileName;
            try { fileName.assign(_PathTemp).append(L":MBInfo"); }
            catch (const std::bad_alloc&)
            {
                _State = CompletedWithError;
                Complete(ktl::status::insufficient_resources);
                return;
            }

            _State = DeleteTempMBInfo;
            Status = KVolumeNamespace::DeleteFileOrDirectory(fileName, GetThisAllocator(), completion);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                _State = CompletedWithError;
                Complete(Status);
                return;
            }
            
            break;
        }

        case DeleteTempMBInfo:
        {
DeleteTempMBInfo:           
            //
            // First step is to create the base log container
            //
            _State = CreateBaseContainer;
            if (!_PathTemp.empty())
            {                
                _CreateLogContext->StartCreateLog(_PathTemp,
                                                  _ContainerId,
                                                  _LogType.data(),
                                                  _LogSize,
                                                  _MaxNumberStreams,
                                                  _MaxRecordSize,
                                                  _Flags,
                                                  _BaseLogContainer,
                                                  this,
                                                  completion);
            } else {
                _CreateLogContext->StartCreateLog(_DiskId,
                                                  _ContainerId,
                                                  _LogType.data(),
                                                  _LogSize,
                                                  _MaxNumberStreams,
                                                  _MaxRecordSize,
                                                  _Flags,
                                                  _BaseLogContainer,
                                                  this,
                                                  completion);
            }
            
            break;
        }

        case CreateBaseContainer:
        {
            //
            // Next step is to create the shared container metadata
            // info
            //
            _State = CreateLCMBInfo;

            //
            // Set shutdown event on the dedicated log container. It will fire
            // when the container is completely shutdown in the
            // destructor.
            //
            Status = _BaseLogContainer->SetShutdownEvent(&_BaseLogShutdownEvent);
            ktl::Invariant(ktl::status::succeeded(Status), "ktl::status::succeeded(Status)");
                        
            _LCMBInfo->Reuse();
            _LCMBInfo->StartInitializeMetadataBlock(this,
                                                    completion);
            
            break;
        }

        case CreateLCMBInfo:
        {
            _State = WaitForContainerClose;
            _BaseLogContainer.Reset();

            _BaseLogShutdownWait->StartWaitUntilSet(this,
                                                    completion);
            
            break;
            
        }

        //
        // The order that the files get renamed is important. On
        // windows, there is only a single file with two streams and so
        // only the MarkContainerReady step is needed. On linux, there
        // are two files, the MBInfo file and the log file. Rename the
        // metadata file first since the container open command will
        // first check for the log container file first.
        //
        case WaitForContainerClose:
        {
            if (_PathTemp.empty())
            {
                goto MarkContainerReady;
            }
            if constexpr (!KTL_LOG_METADATA_IS_STREAM)
            {
                _State = MarkContainerReadyMetadata;

                //
                // Rename the metadata file
                //
                std::wstring pathTempMBInfo, pathMBInfo;
                try
                {
                    pathTempMBInfo.assign(_PathTemp).append(L":MBInfo");
                    pathMBInfo.assign(_Path->AsView()).append(L":MBInfo");
                }
                catch (const std::bad_alloc&)
                {
                    _State = CompletedWithError;
                    Complete(ktl::status::insufficient_resources);
                    return;
                }

                Status = KVolumeNamespace::RenameFile(pathTempMBInfo,
                                                      pathMBInfo,
                                                      true,
                                                      GetThisAllocator(),
                                                      completion,
                                                      this);
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    _State = CompletedWithError;
                    Complete(Status);
                    return;
                }

                break;
            }
            [[fallthrough]];
        }

        case MarkContainerReadyMetadata:
        {
            //
            // Rename the log container file
            //
            _State = MarkContainerReady;
            Status = KVolumeNamespace::RenameFile(_PathTemp,
                                                  _Path->AsView(),
                                                  true,
                                                  GetThisAllocator(),
                                                  completion,
                                                  this);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                _State = CompletedWithError;
                Complete(Status);
                return;
            }
            
            break;
        }       

        case MarkContainerReady:
        {
MarkContainerReady:         
            _State = Completed;
            Complete(ktl::status::success);
            break;
            
        }

        default:
        {
            ktl::Invariant(false, "false");
        }
    }    
}

void
OverlayLogFreeService::AsyncInitializeContainerContext::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    FSMContinue(status); 
}

void
OverlayLogFreeService::AsyncInitializeContainerContext::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayLogFreeService::AsyncInitializeContainerContext::OnStart(
    )
{
    ktl::Invariant(_State == Initial, "_State == Initial");
    
    FSMContinue(ktl::status::success);
}

void
OverlayLogFreeService::AsyncInitializeContainerContext::StartInitializeContainer(
    /* [in] */ RvdLogManager& BaseLogManager,
    /* [in] */ KGuid DiskId,
    /* [in][optional] */ KString const * const Path,
    /* [in] */ KtlLogContainerId ContainerId,
    /* [in] */ std::uint32_t MaxRecordSize,
    /* [in] */ std::uint32_t MaxNumberStreams,
    /* [in] */ std::wstring_view LogType,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t Flags,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _State = Initial;

    _BaseLogManager = &BaseLogManager;
    _DiskId = DiskId;
    _Path = Path;
    _ContainerId = ContainerId;
    _MaxRecordSize = MaxRecordSize;
    _MaxNumberStreams = MaxNumberStreams;
    _LogType = ktl::log::log_type(LogType);
    _LogSize = LogSize;
    _Flags = Flags;
    
    Start(ParentAsyncContext, CallbackPtr);
}

OverlayLogFreeService::AsyncInitializeContainerContext::~AsyncInitializeContainerContext()
{
}

void
OverlayLogFreeService::AsyncInitializeContainerContext::OnReuse(
    )
{
    _BaseLogShutdownEvent.ResetEvent();
    _BaseLogShutdownWait->Reuse();
}

OverlayLogFreeService::AsyncInitializeContainerContext::AsyncInitializeContainerContext(
    /* [in] */ OverlayLogFreeService& OC
    )
{
    ktl::StatusCode status;

    //
    // Allocate a waiter for the base container close event
    //
    status = _BaseLogShutdownEvent.CreateWaitContext(GetThisAllocationTag(),
                                                     GetThisAllocator(),
                                                     _BaseLogShutdownWait);
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    _OC = &OC;
}

ktl::StatusCode
OverlayLogFreeService::CreateAsyncInitializeContainerContext(
    /* [out] */ AsyncInitializeContainerContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    OverlayLogFreeService::AsyncInitializeContainerContext::SPtr context;

    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncInitializeContainerContext(*this);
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
OverlayLogFreeService::OperationCreateCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    ktl::StatusCode status = Async.Status();
    ServiceWrapper::Operation* op = (ServiceWrapper::Operation*)ParentAsync;
    
    if (! ktl::status::succeeded(status))
    {
        KDbgCheckpointWData(op != nullptr ? op->GetActivityId() : 0, "OverlayLogFreeService::OperationCreateCompletion", status,
                            (std::uint64_t)op,
                            (std::uint64_t)this,
                            (std::uint64_t)0,
                            (std::uint64_t)0);
    }
    
    op->CompleteOpAndStartNext(status);
}

void
OverlayLogFreeService::OnOperationCreate(
    /* [in] */ ServiceWrapper::Operation& Op
    )
{
    ktl::StatusCode status;
    OverlayLogFreeService::OperationCreate* operationCreate;
    AsyncInitializeContainerContext::SPtr context;

    operationCreate = (OverlayLogFreeService::OperationCreate*)(&Op);
    
    status = CreateAsyncInitializeContainerContext(context);

    if (ktl::status::succeeded(status))
    {
        context->SetGlobalContext(Op.GetGlobalContext());

        KAsyncContextBase::CompletionCallback completion(this, &OverlayLogFreeService::OperationCreateCompletion);
        context->StartInitializeContainer(*_BaseLogManager,
                                          operationCreate->_DiskId,
                                          operationCreate->_Path.RawPtr(),
                                          _ContainerId,
                                          operationCreate->_MaxRecordSize,
                                          operationCreate->_MaxNumberStreams,
                                          operationCreate->_LogType.data(),
                                          operationCreate->_LogSize,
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

OverlayLogFreeService::OperationCreate::~OperationCreate()
{
}

OverlayLogFreeService::OperationCreate::OperationCreate(
    /* [in] */ OverlayLogFreeService& OC,
    /* [in] */ KGuid& DiskId,
    /* [in][optional] */ KString const * const Path,
    /* [in] */ std::uint32_t MaxRecordSize,
    /* [in] */ std::uint32_t MaxNumberStreams,
    /* [in] */ std::wstring_view LogType,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t Flags
   ) : ServiceWrapper::Operation(static_cast<ServiceWrapper&>(OC)),
       _DiskId(DiskId),
       _Path(Path),
       _MaxNumberStreams(MaxNumberStreams),
       _LogType(ktl::log::log_type(LogType)),
       _LogSize(LogSize),
       _MaxRecordSize(MaxRecordSize),
       _Flags(Flags)
{
}

//
// Delete a shared log container
//
void
OverlayLogFreeService::AsyncDeleteContainerContext::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;
    
    _BaseLogManager = nullptr;
    _LCMBInfo = nullptr;
    _DeleteLogContext = nullptr;
    _OpenBaseLog = nullptr;
    _BaseSharedLog = nullptr;
    _BaseSharedLogShutdownWait = nullptr;
    _Path = nullptr;

    Complete(Status);
}

void
OverlayLogFreeService::AsyncDeleteContainerContext::DeleteStreamCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, _State, 0);
    }

    std::int32_t count = --_DeleteStreamAsyncCount;
    if ((count == 0) && (_State >= CloseLCMBInfo))
    {
        _DeleteStreamCompletionEvent.SetEvent();
    }
}

ktl::StatusCode
OverlayLogFreeService::AsyncDeleteContainerContext::LCEntryCallback(
    /* [in] */ SharedLCMBInfoAccess::LCEntryEnumAsync& Async
    )
{
    ktl::StatusCode status;
    SharedLCMBInfoAccess::SharedLCEntry& entry = Async.GetEntry();
    OverlayStreamFreeService::AsyncDeleteStreamContext::SPtr deleteStreamContext;

    status = OverlayStreamFreeService::CreateAsyncDeleteStreamContext(deleteStreamContext,
                                                                      GetThisAllocator(),
                                                                      GetThisAllocationTag());

    if (! ktl::status::succeeded(status))
    {
        //
        // Fail this back to the caller
        //
        KTraceFailedAsyncRequest(status, this, (std::uint64_t)&entry, 0);
        return(status);
    }

    KString::SPtr path;

    if (entry.PathToDedicatedContainer[0] == 0)
    {
        path = nullptr;
    } else {
        path = KString::Create(&entry.PathToDedicatedContainer[0], GetThisAllocator());
        if (! path)
        {
            KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
            return(ktl::status::insufficient_resources);
        }
    }
    
    //
    // Kick off the delete stream async. Note that these are run
    // independently and in parallel of each other and decoupled from this parent
    // context. A refcount is taken before starting and then released
    // on completion to ensure this context stay around. It would be
    // possible that the shared container deletion finishes before the
    // streams deletion. Also note that if the streams deletion fails
    // then it doesn't effect the returned status of the container
    // deletion.
    //    
    ++_DeleteStreamAsyncCount;
    KAsyncContextBase::CompletionCallback completion(this, &OverlayLogFreeService::AsyncDeleteContainerContext::DeleteStreamCompletion);
    deleteStreamContext->StartDeleteStream(*_BaseLogManager,
                                           nullptr,            // No shared rvdlog ptr
                                           nullptr,            // No shared LCMBInfo ptr
                                           _DiskId,
                                           path.RawPtr(),
                                           entry.LogStreamId,
                                           entry.Index,
                                           entry.MaxLLMetadataSize,
                                           nullptr,               // No parent async
                                           completion);

    return(ktl::status::success);
}

void
OverlayLogFreeService::AsyncDeleteContainerContext::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{   
    KAsyncContextBase::CompletionCallback completion(this, &OverlayLogFreeService::AsyncDeleteContainerContext::OperationCompletion);

    KDbgCheckpointWDataInformational(GetActivityId(), "AsyncDeleteContainerContext", Status,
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
    
    while (true)
    {
        switch (_State)
        {
            case Initial:
            {
                //
                // First grab some contexts for us to do our work
                //
                _State = OpenBaseContainer;
                Status = _BaseLogManager->CreateAsyncOpenLogContext(_OpenBaseLog);
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    DoComplete(Status);
                    return;
                }

                Status = _BaseSharedLogShutdownEvent.CreateWaitContext(GetThisAllocationTag(),
                                                                       GetThisAllocator(),
                                                                       _BaseSharedLogShutdownWait);
                
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    DoComplete(Status);
                    return;
                }
                
                Status = _DeleteStreamCompletionEvent.CreateWaitContext(GetThisAllocationTag(),
                                                                       GetThisAllocator(),
                                                                       _DeleteStreamCompletionWait);
                
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    DoComplete(Status);
                    return;
                }
                
                Status = _BaseLogManager->CreateAsyncDeleteLogContext(_DeleteLogContext);
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    DoComplete(Status);
                    return;
                }

                //
                // Next, open the base log container as we need to grab
                // the max number streams
                //
                if (_Path)
                {
                    _OpenBaseLog->StartOpenLog(_Path->AsView(),
                                               _BaseSharedLog,
                                               this,
                                               completion);
                } else {
                    _OpenBaseLog->StartOpenLog(_DiskId,
                                               _ContainerId,
                                               _BaseSharedLog,
                                               this,
                                               completion);
                }
                                           
                return;
            }
            
            case OpenBaseContainer:
            {
                //
                // Next open up the shared LCMB info for the shared
                // container. The LCMBENtry callback is invoked for
                // each stream and so in the callback each stream will
                // start an async to delete itself. Note that the
                // delete asyncs run in parallel and not in the
                // apartment of this delete container async. In this
                // way they can all run in parallel.
                //
                _State = DeleteAllStreams;
                Status = SharedLCMBInfoAccess::Create(_LCMBInfo,
                                                      _DiskId,
                                                      _Path ? std::optional(_Path->AsView()) : std::nullopt,
                                                      _ContainerId,
                                                      _BaseSharedLog->QueryMaxAllowedStreams(),
                                                      GetThisAllocator(),
                                                      GetThisAllocationTag());
                if (! ktl::status::succeeded(Status))
                {
                    // Other references may still be draining. Wait for shutdown below.
                    _BaseSharedLog.Reset();
                    _BaseSharedLogShutdownWait->StartWaitUntilSet(this,
                                                                  completion);
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    DoComplete(Status);
                    return;
                }

                _DeleteStreamAsyncCount = 0;
                SharedLCMBInfoAccess::LCEntryEnumCallback lCEntryCallback(this,
                                                         &OverlayLogFreeService::AsyncDeleteContainerContext::LCEntryCallback);
                _LCMBInfo->StartOpenMetadataBlock(lCEntryCallback,
                                                  this,
                                                  completion);

                return;
            }

            case DeleteAllStreams:
            {
                //
                // At this point all of the delete stream asyncs should
                // be running. We can move ahead and close the base log
                // container and its metadata in preparation of
                // deleting them.
                //
                _State = CloseLCMBInfo;

                if (_DeleteStreamAsyncCount == 0)
                {
                    _DeleteStreamCompletionEvent.SetEvent();
                }
                
                _LCMBInfo->Reuse();
                _LCMBInfo->StartCloseMetadataBlock(this,
                                                   completion);
                return;
            }

            case CloseLCMBInfo:
            {
                //
                // Now that the base container is opened, get the max
                // number of streams and then close it. 
                //
                _State = CloseBaseContainer;                
                Status = _BaseSharedLog->SetShutdownEvent(&_BaseSharedLogShutdownEvent);
                ktl::Invariant(ktl::status::succeeded(Status), "ktl::status::succeeded(Status)");

#if DBG
                bool freed;
                {
                    //
                    // This assert seems to be hitting sometimes on Linux
                    // which is a timing issue
                    //
                    RvdLog* _BaseSharedLogRaw = _BaseSharedLog.RawPtr();
                    
                    freed = _BaseSharedLog.Reset();
                    if (! freed)
                    {
                        KTraceFailedAsyncRequest(Status, this, _State, (std::uint64_t)_BaseSharedLogRaw);
                    }
                }
#else
                _BaseSharedLog.Reset();
#endif
                _BaseSharedLogShutdownWait->StartWaitUntilSet(this,
                                                              completion);
                
                return;
            }

            case CloseBaseContainer:
            {
                _State = DeleteBaseContainer;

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
                return;                
            }

            case DeleteBaseContainer:
            {
                if constexpr (!KTL_LOG_METADATA_IS_STREAM)
                {
                    _State = DeleteLCMBInfo;
                    _LCMBInfo->Reuse();
                    _LCMBInfo->StartCleanupMetadataBlock(this, completion);
                    return;
                }
                [[fallthrough]];
            }
            
            case DeleteLCMBInfo:

            {
                _State = WaitForAllDeleteStreams;
                _DeleteStreamCompletionWait->StartWaitUntilSet(this,
                                                               completion);
                return;
            }

            case WaitForAllDeleteStreams:
            {
                //
                // All done
                //
                DoComplete(ktl::status::success);
                return;
            }

            default:
            {
                ktl::Invariant(false, "false");
            }
        }
    }
}

void
OverlayLogFreeService::AsyncDeleteContainerContext::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    FSMContinue(status); 
}

void
OverlayLogFreeService::AsyncDeleteContainerContext::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayLogFreeService::AsyncDeleteContainerContext::OnStart(
    )
{
    ktl::Invariant(_State == Initial, "_State == Initial");

    FSMContinue(ktl::status::success);
}

void
OverlayLogFreeService::AsyncDeleteContainerContext::StartDeleteContainer(
    /* [in] */ RvdLogManager& BaseLogManager,
    /* [in] */ KGuid DiskId,
    /* [in][optional] */ KString const * const Path,
    /* [in] */ KtlLogContainerId ContainerId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _State = Initial;

    _BaseLogManager = &BaseLogManager;
    _DiskId = DiskId;
    _Path = Path;
    _ContainerId = ContainerId;
    
    Start(ParentAsyncContext, CallbackPtr);
}

OverlayLogFreeService::AsyncDeleteContainerContext::~AsyncDeleteContainerContext()
{
}

void
OverlayLogFreeService::AsyncDeleteContainerContext::OnReuse(
    )
{
}

OverlayLogFreeService::AsyncDeleteContainerContext::AsyncDeleteContainerContext(
    /* [in] */ OverlayLogFreeService& OC
    )
{
    _OC = &OC;
}

ktl::StatusCode
OverlayLogFreeService::CreateAsyncDeleteContainerContext(
    /* [out] */ AsyncDeleteContainerContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    OverlayLogFreeService::AsyncDeleteContainerContext::SPtr context;

    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncDeleteContainerContext(*this);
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
// Operation Delete
//
void
OverlayLogFreeService::OperationDeleteCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    ktl::StatusCode status = Async.Status();
    ServiceWrapper::Operation* op = (ServiceWrapper::Operation*)ParentAsync;
    
    if (! ktl::status::succeeded(status))
    {
        KDbgCheckpointWDataInformational(op != nullptr ? op->GetActivityId() : 0, "OverlayLogFreeService::OperationDeleteCompletion", status,
                            (std::uint64_t)op,
                            (std::uint64_t)this,
                            (std::uint64_t)0,
                            (std::uint64_t)0);
    }
    
    op->CompleteOpAndStartNext(status);
}

void
OverlayLogFreeService::OnOperationDelete(
    /* [in] */ ServiceWrapper::Operation& Op
    )
{
    ktl::StatusCode status;
    AsyncDeleteContainerContext::SPtr context;
    OverlayLogFreeService::OperationDelete& op = static_cast<OverlayLogFreeService::OperationDelete&>(Op);

    status = CreateAsyncDeleteContainerContext(context);

    if (ktl::status::succeeded(status))
    {
        context->SetGlobalContext(Op.GetGlobalContext());

        KAsyncContextBase::CompletionCallback completion(this, &OverlayLogFreeService::OperationDeleteCompletion);
        context->StartDeleteContainer(*_BaseLogManager,
                                      op._DiskId,
                                      op._Path.RawPtr(),
                                      _ContainerId,
                                      &Op,
                                      completion);
    } else {
        KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)this, (std::uint64_t)&Op);

        //
        // We need to fail the delete back to the original caller
        //
        Op.CompleteOpAndStartNext(status);
    }
}

OverlayLogFreeService::OperationDelete::~OperationDelete()
{
}

OverlayLogFreeService::OperationDelete::OperationDelete(
    /* [in] */ OverlayLogFreeService& OC,
    /* [in] */ KGuid DiskId,
    /* [in][optional] */ KString const * const Path
   ) : ServiceWrapper::Operation(static_cast<ServiceWrapper&>(OC)),
       _DiskId(DiskId),
       _Path(Path)
{
}

OverlayLogFreeService::OperationOpen::~OperationOpen()
{
}

OverlayLogFreeService::OperationOpen::OperationOpen(
    /* [in] */ OverlayLogFreeService& OC,
    /* [in] */ KGuid& DiskId,
    /* [in][optional] */ KString const * const Path
) :
     ServiceWrapper::Operation(static_cast<ServiceWrapper&>(OC)),
    _DiskId(DiskId),
    _Path(Path)
{
}

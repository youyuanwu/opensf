// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module opensf.ktl.logger.shim;
import std;
import opensf.ktl.trace;
import opensf.ktl.scope_exit;

OverlayLog::~OverlayLog()
{
}

ktl::StatusCode
OverlayLog::CommonConstructor()
{
    ktl::StatusCode status;

    ktl::ScopeExit cleanup([&] {
        if (! ktl::status::succeeded(status))
        {
            _LogInstrumentedComponent = nullptr;
            _OpenLogContext = nullptr;
            _BaseLogShutdownWait = nullptr;
            _AccelerateFlushTimer = nullptr;
        }
    });
    
    _ObjectState = Closed;

    status = KInstrumentedComponent::Create(_LogInstrumentedComponent, GetThisAllocator(), GetThisAllocationTag());
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }    
    
    //
    // Gather up resources needed such as the OpenLog context
    //
    status = _BaseLogManager->CreateAsyncOpenLogContext(_OpenLogContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    _LCMBInfo = nullptr;
    
    //
    // Allocate a waiter for the base container close event
    //
    status = _BaseLogShutdownEvent.CreateWaitContext(GetThisAllocationTag(),
                                                     GetThisAllocator(),
                                                     _BaseLogShutdownWait);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    status = KTimer::Create(_AccelerateFlushTimer, GetThisAllocator(), GetThisAllocationTag());
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    
    return(ktl::status::success);
}

OverlayLog::OverlayLog(
    /* [in] */ OverlayManager& OM,
    /* [in] */ RvdLogManager& BaseLogManager,
    /* [in] */ const KGuid& DiskId,
    /* [in] */ KString const * const Path,
    /* [in] */ const KtlLogContainerId& ContainerId,
    /* [in] */ ThrottledKIoBufferAllocator& ThrottledAllocator
    ) : _OverlayManager(&OM),
        _StreamsTable(GetThisAllocator(),
                      GetThisAllocationTag()),
        _AliasToStreamTable(GetThisAllocator(),
                    GetThisAllocationTag()),
        _StreamToAliasTable(GetThisAllocator(),
                    GetThisAllocationTag()),
        _BaseLogManager(&BaseLogManager),
        _DiskId(DiskId),
        _Path(Path),
        _ContainerId(ContainerId),
        _TotalDedicatedSpace(0),
        _ThrottledAllocator(&ThrottledAllocator)
{
    ktl::StatusCode status;
    
    status = CommonConstructor();
    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }       
}

OverlayLog::OverlayLog(
    /* [in] */ RvdLogManager& BaseLogManager,
    /* [in] */ KGuid& DiskId,
    /* [in] */ KString const * const Path,
    /* [in] */ KtlLogContainerId& ContainerId,
    /* [in] */ ThrottledKIoBufferAllocator& ThrottledAllocator
    ) : _OverlayManager(nullptr),
        _StreamsTable(GetThisAllocator(),
                      GetThisAllocationTag()),
        _AliasToStreamTable(GetThisAllocator(),
                    GetThisAllocationTag()),
        _StreamToAliasTable(GetThisAllocator(),
                    GetThisAllocationTag()),
        _BaseLogManager(&BaseLogManager),
        _DiskId(DiskId),
        _Path(Path),
        _ContainerId(ContainerId),
        _TotalDedicatedSpace(0),
        _ThrottledAllocator(&ThrottledAllocator)
{
    ktl::StatusCode status;

    status = CommonConstructor();
    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }       
}

ktl::StatusCode
OverlayLog::CreateUnderlyingService(
    /* [out] */ WrappedServiceBase::SPtr& Context,
    /* [in] */ ServiceWrapper& FreeService,
    /* [in] */ ServiceWrapper::Operation& OperationOpen,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
)
{
    static_cast<void>(OperationOpen);
    
    ktl::StatusCode status;
    OverlayLogFreeService::OperationOpen* op;
    OverlayLogFreeService* oc;
    OverlayLog::SPtr context;

    oc = (OverlayLogFreeService*)&FreeService;
    op = (OverlayLogFreeService::OperationOpen*)&OperationOpen;
    
    context = new (AllocationTag, Allocator) OverlayLog(oc->GetOverlayManager(),
                                                        *oc->GetBaseLogManager(),
                                                        op->GetDiskId(),
                                                        op->GetPath().RawPtr(),
                                                        oc->GetContainerId(),
                                                        *oc->GetOverlayManager().GetThrottledAllocator()
                                                        );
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
// Open Service
//
void
OverlayLog::StreamRecoveryCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    SharedLCMBInfoAccess::LCEntryEnumAsync* enumAsync;
    ktl::StatusCode status = Async.Status();

    //
    // This is the completion when the stream recovery succeeds and the stream is not deleted
    //
    enumAsync = (SharedLCMBInfoAccess::LCEntryEnumAsync*)ParentAsync;
    SharedLCMBInfoAccess::SharedLCEntry& entry = enumAsync->GetEntry();
    
    if (ktl::status::succeeded(status))
    {
        //
        // Process aliases and create entries for each stream
        //
        if (entry.AliasName[0] != 0)
        {
            KString::SPtr alias = KString::Create(entry.AliasName,
                                                  GetThisAllocator());
            if (alias)
            {
                AddOrUpdateAlias(*alias,
                                 entry.LogStreamId);
            } else {
                status = ktl::status::insufficient_resources;
                KTraceOutOfMemory( 0, status, 0, 0, 0);
            }
        }   
    } else {
        ktl::StatusCode statusDontCare;
        bool freed;
        OverlayStreamFreeService::SPtr overlayStreamFS;

        statusDontCare = _StreamsTable.FindOverlayStream(entry.LogStreamId, overlayStreamFS);
        ktl::Invariant(ktl::status::succeeded(statusDontCare), "ktl::status::succeeded(statusDontCare)");

        if (ktl::status::succeeded(statusDontCare))
        {
            KDbgPrintf("Failed to open stream Status %x. Possible Data Loss !! LogId %08x-%04x-%04x-%02x%02x%02x%02x%02x%02x%02x%02x \n", 
                status,
                entry.LogStreamId.Get().Data1, 
                entry.LogStreamId.Get().Data2, 
                entry.LogStreamId.Get().Data3, 
                entry.LogStreamId.Get().Data4[0],
                entry.LogStreamId.Get().Data4[1],
                entry.LogStreamId.Get().Data4[2],
                entry.LogStreamId.Get().Data4[3],
                entry.LogStreamId.Get().Data4[4],
                entry.LogStreamId.Get().Data4[5],
                entry.LogStreamId.Get().Data4[6],
                entry.LogStreamId.Get().Data4[7]);

                freed = _StreamsTable.ReleaseOverlayStream(*overlayStreamFS);
                ktl::Invariant(! freed, "! freed");
        }

        KTraceFailedAsyncRequest(status, this, entry.LogStreamId.Get().Data1, 0);

       if ((status == ktl::status::object_name_not_found) ||
            (status == ktl::status::object_path_not_found) ||
            (status == K_STATUS_LOG_STRUCTURE_FAULT))
        {
            //
            // These specific errors indicate that the dedicated log
            // file or directory containing it have been deleted or
            // have been detected as corrupted. In this unfortunate
            // situation there is already data loss
            // and no way the stream will open successfully. Delete
            // the stream in the shared log so its resources can be
            // freed.
            //
            //
            KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(entry.LogStreamId),
                                "OverlayStreamFS Missing stream file", ktl::status::success,
                            (std::uint64_t)0,
                            (std::uint64_t)0,
                            (std::uint64_t)0,
                            (std::uint64_t)0);

            OverlayStreamFreeService::OperationDelete::SPtr operationDelete;

            operationDelete = new (GetThisAllocationTag(), GetThisAllocator())
                                                OverlayStreamFreeService::OperationDelete(*overlayStreamFS,
                                                                                        *_BaseLogManager,
                                                                                        *_BaseLogContainer,
                                                                                        *_LCMBInfo); 

            if (! operationDelete)
            {
                KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
                enumAsync->CompleteIt(ktl::status::insufficient_resources);
                return;
            }

            status = operationDelete->Status();            
            if (! ktl::status::succeeded(status))
            {
                KTraceFailedAsyncRequest(status, this, entry.LogStreamId.Get().Data1, 0);
                enumAsync->CompleteIt(status);
                return;
            }

            ServiceWrapper::GlobalContext::SPtr globalContext;
            status = ServiceWrapper::GlobalContext::Create(entry.LogStreamId.Get(),
                                                           GetThisAllocator(),
                                                           GetThisAllocationTag(),
                                                           globalContext);
            
            if (! ktl::status::succeeded(status))
            {
                KTraceFailedAsyncRequest(status, this, entry.LogStreamId.Get().Data1, 0);
                enumAsync->CompleteIt(status);
                return;
            }
            
            operationDelete->SetGlobalContext(up_cast<KAsyncGlobalContext, ServiceWrapper::GlobalContext>(globalContext));
            
            KAsyncContextBase::CompletionCallback failedCompletion(this, &OverlayLog::StreamFailedRecoveryCompletion);
            operationDelete->StartDeleteOperation(ParentAsync,
                                                  failedCompletion);           
            return;
        }               
        
        //
        // Don't fail container open
        //
        status = ktl::status::success;
    }

    enumAsync->CompleteIt(status);
}

void
OverlayLog::StreamFailedRecoveryCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    SharedLCMBInfoAccess::LCEntryEnumAsync* enumAsync;
    ktl::StatusCode status = Async.Status();

    //
    // This is the completion when the stream recovery fails and the stream is deleted
    //

    enumAsync = (SharedLCMBInfoAccess::LCEntryEnumAsync*)ParentAsync;
    
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }

    //
    // Remove usage count on the OverlayStreamFreeService
    //
    bool freed;
    OverlayStreamFreeService::SPtr overlayStreamFS;
    SharedLCMBInfoAccess::SharedLCEntry& entry = enumAsync->GetEntry();

    status = _StreamsTable.FindOverlayStream(entry.LogStreamId, overlayStreamFS);
    ktl::Invariant(ktl::status::succeeded(status), "ktl::status::succeeded(status)");

    if (ktl::status::succeeded(status))
    {
        //
        // Deactivate the queue that is part of the OverlayStreamFreeService
        //
        ServiceWrapper::DeactivateQueueCallback queueDeactivated(this,
                                &OverlayLog::StreamFailedRecoveryQueueDeactivated);           
        overlayStreamFS->DeactivateQueue(queueDeactivated);

        //
        // Release one count for the FindOverlayStream above and then one count for the 
        // CreateOrGet in the LCEntry callback below
        //
        freed = _StreamsTable.ReleaseOverlayStream(*overlayStreamFS);
        ktl::Invariant(! freed, "! freed");
        freed = _StreamsTable.ReleaseOverlayStream(*overlayStreamFS);
        ktl::Invariant(freed, "freed");
    } else {
        status = ktl::status::success;
    }

    enumAsync->CompleteIt(status);
}

void
OverlayLog::StreamFailedRecoveryQueueDeactivated(
    /* [in] */ ServiceWrapper& Service
    )
{
    static_cast<void>(Service);

    // Nothing to do....
}

ktl::StatusCode
OverlayLog::LCEntryCallback(
    /* [in] */ SharedLCMBInfoAccess::LCEntryEnumAsync& Async
    )
{
    ktl::StatusCode status;
    OverlayStreamFreeService::SPtr overlayStreamFS;
    bool created;
    SharedLCMBInfoAccess::SharedLCEntry& entry = Async.GetEntry();
    KString::SPtr path;

    // NOTE: Any return other than STATUS_PENDING will autocomplete the LCEntryEnumAsync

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
    
    status = _StreamsTable.CreateOrGetOverlayStream(false,    // Read Only
                                                    entry.LogStreamId,
                                                    _DiskId,
                                                    path.RawPtr(),
                                                    entry.MaxRecordSize,
                                                    entry.StreamSize,
                                                    entry.MaxLLMetadataSize,
                                                    overlayStreamFS,
                                                    created);

    if (ktl::status::succeeded(status))
    {
        if (! created)
        {
            KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(entry.LogStreamId),
                                "OverlayLog::LCEntryCallback, expect unique StreamId", status,
                                (std::uint64_t)0,
                                (std::uint64_t)0,
                                (std::uint64_t)0,
                                (std::uint64_t)0);
            
            _StreamsTable.ReleaseOverlayStream(*overlayStreamFS);

            return(ktl::status::success);
        }
        
        overlayStreamFS->SetLCMBEntryIndex(entry.Index);

        //
        // Determine what kind of recovery actions are needed
        //
        if (entry.Flags == SharedLCMBInfoAccess::FlagCreated)
        {
            //
            // This log stream looks just fine, perform the normal
            // recovery
            //
#ifdef VERBOSE
            KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(entry.LogStreamId),
                                "OverlayStreamFS Recovery", ktl::status::success,
                                (std::uint64_t)entry.Index,
                                (std::uint64_t)0,
                                (std::uint64_t)0,
                                (std::uint64_t)0);
#endif                        
            OverlayStreamFreeService::OperationOpen::SPtr operationOpen;

            operationOpen = new (GetThisAllocationTag(), GetThisAllocator())
                                                OverlayStreamFreeService::OperationOpen(*overlayStreamFS,
                                                                                        *this,
                                                                                        *_BaseLogManager,
                                                                                        *_BaseLogContainer,
                                                                                        *_LCMBInfo); 

            if (! operationOpen)
            {
                KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
                return(ktl::status::insufficient_resources);
            }

            status = operationOpen->Status();            
            if (! ktl::status::succeeded(status))
            {
                KTraceFailedAsyncRequest(status, this, entry.LogStreamId.Get().Data1, 0);
                return(status);
            }

            KAsyncContextBase::CompletionCallback completion(this, &OverlayLog::StreamRecoveryCompletion);
            operationOpen->StartRecoverOperation(&Async,
                                                 completion);
            return(ktl::status::pending);
        } else {
            //
            // This is some other type of recovery; end result is
            // deleting the stream
            //
            ktl::Invariant(entry.Flags != SharedLCMBInfoAccess::FlagDeleted,
                "entry.Flags != SharedLCMBInfoAccess::FlagDeleted");
            
            KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(entry.LogStreamId),
                                "OverlayStreamFS Delete Stream Recovery", ktl::status::success,
                            (std::uint64_t)entry.Index,
                            (std::uint64_t)entry.Flags,
                            (std::uint64_t)0,
                            (std::uint64_t)0);

            OverlayStreamFreeService::OperationDelete::SPtr operationDelete;

            operationDelete = new (GetThisAllocationTag(), GetThisAllocator())
                                                OverlayStreamFreeService::OperationDelete(*overlayStreamFS,
                                                                                        *_BaseLogManager,
                                                                                        *_BaseLogContainer,
                                                                                        *_LCMBInfo); 

            if (! operationDelete)
            {
                KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
                return(ktl::status::insufficient_resources);
            }

            status = operationDelete->Status();            
            if (! ktl::status::succeeded(status))
            {
                KTraceFailedAsyncRequest(status, this, entry.LogStreamId.Get().Data1, 0);
                return(status);
            }

            ServiceWrapper::GlobalContext::SPtr globalContext;
            status = ServiceWrapper::GlobalContext::Create(entry.LogStreamId.Get(),
                                                           GetThisAllocator(),
                                                           GetThisAllocationTag(),
                                                           globalContext);
            
            if (! ktl::status::succeeded(status))
            {
                KTraceFailedAsyncRequest(status, this, entry.LogStreamId.Get().Data1, 0);
                return(status);
            }
            
            operationDelete->SetGlobalContext(up_cast<KAsyncGlobalContext, ServiceWrapper::GlobalContext>(globalContext));
            
            KAsyncContextBase::CompletionCallback failedCompletion(this, &OverlayLog::StreamFailedRecoveryCompletion);
            operationDelete->StartDeleteOperation(&Async,
                                                  failedCompletion);           
            return(ktl::status::pending);
        }        
    }

    return(ktl::status::success);
}

void
OverlayLog::OpenServiceFSM(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayLog::OpenServiceCompletion);

    KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(_ContainerId), "OpenServiceFSM", Status,
                        (std::uint64_t)_State,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);
            
    if (! ktl::status::succeeded(Status))
    {
        if ((_State != OpenBaseContainer) || (Status != ktl::status::object_name_not_found))
        {
            KTraceFailedAsyncRequest(Status, this, _State, 0);          
            KDbgPrintf("Failed to open log LogId %08x-%04x-%04x-%02x%02x%02x%02x%02x%02x%02x%02x \n", 
                _ContainerId.Get().Data1, 
                _ContainerId.Get().Data2, 
                _ContainerId.Get().Data3, 
                _ContainerId.Get().Data4[0],
                _ContainerId.Get().Data4[1],
                _ContainerId.Get().Data4[2],
                _ContainerId.Get().Data4[3],
                _ContainerId.Get().Data4[4],
                _ContainerId.Get().Data4[5],
                _ContainerId.Get().Data4[6],
                _ContainerId.Get().Data4[7]);
        }

        if (_State == OpenBaseContainer)
        {
            //
            // On failure to open base container just propogate the
            // error back
            //
            _BaseLogContainer = nullptr;
            CompleteOpen(Status);
            return;
        }
        
        if (_State == OpenLCMBInfo)
        {           
            //
            // On failure we need to cleanup any streams that have been
            // accessed.
            //
            _FinalStatus = Status;
            
            _State = CleanupStreams;
            _LastOverlayStreamFS = nullptr;

            // Fall through
        }
    }

    switch (_State)
    {
        case OpenInitial:
        {                   
            //
            // Flag this service for deferred close behavior to ensure
            // that all operations against the container are drained
            // before close process starts
            //
            _FinalStatus = ktl::status::success;
            
            ktl::Invariant(_ObjectState == Closed, "_ObjectState == Closed");
            
            SetDeferredCloseBehavior();
            
            Status = _LogInstrumentedComponent->SetComponentName(L"SharedLogWrite", _ContainerId.Get());
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                CompleteOpen(Status);
                return;
            }

            //
            // First step is to open the base log container
            //
            _State = OpenBaseContainer;
            if (_Path)
            {
                _OpenLogContext->StartOpenLog(_Path->AsView(),
                                              _BaseLogContainer,
                                              this,
                                              completion);
            } else {
                _OpenLogContext->StartOpenLog(_DiskId,
                                              _ContainerId,
                                              _BaseLogContainer,
                                              this,
                                              completion);
            }
            break;
        }

        case OpenBaseContainer:
        {
            //
            // Next step is to open the shared log container
            // metadata
            //
            _State = OpenLCMBInfo;

            //
            // Determine the throttle threshold which is the number of
            // bytes remaining in the shared log before throttling
            // starts to occur. If 0 then no throttling is going to
            // happen.
            //

            std::uint32_t sharedLogThrottleLimit;
            std::uint64_t totalSpace = 0, freeSpace = 0;
            OverlayManager::SPtr overlayManager = GetOverlayManager();
            if (overlayManager)
            {
                sharedLogThrottleLimit = overlayManager->GetSharedLogThrottleLimit();
            } else {
                sharedLogThrottleLimit = KtlLogManager::MemoryThrottleLimits::_DefaultSharedLogThrottleLimit;
            }
            
            if (sharedLogThrottleLimit == KtlLogManager::MemoryThrottleLimits::_NoSharedLogThrottleLimit)
            {
                _ThrottleThreshold = 0;
            } else {            
                _BaseLogContainer->QuerySpaceInformation(&totalSpace,
                                                         &freeSpace);

                //
                // start throttling based on config setting
                //
                ktl::Invariant(sharedLogThrottleLimit < 100, "sharedLogThrottleLimit < 100");
                _ThrottleThreshold = (totalSpace / 100) * (100 - sharedLogThrottleLimit);
                if (_ThrottleThreshold == 0)
                {
                    _ThrottleThreshold = KtlLogContainer::MinimumThrottleAmountInBytes;
                }

            }

            KDbgCheckpointWDataInformational(GetActivityId(), "SharedLogThrottlingLimix", ktl::status::success,
                (std::uint64_t)_ThrottleThreshold,
                (std::uint64_t)totalSpace,
                (std::uint64_t)sharedLogThrottleLimit,
                (std::uint64_t)0);
            
            //
            // Open up the shared metadata to process each stream
            //
            Status = SharedLCMBInfoAccess::Create(_LCMBInfo,
                                                  _DiskId,
                                                  _Path ? std::optional(_Path->AsView()) : std::nullopt,
                                                  _ContainerId,
                                                  _BaseLogContainer->QueryMaxAllowedStreams(),
                                                  GetThisAllocator(),
                                                  GetThisAllocationTag());
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                _BaseLogContainer = nullptr;

                CompleteOpen(Status);
                return;
            }

            SharedLCMBInfoAccess::LCEntryEnumCallback lCEntryCallback(this, &OverlayLog::LCEntryCallback);
            _LCMBInfo->StartOpenMetadataBlock(lCEntryCallback,
                                              this,
                                              completion);
            break;
        }

        case OpenLCMBInfo:
        {           
            _LogInstrumentedComponent->SetReportFrequency(KInstrumentedComponent::DefaultReportFrequency);

            std::uint64_t freeSpace, totalSpace, onePercentSpace;
            _BaseLogContainer->QuerySpaceInformation(&totalSpace,
                                                     &freeSpace);

            if (_OverlayManager)
            {
                KtlLogManager::AcceleratedFlushLimits* acceleratedFlushLimits = _OverlayManager->GetAcceleratedFlushLimits();
                
                _AccelerateFlushActiveTimerInMs = acceleratedFlushLimits->AccelerateFlushActiveTimerInMs;
                _AccelerateFlushPassiveTimerInMs = acceleratedFlushLimits->AccelerateFlushPassiveTimerInMs;
                _AccelerateFlushActivePercent = acceleratedFlushLimits->AccelerateFlushActivePercent;
                _AccelerateFlushPassivePercent = acceleratedFlushLimits->AccelerateFlushPassivePercent;
            } else {
                _AccelerateFlushActiveTimerInMs = KtlLogManager::AcceleratedFlushLimits::DefaultAccelerateFlushActiveTimerInMs;
                _AccelerateFlushPassiveTimerInMs = KtlLogManager::AcceleratedFlushLimits::DefaultAccelerateFlushPassiveTimerInMs;
                _AccelerateFlushActivePercent = KtlLogManager::AcceleratedFlushLimits::DefaultAccelerateFlushActivePercent;
                _AccelerateFlushPassivePercent = KtlLogManager::AcceleratedFlushLimits::DefaultAccelerateFlushPassivePercent;
            }
                    
            _IsAccelerateInActiveMode = false;
            _AccelerateFlushTimerInMs = _AccelerateFlushPassiveTimerInMs;
                                       
            onePercentSpace = totalSpace / 100;
            _AcceleratedFlushActiveThreshold = _AccelerateFlushActivePercent * onePercentSpace;
            _AcceleratedFlushPassiveThreshold = _AccelerateFlushPassivePercent * onePercentSpace;
            _ActiveFlushCount = 0;

            KDbgCheckpointWDataInformational(GetActivityId(), "AcceleratedFlushLimits", ktl::status::success,
                (std::uint64_t)_AccelerateFlushActiveTimerInMs,
                (std::uint64_t)_AccelerateFlushPassiveTimerInMs,
                (std::uint64_t)_AcceleratedFlushActiveThreshold,
                (std::uint64_t)_AcceleratedFlushPassiveThreshold);
            
            _AcceleratedFlushInProgress = nullptr;
            KAsyncContextBase::CompletionCallback accelerateFlushTimerCompletion(this,
                                                       &OverlayLog::AccelerateFlushTimerCompletion);

            if (_AccelerateFlushTimerInMs != KtlLogManager::AcceleratedFlushLimits::AccelerateFlushActiveTimerInMsNoAction)
            {
                _AccelerateFlushTimer->Reuse();
                _AccelerateFlushTimer->StartTimer(_AccelerateFlushTimerInMs, this, accelerateFlushTimerCompletion);
            }
                        
            _ObjectState = Opened;
            CompleteOpen(ktl::status::success);
            break;
        }

        //
        // On an open failure, cleanup of any OverlayStreamFreeService
        // data structures need to be performed
        //
        case CleanupStreams:
        {
            //
            // remove an old stream free service
            //
            if (_LastOverlayStreamFS)
            {
                bool freed = _StreamsTable.ReleaseOverlayStream(*_LastOverlayStreamFS);
                ktl::Invariant(freed, "freed");
                _LastOverlayStreamFS = nullptr;
            }

            //
            // Clean up next entries on the global streams table
            //
            KtlLogStreamId key;
            void* index;

            Status = _StreamsTable.GetFirstObject(_LastOverlayStreamFS, key, index);

            if (ktl::status::succeeded(Status))
            {
                //
                // Stream should not be opened at this point
                //
                ktl::Invariant(! _LastOverlayStreamFS->GetOverlayStream(),
                    "! _LastOverlayStreamFS->GetOverlayStream()");
                
                ServiceWrapper::DeactivateQueueCallback queueDeactivated(this,
                                                                    &OverlayLog::StreamQueueDeactivatedOnCleanup);
                _LastOverlayStreamFS->DeactivateQueue(queueDeactivated);
                
                return;
            }

            //
            // All streams are closed and removed. Next remove ref to base log container and close out LCMBInfo
            //
            _State = CloseBaseLog;
#if DBG
            _BaseLogContainerRaw = _BaseLogContainer.RawPtr();
#endif

            //
            // Set shutdown event on the log container. It will fire
            // when the container is completely shutdown in the
            // destructor.
            //
            Status = _BaseLogContainer->SetShutdownEvent(&_BaseLogShutdownEvent);
            ktl::Invariant(ktl::status::succeeded(Status), "ktl::status::succeeded(Status)");
            
            _BaseLogContainer = nullptr;
            _BaseLogShutdownWait->StartWaitUntilSet(this,
                                                    completion);
            return;
        }

        case CloseBaseLog:
        {
            CompleteOpen(_FinalStatus);
            return;
        }
        
        default:
        {
            ktl::Invariant(false, "false");
        }
    }
}

void
OverlayLog::OpenServiceCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();
    
    OpenServiceFSM(status);
}

void
OverlayLog::StreamQueueDeactivatedOnCleanup(
    /* [in] */ ServiceWrapper& Service
    )
{
    static_cast<void>(Service);
    OpenServiceFSM(ktl::status::success);
}

void
OverlayLog::OnServiceOpen(
    )
{
    _State = OpenInitial;
    OpenServiceFSM(ktl::status::success);
}

void
OverlayLog::OnServiceReuse(
    )
{
    ktl::Invariant(false, "false");
    
    _LCMBInfo->Reuse();
    _OpenLogContext->Reuse();
}        

//
// Close Service
//
void
OverlayLog::CloseServiceFSM(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayLog::CloseServiceCompletion);

    KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(_ContainerId), "CloseServiceFSM", Status,
                        (std::uint64_t)_State,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);
                
    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        _CloseFSOperation = nullptr;
        _LastOverlayStreamFS = nullptr;
        CompleteClose(Status);
        return;
    }
    
    while (true)
    {
        switch (_State)
        {
            case CloseInitial:
            {
                ktl::Invariant(_ObjectState == Opened, "_ObjectState == Opened");

                _State = CleanupStreams;
                _LastOverlayStreamFS = nullptr;

                _AccelerateFlushTimer->Cancel();
                
                // fall through
            }

            case CleanupStreams:
            {
                //
                // remove an old stream free service
                //
                if (_LastOverlayStreamFS)
                {
                    bool freed = _StreamsTable.ReleaseOverlayStream(*_LastOverlayStreamFS);
                    ktl::Invariant(freed, "freed");
                    _LastOverlayStreamFS = nullptr;
                }

                //
                // Clean up next entries on the global streams table
                //
                KtlLogStreamId key;
                void* index;
                
                Status = _StreamsTable.GetFirstObject(_LastOverlayStreamFS, key, index);

                if (ktl::status::succeeded(Status))
                {
                    //
                    // Force close the stream
                    //
                    OverlayStream::SPtr overlayStream = _LastOverlayStreamFS->GetOverlayStream();
                    if (overlayStream)
                    {
                        _CloseFSOperation = nullptr;
                        Status = ServiceWrapper::Operation::Create(_CloseFSOperation,
                                                                 *(static_cast<ServiceWrapper*>(_LastOverlayStreamFS.RawPtr())),
                                                                 GetThisAllocator(),
                                                                 GetThisAllocationTag());

                        if (! ktl::status::succeeded(Status))
                        {
                            _CloseFSOperation = nullptr;
                            _LastOverlayStreamFS = nullptr;
                            KTraceFailedAsyncRequest(Status, this, _State, 0);
                            CompleteClose(Status);
                            return;
                        }

                        ServiceWrapper::GlobalContext::SPtr globalContext;
                        Status = ServiceWrapper::GlobalContext::Create(overlayStream->GetStreamId().Get(),
                                                                       GetThisAllocator(),
                                                                       GetThisAllocationTag(),
                                                                       globalContext);

                        if (! ktl::status::succeeded(Status))
                        {
                            _CloseFSOperation = nullptr;
                            _LastOverlayStreamFS = nullptr;
                            KTraceFailedAsyncRequest(Status, this, _State, 0);
                            CompleteClose(Status);
                            return;
                        }

                        _CloseFSOperation->SetGlobalContext(up_cast<KAsyncGlobalContext, ServiceWrapper::GlobalContext>(globalContext));

                        _State = ClosedStream;

                        KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(overlayStream->GetStreamId()),
                                            "Container closing stream", Status,
                                            (std::uint64_t)overlayStream.RawPtr(),
                                            (std::uint64_t)this,
                                            (std::uint64_t)0,
                                            (std::uint64_t)0);

                        _CloseFSOperation->StartCloseOperation(overlayStream.RawPtr(),
                                                               this,
                                                               completion);         

                        return;
                    } else {
                        //
                        // Stream already closed, jump ahead to
                        // deactivate the queue
                        //
                        _State = ClosedStream;
                        continue;
                    }
                    return;
                }

                //
                // All streams are closed and removed. Next remove ref to base log container and close out LCMBInfo
                //
                _State = CloseLCMBInfo;
                
                _LCMBInfo->Reuse();
                _LCMBInfo->StartCloseMetadataBlock(this, completion);
                return;
            }
            
            case ClosedStream:
            {
                //
                // Stream was closed, deactivate its queue processing
                //
                _State = CleanupStreams;
                        
                ServiceWrapper::DeactivateQueueCallback queueDeactivated(this,
                                                                    &OverlayLog::StreamQueueDeactivated);           
                _LastOverlayStreamFS->DeactivateQueue(queueDeactivated);
                return;
            }

            case CloseLCMBInfo:
            {
                _State = CloseBaseLog;
#if DBG
                _BaseLogContainerRaw = _BaseLogContainer.RawPtr();
#endif
                //
                // Set shutdown event on the log container. It will fire
                // when the container is completely shutdown in the
                // destructor.
                //
                Status = _BaseLogContainer->SetShutdownEvent(&_BaseLogShutdownEvent);
                ktl::Invariant(ktl::status::succeeded(Status), "ktl::status::succeeded(Status)");
                
                _BaseLogContainer = nullptr;
                _BaseLogShutdownWait->StartWaitUntilSet(this,
                                                        completion);
                return;
            }

            case CloseBaseLog:
            {
                _CloseFSOperation = nullptr;
                _LastOverlayStreamFS = nullptr;
                CompleteClose(ktl::status::success);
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
OverlayLog::CloseServiceCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);

    ktl::StatusCode status = Async.Status();
    
    CloseServiceFSM(status);
}

void
OverlayLog::StreamQueueDeactivated(
    /* [in] */ ServiceWrapper& Service
    )
{
    static_cast<void>(Service);
    CloseServiceFSM(ktl::status::success);
}

void
OverlayLog::OnServiceClose(
    )
{
    _State = CloseInitial;
    CloseServiceFSM(ktl::status::success);
}

ktl::StatusCode
OverlayLog::TryAcquireRequestRef()
{
    ktl::StatusCode status;
    bool acquired;

    acquired = TryAcquireServiceActivity();
    if (acquired)
    {
        status = ktl::status::success;
    } else {
        status = ktl::status::object_no_longer_exists;
    }

    return(status);
}

void
OverlayLog::ReleaseRequestRef()
{
    ReleaseServiceActivity();
}

ktl::StatusCode
OverlayLog::StartServiceOpen(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ OpenCompletionCallback OpenCallbackPtr,
    /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride
)
{
    ktl::StatusCode status;

    status = StartOpen(ParentAsync, OpenCallbackPtr, GlobalContextOverride);

    return(status);
}

ktl::StatusCode
OverlayLog::StartServiceClose(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
)
{
    ktl::StatusCode status;

    status = StartClose(ParentAsync, CloseCallbackPtr);

    return(status);
}

void
OverlayLog::AccountForStreamOpen(
    /* [in] */ OverlayStream& Os
    )
{
    OverlayStream::SPtr os = &Os;

    _TotalDedicatedSpace += os->GetStreamSize();
    RecomputeStreamQuotas(false, _TotalDedicatedSpace);
    os->SetThrottledAllocatorBytes(0);
}

void
OverlayLog::AccountForStreamClosed(
    /* [in] */ OverlayStream& Os
    )
{
    OverlayStream::SPtr os = &Os;

    _TotalDedicatedSpace -= os->GetStreamSize();
    RecomputeStreamQuotas(false, _TotalDedicatedSpace);
}

bool
OverlayLog::IsUnderThrottleLimit(
    /* [out] */ std::uint64_t& TotalSpace,
    /* [out] */ std::uint64_t& FreeSpace
    )
{
    _BaseLogContainer->QuerySpaceInformation(&TotalSpace,
                                             &FreeSpace);
    return(FreeSpace >= _ThrottleThreshold);
}

void
OverlayLog::AccelerateFlushTimerCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase&
)
{
    ktl::StatusCode status;

    status = TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        //
        // OverlayLog must be shutting down, just go away
        //
        return;
    }
    ktl::ScopeExit cleanup([&] { ReleaseRequestRef(); });

    //
    // There is a potential race here where the timer could fire before
    // the an entire timer cycle has completed. This is because a new
    // flush could have been initiated by the truncation completion
    // event. It is very possible that a flush is started by the
    // truncation completion and then immediately after the timer
    // fires. 
    //
    // If the flush has been outstanding for a whole timer cycle,
    // assume it may never finish and cancel it. If it was just being
    // slow then the flush will finish eventually. In any case a new
    // flush will restart here anyway. Cancel() is thread safe so if
    // the signal races then this is not an issue.
    //
    //           Timestamp the start of the accelerated flush and only
    //           cancel if it has been stuck for longer than a specific
    //           threshold in the retail build. Set TEST_CANCEL_FLUSHES
    //           to allow the timeout to happen right away to induce extra
    //           race conditions.
    //
    std::uint32_t nextTimerPeriod = _AccelerateFlushTimerInMs;
    KAsyncEvent::WaitContext::SPtr acceleratedFlushInProgress = _AcceleratedFlushInProgress;    
    if (acceleratedFlushInProgress)
    {
#if TEST_CANCEL_FLUSHES
        //
        // For testing, force more flush cancellations so that the
        // codepath can be exercised more often since the race
        // condition is relatively rare.
        //
        std::uint32_t timeRunning = (std::uint32_t)_AccelerateFlushTimerInMs;
#else
        using namespace std::chrono;
        auto const timeRunning = duration_cast<milliseconds>(steady_clock::now() - _AcceleratedFlushInProgressTimestamp).count();
#endif
        if (timeRunning >= _AccelerateFlushTimerInMs)
        {
            KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(_AcceleratedFlushInProgressStreamId),
                                             "IsTimeToAccelerateFlush Cancel", ktl::status::success,
                                             (std::uint64_t)acceleratedFlushInProgress.RawPtr(), 0,
                                             0, 0);

            acceleratedFlushInProgress->Cancel();
        } else {
            nextTimerPeriod = _AccelerateFlushTimerInMs - timeRunning;
        }
    } else {    
        AccelerateFlushesIfNeeded();
    }
    
    KAsyncContextBase::CompletionCallback accelerateFlushTimerCompletion(this,
                                               &OverlayLog::AccelerateFlushTimerCompletion);
    _AccelerateFlushTimer->Reuse();
    _AccelerateFlushTimer->StartTimer(nextTimerPeriod, this, accelerateFlushTimerCompletion);
}

void
OverlayLog::AccelerateFlushesIfNeeded(
    )
{    
    std::uint64_t freeSpace, totalSpace, usedSpace;
    std::int64_t lowestLsn, highestLsn;
    RvdLogStreamId lowestLsnStreamId;
    bool isTimeToAccelerateFlush;
    bool freeActiveFlushCount = true;

    //
    // Only allow a single thread to be actively flushing or starting a
    // flush
    //
    std::int32_t activeFlushCount = 0;
    if (_ActiveFlushCount.compare_exchange_strong(activeFlushCount, 1))
    {
        //
        // Accelerate flushes when above threshold for shared log usage.
        // Find the stream that has the lowest LSN and is thus in
        // most need of being flushed and then kick off a flush for it.
        //
        _AcceleratedFlushInProgress = nullptr;
        
        _BaseLogContainer->QuerySpaceInformation(&totalSpace,
                                                 &freeSpace);
        usedSpace = totalSpace - freeSpace;

        if (_IsAccelerateInActiveMode)
        {
            isTimeToAccelerateFlush = (usedSpace > _AcceleratedFlushPassiveThreshold);
        } else {
            isTimeToAccelerateFlush = (usedSpace > _AcceleratedFlushActiveThreshold);
        }   

        if (isTimeToAccelerateFlush)
        {
            if (! _IsAccelerateInActiveMode)
            {
                KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(_AcceleratedFlushInProgressStreamId),
                                                 "IsTimeToAccelerateFlush XActive", ktl::status::success,
                                                 usedSpace, _AcceleratedFlushActiveThreshold,
                                                 _AcceleratedFlushPassiveThreshold, freeSpace);
            }
            
            _IsAccelerateInActiveMode = true;
            _AccelerateFlushTimerInMs = _AccelerateFlushActiveTimerInMs;

            _BaseLogContainer->QueryLsnRangeInformation(lowestLsn, highestLsn, lowestLsnStreamId);
            ktl::StatusCode status2;
            OverlayStreamFreeService::SPtr overlayStreamFS;
            OverlayStream::SPtr overlayStream;

            status2 = _StreamsTable.FindOverlayStream(lowestLsnStreamId, overlayStreamFS);
            if (ktl::status::succeeded(status2))
            {               
                overlayStream = overlayStreamFS->GetOverlayStream();
                _StreamsTable.ReleaseOverlayStream(*overlayStreamFS);
                if (overlayStream)
                {
                    OverlayStream::CoalesceRecords::SPtr coalesceRecords;
                    coalesceRecords = overlayStream-> GetCoalesceRecords();
                    if (coalesceRecords)
                    {
                        status2 = overlayStream->CreateTruncateCompletedWaiter(_AcceleratedFlushInProgress);

                        if (ktl::status::succeeded(status2))
                        {
                            freeActiveFlushCount = false;
                            KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(lowestLsnStreamId),
                                                             "IsTimeToAccelerateFlush", ktl::status::success,
                                                             lowestLsn, (std::uint64_t)_AcceleratedFlushInProgress.RawPtr(),
                                                             usedSpace, freeSpace);

                            _AcceleratedFlushInProgressStreamId = lowestLsnStreamId;
                            overlayStream->ResetTruncateCompletedEvent();                       
                            KAsyncContextBase::CompletionCallback truncateCompletedCompletion(this,
                                                                       &OverlayLog::TruncateCompletedCompletion);
                            _AcceleratedFlushInProgressTimestamp = std::chrono::steady_clock::now();
                            _AcceleratedFlushInProgress->StartWaitUntilSet(this,
                                                                           truncateCompletedCompletion);
                        } else {
                            KTraceFailedAsyncRequest(status2, this, overlayStream->GetStreamId().Get().Data1, 0);                      
                        }

                        coalesceRecords->StartPeriodicFlush();
                    }
                } else {
                    KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(lowestLsnStreamId),
                                                     "IsTimeToAccelerateFlush Fail", ktl::status::success,
                                                     lowestLsn, 0,
                                                     usedSpace, freeSpace);
                }

            } else {
                KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(lowestLsnStreamId),
                                                 "IsTimeToAccelerateFlush Fail", ktl::status::success,
                                                 lowestLsn, 0,
                                                 usedSpace, freeSpace);
            }
        } else {
            if (_IsAccelerateInActiveMode)
            {
                KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(_AcceleratedFlushInProgressStreamId),
                                                 "IsTimeToAccelerateFlush XPassive", ktl::status::success,
                                                 usedSpace, _AcceleratedFlushActiveThreshold,
                                                 _AcceleratedFlushPassiveThreshold, freeSpace);
            }
            
            _IsAccelerateInActiveMode = false;
            _AccelerateFlushTimerInMs = _AccelerateFlushPassiveTimerInMs;
        }

        if (freeActiveFlushCount)
        {
            //
            // Since truncation completion event won't
            // fire, reset this and let next timer
            // cycle try again.
            //
            _ActiveFlushCount = 0;
        }
    } else {
        KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(_AcceleratedFlushInProgressStreamId),
                                         "IsTimeToAccelerateFlush Busy", ktl::status::success,
                                         (std::uint64_t)_AcceleratedFlushInProgress.RawPtr(), _ActiveFlushCount.load(),
                                         0, 0);
    }
}

void
OverlayLog::TruncateCompletedCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
)
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status;
    KAsyncEvent::WaitContext::SPtr waitContext = (KAsyncEvent::WaitContext*)(&Async);

    ktl::Invariant(_AcceleratedFlushInProgress == waitContext, "_AcceleratedFlushInProgress == waitContext");
    
    status = TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        //
        // OverlayLog must be shutting down, just go away
        //
        return;
    }
    ktl::ScopeExit cleanup([&] { ReleaseRequestRef(); });

    KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(_AcceleratedFlushInProgressStreamId),
                                     "IsTimeToAccelerateFlush TruncationCompletion", ktl::status::success,
                                     (std::uint64_t)waitContext.RawPtr(), 0,
                                     0, 0);
    
    _ActiveFlushCount = 0;
    AccelerateFlushesIfNeeded();
}

bool
OverlayLog::ShouldThrottleSharedLog(
    /* [in] */ OverlayStream::AsyncDestagingWriteContextOverlay& DestagingWriteContext,
    /* [out] */ std::uint64_t& TotalSpace,
    /* [out] */ std::uint64_t& FreeSpace,
    /* [out] */ std::int64_t& LowestLsn,
    /* [out] */ std::int64_t& HighestLsn,
    /* [out] */ RvdLogStreamId& LowestLsnStreamId
)
{

    if (_ThrottleThreshold == 0)
    {
        return(false);
    }

    bool b = IsUnderThrottleLimit(TotalSpace, FreeSpace);

    // TODO: Consider if these really need to be returned
    _BaseLogContainer->QueryLsnRangeInformation(LowestLsn, HighestLsn, LowestLsnStreamId);

    if (! b)
    {        
        {
            std::lock_guard guard(_ThrottleWriteLock);
            _ThrottledWritesList.AppendTail(&DestagingWriteContext, &OverlayStream::AsyncDestagingWriteContextOverlay::_ThrottleListEntry);
        }
        
        return(true);
    }

    return(false);
}

void
OverlayLog::ShouldUnthrottleSharedLog(
    /* [in] */ bool ReleaseOne
)
{    
    bool continueUnthrottling = true;
    OverlayStream::AsyncDestagingWriteContextOverlay* throttledWrite = nullptr;
    std::uint64_t freeSpace = 0, totalSpace = 0;

    while (continueUnthrottling)
    {
        throttledWrite = nullptr;

        {
            std::lock_guard guard(_ThrottleWriteLock);
            throttledWrite = _ThrottledWritesList.PeekHead();

            if (throttledWrite == nullptr)
            {
                //
                // If there is nothing on the list then nothing to
                // unthrottle
                //
                return;
            }

            if (ReleaseOne || (IsUnderThrottleLimit(totalSpace, freeSpace)))
            {
                throttledWrite = _ThrottledWritesList.RemoveHead();
            } else {
                // TODO: Remove when stabilized
                KDbgCheckpointWDataInformational(throttledWrite->GetActivityId(), "Didnt Unthrottled write", ktl::status::success,
                                    (std::uint64_t)throttledWrite, totalSpace,
                                    throttledWrite->GetRecordAsn().Get(), freeSpace);
                return;
            }
            
            ReleaseOne = false;
        }

        // TODO: Remove when stabilized
        KDbgCheckpointWDataInformational(throttledWrite->GetActivityId(), "Unthrottled write", ktl::status::success,
                            (std::uint64_t)throttledWrite, totalSpace,
                            throttledWrite->GetRecordAsn().Get(), freeSpace);
        throttledWrite->OnStartAllocateBuffer();
    }
}

void
OverlayLog::RecomputeStreamQuotas(
    /* [in] */ bool IncludeClosedStreams,
    /* [in] */ std::uint64_t TotalDedicatedSpace
    )
{
    std::uint64_t totalSharedSpace;
    std::uint64_t freeSharedSpace;
    float scale;

    //
    // If there are no streams open then nothing to do
    //
    if (TotalDedicatedSpace == 0)
    {
        return;
    }
    
    //
    // First obtain the total shared log space
    //
    _BaseLogContainer->QuerySpaceInformation(&totalSharedSpace,
                                             &freeSharedSpace);

    ktl::Invariant(TotalDedicatedSpace != 0, "TotalDedicatedSpace != 0");
    scale = (float)totalSharedSpace / (float)TotalDedicatedSpace;
    
    //
    // Next, compute the total space for all streams using the
    // shared log and then go back and assign quotas for each log
    //
    {
        std::lock_guard guard(_StreamsTable.GetLock());
        ktl::StatusCode status;
        void* index;
        KtlLogStreamId key;
        OverlayStreamFreeService::SPtr osfs;
    
        status = _StreamsTable.GetFirstObjectNoLock(osfs,
                                                    key,
                                                    index);
        while (ktl::status::succeeded(status))
        {
            OverlayStream::SPtr os = down_cast<OverlayStream>(osfs->GetUnderlyingService());

            if (IncludeClosedStreams || ((osfs->GetObjectState() == ServiceWrapper::Opened) ||
                                         (osfs->GetObjectState() == ServiceWrapper::Opening)))
            {
                float fquota;
                std::int64_t quota;

                fquota = scale * (float)osfs->GetStreamSize();
                quota = (std::uint64_t)fquota;
                if (quota > osfs->GetStreamSize())
                {
                    quota = osfs->GetStreamSize();
                }

                osfs->SetSharedQuota(quota);
                
                if (os)
                {                
                    os->SetSharedQuota(quota);
                }
                    
            }

            osfs = nullptr;
            status = _StreamsTable.GetNextObjectNoLock(index,
                                                       osfs);
        }               
    }
}

ktl::StatusCode
OverlayLog::GetStreamQuota(
    /* [in] */ KtlLogStreamId StreamId,
    /* [out] */ std::uint64_t& Quota
    )
{
    ktl::StatusCode status;
    OverlayStreamFreeService::SPtr osfs;

    status = _StreamsTable.LookupObject(osfs,
                                        StreamId);
    if (ktl::status::succeeded(status))
    {
        Quota = osfs->GetSharedQuota();
    }

    return(status);
}

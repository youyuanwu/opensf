// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;
#include <cstddef>

module opensf.ktl.logger.shim;
import std;
import opensf.ktl.trace;
import opensf.ktl.scope_exit;
import opensf.ktl.volume;

#define VERBOSE 1

//
// Overlay Manager implementation
//
OverlayManager::~OverlayManager()
{
    ktl::Invariant(GetPinnedIoBufferUsage() == 0, "GetPinnedIoBufferUsage() == 0");
}

OverlayManager::OverlayManager(
    /* [in] */ KtlLogManager::MemoryThrottleLimits& MemoryThrottleLimits,
    /* [in] */ KtlLogManager::AcceleratedFlushLimits& AcceleratedFlushLimits
      ) :
   _MemoryThrottleLimits(MemoryThrottleLimits),
   _AcceleratedFlushLimits(AcceleratedFlushLimits),
   _ContainersTable(*this,
                    GetThisAllocator(),
                    GetThisAllocationTag()),
   _ActiveCount(0),
   _PinnedIoBufferUsage(0),
#if DBG
   _PinMemoryFailureCount(0),
#endif
    _UsageCount(0),
    _OpenWaitEvent(true, false),
   _ObjectState(Closed),
   _State(Created)
{
    ktl::StatusCode status;
    
    //
    // Create the base log manager to which calls will be forwarded
    //
    status = RvdLogManager::Create(GetThisAllocationTag(),
                                   GetThisAllocator(),
                                   _BaseLogManager);
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    _ContainersTable.SetBaseLogManager(*_BaseLogManager);
}

ktl::StatusCode
OverlayManager::Create(
    /* [out] */ OverlayManager::SPtr& Context,
    /* [in] */ KtlLogManager::MemoryThrottleLimits& MemoryThrottleLimits,
    /* [in] */ KtlLogManager::AcceleratedFlushLimits& AcceleratedFlushLimits,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
    )
{
    ktl::StatusCode status;
    OverlayManager::SPtr context;

    context = new (AllocationTag, Allocator) OverlayManager(MemoryThrottleLimits, AcceleratedFlushLimits);
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, nullptr, AllocationTag, 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

ktl::StatusCode
OverlayManager::StartServiceOpen(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncServiceBase::OpenCompletionCallback OpenCallbackPtr,
    /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride
)
{
    ktl::StatusCode status;

    status = StartOpen(ParentAsync, OpenCallbackPtr, GlobalContextOverride);

    return(status);
}

ktl::StatusCode
OverlayManager::StartServiceClose(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncServiceBase::CloseCompletionCallback CloseCallbackPtr
)
{
    ktl::StatusCode status;

    status = StartClose(ParentAsync, CloseCallbackPtr);

    return(status);
}        

ktl::StatusCode OverlayManager::CreateOpenWaitContext(
    /* [out] */ KAsyncEvent::WaitContext::SPtr & WaitContext
    )
{
    ktl::StatusCode status;

    status = _OpenWaitEvent.CreateWaitContext(GetThisAllocationTag(),
                                               GetThisAllocator(),
                                               WaitContext);
    return(status);
}

void
OverlayManager::OnServiceOpen(
    )
{
    ktl::StatusCode status;

    ktl::Invariant(_ObjectState == Closed, "_ObjectState == Closed");
    
    //
    // Ensure that all in flight operations finish before close started
    //
    SetDeferredCloseBehavior();

    _State = OpenAttempted;

    //
    // Allocate throttled memory allocator
    //
    status = ThrottledKIoBufferAllocator::CreateThrottledKIoBufferAllocator(GetMemoryThrottleLimits(),
                                                                            GetThisAllocator(),
                                                                            GetThisAllocationTag(),
                                                                            _ThrottledAllocator);
    if (! ktl::status::succeeded(status))
    {
        CompleteOpen(status);
        return;
    }

    //
    // Register verification callback for winfab logical log records
    // and Activate the underlying log manager
    //
    status = _BaseLogManager->RegisterVerificationCallback(KtlLogInformation::KtlLogDefaultStreamType(),
                                                           &KtlLogVerify::VerifyRecordCallback);

    if (! ktl::status::succeeded(status))
    {
        CompleteOpen(status);
        return;
    }
    
    status = _BaseLogManager->RegisterVerificationCallback(KLogicalLogInformation::GetLogicalLogStreamType(),
                                                           &KtlLogVerify::VerifyRecordCallback);

    if (! ktl::status::succeeded(status))
    {
        CompleteOpen(status);
        return;
    }

    KAsyncContextBase::CompletionCallback completion(this, &OverlayManager::CloseServiceCompletion);
    status = _BaseLogManager->Activate(this,
                                       completion);

    ktl::Invariant(status == ktl::status::pending, "status == STATUS_PENDING");

    if (! ktl::status::succeeded(status))
    {
        CompleteOpen(status);
        return;
    }

    _ObjectState = Opened;
    CompleteOpen(ktl::status::success);

    _OpenWaitEvent.SetEvent();  
}

void
OverlayManager::QueueDeactivated(
    /* [in] */ ServiceWrapper&
    )
{
    CloseServiceFSM(ktl::status::success);
}

void
OverlayManager::DoCompleteClose(
    /* [in] */ ktl::StatusCode Status
    )
{
    if (_LastOverlayLogFS)
    {
        bool freed;
        
        freed = _ContainersTable.ReleaseOverlayContainer(*_LastOverlayLogFS);

        if (freed)
        {
            //
            // Stop queue as we shut this down. 
            //
            _State = CloseCleanup;
            OverlayLogFreeService::SPtr oc = std::move(_LastOverlayLogFS);
            _FinalStatus = Status;
            ServiceWrapper::DeactivateQueueCallback queueDeactivated(this,
                                                                   &OverlayManager::QueueDeactivated);           
            oc->DeactivateQueue(queueDeactivated);
            return;
        }
    }
    _CloseOperation = nullptr;
    
    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;
    
    CompleteClose(Status);
}

void
OverlayManager::CloseServiceFSM(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayManager::CloseServiceCompletion);

    KDbgCheckpointWDataInformational(0, "CloseServiceFSM", Status,
                        (std::uint64_t)_State,
                        (std::uint64_t)this,
                        (std::uint64_t)0,
                        (std::uint64_t)0);
                
    if ((! ktl::status::succeeded(Status)) && (_State != WaitForQuotaGateDeactivation))
    {
        
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        DoCompleteClose(Status);
        return;
    }
    
    switch (_State)
    {
        case CloseInitial:
        {
            ktl::Invariant(_ObjectState == Opened, "_ObjectState == Opened");

            _ThrottledAllocator->Shutdown();
            _ThrottledAllocator = nullptr;
            
            _LastOverlayLogFS = nullptr;
            
            _GateCount = DeactivateAllLogStreamGates();
            if (_GateCount != 0)
            {
                _State = WaitForQuotaGateDeactivation;
                return;
            }
            
            _State = CloseContainers;
            goto CloseContainersCode;
        }

        case WaitForQuotaGateDeactivation:
        {
            // NOTE: Errors are ignored

            _GateCount--;
            if (_GateCount != 0)
            {
                return;
            }

            _State = CloseContainers;
            goto CloseContainersCode;
        }
        
        case CloseContainers:
        {
CloseContainersCode:            
            //
            // First step is to force close all of the open containers
            //
            if (_LastOverlayLogFS)
            {
                bool freed;
                
                do
                {
                    freed = _ContainersTable.ReleaseOverlayContainer(*_LastOverlayLogFS);
                } while (! freed);

                OverlayLogFreeService::SPtr oc = std::move(_LastOverlayLogFS);
            
                ServiceWrapper::DeactivateQueueCallback queueDeactivated(this,
                                                                       &OverlayManager::QueueDeactivated);
                _LastOverlayLogFS = nullptr;
                _CloseOperation = nullptr;
                
                oc->DeactivateQueue(queueDeactivated);
                
                return;
            }

            Status = _ContainersTable.GetFirstContainer(_LastOverlayLogFS);
            if (! ktl::status::succeeded(Status))
            {
                //
                // No more containers to close, move on to disable base
                // log manager
                //
                _State = DeactivateBaseLogManager;

                _BaseLogManager->Deactivate();
                break;
            }

            //
            // Close the overlay log
            //
            Status = ServiceWrapper::Operation::Create(_CloseOperation,
                                                     *(static_cast<ServiceWrapper*>(_LastOverlayLogFS.RawPtr())),
                                                     GetThisAllocator(),
                                                     GetThisAllocationTag());
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoCompleteClose(Status);
                return;
            }

            ServiceWrapper::GlobalContext::SPtr globalContext;
            Status = ServiceWrapper::GlobalContext::Create(_LastOverlayLogFS->GetContainerId().Get(),
                                                           GetThisAllocator(),
                                                           GetThisAllocationTag(),
                                                           globalContext);
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoCompleteClose(Status);
                return;
            }
            
            _CloseOperation->SetGlobalContext(up_cast<KAsyncGlobalContext, ServiceWrapper::GlobalContext>(globalContext));          
            
            _CloseOperation->StartShutdownOperation(this,
                                                    completion);
            break;
        }

        case DeactivateBaseLogManager:
        {
            _ObjectState = Closed;
            DoCompleteClose(Status);
            break;
        }

        case CloseCleanup:
        {
            DoCompleteClose(_FinalStatus);
            break;
        }
                
        default:
        {
            ktl::Invariant(false, "false");

            Status = ktl::status::unsuccessful;
            KTraceFailedAsyncRequest(Status, this, _State, 0);
            
            DoCompleteClose(Status);
            return;
        }
    }    
}

void
OverlayManager::CloseServiceCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{
    ktl::StatusCode status = Async.Status();
    
    CloseServiceFSM(status);
}

void
OverlayManager::OnServiceClose(
    )
{
    _State = CloseInitial;
    CloseServiceFSM(ktl::status::success);
}

void
OverlayManager::OnServiceReuse()
{
    ktl::Invariant(false, "false");
    _BaseLogManager->Reuse();
    
}

ktl::StatusCode
OverlayManager::TryAcquireRequestRef()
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
OverlayManager::ReleaseRequestRef()
{
    ReleaseServiceActivity();
}

ktl::StatusCode
OverlayManager::Activate(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback)
{
    ktl::Invariant(false, "false");
    
    return(ktl::status::unsuccessful);
}

void
OverlayManager::Deactivate()
{
    ktl::Invariant(false, "false");
}

//
// KQuotaGate management
//

void
LogStreamOpenGateContext::OnCompleted(
    )
{
    _QuotaAcquireContext = nullptr;
}

void
LogStreamOpenGateContext::OperationCompleted(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{
    ktl::StatusCode status;

    status = Async.Status();
        
    FSMContinue(status);
}

void
LogStreamOpenGateContext::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &LogStreamOpenGateContext::OperationCompleted);

    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        _Gate = nullptr;
        _State = CompletedWithError;
        Complete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {
            KQuotaGate::SPtr quotaGate;

            //
            // Create or get the entry for our specific disk id
            //
            Status = _OverlayManager->CreateOrGetLogStreamGate(_DiskId,
                                                               quotaGate);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                _State = CompletedWithError;
                Complete(Status);
                return;
            }

            _State = WaitForQuanta;

            Status = quotaGate->CreateAcquireContext(_QuotaAcquireContext);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                _State = CompletedWithError;
                Complete(Status);
                return;
            }

            _Gate = quotaGate;
            _QuotaAcquireContext->StartAcquire(1,
                                               this,
                                               completion);
            
            break;
        }

        case WaitForQuanta:
        {
            //
            // Quanta acquired from the gate, we can proceed
            //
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
LogStreamOpenGateContext::OnStart(
    )
{
    FSMContinue(ktl::status::success);
}

void
LogStreamOpenGateContext::StartWaitForGate(
    /* [in] */ KGuid& DiskId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _State = Initial;
    _DiskId = DiskId;
        
    Start(ParentAsyncContext, CallbackPtr); 
}

void
LogStreamOpenGateContext::OnReuse(
    )
{
    ktl::Invariant(_Gate == nullptr, "_Gate == nullptr");
    ktl::Invariant(_QuotaAcquireContext == nullptr, "_QuotaAcquireContext == nullptr");
}

void
LogStreamOpenGateContext::ReleaseGate(
    /* [in] */ OverlayStream&
)
{
    ktl::Invariant(static_cast<bool>(_Gate), "_Gate");

    _Gate->ReleaseQuanta(1);
    _Gate = nullptr;
}

void
LogStreamOpenGateContext::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
    _QuotaAcquireContext->Cancel();       
}

LogStreamOpenGateContext::LogStreamOpenGateContext(
    /* [in] */ OverlayManager& OM
    ) : _OverlayManager(&OM)
{
    _Gate = nullptr;
    _QuotaAcquireContext = nullptr;
}

LogStreamOpenGateContext::~LogStreamOpenGateContext()
{
}

ktl::StatusCode
OverlayManager::CreateLogStreamOpenGateContext(
    /* [out] */ LogStreamOpenGateContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    LogStreamOpenGateContext::SPtr context;
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) LogStreamOpenGateContext(*this);
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, this, GetThisAllocationTag(), 0);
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

ktl::StatusCode
OverlayManager::CreateOrGetLogStreamGate(
    /* [in] */ KGuid& DiskId,
    /* [out] */ KQuotaGate::SPtr& Gate
)
{
    ktl::StatusCode status;
    GateTableEntry* gateTableEntry;
    KQuotaGate::SPtr gate;

    opensf::guid nullGuid = { 0 };
    ktl::Invariant(DiskId != nullGuid, "DiskId != nullGuid");
    
    status = ktl::status::not_found;
    Gate = nullptr;
    
    {
        std::lock_guard guard(_GateTableSpinLock);
        //
        // See if there is an already existing gate for this diskid
        //
        gateTableEntry = _GateList.PeekHead();
        while (gateTableEntry != nullptr)
        {
            if (gateTableEntry->DiskId == DiskId)
            {
                Gate = gateTableEntry->Gate;
                return(ktl::status::success);
            }

            gateTableEntry = _GateList.Successor(gateTableEntry);
        }

        //
        // As there is not already a gate for this diskid, create a new
        // one
        //
        status = KQuotaGate::Create(GetThisAllocationTag(),
                                    GetThisAllocator(),
                                    gate);
        if (! ktl::status::succeeded(status))
        {
            KTraceOutOfMemory( 0, status, nullptr, GetThisAllocationTag(), 0);
            return(status);
        }

        gateTableEntry = new (GetThisAllocationTag(), GetThisAllocator()) GateTableEntry();
        if (! gateTableEntry)
        {
            status = ktl::status::insufficient_resources;
            KTraceOutOfMemory( 0, status, nullptr, GetThisAllocationTag(), 0);
            return(status);
        }

        gateTableEntry->DiskId = DiskId;
        gateTableEntry->Gate = gate;
        _GateList.InsertHead(gateTableEntry, &GateTableEntry::Link);

        //
        // Activate gate but have the deactivation completion callback
        // be the CloseServiceCompletion as that is the component that
        // will handle deactivation
        //
        KAsyncContextBase::CompletionCallback completion(this, &OverlayManager::CloseServiceCompletion);        
        gate->Activate(1,
                       this,
                       completion);
        Gate = gate;
        status = ktl::status::success;
    }
    
    return(status);
}

std::uint32_t OverlayManager::DeactivateAllLogStreamGates(
    )
{
    std::uint32_t gateCount = 0;
    GateTableEntry* gateTableEntry;

    {
        std::lock_guard guard(_GateTableSpinLock);
        while ((gateTableEntry = _GateList.RemoveHead()) != nullptr)
        {
            gateTableEntry->Gate->Deactivate();
            _delete(gateTableEntry);
            gateCount++;
        }
    }
    
    return(gateCount);
}

ktl::StatusCode
OverlayManager::FindLogStreamGate(
    /* [in] */ KGuid& DiskId,
    /* [out] */ KQuotaGate::SPtr& Gate
)
{
    ktl::StatusCode status;
    GateTableEntry* gateTableEntry;

    status = ktl::status::not_found;
    Gate = nullptr;
    
    {
        std::lock_guard guard(_GateTableSpinLock);
        gateTableEntry = _GateList.PeekHead();
        while (gateTableEntry != nullptr)
        {
            if (gateTableEntry->DiskId == DiskId)
            {
                Gate = gateTableEntry->Gate;
                return(ktl::status::success);
            }
        }
    }

    return(status);
}

//
// Enum Logs
//
void
OverlayManager::AsyncEnumerateLogsOverlay::OnCancel(
    )
{   
    KTraceCancelCalled(this, false, false, 0);
}

void OverlayManager::AsyncEnumerateLogsOverlay::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{
    _OM->ReleaseRequestRef();
    
    Complete(Async.Status());
}

void
OverlayManager::AsyncEnumerateLogsOverlay::OnStart(
    )
{
    ktl::StatusCode status = _OM->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }
        
    KAsyncContextBase::CompletionCallback completion(this, &OverlayManager::AsyncEnumerateLogsOverlay::OperationCompletion);
    _BaseEnumerateLogs->StartEnumerateLogs(_DiskId,
                                           *_LogIdArray,
                                           this,
                                           completion);
}

void
OverlayManager::AsyncEnumerateLogsOverlay::StartEnumerateLogs(
    /* [in] */ const KGuid& DiskId,
    /* [out] */ KArray<RvdLogId>& LogIdArray,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _DiskId = DiskId;
    _LogIdArray = &LogIdArray;
    
    Start(ParentAsyncContext, CallbackPtr);
}

OverlayManager::AsyncEnumerateLogsOverlay::~AsyncEnumerateLogsOverlay(
    )
{
}

void
OverlayManager::AsyncEnumerateLogsOverlay::OnReuse(
    )
{
    _BaseEnumerateLogs->Reuse();
}

OverlayManager::AsyncEnumerateLogsOverlay::AsyncEnumerateLogsOverlay(
    /* [in] */ OverlayManager& OM
    ) : _OM(&OM)
{
    ktl::StatusCode status;
    
    status = _OM->_BaseLogManager->CreateAsyncEnumerateLogsContext(_BaseEnumerateLogs);
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }
}

ktl::StatusCode
OverlayManager::CreateAsyncEnumerateLogsContext(
    /* [out] */ AsyncEnumerateLogs::SPtr& Context
    )
{
    ktl::StatusCode status;
    OverlayManager::AsyncEnumerateLogsOverlay::SPtr context;

    status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    ktl::ScopeExit cleanup([&] { ReleaseRequestRef(); });
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncEnumerateLogsOverlay(*this);
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, this, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

//
// Create log
//
void
OverlayManager::AsyncCreateLogOverlay::QueueDeactivated(
    /* [in] */ ServiceWrapper&
    )
{
    DoComplete(_FinalStatus);
}

void
OverlayManager::AsyncCreateLogOverlay::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;
    
    if ((! ktl::status::succeeded(Status)) && (_OCReferenced))
    {
        //
        // On a failure we need to release any ref to the OC that is
        // keeping it on the list.
        //        
        bool freed = _OM->_ContainersTable.ReleaseOverlayContainer(*_OC);
        if (freed)
        {
            _State = Cleanup;
            _OCReferenced = false;
            _FinalStatus = Status;
                        
            ServiceWrapper::DeactivateQueueCallback queueDeactivated(this,
                                                                   &OverlayManager::AsyncCreateLogOverlay::QueueDeactivated);           
            _OC->DeactivateQueue(queueDeactivated);
            return;                     
        }
    }
    
    _OC = nullptr;
    _OCOperation = nullptr;
    _Path = nullptr;

    _OM->ReleaseRequestRef();
    
    Complete(Status);
}

void
OverlayManager::AsyncCreateLogOverlay::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayManager::AsyncCreateLogOverlay::OperationCompletion);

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
            bool addedToList;
            
            _State = InitializeContainer;
            //
            // First thing is to get the OverlayContainer
            //

            Status = _OM->_ContainersTable.CreateOrGetOverlayContainer(_DiskId,
                                                                       _LogId,
                                                                       _OC,
                                                                       addedToList);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }
            
            //
            // Next step is to kick off the create process
            //
            _OCReferenced = true;

            _OCOperation = new (GetThisAllocationTag(), GetThisAllocator())
                OverlayLogFreeService::OperationCreate(*_OC,
                                                        _DiskId,
                                                        _Path.RawPtr(),
                                                        _MaxRecordSize,
                                                        _MaxNumberStreams,
                                                        _LogType.data(),
                                                        _LogSize,
                                                        _Flags);

            if (! _OCOperation)
            {
                Status = ktl::status::insufficient_resources;
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            Status = _OCOperation->Status();
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            ServiceWrapper::GlobalContext::SPtr globalContext;
            Status = ServiceWrapper::GlobalContext::Create(_LogId.Get(),
                                                           GetThisAllocator(),
                                                           GetThisAllocationTag(),
                                                           globalContext);
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }
            
            _OCOperation->SetGlobalContext(up_cast<KAsyncGlobalContext, ServiceWrapper::GlobalContext>(globalContext));
            
            _OCOperation->StartCreateOperation(this,
                                               completion);
            
            break;
        }

        case InitializeContainer:
        {
            //
            // Now that the container is initialized we can go ahead
            // and reopen it
            //
            _State = ReopenContainer;
            _OCOperation->Reuse();
            _OCOperation->StartOpenOperation(this,
                                             completion);
            break;
        }

        case ReopenContainer:
        {
            //
            // Container is opened and ready to go
            //
            _State = Completed;         
            _OCReferenced = false;    // Keep this on the list
            *_LogPtr = down_cast<OverlayLog>(_OC->GetUnderlyingService());
            DoComplete(ktl::status::success);
            break;
        }

        default:
        {
            ktl::Invariant(false, "false");
        }
    }    
}
               
void
OverlayManager::AsyncCreateLogOverlay::OnCancel(
    )
{   
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayManager::AsyncCreateLogOverlay::OnStart(
    )
{
    ktl::StatusCode status = _OM->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }
        
    _State = Initial;
    _OCReferenced = false;
    
    FSMContinue(ktl::status::success);
}

void
OverlayManager::AsyncCreateLogOverlay::StartCreateLog(
    /* [in] */ KGuid const& DiskId,
    /* [in][optional] */ KString const * const Path,
    /* [in] */ RvdLogId const& LogId,
    /* [in] */ std::wstring_view LogType,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaxAllowedStreams,
    /* [in] */ std::uint32_t MaxRecordSize,
    /* [in] */ std::uint32_t Flags,
    /* [out] */ OverlayLog::SPtr& Log,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _DiskId = DiskId;
    _Path = Path;
    _LogId = LogId;
    _LogType = ktl::log::log_type(LogType);
    _LogSize = LogSize;
    _LogPtr = &Log;
    _MaxNumberStreams = MaxAllowedStreams == 0 ? _DefaultMaxNumberStreams : MaxAllowedStreams;
    _MaxRecordSize = MaxRecordSize;
    _Flags = Flags;

    Start(ParentAsyncContext, CallbackPtr);
}

void OverlayManager::AsyncCreateLogOverlay::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{
    FSMContinue(Async.Status());
}
            
OverlayManager::AsyncCreateLogOverlay::~AsyncCreateLogOverlay(
    )
{
}

OverlayManager::AsyncCreateLogOverlay::AsyncCreateLogOverlay(
    /* [in] */ OverlayManager& OM
    ) : _OM(&OM)
{
}

void
OverlayManager::AsyncCreateLogOverlay::OnReuse(
    )
{
}

ktl::StatusCode
OverlayManager::CreateAsyncCreateLogContext(
    /* [out] */ AsyncCreateLog::SPtr& Context
    )
{
    ktl::StatusCode status;
    OverlayManager::AsyncCreateLogOverlay::SPtr context;

    status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    ktl::ScopeExit cleanup([&] { ReleaseRequestRef(); });

    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncCreateLogOverlay(*this);
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, this, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

//
// Open Log
//

void
OverlayManager::AsyncOpenLogOverlay::QueueDeactivated(
    /* [in] */ ServiceWrapper&
    )
{
    DoComplete(_FinalStatus);
}

void
OverlayManager::AsyncOpenLogOverlay::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;
    
    if ((! ktl::status::succeeded(Status)) && (_OCReferenced))
    {
        //
        // On a failure we need to release any ref to the OC that is
        // keeping it on the list.
        //
        
        bool freed = _OM->_ContainersTable.ReleaseOverlayContainer(*_OC);
        if (freed)
        {
            _State = Cleanup;
            _OCReferenced = false;
            _FinalStatus = Status;
            
            ServiceWrapper::DeactivateQueueCallback queueDeactivated(this,
                                                                   &OverlayManager::AsyncOpenLogOverlay::QueueDeactivated);
            _OC->DeactivateQueue(queueDeactivated);
            return;                     
        }
    }
    
    _OC = nullptr;
    _OCOperation = nullptr;
    _Path = nullptr;

    _OM->ReleaseRequestRef();
    
    Complete(Status);
}

void
OverlayManager::AsyncOpenLogOverlay::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayManager::AsyncOpenLogOverlay::OperationCompletion);

    if (! ktl::status::succeeded(Status))
    {
        DoComplete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {
            bool addedToList;
            //
            // First thing is to get the OverlayContainer
            //
            _State = OpenLog;

            Status = _OM->_ContainersTable.CreateOrGetOverlayContainer(_DiskId,
                                                                       _LogId,
                                                                       _OC,
                                                                       addedToList);
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            _OCReferenced = true;

            _OCOperation = new (GetThisAllocationTag(), GetThisAllocator()) OverlayLogFreeService::OperationOpen(
                                                                               *_OC,
                                                                               _DiskId,
                                                                               _Path.RawPtr());
            if (! _OCOperation)
            {
                Status = ktl::status::insufficient_resources;
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            Status = _OCOperation->Status();
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            ServiceWrapper::GlobalContext::SPtr globalContext;
            Status = ServiceWrapper::GlobalContext::Create(_LogId.Get(),
                                                           GetThisAllocator(),
                                                           GetThisAllocationTag(),
                                                           globalContext);
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }
            
            _OCOperation->SetGlobalContext(up_cast<KAsyncGlobalContext, ServiceWrapper::GlobalContext>(globalContext));            
            
            _OCOperation->StartOpenOperation(this,
                                             completion);
            
            break;
        }

        case OpenLog:
        {
            //
            // Log opened successfully
            //
            *_LogPtr = down_cast<OverlayLog>(_OC->GetUnderlyingService());
            DoComplete(ktl::status::success);
            break;
        }

        default:
        {
            ktl::Invariant(false, "false");
        }
    }    
}
               
void
OverlayManager::AsyncOpenLogOverlay::OnCancel(
    )
{   
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayManager::AsyncOpenLogOverlay::OnStart(
    )
{
    ktl::StatusCode status = _OM->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }
        
    _State = Initial;
    _OCReferenced = false;
    
    FSMContinue(ktl::status::success);
}

void
OverlayManager::AsyncOpenLogOverlay::StartOpenLog(
    /* [in] */ const KGuid& DiskId,
    /* [in][optional] */ KString const * const Path,
    /* [in] */ const RvdLogId& LogId,
    /* [out] */ OverlayLog::SPtr& Log,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _DiskId = DiskId;
    _Path = Path;
    _LogId = LogId;
    _LogPtr = &Log;

    Start(ParentAsyncContext, CallbackPtr);
}

void OverlayManager::AsyncOpenLogOverlay::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{
    FSMContinue(Async.Status());
}

OverlayManager::AsyncOpenLogOverlay::~AsyncOpenLogOverlay(
    )
{
}

void
OverlayManager::AsyncOpenLogOverlay::OnReuse(
    )
{
}

OverlayManager::AsyncOpenLogOverlay::AsyncOpenLogOverlay(
    /* [in] */ OverlayManager& OM
    ) : _OM(&OM)
{
}

ktl::StatusCode
OverlayManager::CreateAsyncOpenLogContext(
    /* [out] */ AsyncOpenLog::SPtr& Context
    )
{
    ktl::StatusCode status;
    OverlayManager::AsyncOpenLogOverlay::SPtr context;

    status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    ktl::ScopeExit cleanup([&] { ReleaseRequestRef(); });
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncOpenLogOverlay(*this);
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, this, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

//
// QueryLogId
//

void
OverlayManager::AsyncQueryLogIdOverlay::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;
    
    _OM->ReleaseRequestRef();
    
    Complete(Status);
}

void
OverlayManager::AsyncQueryLogIdOverlay::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayManager::AsyncQueryLogIdOverlay::OperationCompletion);

    if (! ktl::status::succeeded(Status))
    {
        DoComplete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {
            RvdLogManager::AsyncQueryLogId::SPtr context;

            Status = _OM->GetBaseLogManager()->CreateAsyncQueryLogIdContext(context);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            _State = QueryLogId;
            context->StartQueryLogId(_Path, *_LogId, this, completion);
            
            break;
        }

        case QueryLogId:
        {           
            DoComplete(ktl::status::success);
            break;
        }

        default:
        {
            ktl::Invariant(false, "false");
        }
    }    
}
               
void
OverlayManager::AsyncQueryLogIdOverlay::OnCancel(
    )
{   
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayManager::AsyncQueryLogIdOverlay::OnStart(
    )
{
    if (!ktl::status::succeeded(_PathStatus)) { Complete(_PathStatus); return; }
    ktl::StatusCode status = _OM->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }
        
    _State = Initial;
    
    FSMContinue(ktl::status::success);
}

void
OverlayManager::AsyncQueryLogIdOverlay::StartQueryLogId(
    /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
    /* [out] */ RvdLogId& LogId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _PathStatus = ktl::log::copy_path(FullyQualifiedLogFilePath, _Path);
    _LogId = &LogId;

    Start(ParentAsyncContext, CallbackPtr);
}

void OverlayManager::AsyncQueryLogIdOverlay::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{
    FSMContinue(Async.Status());
}

OverlayManager::AsyncQueryLogIdOverlay::~AsyncQueryLogIdOverlay(
    )
{
}

void
OverlayManager::AsyncQueryLogIdOverlay::OnReuse(
    )
{
}

OverlayManager::AsyncQueryLogIdOverlay::AsyncQueryLogIdOverlay(
    /* [in] */ OverlayManager& OM
    ) : _OM(&OM)
{
}

ktl::StatusCode
OverlayManager::CreateAsyncQueryLogIdContext(
    /* [out] */ AsyncQueryLogId::SPtr& Context
    )
{
    ktl::StatusCode status;
    OverlayManager::AsyncQueryLogIdOverlay::SPtr context;

    status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    ktl::ScopeExit cleanup([&] { ReleaseRequestRef(); });
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncQueryLogIdOverlay(*this);
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, this, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

//
// Close Log
//

void
OverlayManager::AsyncCloseLogOverlay::QueueDeactivated(
    /* [in] */ ServiceWrapper&
    )
{
    DoComplete(_FinalStatus);
}

void
OverlayManager::AsyncCloseLogOverlay::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;
    
    if (_OCReferenced)
    {
        bool freed = _OM->_ContainersTable.ReleaseOverlayContainer(*_OC);
        if (freed)
        {
            _State = Cleanup;
            _OCReferenced = false;
            _FinalStatus = Status;
            
            ServiceWrapper::DeactivateQueueCallback queueDeactivated(this,
                                                                   &OverlayManager::AsyncCloseLogOverlay::QueueDeactivated);           
            _OC->DeactivateQueue(queueDeactivated);
            return;
        }
   }

    _Log = nullptr;
    _OC = nullptr;
    _OCOperation = nullptr;

    _OM->ReleaseRequestRef();
    
    Complete(Status);
}

void
OverlayManager::AsyncCloseLogOverlay::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayManager::AsyncCloseLogOverlay::OperationCompletion);

    if (! ktl::status::succeeded(Status))
    {
        if ((_State == CloseLog) && (Status == ktl::status::object_no_longer_exists))
        {
            //
            // This is the case where a log was deleted while it was
            // opened. We need to be sure to take away the onlist count
            // for that open
            //
            _State = CloseLog;
        } else {        
            KTraceFailedAsyncRequest(Status, this, _State, 0);
            DoComplete(Status);
            return;
        }
    }
    
    switch (_State)
    {
        case Initial:
        {
            bool addedToList;
            
            //
            // First thing is to get the OverlayContainer
            //
            _State = CloseLog;

            Status = _OM->_ContainersTable.CreateOrGetOverlayContainer(_Log->GetDiskId(),
                                                                       _Log->GetContainerId(),
                                                                       _OC,
                                                                       addedToList);

            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }
            ktl::Invariant(! addedToList, "! addedToList");

            _OCReferenced = true;
            Status = ServiceWrapper::Operation::Create(_OCOperation,
                                                     *(static_cast<ServiceWrapper*>(_OC.RawPtr())),
                                                     GetThisAllocator(),
                                                     GetThisAllocationTag());

            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            ServiceWrapper::GlobalContext::SPtr globalContext;
            Status = ServiceWrapper::GlobalContext::Create(_Log->GetContainerId().Get(),
                                                           GetThisAllocator(),
                                                           GetThisAllocationTag(),
                                                           globalContext);
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }
            
            _OCOperation->SetGlobalContext(up_cast<KAsyncGlobalContext, ServiceWrapper::GlobalContext>(globalContext));         
            
            _OCOperation->StartCloseOperation(_Log.RawPtr(),
                                              this,
                                              completion);
            
            break;
        }

        case CloseLog:
        {
            //
            // Log Closeed successfully, release the ref from the open
            // that was keeping it on the list
            //
            bool freed = _OM->_ContainersTable.ReleaseOverlayContainer(*_OC);

            if (freed)
            {
                _State = Cleanup;
                _FinalStatus = Status;

                ServiceWrapper::DeactivateQueueCallback queueDeactivated(this,
                                                                       &OverlayManager::AsyncCloseLogOverlay::QueueDeactivated);           
                _OC->DeactivateQueue(queueDeactivated);
                return;
            }

            DoComplete(Status);
            return;
        }

        default:
        {
            ktl::Invariant(false, "false");
        }
    }    
}
               
void
OverlayManager::AsyncCloseLogOverlay::OnCancel(
    )
{   
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayManager::AsyncCloseLogOverlay::OnStart(
    )
{
    ktl::StatusCode status = _OM->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }
        
    _State = Initial;
    _OCReferenced = false;
    
    FSMContinue(ktl::status::success);
}

void
OverlayManager::AsyncCloseLogOverlay::StartCloseLog(
    /* [in] */ const OverlayLog::SPtr& OverlayLog,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _Log = OverlayLog;

    Start(ParentAsyncContext, CallbackPtr);
}

void OverlayManager::AsyncCloseLogOverlay::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{
    FSMContinue(Async.Status());
}

OverlayManager::AsyncCloseLogOverlay::~AsyncCloseLogOverlay(
    )
{
}

void
OverlayManager::AsyncCloseLogOverlay::OnReuse(
    )
{
}

OverlayManager::AsyncCloseLogOverlay::AsyncCloseLogOverlay(
    /* [in] */ OverlayManager& OM
    ) : _OM(&OM)
{
}

ktl::StatusCode
OverlayManager::CreateAsyncCloseLogContext(
    /* [out] */ AsyncCloseLogOverlay::SPtr& Context
    )
{
    ktl::StatusCode status;
    OverlayManager::AsyncCloseLogOverlay::SPtr context;

    status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    ktl::ScopeExit cleanup([&] { ReleaseRequestRef(); });
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncCloseLogOverlay(*this);
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, this, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

//
// AllocateKIoBuffer
//

ThrottledKIoBufferAllocator::ThrottledKIoBufferAllocator() = default;

ThrottledKIoBufferAllocator::ThrottledKIoBufferAllocator(
    /* [in] */ KtlLogManager::MemoryThrottleLimits& MemoryThrottleLimits
    )
{
    ktl::StatusCode status;

    _AllocationTimeoutInMs = MemoryThrottleLimits.AllocationTimeoutInMs;
    _TotalAllocationLimit = MemoryThrottleLimits.WriteBufferMemoryPoolMin;
    
    _CurrentAllocations = 0;
    _ShuttingDown = false;
    _TimerRunning = false;

    status = KTimer::Create(_Timer, GetThisAllocator(), GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
    }
}

ThrottledKIoBufferAllocator::~ThrottledKIoBufferAllocator()
{
    ktl::Invariant(GetCurrentAllocations() == 0, "GetCurrentAllocations() == 0");
}

ktl::StatusCode
ThrottledKIoBufferAllocator::CreateThrottledKIoBufferAllocator(
    /* [in] */ KtlLogManager::MemoryThrottleLimits& MemoryThrottleLimits,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [out] */ ThrottledKIoBufferAllocator::SPtr& Context
    )
{
    ktl::StatusCode status;
    ThrottledKIoBufferAllocator::SPtr context;

    context = new (AllocationTag, Allocator) ThrottledKIoBufferAllocator(MemoryThrottleLimits);
    
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, nullptr, 0, 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    context->SetLimit(MemoryThrottleLimits.WriteBufferMemoryPoolMin,
                      MemoryThrottleLimits.WriteBufferMemoryPoolMax,
                      MemoryThrottleLimits.WriteBufferMemoryPoolPerStream);
    
    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

void ThrottledKIoBufferAllocator::SetLimit(
    /* [in] */ std::int64_t Min,
    /* [in] */ std::int64_t Max,
    /* [in] */ std::int32_t PerStream
)
{
    auto previous = _TotalAllocationLimit.exchange(Min);
    if (Min > previous)
    {
        //
        // Since the limit has grown, we may be able to provide memory to
        // requests that are waiting
        //
        ProcessFreedMemory();
    }

    if (Max == KtlLogManager::MemoryThrottleLimits::_NoLimit)
    {
        Max = std::numeric_limits<std::int64_t>::max();
    }
    _MaxAllocationLimit = Max;
    _PerStreamAllocation = PerStream;
    
}

std::int32_t ThrottledKIoBufferAllocator::AddToLimit(
)
{
    std::int32_t addedToLimit = 0;
    
    auto expected = _TotalAllocationLimit.load();
    while (expected != KtlLogManager::MemoryThrottleLimits::_NoLimit && _PerStreamAllocation != 0)
    {
        if (expected > _MaxAllocationLimit - _PerStreamAllocation) break;
        if (_TotalAllocationLimit.compare_exchange_weak(expected, expected + _PerStreamAllocation))
        {
            addedToLimit = _PerStreamAllocation;
            break;
        }
    }

    //
    // Since the limit has grown, we may be able to provide memory to
    // requests that are waiting
    //
    ProcessFreedMemory();

    return(addedToLimit);
}

void ThrottledKIoBufferAllocator::RemoveFromLimit(
    std::int32_t Limit
)
{
    if (GetTotalAllocationLimit() != KtlLogManager::MemoryThrottleLimits::_NoLimit)
    {
        ktl::Invariant(Limit <= GetTotalAllocationLimit(), "Limit <= GetTotalAllocationLimit()");
        _TotalAllocationLimit.fetch_sub(Limit);
        //
        // Allocator may be running above the new limit but won't be
        // providing allocations until the allocator is back under the
        // limit
        //
    }
}

void ThrottledKIoBufferAllocator::ProcessFreedMemory()
{
    ktl::StatusCode status;
    ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::SPtr waitingAlloc;

    do
    {
        waitingAlloc = RemoveTopOfList();

        if (waitingAlloc)
        {
            //
            // If there is not enough free memory to satisfy the item
            // at the top of the list then put it back on the top of
            // the list for next time. This way larger allocations
            // won't get starved while smaller allocations are
            // satisfied
            //
            status = AllocateIfPossible(true,      // Insert at head of list
                                        *waitingAlloc);
            
            if (status != ktl::status::pending)
            {
                //
                // alloc was either successful or failed. Since it was actionable then 
                // we want to get the next one on the list.
                //
                KDbgCheckpointWDataInformational(waitingAlloc->GetActivityId(), "ThrottledKIoBufferAllocator waiter processed", status,
                    (std::uint64_t)waitingAlloc.RawPtr(),
                    (std::uint64_t)waitingAlloc->GetSize(),
                    (std::uint64_t)GetCurrentAllocations(),
                    (std::uint64_t)GetTotalAllocationLimit());
                waitingAlloc->DoComplete(status);
            }
        }
        else 
        {
            //
            // if list is empty then nothing to do
            //
            status = ktl::status::pending;
        }
    } while (status != ktl::status::pending);
}

void ThrottledKIoBufferAllocator::ProcessTimedOutRequests()
{
    ktl::StatusCode status = ktl::status::success;
    ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::SPtr waitingAlloc;
    ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::SPtr nextAlloc;

    if (GetTotalAllocationLimit() != KtlLogManager::MemoryThrottleLimits::_NoLimit)
    {   
        using namespace std::chrono;
        auto const now = floor<milliseconds>(steady_clock::now());
        
        {
            std::lock_guard guard(_Lock);
            waitingAlloc = _WaitingAllocsList.PeekHead();
            while (waitingAlloc)
            {

                KDbgCheckpointWData(waitingAlloc->GetActivityId(), "ThrottledKIoBufferAllocator consider timeout", status,
                    (std::uint64_t)waitingAlloc.RawPtr(),
                    (std::uint64_t)waitingAlloc->GetSize(),
                    (std::uint64_t)waitingAlloc->GetTickTimeout(),
                    (std::uint64_t)now.time_since_epoch().count());
                
                KDbgCheckpointWData(waitingAlloc->GetActivityId(), "ThrottledKIoBufferAllocator consider timeout 2", status,
                    (std::uint64_t)waitingAlloc.RawPtr(),
                    (std::uint64_t)waitingAlloc->GetSize(),
                    (std::uint64_t)GetCurrentAllocations(),
                    (std::uint64_t)GetTotalAllocationLimit());
                
                nextAlloc = _WaitingAllocsList.Successor(waitingAlloc.RawPtr());
                if (waitingAlloc->_deadline <= now)
                {
                    //
                    // Allocation has timed out, complete with failure
                    //
                    status = ktl::status::insufficient_resources;
                    KDbgCheckpointWDataInformational(waitingAlloc->GetActivityId(), "ThrottledKIoBufferAllocator OutOfRetries", status,
                        (std::uint64_t)waitingAlloc.RawPtr(),
                        (std::uint64_t)waitingAlloc->GetSize(),
                        (std::uint64_t)GetCurrentAllocations(),
                        (std::uint64_t)GetTotalAllocationLimit());
                    
                    _WaitingAllocsList.Remove(waitingAlloc.RawPtr());
                    waitingAlloc->CompleteRequest(status);
                }
                waitingAlloc = nextAlloc;
            }
        }
    }
}

void ThrottledKIoBufferAllocator::AddToList(
    /* [in] */ bool InsertHead,
    /* [in] */ AsyncAllocateKIoBufferContext& WaitingAlloc
)
{
    //
    // NOTE that there is no need to take ref for allocs on the list as they should be
    //      kept alive by the fact that they are running asyncs.
    //
    //      It is assumed that this is only called when holding the
    //      lock for the list
    //
    if (InsertHead)
    {
        _WaitingAllocsList.InsertHead(&WaitingAlloc, &AsyncAllocateKIoBufferContext::_AllocsWaitingListEntry);
    } else {
        _WaitingAllocsList.AppendTail(&WaitingAlloc, &AsyncAllocateKIoBufferContext::_AllocsWaitingListEntry);
    }

    bool startTimer = RestartTimerIfNeeded();

    if (startTimer)
    {
        KAsyncContextBase::CompletionCallback completion(this,
                                                         &ThrottledKIoBufferAllocator::TimerCompletion);
        _Timer->Reuse();
        _Timer->StartTimer(_PingTimerInMs, nullptr, completion);
    }
    
}

ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::SPtr ThrottledKIoBufferAllocator::RemoveTopOfList()
{
    ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::SPtr alloc;

    {
        std::lock_guard guard(_Lock);
        alloc = _WaitingAllocsList.RemoveHead();
        if (alloc)
        {
#if VERBOSE
            KDbgCheckpointWData(alloc->GetActivityId(), "ThrottledKIoBufferAllocator RemoveFromList", ktl::status::success,
                (std::uint64_t)alloc.RawPtr(),
                (std::uint64_t)alloc->GetSize(),
                (std::uint64_t)GetCurrentAllocations(),
                (std::uint64_t)GetTotalAllocationLimit());
#endif
        }
    }

    return(alloc);
}

void
ThrottledKIoBufferAllocator::FreeKIoBuffer(
    /* [in] */ KActivityId ,
    /* [in] */ std::int32_t Size
    )
{
    
    ktl::Invariant(GetCurrentAllocations() >= Size, "GetCurrentAllocations() >= Size");
    _CurrentAllocations.fetch_sub(Size);

    //
    // Since memory has been freed, there may be waiting allocs that
    // can be specified
    //
    ProcessFreedMemory();
}

ktl::StatusCode
ThrottledKIoBufferAllocator::AllocateIfPossible(
    /* [in] */ bool RetryAlloc,
    /* [in] */ AsyncAllocateKIoBufferContext& Alloc
)
{
    ktl::StatusCode status = ktl::status::pending;
    AsyncAllocateKIoBufferContext::SPtr alloc = &Alloc;

    if (GetTotalAllocationLimit() != KtlLogManager::MemoryThrottleLimits::_NoLimit)
    {   
        //
        // If the allocation is more than the limit then fail the request
        //
        if (GetTotalAllocationLimit() < alloc->GetSize())
        {
            status = ktl::status::invalid_buffer_size;
            KTraceFailedAsyncRequest(status, alloc.RawPtr(), alloc->GetSize(), GetTotalAllocationLimit());
            return(status);
        }

        //
        // Is there enough allocation for our request
        //
        {
            std::lock_guard guard(_Lock);
            if ((alloc->GetSize() <= GetFreeAllocation()) &&
                ((RetryAlloc) ||
                 ((! RetryAlloc) && (_WaitingAllocsList.Count() == 0))))
            {
                //
                // We do not want to allow newer smaller allocs to go
                // ahead of older larger allocs. So if there is space to
                // satisfy the alloc and it is either a retry for an older alloc
                // or a newer alloc with no older allocs waiting then move
                // forward
                // 
                _CurrentAllocations.fetch_add(alloc->GetSize());
            } else {
                //
                // Not enough space, if this is a retry of an allocation
                // that is already on the list then place this on the back of the list
                // at the head so next time around we try to satisfy
                // this allocation
                //
                
#if VERBOSE
                KDbgCheckpointWDataInformational(alloc->GetActivityId(), "ThrottledKIoBufferAllocator AddToAlloclist", ktl::status::success,
                    (std::uint64_t)alloc.RawPtr(),
                    (std::uint64_t)alloc->GetSize(),
                    (std::uint64_t)GetCurrentAllocations(),
                    (std::uint64_t)GetTotalAllocationLimit());
                KDbgCheckpointWDataInformational(alloc->GetActivityId(), "ThrottledKIoBufferAllocator AddToAlloclist2", ktl::status::success,
                    (std::uint64_t)alloc.RawPtr(),
                    (std::uint64_t)alloc->GetSize(),
                    (std::uint64_t)alloc->GetTimeout(),
                    (std::uint64_t)alloc->GetTickTimeout());
#endif
                
                AddToList(RetryAlloc, Alloc);
                // NOTE: once placed back on the list, another thread
                //       may complete it
                return(ktl::status::pending);
            }
        }
    } else {
        _CurrentAllocations.fetch_add(alloc->GetSize());
    }

    //
    // Perform allocation outside of lock. Instead of allocating a
    // single large contiguous blocks, we allocate a series of smaller
    // blocks. Since IO is done via scatter gather anyway there is not
    // much downside to the smaller blocks and the advantage of a
    // smaller chance of failing when trying to create a large contiguous
    // block. 
    //
    // TODO: _AllocationExtentSize may need to be configurable or
    //       adjusted.
    //
    std::uint32_t elementCount;
    std::uint32_t lastElementSize;

    elementCount = alloc->GetSizeUlong() / alloc->GetAllocationExtentSize();
    lastElementSize = alloc->GetSizeUlong() % alloc->GetAllocationExtentSize();

    KIoBuffer::SPtr ioBuffer;
    KIoBufferElement::SPtr ioBufferElement;
    void* p;

    status = KIoBuffer::CreateEmpty(ioBuffer, GetThisAllocator(), GetThisAllocationTag());

    for (std::uint32_t i = 0; i < elementCount; i++)
    {
        status = KIoBufferElement::CreateNew(alloc->GetAllocationExtentSize(), ioBufferElement, p, GetThisAllocator(), GetThisAllocationTag());
        if (!ktl::status::succeeded(status))
        {
            break;
        }

        ioBuffer->AddIoBufferElement(*ioBufferElement);
    }

    if (ktl::status::succeeded(status))
    {
        if (lastElementSize != 0)
        {
            status = KIoBufferElement::CreateNew(lastElementSize, ioBufferElement, p, GetThisAllocator(), GetThisAllocationTag());
            if (ktl::status::succeeded(status))
            {
                ioBuffer->AddIoBufferElement(*ioBufferElement);
                alloc->SetIoBufferPtr(ioBuffer.RawPtr());
            }
        } else {
            alloc->SetIoBufferPtr(ioBuffer.RawPtr());
        }
    }

    //
    // If we failed to allocate all of the memory from the system then
    // we need to try again or give up
    //    
    if (! ktl::status::succeeded(status))
    {
        KTraceOutOfMemory(alloc->GetActivityId(), status, alloc.RawPtr(), alloc->GetSize(), GetCurrentAllocations());
        
        {
            std::lock_guard guard(_Lock);
            _CurrentAllocations.fetch_sub(alloc->GetSize());

            //
            // Not enough space, if this is a retry of an allocatin
            // that is already on the list then place this on the back of the list
            // at the head so next time around we try to satisfy
            // this allocation
            //
#if VERBOSE            
            KDbgCheckpointWDataInformational(alloc->GetActivityId(), "ThrottledKIoBufferAllocator AddToAlloclistB", status,
                (std::uint64_t)alloc.RawPtr(),
                (std::uint64_t)alloc->GetSize(),
                (std::uint64_t)GetCurrentAllocations(),
                (std::uint64_t)GetTotalAllocationLimit());
            KDbgCheckpointWDataInformational(alloc->GetActivityId(), "ThrottledKIoBufferAllocator AddToAlloclistB2", ktl::status::success,
                (std::uint64_t)alloc.RawPtr(),
                (std::uint64_t)alloc->GetSize(),
                (std::uint64_t)alloc->GetTimeout(),
                (std::uint64_t)alloc->GetTickTimeout());
#endif            
            AddToList(RetryAlloc, Alloc);
            // NOTE: once placed back on the list, another thread
            //       may complete it
        }        
        return(ktl::status::pending);
    }
    return(status);
}

void ThrottledKIoBufferAllocator::TimerCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{
    ktl::StatusCode status = Async.Status();

    _TimerRunning = false;
    
    if (status != ktl::status::cancelled)
    {
        //
        // Try to satisfy waiting requests
        //
        ProcessFreedMemory();

        //
        // Go through the waiting lists and see if any allocations have
        // timed out
        //
        ProcessTimedOutRequests();

        // CONSIDER: If total requests are above a threshold then take
        // action by asking streams to trim their allocations and/or
        // flush
        
        bool startTimer = false;
        {
            std::lock_guard guard(_Lock);
            startTimer = RestartTimerIfNeeded();
        }

        if (startTimer)
        {
            KAsyncContextBase::CompletionCallback completion(this,
                                                             &ThrottledKIoBufferAllocator::TimerCompletion);
            _Timer->Reuse();
            _Timer->StartTimer(_PingTimerInMs, nullptr, completion);
        }
    } else {
        //
        // Remove ref taken when cancelled. After release the object
        // might no longer exist
        //
        KDbgPrintfInformational("Timer Cancelled");
        ktl::Invariant(static_cast<bool>(_ShuttingDown), "_ShuttingDown");
        Release();
    }
}

bool ThrottledKIoBufferAllocator::RestartTimerIfNeeded()
{
    //
    // This routine assumes that the _Lock is held
    //
    bool startTimer = false;
    
    if ((_WaitingAllocsList.Count() > 0) && (! _TimerRunning) && (! _ShuttingDown))
    {
        _TimerRunning = true;
        startTimer = true;
    }
    return(startTimer);
}

void ThrottledKIoBufferAllocator::Shutdown()
{
    //
    // Take refcount so this will live until the timer is cancelled
    //
    {
        std::lock_guard guard(_Lock);
        _ShuttingDown = true;
        if (_TimerRunning)
        {
            AddRef();
            _Timer->Cancel();
        }
    }   
}

void
ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    Complete(Status);
}

void
ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::OperationCompletion);

#if VERBOSE
    KDbgCheckpointWDataInformational(GetActivityId(), "mthrottle AsyncAllocateKIoBufferContext", Status,
                        (std::uint64_t)this,
                        (std::uint64_t)_Size,
                        (std::uint64_t)_OM->GetCurrentAllocations(),
                        (std::uint64_t)_OM->GetTotalAllocationLimit());
#endif        
    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _OM->GetTotalAllocationLimit(), _OM->GetCurrentAllocations());
        DoComplete(Status);
        return;
    }
    
    switch (_State)
    {
        case Initial:
        {
            if (_Timeout == KtlLogManager::MemoryThrottleLimits::_UseDefaultAllocationTimeoutInMs)
            {
                _Timeout = _OM->GetAllocationTimeoutInMs();
            }
            
            using namespace std::chrono;
            auto const now = floor<milliseconds>(steady_clock::now());
            _deadline = _Timeout == KtlLogManager::MemoryThrottleLimits::_NoAllocationTimeoutInMs ||
                        std::cmp_greater(_Timeout, (Deadline::max() - now).count())
                ? Deadline::max() : now + milliseconds(_Timeout);
            
            Status =  _OM->AllocateIfPossible(false,    // Insert at end of list
                                              *this);
            if (Status != ktl::status::pending)
            {
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _OM->GetTotalAllocationLimit(), _OM->GetCurrentAllocations());
                }
                DoComplete(Status);
            }
            return;
        }
        
        default:
        {
            ktl::Invariant(false, "false");
        }
    }    
}
               
void
ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::OnCancel(
    )
{   
    KTraceCancelCalled(this, false, false, 0);
    // CONSIDER: Do we need a cancel ?
}

void
ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::OnStart(
    )
{
    _State = Initial;
    
    FSMContinue(ktl::status::success);
}

void
ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::StartAllocateKIoBuffer(
    /* [in] */ std::uint32_t Size,
    /* [in] */ std::uint64_t Timeout,
    /* [out] */ KIoBuffer::SPtr& IoBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    //
    // Size must be a multiple of 4K
    //
    ktl::Invariant((Size % 0x1000) == 0, "(Size % 0x1000) == 0");

    _Size = (std::int32_t)Size;
    _IoBufferPtr = &IoBuffer;
    *_IoBufferPtr = nullptr;
    _Timeout = Timeout;

    Start(ParentAsyncContext, CallbackPtr);
}

void
ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{
    FSMContinue(Async.Status());
}

ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::~AsyncAllocateKIoBufferContext(
    )
{
}

void
ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::OnReuse(
    )
{
}

ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::AsyncAllocateKIoBufferContext(
    ThrottledKIoBufferAllocator& ThrottledAllocator
    ) : _OM(&ThrottledAllocator)
{
}

ktl::StatusCode
ThrottledKIoBufferAllocator::CreateAsyncAllocateKIoBufferContext(
    /* [out] */ AsyncAllocateKIoBufferContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::SPtr context;

    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncAllocateKIoBufferContext(*this);
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, this, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

//
// Throttled Allocator
//
void OverlayManager::FreeKIoBuffer(
    /* [in] */ KActivityId ActivityId,
    /* [in] */ std::uint32_t Size
  )
{
    _ThrottledAllocator->FreeKIoBuffer(ActivityId, Size);
}

ktl::StatusCode
OverlayManager::CreateAsyncAllocateKIoBufferContext(
    /* [out] */ ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::SPtr& Context)
{
    return(_ThrottledAllocator->CreateAsyncAllocateKIoBufferContext(Context));
}

//
// ConfigureContext
//
void
OverlayManager::AsyncConfigureContextOverlay::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _InBuffer = nullptr;
    
    _OM->ReleaseRequestRef();
        
    Complete(Status);
}

void
OverlayManager::AsyncConfigureContextOverlay::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    std::uint32_t sizeExpected;
    KAsyncContextBase::CompletionCallback completion(this, &OverlayManager::AsyncConfigureContextOverlay::OperationCompletion);
    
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
            KDbgCheckpointWDataInformational(_OM->GetActivityId(),
                                "OverlayManager::AsyncConfigureContextOverlay::FSMContinue", Status,
                                (std::uint64_t)_State,
                                (std::uint64_t)this,
                                (std::uint64_t)_Code,
                                (std::uint64_t)0);

            //
            // assume that the control is not valid
            //
            Status = ktl::status::invalid_parameter;
            
            switch (_Code)
            {
                case KtlLogManager::ConfigureSharedLogContainerSettings:
                {                                                                          
                    // Validate the compatibility request, but Unify never remaps caller-supplied logs.
                    if (! _InBuffer || (_InBuffer->QuerySize() < sizeof(KtlLogManager::SharedLogContainerSettings)))
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this, _State, _InBuffer ? _InBuffer->QuerySize() : (std::uint64_t)-1);

                        DoComplete(Status);
                        return;
                    }

                    auto const* settings = static_cast<KtlLogManager::SharedLogContainerSettings const*>(_InBuffer->GetBuffer());
                    
                    //
                    // Validate settings
                    //
                    if (settings->LogSize < KtlLogManager::SharedLogContainerSettings::_DefaultLogSizeMin)
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this,
                                                 settings->LogSize,
                                                 0);

                        DoComplete(Status);
                        return;
                    }

                    if ((settings->MaximumNumberStreams < KtlLogManager::SharedLogContainerSettings::_DefaultMaximumNumberStreamsMin) ||
                        (settings->MaximumNumberStreams > KtlLogManager::SharedLogContainerSettings::_DefaultMaximumNumberStreamsMax))
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this,
                                                 settings->MaximumNumberStreams,
                                                 0);

                        DoComplete(Status);
                        return;
                    }

                    if (settings->MaximumRecordSize != 0)
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this,
                                                 settings->MaximumRecordSize,
                                                 0);

                        DoComplete(Status);
                        return;
                    }
                    
                    if ((settings->Flags != 0) &&
                        (settings->Flags != KtlLogManager::FlagSparseFile))
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this,
                                                 settings->Flags,
                                                 0);

                        DoComplete(Status);
                        return;
                    }

                    KGuid guidNull(0x00000000,0x0000,0x0000,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00);
                    if ((settings->DiskId != guidNull) && (*settings->Path != 0))
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this,
                                                 settings->DiskId.Data1,
                                                 0);

                        DoComplete(Status);
                        return;
                    }

                    if (((settings->LogContainerId.Get() == guidNull) && (*settings->Path != 0)) ||
                        ((settings->LogContainerId.Get() != guidNull) && (*settings->Path == 0)))
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this,
                                                 settings->DiskId.Data1,
                                                 0);

                        DoComplete(Status);
                        return;
                    }

                    if (*settings->Path != 0)
                    {
                        KString::SPtr path;
                        path = KString::Create(settings->Path,
                                               GetThisAllocator());
                        if (path == nullptr)
                        {
                            Status = ktl::status::insufficient_resources;
                            KTraceFailedAsyncRequest(Status, this,
                                                     settings->DiskId.Data1,
                                                     0);

                            DoComplete(Status);
                            return;
                        }

                        //
                        // Validate format of the path passed in
                        //
                        std::wstring objectRoot, rootRelative;
                        Status = KVolumeNamespace::SplitAndNormalizeObjectPath(path->AsView(), objectRoot, rootRelative);
                        if (! ktl::status::succeeded(Status))
                        {
                            KTraceFailedAsyncRequest(Status, this,
                                                     0,
                                                     0);
                            DoComplete(Status);
                            return;
                        }
                    }
                    
                    Status = ktl::status::success;
                    break;
                }

                case KtlLogManager::ConfigureMemoryThrottleLimits:
                {
                    sizeExpected = offsetof(KtlLogManager::MemoryThrottleLimits, MaximumDestagingWriteOutstanding);
                    goto DoConfigureMemoryThrottleLimits;
                }
                
                case KtlLogManager::ConfigureMemoryThrottleLimits2:
                {
                    sizeExpected = offsetof(KtlLogManager::MemoryThrottleLimits, SharedLogThrottleLimit);
                    goto DoConfigureMemoryThrottleLimits;
                }
                
                case KtlLogManager::ConfigureMemoryThrottleLimits3:
                {
                    sizeExpected = sizeof(KtlLogManager::MemoryThrottleLimits);                                         ;
DoConfigureMemoryThrottleLimits:
                    
                    //
                    // Establish the new throttle memory limits
                    //
                    KtlLogManager::MemoryThrottleLimits* limits;                                                                                               
                    
                    if (! _InBuffer || (_InBuffer->QuerySize() < sizeExpected))
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this, _State, _InBuffer ? _InBuffer->QuerySize() : (std::uint64_t)-1);

                        DoComplete(Status);
                        return;
                    }

                    limits = (KtlLogManager::MemoryThrottleLimits*)_InBuffer->GetBuffer();

                    //
                    // Validate settings
                    //
                    if ((limits->PeriodicFlushTimeInSec < KtlLogManager::MemoryThrottleLimits::_DefaultPeriodicFlushTimeInSecMin) ||
                        (limits->PeriodicFlushTimeInSec > KtlLogManager::MemoryThrottleLimits::_DefaultPeriodicFlushTimeInSecMax))
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this,
                                                 limits->PeriodicFlushTimeInSec,
                                                 0);

                        DoComplete(Status);
                        return;
                    }

                    if ((limits->PeriodicTimerIntervalInSec < KtlLogManager::MemoryThrottleLimits::_DefaultPeriodicTimerIntervalInSecMin) ||
                        (limits->PeriodicTimerIntervalInSec > KtlLogManager::MemoryThrottleLimits::_DefaultPeriodicTimerIntervalInSecMax))
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this,
                                                 limits->PeriodicTimerIntervalInSec,
                                                 0);

                        DoComplete(Status);
                        return;
                    }

                    if ((limits->AllocationTimeoutInMs != KtlLogManager::MemoryThrottleLimits::_UseDefaultAllocationTimeoutInMs) &&
                        (limits->AllocationTimeoutInMs > KtlLogManager::MemoryThrottleLimits::_DefaultAllocationTimeoutInMsMax))
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this,
                                                 limits->AllocationTimeoutInMs,
                                                 0);

                        DoComplete(Status);
                        return;
                    }

                    if ((limits->PinnedMemoryLimit != KtlLogManager::MemoryThrottleLimits::_NoLimit) &&
                        (limits->PinnedMemoryLimit < KtlLogManager::MemoryThrottleLimits::_PinnedMemoryLimitMin))
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this,
                                                 limits->PinnedMemoryLimit,
                                                 0);

                        DoComplete(Status);
                        return;
                    }

                    if (limits->WriteBufferMemoryPoolMin != KtlLogManager::MemoryThrottleLimits::_NoLimit)
                    {
                        if (limits->WriteBufferMemoryPoolMin < KtlLogManager::MemoryThrottleLimits::_DefaultWriteBufferMemoryPoolMinMin)
                        {
                            Status = ktl::status::invalid_parameter;
                            KTraceFailedAsyncRequest(Status, this,
                                                     limits->WriteBufferMemoryPoolMin,
                                                     0);

                            DoComplete(Status);
                            return;
                        }

                        if ((limits->WriteBufferMemoryPoolMax != KtlLogManager::MemoryThrottleLimits::_NoLimit) && 
                            (limits->WriteBufferMemoryPoolMin > limits->WriteBufferMemoryPoolMax))
                        {
                            Status = ktl::status::invalid_parameter;
                            KTraceFailedAsyncRequest(Status, this,
                                                     limits->WriteBufferMemoryPoolMin,
                                                     limits->WriteBufferMemoryPoolMax);

                            DoComplete(Status);
                            return;
                        }
                    } else if (limits->WriteBufferMemoryPoolMax != KtlLogManager::MemoryThrottleLimits::_NoLimit) {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this,
                                                 limits->WriteBufferMemoryPoolMin,
                                                 limits->WriteBufferMemoryPoolMax);

                        DoComplete(Status);
                        return;
                    }

                    if ((limits->WriteBufferMemoryPoolPerStream != 0) &&
                        (limits->WriteBufferMemoryPoolPerStream < KtlLogManager::MemoryThrottleLimits::_DefaultWriteBufferMemoryPoolPerStreamMin))
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this,
                                                 limits->WriteBufferMemoryPoolPerStream,
                                                 KtlLogManager::MemoryThrottleLimits::_DefaultWriteBufferMemoryPoolPerStreamMin);

                        DoComplete(Status);
                        return;
                    }                   
                                        
                    _OM->_ThrottledAllocator->SetLimit(limits->WriteBufferMemoryPoolMin,
                                                       limits->WriteBufferMemoryPoolMax,
                                                       limits->WriteBufferMemoryPoolPerStream);

                    // TODO: Configure and enforce PinnedMemoryLimit

                    std::int64_t maximumDestagingWriteOutstanding;
                    if (_Code >= KtlLogManager::ConfigureMemoryThrottleLimits2)
                    {
                        maximumDestagingWriteOutstanding = limits->MaximumDestagingWriteOutstanding;
                    } else {
                        maximumDestagingWriteOutstanding = KtlLogManager::MemoryThrottleLimits::_NoLimit;
                    }

                    if ((maximumDestagingWriteOutstanding != KtlLogManager::MemoryThrottleLimits::_NoLimit) &&
                        (maximumDestagingWriteOutstanding < KtlLogManager::MemoryThrottleLimits::_DefaultMaximumDestagingWriteOutstandingMin))
                    {
                        maximumDestagingWriteOutstanding = KtlLogManager::MemoryThrottleLimits::_DefaultMaximumDestagingWriteOutstandingMin;
                    }

                    std::uint32_t sharedLogThrottleLimit;
                    if (_Code >= KtlLogManager::ConfigureMemoryThrottleLimits3)
                    {
                        sharedLogThrottleLimit = limits->SharedLogThrottleLimit;
                    } else {
                        sharedLogThrottleLimit = KtlLogManager::MemoryThrottleLimits::_DefaultSharedLogThrottleLimit;
                    }

                    if ((sharedLogThrottleLimit == 0) || (sharedLogThrottleLimit > 100))
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this,
                                                 sharedLogThrottleLimit,
                                                 0);

                        DoComplete(Status);
                        return;
                    }

                    KDbgCheckpointWDataInformational(GetActivityId(), "SetMemoryThrottleLimits", ktl::status::success,
                        (std::uint64_t)limits->WriteBufferMemoryPoolMin,
                        (std::uint64_t)limits->WriteBufferMemoryPoolMax,
                        (std::uint64_t)limits->PeriodicFlushTimeInSec * 0x100000000 + limits->PeriodicTimerIntervalInSec,
                        (std::uint64_t)limits->WriteBufferMemoryPoolPerStream);

                    KDbgCheckpointWDataInformational(GetActivityId(), "SetMemoryThrottleLimits2", ktl::status::success,
                        (std::uint64_t)limits->AllocationTimeoutInMs,
                        (std::uint64_t)limits->PinnedMemoryLimit,
                        (std::uint64_t)maximumDestagingWriteOutstanding,
                        (std::uint64_t)sharedLogThrottleLimit);

                    //
                    // Remember the limits that are originally set
                    //
                    _OM->_MemoryThrottleLimits.WriteBufferMemoryPoolMax = limits->WriteBufferMemoryPoolMax;
                    _OM->_MemoryThrottleLimits.WriteBufferMemoryPoolMin = limits->WriteBufferMemoryPoolMin;
                    _OM->_MemoryThrottleLimits.WriteBufferMemoryPoolPerStream = limits->WriteBufferMemoryPoolPerStream;
                    _OM->_MemoryThrottleLimits.PinnedMemoryLimit = limits->PinnedMemoryLimit;
                    _OM->_MemoryThrottleLimits.PeriodicFlushTimeInSec = limits->PeriodicFlushTimeInSec;
                    _OM->_MemoryThrottleLimits.PeriodicTimerIntervalInSec = limits->PeriodicTimerIntervalInSec;
                    _OM->_MemoryThrottleLimits.AllocationTimeoutInMs = limits->AllocationTimeoutInMs;
                    _OM->_ThrottledAllocator->SetAllocationTimeoutInMs(limits->AllocationTimeoutInMs);
            
                    _OM->_MemoryThrottleLimits.MaximumDestagingWriteOutstanding = maximumDestagingWriteOutstanding;
                    _OM->_MemoryThrottleLimits.SharedLogThrottleLimit = sharedLogThrottleLimit;
                    
                    Status = ktl::status::success;
                    break;
                }

                case KtlLogManager::QueryMemoryThrottleUsage:
                {
                    KBuffer::SPtr outBuffer;
                    KtlLogManager::MemoryThrottleUsage* outStruct;

                    if (! _OutBuffer)
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this, _State, _InBuffer ? _InBuffer->QuerySize() : (std::uint64_t)-1);

                        DoComplete(Status);
                        return;
                    }

                    Status = KBuffer::Create(sizeof(KtlLogManager::MemoryThrottleUsage),
                                             outBuffer,
                                             GetThisAllocator());
                    if (! ktl::status::succeeded(Status))
                    {
                        KTraceFailedAsyncRequest(Status, this, _State, 0);

                        Complete(Status);
                        return;
                    }

                    outStruct = (KtlLogManager::MemoryThrottleUsage*)outBuffer->GetBuffer();
                    outStruct->ConfiguredLimits = _OM->GetMemoryThrottleLimits();
                    outStruct->TotalAllocationLimit = _OM->_ThrottledAllocator->GetTotalAllocationLimit();
                    outStruct->CurrentAllocations = _OM->_ThrottledAllocator->GetCurrentAllocations();
                    outStruct->IsUnderMemoryPressure = _OM->_ThrottledAllocator->IsUnderMemoryPressure();
                    outStruct->PinnedMemoryAllocations = _OM->GetPinnedIoBufferUsage();

                    *_OutBuffer = outBuffer;
                    Status = ktl::status::success;
                    break;
                }

#if DBG
                case KtlLogManager::QueryDebugUnitTestInformation:
                {
                    KBuffer::SPtr outBuffer;
                    KtlLogManager::DebugUnitTestInformation* outStruct;

                    if (! _OutBuffer)
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this, _State, _InBuffer ? _InBuffer->QuerySize() : (std::uint64_t)-1);

                        DoComplete(Status);
                        return;
                    }

                    Status = KBuffer::Create(sizeof(KtlLogManager::MemoryThrottleUsage),
                                             outBuffer,
                                             GetThisAllocator());
                    if (! ktl::status::succeeded(Status))
                    {
                        KTraceFailedAsyncRequest(Status, this, _State, 0);

                        Complete(Status);
                        return;
                    }

                    outStruct = (KtlLogManager::DebugUnitTestInformation*)outBuffer->GetBuffer();
                    outStruct->PinMemoryFailureCount = _OM->GetPinMemoryFailureCount();

                    *_OutBuffer = outBuffer;
                    Status = ktl::status::success;
                    break;
                }
#endif

                case KtlLogManager::ConfigureAcceleratedFlushLimits:
                {                                                                          
                    //
                    // Establish the new write throttle threshold
                    //
                    KtlLogManager::AcceleratedFlushLimits* settings;

                    if (! _InBuffer || (_InBuffer->QuerySize() < sizeof(KtlLogManager::AcceleratedFlushLimits)))
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this, _State, _InBuffer ? _InBuffer->QuerySize() : (std::uint64_t)-1);

                        DoComplete(Status);
                        return;
                    }

                    settings = (KtlLogManager::AcceleratedFlushLimits*)_InBuffer->GetBuffer();
                    
                    //
                    // Validate settings
                    //
                    if ((settings->AccelerateFlushActiveTimerInMs != KtlLogManager::AcceleratedFlushLimits::AccelerateFlushActiveTimerInMsNoAction) &&
                        ((settings->AccelerateFlushActiveTimerInMs < KtlLogManager::AcceleratedFlushLimits::AccelerateFlushActiveTimerInMsMin) ||
                         (settings->AccelerateFlushActiveTimerInMs > KtlLogManager::AcceleratedFlushLimits::AccelerateFlushActiveTimerInMsMax)))
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this,
                                                 settings->AccelerateFlushActiveTimerInMs,
                                                 0);

                        DoComplete(Status);
                        return;
                    }

                    if ((settings->AccelerateFlushPassiveTimerInMs < KtlLogManager::AcceleratedFlushLimits::AccelerateFlushPassiveTimerInMsMin) ||
                        (settings->AccelerateFlushPassiveTimerInMs > KtlLogManager::AcceleratedFlushLimits::AccelerateFlushPassiveTimerInMsMax))
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this,
                                                 settings->AccelerateFlushPassiveTimerInMs,
                                                 0);

                        DoComplete(Status);
                        return;
                    }

                    if ((settings->AccelerateFlushActivePercent < settings->AccelerateFlushPassivePercent) ||
                        (settings->AccelerateFlushActivePercent < KtlLogManager::AcceleratedFlushLimits::AccelerateFlushActivePercentMin) ||
                        (settings->AccelerateFlushActivePercent > KtlLogManager::AcceleratedFlushLimits::AccelerateFlushActivePercentMax) ||
                        (settings->AccelerateFlushPassivePercent < KtlLogManager::AcceleratedFlushLimits::AccelerateFlushPassivePercentMin) ||
                        (settings->AccelerateFlushPassivePercent > KtlLogManager::AcceleratedFlushLimits::AccelerateFlushPassivePercentMax))
                    {
                        Status = ktl::status::invalid_parameter;
                        KTraceFailedAsyncRequest(Status, this,
                                                 settings->AccelerateFlushActivePercent,
                                                 settings->AccelerateFlushPassivePercent);

                        DoComplete(Status);
                        return;
                    }

                    _OM->_AcceleratedFlushLimits = *settings;

                    Status = ktl::status::success;
                    break;
                }
                
                default:
                {
                    break;
                }
            }
            
            _State = Completed;
            DoComplete(Status);
            return;
        }
        
        default:
        {
            ktl::Invariant(false, "false");
        }
    }    
}
               
void
OverlayManager::AsyncConfigureContextOverlay::OnCancel(
    )
{   
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayManager::AsyncConfigureContextOverlay::OnStart(
    )
{
    ktl::StatusCode status = _OM->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }
    
    _State = Initial;
    
    FSMContinue(ktl::status::success);
}

void
OverlayManager::AsyncConfigureContextOverlay::StartConfigure(
    /* [in] */ std::uint32_t Code,
    /* [in][optional] */ KBuffer* const InBuffer,
    /* [out] */ std::uint32_t& Result,
    /* [out] */ KBuffer::SPtr& OutBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _State = Initial;
    
    _Code = Code;
    _InBuffer = InBuffer;
    _Result = &Result;
    _OutBuffer = &OutBuffer;
    *_OutBuffer = nullptr;

    Start(ParentAsyncContext, CallbackPtr);
}

void OverlayManager::AsyncConfigureContextOverlay::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{
    FSMContinue(Async.Status());
}
            
OverlayManager::AsyncConfigureContextOverlay::~AsyncConfigureContextOverlay(
    )
{
}

void
OverlayManager::AsyncConfigureContextOverlay::OnReuse(
    )
{
}

OverlayManager::AsyncConfigureContextOverlay::AsyncConfigureContextOverlay(
    /* [in] */ OverlayManager& OM
    ) : _OM(&OM)
{
}

ktl::StatusCode
OverlayManager::CreateAsyncConfigureContext(
    /* [out] */ AsyncConfigureContextOverlay::SPtr& Context
    )
{
    ktl::StatusCode status;
    OverlayManager::AsyncConfigureContextOverlay::SPtr context;

    status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    ktl::ScopeExit cleanup([&] { ReleaseRequestRef(); });
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncConfigureContextOverlay(*this);
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, this, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = std::move(context);
    
    return(ktl::status::success);
}

//
// Delete Log
//
void
OverlayManager::AsyncDeleteLogOverlay::QueueDeactivated(
    /* [in] */ ServiceWrapper&
    )
{
    DoComplete(_FinalStatus);
}

void
OverlayManager::AsyncDeleteLogOverlay::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _State = ktl::status::succeeded(Status) ? Completed : CompletedWithError;
    
    if (_OCReferenced)
    {
        bool freed = _OM->_ContainersTable.ReleaseOverlayContainer(*_OC);
        if (freed)
        {
            _State = Cleanup;
            _OCReferenced = false;
            _FinalStatus = Status;

            ServiceWrapper::DeactivateQueueCallback queueDeactivated(this,
                                                                   &OverlayManager::AsyncDeleteLogOverlay::QueueDeactivated);           
            _OC->DeactivateQueue(queueDeactivated);
            return;
        }
    }
    
    _OC = nullptr;
    _OCOperation = nullptr;
    _Path = nullptr;

    _OM->ReleaseRequestRef();
        
    Complete(Status);
}

void
OverlayManager::AsyncDeleteLogOverlay::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &OverlayManager::AsyncDeleteLogOverlay::OperationCompletion);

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
            bool addedToList;
                        
            //
            // First thing is to get the OverlayContainer
            //
            _State = DeleteLog;
            
            Status = _OM->_ContainersTable.CreateOrGetOverlayContainer(_DiskId,
                                                                       _LogId,
                                                                       _OC,
                                                                       addedToList);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            _OCReferenced = true;
            
            _OCOperation = new (GetThisAllocationTag(), GetThisAllocator())
                                             OverlayLogFreeService::OperationDelete(*_OC,
                                                                                    _DiskId,
                                                                                    _Path.RawPtr());
            
            if (! _OCOperation)
            {
                Status = ktl::status::insufficient_resources;
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
                DoComplete(Status);
                return;
            }

            Status = _OCOperation->Status();
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }

            ServiceWrapper::GlobalContext::SPtr globalContext;
            Status = ServiceWrapper::GlobalContext::Create(_LogId.Get(),
                                                           GetThisAllocator(),
                                                           GetThisAllocationTag(),
                                                           globalContext);
            
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                DoComplete(Status);
                return;
            }
            
            _OCOperation->SetGlobalContext(up_cast<KAsyncGlobalContext, ServiceWrapper::GlobalContext>(globalContext));         
            
            KDbgCheckpointWDataInformational(
                KAsyncGlobalContext::GetActivityId(up_cast<KAsyncGlobalContext, ServiceWrapper::GlobalContext>(globalContext)),
                "OverlayManager::AsyncDeleteLogOverlay StartDeleteOperation",
                Status,
                (std::uint64_t)this,
                (std::uint64_t)_OC.RawPtr(),
                (std::uint64_t)_OCOperation.RawPtr(),
                (std::uint64_t)_State);

            _OCOperation->StartDeleteOperation(this,
                                               completion);

            break;
        }

        case DeleteLog:
        {
            DoComplete(ktl::status::success);
            break;
        }

        default:
        {
            ktl::Invariant(false, "false");
        }
    }    
}
               
void
OverlayManager::AsyncDeleteLogOverlay::OnCancel(
    )
{   
    KTraceCancelCalled(this, false, false, 0);
}

void
OverlayManager::AsyncDeleteLogOverlay::OnStart(
    )
{
    ktl::StatusCode status = _OM->TryAcquireRequestRef();
    if (! ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }
    
    _State = Initial;
    
    FSMContinue(ktl::status::success);
}

void
OverlayManager::AsyncDeleteLogOverlay::StartDeleteLog(
    /* [in] */ const KGuid& DiskId,
    /* [in][optional] */ KString const * const Path,
    /* [in] */ const RvdLogId& LogId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _DiskId = DiskId;
    _Path = Path;
    _LogId = LogId;
    
    Start(ParentAsyncContext, CallbackPtr);
}

void OverlayManager::AsyncDeleteLogOverlay::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const,
    /* [in] */ KAsyncContextBase& Async
    )
{
    FSMContinue(Async.Status());
}
            
OverlayManager::AsyncDeleteLogOverlay::~AsyncDeleteLogOverlay(
    )
{
}

void
OverlayManager::AsyncDeleteLogOverlay::OnReuse(
    )
{
}

OverlayManager::AsyncDeleteLogOverlay::AsyncDeleteLogOverlay(
    /* [in] */ OverlayManager& OM
    ) : _OM(&OM)
{
}

ktl::StatusCode
OverlayManager::CreateAsyncDeleteLogContext(
    /* [out] */ AsyncDeleteLog::SPtr& Context
    )
{
    ktl::StatusCode status;
    OverlayManager::AsyncDeleteLogOverlay::SPtr context;

    status = TryAcquireRequestRef();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    ktl::ScopeExit cleanup([&] { ReleaseRequestRef(); });
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncDeleteLogOverlay(*this);
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, this, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

//
// Verification callbacks
//
ktl::StatusCode
OverlayManager::RegisterVerificationCallback(
    /* [in] */ const RvdLogStreamType&,
    /* [in] */ RvdLogManager::VerificationCallback
    )
{
    ktl::Invariant(false, "false");
    
    return(ktl::status::unsuccessful);
}

RvdLogManager::VerificationCallback
OverlayManager::UnRegisterVerificationCallback(
    /* [in] */ const RvdLogStreamType&
    )
{
    ktl::Invariant(false, "false");
    
    return(nullptr);
}

RvdLogManager::VerificationCallback
OverlayManager::QueryVerificationCallback(
    /* [in] */ const RvdLogStreamType&
    )
{    
    ktl::Invariant(false, "false");
    
    return(nullptr);
}

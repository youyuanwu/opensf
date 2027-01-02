// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;
#include <cstddef>

module opensf.ktl.logger.service;
import std;
import opensf.ktl.trace;

WrappedServiceBase::~WrappedServiceBase()
{
}

WrappedServiceBase::WrappedServiceBase()
{
}

ServiceWrapper::ServiceWrapper()
{
    ktl::Invariant(false, "false");
}

ServiceWrapper::ServiceWrapper(
    /* [in] */ CreateServiceFactory CreateUnderlyingService
    ) : _CreateUnderlyingService(CreateUnderlyingService),
        _ObjectState(Closed),
        _UnderlyingService(nullptr),
        _UsageCount(0),
        _WaitForDeactivate(nullptr),
        _DequeueItem(nullptr)
{
    ktl::StatusCode status;

    status = OperationQueue::Create(GetThisAllocationTag(),
                                    GetThisAllocator(),
                                    offsetof(Operation::QueueEntry, link),
                                    _OperationQueue);
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }
}

ServiceWrapper::~ServiceWrapper()
{
    //
    // Proper process is for the underlying service to be closed before
    // the wrapper is destructed
    //
    ktl::Invariant(_ObjectState == Closed, "_ObjectState == Closed");
    ktl::Invariant(! _UnderlyingService, "! _UnderlyingService");
    ktl::Invariant(_UsageCount == 0, "_UsageCount == 0");
}

ServiceWrapper::WaitForQueueToDeactiveContext::WaitForQueueToDeactiveContext(
    /* [in] */ ServiceWrapper& Service
    )
{
    _Service = &Service;
}

ServiceWrapper::WaitForQueueToDeactiveContext::~WaitForQueueToDeactiveContext()
{
}

void
ServiceWrapper::DroppedItemCallback(
    /* [in] */ OperationQueue& DeactivatingQueue,
    /* [in] */ Operation::QueueEntry& DroppedItem
    )
{
    static_cast<void>(DeactivatingQueue);

    ktl::StatusCode status = K_STATUS_SHUTDOWN_PENDING;
    KTraceFailedAsyncRequest(status, DroppedItem.owner, DroppedItem.owner->GetOperationType(), 0);
    DroppedItem.owner->Complete(status);
}

void
ServiceWrapper::WaitForQueueToDeactiveContext::DeactivateCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(Async);
    static_cast<void>(ParentAsync);
    
    // The callback can immediately activate a new generation of the queue.
    _Service->_DequeueItem.Reset();
    if (_DeactivateQueueCallback)
    {
        _DeactivateQueueCallback(*_Service);
    }
    
    _Service = nullptr;
    
    Complete(ktl::status::success);
}

void
ServiceWrapper::DeactivateQueue(
    /* [in][optional] */ DeactivateQueueCallback Callback
    )
{
    _WaitForDeactivate->_DeactivateQueueCallback = Callback;

    OperationQueue::DroppedItemCallback droppedItemCallback(this, &ServiceWrapper::DroppedItemCallback);

    _OperationQueue->Deactivate(droppedItemCallback);
}

ktl::StatusCode
ServiceWrapper::ActivateQueue(
    )
{
    ktl::StatusCode status;
    
    WaitForQueueToDeactiveContext::SPtr wait =
        new (GetThisAllocationTag(), GetThisAllocator()) WaitForQueueToDeactiveContext(*this);
    if (!wait)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
        return(status);
    }

    //
    // A new DequeueItem is required each time the queue is
    // activated since the KAsyncQueue keeps track of the version
    // of the DequeueItem and the Queue so that an older dequeue
    // won't work when the queue is deactivated and then
    // reactivated quickly.
    //
    ktl::Invariant(_DequeueItem == nullptr, "_DequeueItem == nullptr");
    status = _OperationQueue->CreateDequeueOperation(_DequeueItem);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    // The wait holds a reference back to this wrapper. Publish it only after allocation succeeds.
    _WaitForDeactivate = std::move(wait);
    KAsyncContextBase::CompletionCallback deactivateCompletion(_WaitForDeactivate.RawPtr(),
                                                     &ServiceWrapper::WaitForQueueToDeactiveContext::DeactivateCompletion);

    _WaitForDeactivate->Start(nullptr, nullptr);

    _OperationQueue->Reuse();
    status = _OperationQueue->Activate(_WaitForDeactivate.RawPtr(), deactivateCompletion);
    if (! ktl::status::succeeded(status))
    {
        _WaitForDeactivate = nullptr;
        return(status);
    }

    StartDequeueNextOperation();
    
    return(ktl::status::success);
}


void
ServiceWrapper::StartDequeueNextOperation(
    )
{
    KAsyncContextBase::CompletionCallback dequeueCompletion(this,
                                                             &ServiceWrapper::DequeueCompletion);
    _DequeueItem->Reuse();
    _DequeueItem->StartDequeue(_WaitForDeactivate.RawPtr(), dequeueCompletion);
}

void
ServiceWrapper::DequeueCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status;
    OperationQueue::DequeueOperation::SPtr dequeueItem;
    
    status = Async.Status();
    if (! ktl::status::succeeded(status))
    {
        ktl::Invariant(status == K_STATUS_SHUTDOWN_PENDING, "status == K_STATUS_SHUTDOWN_PENDING");

        return;
    }

    dequeueItem = static_cast<OperationQueue::DequeueOperation*>(&Async);
                 
    Operation& operation = *dequeueItem->GetDequeuedItem().owner;

    KDbgCheckpointWDataInformational(
        operation.GetActivityId(),
        "ServiceWrapper::DequeueCompletion",
        status,
        (std::uint64_t)_ObjectState,
        (std::uint64_t)this,
        (std::uint64_t)_UsageCount,
        (std::uint64_t)&operation);

    switch (operation.GetOperationType())
    {
        case Operation::Open:
        {
            OnOperationOpen(operation);
            break;
        }

        case Operation::Close:
        {
            OnOperationClose(operation);
            break;
        }

        case Operation::Shutdown:
        {
            OnOperationDeleteOrShutdown(operation);
            break;
        }

        case Operation::Delete:
        {               
            OnOperationDeleteOrShutdown(operation);
            break;
        }

        case Operation::Creation:
        {
            OnOperationCreate(operation);
            break;
        }

        case Operation::Recover:
        {
            OuterOperationRecover(operation);
            break;
        }

        default:
        {
            ktl::Invariant(false, "false");
            break;
        }
    }
}

void
ServiceWrapper::OpenCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncServiceBase& Async,
    /* [in] */ ktl::StatusCode Status
    )
{
    static_cast<void>(Async);

    ktl::Invariant(ParentAsync != nullptr, "ParentAsync != NULL");
    Operation* op = (Operation*)ParentAsync;    

    //
    // Since we are transitioning from closed to open, the usage count
    // must be 0
    //
    ktl::Invariant(_ObjectState == Opening, "_ObjectState == Opening");
    ktl::Invariant(_UsageCount == 0, "_UsageCount == 0");

    if (ktl::status::succeeded(Status))
    {
        //
        // Since the open succeeded we need to assign a usage count for
        // it.
        //
        _UsageCount++;
        _ObjectState = Opened;
    } else {
        KTraceFailedAsyncRequest(Status, nullptr, (std::uint64_t)this, (std::uint64_t)op);

        //
        // Opening the service failed so propagate this back to the
        // originator. This does not qualify as a usage count as the
        // object isn't opened
        //
        _UnderlyingService = nullptr;
        _ObjectState = Closed;
    }
    
    KDbgCheckpointWDataInformational(
        op->GetActivityId(),
        "ServiceWrapper::OperationOpenWorker Completion",
        Status,
        (std::uint64_t)_ObjectState,
        (std::uint64_t)this,
        (std::uint64_t)_UsageCount,
        (std::uint64_t)op);
    
    op->CompleteOpAndStartNext(Status);
}

ktl::StatusCode ServiceWrapper::OperationOpenWorker(
    /* [in] */ Operation& Op,
    /* [in] */ KAsyncServiceBase::OpenCompletionCallback OpenCompletion
    )
{
    ktl::StatusCode status;
    
    KDbgCheckpointWDataInformational(
        Op.GetActivityId(),
        "ServiceWrapper::OperationOpenWorker",
        ktl::status::success,
        (std::uint64_t)_ObjectState,
        (std::uint64_t)this,
        (std::uint64_t)_UsageCount,
        (std::uint64_t)&Op);

    if (_UsageCount == 0)
    {        
        //
        // Service is transitioning from closed to opened so there is
        // work to do to open the service before moving forward
        // 
        ktl::Invariant(_ObjectState == Closed, "_ObjectState == Closed");
        ktl::Invariant(! _UnderlyingService, "! _UnderlyingService");

        _ObjectState = Opening;
        
        status = _CreateUnderlyingService(_UnderlyingService, *this, Op, GetThisAllocator(), GetThisAllocationTag());
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)this, (std::uint64_t)&Op);

            //
            // Open failed, report it back
            //
            _ObjectState = Closed;
            return(status);
        }

        status = _UnderlyingService->StartServiceOpen(&Op,
                                                      OpenCompletion);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)this, (std::uint64_t)&Op);

            //
            // Open failed, report it back
            //
            _ObjectState = Closed;
            _UnderlyingService = nullptr;
        }
        
    } else {
        //
        // Service is running and in use, just bump ref count
        //
        ktl::Invariant(_ObjectState == Opened, "_ObjectState == Opened");
        
        _UsageCount++;
        
        status = ktl::status::success;
    }
    
    return(status);
}

void ServiceWrapper::OnOperationOpen(
    /* [in] */ Operation& Op
    )
{
    ktl::StatusCode status;
    KAsyncServiceBase::OpenCompletionCallback openCompletion(this,
                                &ServiceWrapper::OpenCompletion);
        
    status = OperationOpenWorker(Op, openCompletion);

    if (status != ktl::status::pending)
    {
        Op.CompleteOpAndStartNext(status);
    } 
}

void
ServiceWrapper::CloseCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncServiceBase& Async,
    /* [in] */ ktl::StatusCode Status
    )
{
    static_cast<void>(Async);

    ServiceWrapper::Operation* op = (ServiceWrapper::Operation*)ParentAsync;
    
    ktl::Invariant(ParentAsync != nullptr, "ParentAsync != NULL");

    //
    // Since we are transitioning from open to close, the usage count
    // must be 1
    //
    ktl::Invariant(_ObjectState == Closing, "_ObjectState == Closing");
    ktl::Invariant(_UsageCount == 1, "_UsageCount == 1");

    if (ktl::status::succeeded(Status))
    {
        //
        // Since the close succeeded we need to clean up
        //
        _UsageCount--;
        _ObjectState = Closed;
        _UnderlyingService = nullptr;
    } else {
        KTraceFailedAsyncRequest(Status, nullptr, (std::uint64_t)this, (std::uint64_t)op);

        //
        // Closing the service failed so propagate this back to the
        // originator. This does not qualify as a usage count as the
        // object isn't closed
        //
        _ObjectState = Opened;
    }
    
    KDbgCheckpointWDataInformational(
        op->GetActivityId(),
        "ServiceWrapper::CloseCompletion",
        Status,
        (std::uint64_t)_ObjectState,
        (std::uint64_t)this,
        (std::uint64_t)_UsageCount,
        (std::uint64_t)op);
    
    op->CompleteOpAndStartNext(Status);     
}

ktl::StatusCode ServiceWrapper::OpenToCloseTransitionWorker(
    /* [in] */ ktl::StatusCode Status,
    /* [in] */ Operation& Op,
    /* [in] */ KAsyncServiceBase::CloseCompletionCallback CloseCompletion
    )
{
    if (ktl::status::succeeded(Status))
    {
        Status = _UnderlyingService->StartServiceClose(&Op,
                                                       CloseCompletion);
    }
    
    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, nullptr, (std::uint64_t)this, (std::uint64_t)&Op);

        _ObjectState = Opened;
    }

    KDbgCheckpointWDataInformational(
        Op.GetActivityId(),
        "ServiceWrapper::OpenToCloseTransitionWorker",
        Status,
        (std::uint64_t)_ObjectState,
        (std::uint64_t)this,
        (std::uint64_t)_UsageCount,
        (std::uint64_t)&Op);
    
    return(Status);
}

ktl::StatusCode ServiceWrapper::OperationCloseWorker(
    /* [in] */ Operation& Op,
    /* [in] */ KAsyncServiceBase::CloseCompletionCallback CloseCompletion
    )
{
    ktl::StatusCode status;
    
    ktl::Invariant(_ObjectState == Opened, "_ObjectState == Opened");
    
    KDbgCheckpointWDataInformational(
        Op.GetActivityId(),
        "ServiceWrapper::OperationCloseWorker",
        ktl::status::success,
        (std::uint64_t)_ObjectState,
        (std::uint64_t)this,
        (std::uint64_t)_UsageCount,
        (std::uint64_t)&Op);

    if (_UsageCount > 1)
    {
        //
        // Just remove a ref and continue
        //
        _UsageCount--;
        status = ktl::status::success;
    } else {
        //
        // We are transitioning from open to closed
        //
        _ObjectState = Closing;
        status = OpenToCloseTransitionWorker(ktl::status::success, Op, CloseCompletion);
    }
    
    return(status);
}

void ServiceWrapper::OnOperationClose(
    /* [in] */ Operation& Op
    )
{
    ktl::StatusCode status;

    KDbgCheckpointWDataInformational(
        Op.GetActivityId(),
       "ServiceWrapper::OnOperationClose",
        ktl::status::success,
        (std::uint64_t)_ObjectState,
        (std::uint64_t)this,
        (std::uint64_t)_UsageCount,
        (std::uint64_t)&Op);
    
    if (Op._ClosingService != _UnderlyingService.RawPtr())
    {
        //
        // This is the case where a user is closing an older instance
        // of our service. Return back an error as it should affect the
        // current instance.
        //
        status = ktl::status::object_no_longer_exists;
        KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)this, (std::uint64_t)&Op);
        Op.CompleteOpAndStartNext(status);
        return;
    }

    KAsyncServiceBase::CloseCompletionCallback closeCompletion(this,
                                                               &ServiceWrapper::CloseCompletion);
    
    status = OperationCloseWorker(Op, closeCompletion);
    
    KDbgCheckpointWDataInformational(
        Op.GetActivityId(),
        "ServiceWrapper::OperationCloseWorker Done",
        status,
        (std::uint64_t)_ObjectState,
        (std::uint64_t)this,
        (std::uint64_t)_UsageCount,
        (std::uint64_t)&Op);
    
    if (status != ktl::status::pending)
    {
        Op.CompleteOpAndStartNext(status);
    } 
}

void
ServiceWrapper::ForceCloseCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncServiceBase& Async,
    /* [in] */ ktl::StatusCode Status
    )
{
    static_cast<void>(Async);
    
    ktl::Invariant(ParentAsync != nullptr, "ParentAsync != NULL");

    ServiceWrapper::Operation& op = *(static_cast<ServiceWrapper::Operation*>(ParentAsync));
    
    KDbgCheckpointWDataInformational(
        op.GetActivityId(),
        "ServiceWrapper::ForceCloseCompletion",
        Status,
        (std::uint64_t)_ObjectState,
        (std::uint64_t)this,
        (std::uint64_t)_UsageCount,
        (std::uint64_t)&op);
        
    if (ktl::status::succeeded(Status))
    {
        //
        // Since the close succeeded we need to clean up
        //
        _UsageCount = 0;
        _ObjectState = Closed;
        _UnderlyingService = nullptr;
    } else {
        KTraceFailedAsyncRequest(Status, nullptr, (std::uint64_t)this, (std::uint64_t)&op);

        //
        // Closing the service failed so propagate this back to the
        // originator. This does not qualify as a usage count as the
        // object isn't closed
        //
        _ObjectState = Opened;
        op.CompleteOpAndStartNext(Status);
        return;
    }

    if (op.GetOperationType() == Operation::Delete)
    {
        //
        // Now pass on the operation to do the actual delete
        //
        OnOperationDelete(op);
    } else {
        //
        // Otherwise we are just shutting down
        //
        ktl::Invariant(op.GetOperationType() == Operation::Shutdown, "op.GetOperationType() == Operation::Shutdown");
        op.CompleteOpAndStartNext(ktl::status::success);
    }
}

void ServiceWrapper::OnOperationDeleteOrShutdown(
    /* [in] */ Operation& Op
    )
{
    ktl::StatusCode status;

    KDbgCheckpointWDataInformational(
        Op.GetActivityId(),
        "ServiceWrapper::OnOperationDeleteOrShutdown",
        ktl::status::success,
        (std::uint64_t)_ObjectState,
        (std::uint64_t)this,
        (std::uint64_t)_UsageCount,
        (std::uint64_t)&Op);

    if (_UnderlyingService)
    {
        //
        // If the service is running then force it to shutdown
        //

        _ObjectState = Closing;
        KAsyncServiceBase::CloseCompletionCallback forceCloseCompletion(this,
                                                                   &ServiceWrapper::ForceCloseCompletion);
        
        status = OpenToCloseTransitionWorker(ktl::status::success, Op, forceCloseCompletion);

        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)this, (std::uint64_t)&Op);

            //
            // Close failed, report it back
            //
            Op.CompleteOpAndStartNext(status);
        }
    } else {
        if (Op.GetOperationType() == Operation::Delete)
        {
            //
            // Move on to second phase of delete
            //
            OnOperationDelete(Op);
        } else {
            //
            // Otherwise we are just shutting down
            //
            ktl::Invariant(Op.GetOperationType() == Operation::Shutdown, "Op.GetOperationType() == Operation::Shutdown");
        }
    }
}

void ServiceWrapper::OnOperationCreate(
    /* [in] */ Operation& Op
    )
{
    //
    // Expect this to be overridden
    //
    Op.CompleteOpAndStartNext(ktl::status::success);
}

void ServiceWrapper::OnOperationDelete(
    /* [in] */ Operation& Op
    )
{
    //
    // Expect this to be overridden
    //
    Op.CompleteOpAndStartNext(ktl::status::success);
}

void
ServiceWrapper::RecoveryOpenCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncServiceBase& Async,
    /* [in] */ ktl::StatusCode Status
    )
{
    static_cast<void>(Async);

    ktl::Invariant(ParentAsync != nullptr, "ParentAsync != NULL");
    Operation* op = (Operation*)ParentAsync;

    KDbgCheckpointWDataInformational(
        op->GetActivityId(),
        "ServiceWrapper::RecoveryOpenCompletion",
        Status,
        (std::uint64_t)_ObjectState,
        (std::uint64_t)this,
        (std::uint64_t)_UsageCount,
        (std::uint64_t)op);

    if (ktl::status::succeeded(Status))
    {
        _UsageCount++;
        _ObjectState = Opened;
        
        KAsyncServiceBase::CloseCompletionCallback closeCompletion(this,
                                                                   &ServiceWrapper::CloseCompletion);

        Status = OperationCloseWorker(*op, closeCompletion);

        if (Status == ktl::status::pending)
        {
            return;
        } 
    } else {
        KTraceFailedAsyncRequest(Status, nullptr, (std::uint64_t)this, (std::uint64_t)op);

        _ObjectState = Closed;
        _UnderlyingService = nullptr;
    }
    
    op->CompleteOpAndStartNext(Status);
}

void ServiceWrapper::OuterOperationRecover(
    /* [in] */ Operation& Op
    )
{
    ktl::StatusCode status;
    KAsyncServiceBase::OpenCompletionCallback openCompletion(this,
                                &ServiceWrapper::RecoveryOpenCompletion);
    
    status = OperationOpenWorker(Op, openCompletion);
    if (status == ktl::status::pending)
    {
        return;
    } else if (ktl::status::succeeded(status)) {
        KAsyncServiceBase::CloseCompletionCallback closeCompletion(this,
                                                                   &ServiceWrapper::CloseCompletion);

        status = OperationCloseWorker(Op, closeCompletion);

        if (status == ktl::status::pending)
        {
            return;
        } 
    }
        
    Op.CompleteOpAndStartNext(status);
}

//
// Operation sub-op
//
ServiceWrapper::GlobalContext::GlobalContext(
    /* [in] */ KActivityId ActivityId
    ) :
    KAsyncGlobalContext(ActivityId)
{
}

ServiceWrapper::GlobalContext::GlobalContext()
{
}

ServiceWrapper::GlobalContext::~GlobalContext()
{
}

ktl::StatusCode ServiceWrapper::GlobalContext::Create(
    /* [in] */ KGuid Id,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [out] */ ServiceWrapper::GlobalContext::SPtr& GlobalContext
    )
{
    KActivityId activityId = (KActivityId)Id.Data1;
    ServiceWrapper::GlobalContext::SPtr globalContext;

    globalContext = new (AllocationTag, Allocator) ServiceWrapper::GlobalContext(activityId);
    if (!globalContext)
    {
        KTraceOutOfMemory(activityId, ktl::status::insufficient_resources, nullptr, 0, 0);
        return(ktl::status::insufficient_resources);
    }

    if (!ktl::status::succeeded(globalContext->Status()))
    {
        return(globalContext->Status());
    }

    GlobalContext = std::move(globalContext);
    return(ktl::status::success);
}


ServiceWrapper::Operation::~Operation()
{
}

ServiceWrapper::Operation::Operation(
    /* [in] */ ServiceWrapper& Service
    ) : _Service(&Service)
{
}

ktl::StatusCode ServiceWrapper::Operation::Create(
    /* [out] */ Operation::SPtr& Context,
    /* [in] */ ServiceWrapper& Service,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
)
{
    ktl::StatusCode status;
    Operation::SPtr context;

    context = new (AllocationTag, Allocator) Operation(Service);
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory(0, ktl::status::insufficient_resources, 0, 0, 0);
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

void
ServiceWrapper::Operation::OnStart()
{
}

void
ServiceWrapper::Operation::StartAndQueueOperation(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    ktl::StatusCode status;

    KDbgCheckpointWDataInformational(
        GetActivityId(),
        "ServiceWrapper::Operation::StartAndQueueOperation",
        ktl::status::success,
        (std::uint64_t)this,
        (std::uint64_t)_Service.RawPtr(),
        (std::uint64_t)_ClosingService,
        _Type);
    
    Start(ParentAsyncContext, CallbackPtr);
    status = _Service->_OperationQueue->Enqueue(_QueueEntry);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, (std::uint64_t)ParentAsyncContext, 0);
        Complete(status);
    }
}
   
void
ServiceWrapper::Operation::StartOpenOperation(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _Type = Open;
    StartAndQueueOperation(ParentAsyncContext, CallbackPtr);
}

void
ServiceWrapper::Operation::StartCloseOperation(
    /* [in] */ void* ClosingService,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _Type = Close;
    _ClosingService = ClosingService;
    StartAndQueueOperation(ParentAsyncContext, CallbackPtr);
}

void
ServiceWrapper::Operation::StartCreateOperation(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _Type = Creation;
    StartAndQueueOperation(ParentAsyncContext, CallbackPtr);
}

void
ServiceWrapper::Operation::StartShutdownOperation(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _Type = Shutdown;
    StartAndQueueOperation(ParentAsyncContext, CallbackPtr);
}

void
ServiceWrapper::Operation::StartRecoverOperation(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _Type = Recover;
    StartAndQueueOperation(ParentAsyncContext, CallbackPtr);
}

void
ServiceWrapper::Operation::StartDeleteOperation(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _Type = Delete;
    StartAndQueueOperation(ParentAsyncContext, CallbackPtr);
}

void
ServiceWrapper::Operation::CompleteOpAndStartNext(
    /* [in] */ ktl::StatusCode Status
    )
{
    KDbgCheckpointWDataInformational(
        GetActivityId(),
        "ServiceWrapper::Operation::CompleteOpAndStartNext",
        Status,
        (std::uint64_t)this,
        (std::uint64_t)_Service.RawPtr(),
        (std::uint64_t)_ClosingService,
        _Type);

    auto service = _Service;
    Complete(Status);
    service->StartDequeueNextOperation();
}

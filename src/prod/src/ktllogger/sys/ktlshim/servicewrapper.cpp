// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#ifdef UNIFY
#define UPASSTHROUGH 1
#endif

#include <ktl.h>
#include <ktrace.h>

#include "servicewrapper.h"

import std;

const std::uint32_t ServiceWrapper::Operation::ListEntryOffset = FIELD_OFFSET(Operation, _ListEntry);

WrappedServiceBase::~WrappedServiceBase()
{
}

WrappedServiceBase::WrappedServiceBase()
{
}

ServiceWrapper::ServiceWrapper()
{
    KInvariant(false);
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

    status = KAsyncQueue<Operation>::Create(GetThisAllocationTag(),
                                            GetThisAllocator(),
                                            Operation::ListEntryOffset,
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
    KInvariant(_ObjectState == Closed);
    KInvariant(! _UnderlyingService);
    KInvariant(_UsageCount == 0);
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
    /* [in] */ KAsyncQueue<Operation>& DeactivatingQueue,
    /* [in] */ Operation& DroppedItem
    )
{
    static_cast<void>(DeactivatingQueue);

    ktl::StatusCode status = K_STATUS_SHUTDOWN_PENDING;
    KTraceFailedAsyncRequest(status, &DroppedItem, DroppedItem.GetOperationType(), 0);
    DroppedItem.Complete(status);
}

void
ServiceWrapper::WaitForQueueToDeactiveContext::DeactivateCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(Async);
    static_cast<void>(ParentAsync);
    
    if (_DeactivateQueueCallback)
    {
        _DeactivateQueueCallback(*_Service);
    }
    
    _Service->_DequeueItem = nullptr;
    
    _Service = nullptr;
    
    Complete(STATUS_SUCCESS);
}

void
ServiceWrapper::DeactivateQueue(
    /* [in][optional] */ DeactivateQueueCallback Callback
    )
{
    _WaitForDeactivate->_DeactivateQueueCallback = Callback;

    KAsyncQueue<Operation>::DroppedItemCallback droppedItemCallback(this, &ServiceWrapper::DroppedItemCallback);

    _OperationQueue->Deactivate(droppedItemCallback);
}

ktl::StatusCode
ServiceWrapper::ActivateQueue(
    )
{
    ktl::StatusCode status;
    
    _WaitForDeactivate = nullptr;
    _WaitForDeactivate = _new(GetThisAllocationTag(), GetThisAllocator()) WaitForQueueToDeactiveContext(*this);
    if (! _WaitForDeactivate)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, STATUS_INSUFFICIENT_RESOURCES, 0, 0, 0);
        return(status);
    }

    //
    // A new DequeueItem is required each time the queue is
    // activated since the KAsyncQueue keeps track of the version
    // of the DequeueItem and the Queue so that an older dequeue
    // won't work when the queue is deactivated and then
    // reactivated quickly.
    //
    KInvariant(_DequeueItem == nullptr);
    status = _OperationQueue->CreateDequeueOperation(_DequeueItem);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    KAsyncContextBase::CompletionCallback deactivateCompletion(_WaitForDeactivate.RawPtr(),
                                                     &ServiceWrapper::WaitForQueueToDeactiveContext::DeactivateCompletion);

    _WaitForDeactivate->Start(NULL, nullptr);

    _OperationQueue->Reuse();
    status = _OperationQueue->Activate(_WaitForDeactivate.RawPtr(), deactivateCompletion);
    if (! ktl::status::succeeded(status))
    {
        _WaitForDeactivate = nullptr;
        return(status);
    }

    StartDequeueNextOperation();
    
    return(STATUS_SUCCESS);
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
    KAsyncQueue<Operation>::DequeueOperation::SPtr dequeueItem;
    
    status = Async.Status();
    if (! ktl::status::succeeded(status))
    {
        KInvariant(status == K_STATUS_SHUTDOWN_PENDING);

        return;
    }

    dequeueItem = static_cast<KAsyncQueue<Operation>::DequeueOperation*>(&Async);
                 
    Operation& operation = dequeueItem->GetDequeuedItem();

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
            KInvariant(false);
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

    KInvariant(ParentAsync != NULL);
    Operation* op = (Operation*)ParentAsync;    

    //
    // Since we are transitioning from closed to open, the usage count
    // must be 0
    //
    KInvariant(_ObjectState == Opening);
    KInvariant(_UsageCount == 0);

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
        STATUS_SUCCESS,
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
        KInvariant(_ObjectState == Closed);
        KInvariant(! _UnderlyingService);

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
        KInvariant(_ObjectState == Opened);
        
        _UsageCount++;
        
        status = STATUS_SUCCESS;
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

    if (status != STATUS_PENDING)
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
    
    KInvariant(ParentAsync != NULL);

    //
    // Since we are transitioning from open to close, the usage count
    // must be 1
    //
    KInvariant(_ObjectState == Closing);
    KInvariant(_UsageCount == 1);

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
    
    KInvariant(_ObjectState == Opened);
    
    KDbgCheckpointWDataInformational(
        Op.GetActivityId(),
        "ServiceWrapper::OperationCloseWorker",
        STATUS_SUCCESS,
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
        status = STATUS_SUCCESS;
    } else {
        //
        // We are transitioning from open to closed
        //
        _ObjectState = Closing;
        status = OpenToCloseTransitionWorker(STATUS_SUCCESS, Op, CloseCompletion);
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
        STATUS_SUCCESS,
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
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, NULL, (std::uint64_t)this, (std::uint64_t)&Op);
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
    
    if (status != STATUS_PENDING)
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
    
    KInvariant(ParentAsync != NULL);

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
        KTraceFailedAsyncRequest(Status, NULL, (std::uint64_t)this, (std::uint64_t)&op);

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
        KInvariant(op.GetOperationType() == Operation::Shutdown);
        op.CompleteOpAndStartNext(STATUS_SUCCESS);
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
        STATUS_SUCCESS,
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
        
        status = OpenToCloseTransitionWorker(STATUS_SUCCESS, Op, forceCloseCompletion);

        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, NULL, (std::uint64_t)this, (std::uint64_t)&Op);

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
            KInvariant(Op.GetOperationType() == Operation::Shutdown);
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
    Op.CompleteOpAndStartNext(STATUS_SUCCESS);
}

void ServiceWrapper::OnOperationDelete(
    /* [in] */ Operation& Op
    )
{
    //
    // Expect this to be overridden
    //
    Op.CompleteOpAndStartNext(STATUS_SUCCESS);
}

void
ServiceWrapper::RecoveryOpenCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncServiceBase& Async,
    /* [in] */ ktl::StatusCode Status
    )
{
    static_cast<void>(Async);

    KInvariant(ParentAsync != NULL);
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

        if (Status == STATUS_PENDING)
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
    if (status == STATUS_PENDING)
    {
        return;
    } else if (ktl::status::succeeded(status)) {
        KAsyncServiceBase::CloseCompletionCallback closeCompletion(this,
                                                                   &ServiceWrapper::CloseCompletion);

        status = OperationCloseWorker(Op, closeCompletion);

        if (status == STATUS_PENDING)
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

    globalContext = _new(AllocationTag, Allocator) ServiceWrapper::GlobalContext(activityId);
    if (!globalContext)
    {
        KTraceOutOfMemory(activityId, STATUS_INSUFFICIENT_RESOURCES, NULL, 0, 0);
        return(STATUS_INSUFFICIENT_RESOURCES);
    }

    if (!ktl::status::succeeded(globalContext->Status()))
    {
        return(globalContext->Status());
    }

    GlobalContext = std::move(globalContext);
    return(STATUS_SUCCESS);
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

    context = _new(AllocationTag, Allocator) Operation(Service);
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory(0, STATUS_INSUFFICIENT_RESOURCES, 0, 0, 0);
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
        STATUS_SUCCESS,
        (std::uint64_t)this,
        (std::uint64_t)_Service.RawPtr(),
        (std::uint64_t)_ClosingService,
        _Type);
    
    Start(ParentAsyncContext, CallbackPtr);
    status = _Service->_OperationQueue->Enqueue(*this);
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

    Complete(Status);
    _Service->StartDequeueNextOperation();
}

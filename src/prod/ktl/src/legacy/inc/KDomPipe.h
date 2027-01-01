/*++

    (c) 2012 by Microsoft Corp. All Rights Reserved.

    KDomPipe.h

    Description:
      KTL in-memory Document Object Model framework definitions - XML info set based

    History:
      richhas          12-Jan-2012         Initial version.

--*/

#pragma once
#include <ktl.h>

//*** KDOM Pipe facility
//
//  To support the abstracted transfer of KIDomNode instances between anonymous components
//  within a KtlSystem, the KDomPipe facility is provided.
//
//  KIDomNode instances are written into a KDomPipe via StartWrite(). The completion delegate
//  supplied to StartWrite() will be invoked once the pipe starts the delivery process to the
//  KDomPipe consumer implemented via KDomPipe::DequeueOperation instances; using the KAsyncQueue
//  base class' DequeueOperation's StartDequeue() method. Once the completion function supplied
//  to StartDequeue() is invoked, KDomPipe::DequeueOperation's GetDom() method may be used to extract
//  the dom reference related to that completion. Beyond these minor differences, all other KAsyncQueue
//  behaviors apply. See KAsyncQueue.h
//

class KDomPipe;

//** Private class for transport of DOMs thru a KDomPipe - is completed once
//   Dom is scheduled for dequeue KDomPipe::DequeueOperation completion
//   on the consumer side of a KDomPipe.
//
class KDomPipeQueuedWriteOp : public KAsyncContextBase
{
    K_FORCE_SHARED(KDomPipeQueuedWriteOp);

private:
    friend class KDomPipe;              // NOTE: Class is meant to be completly private to KDomPipe
    using KAsyncContextBase::Start;
    using KAsyncContextBase::Complete;

    void OnStart();

private:
    KListEntry              _QueueEntry;
    KIDomNode::SPtr         _Dom;
};

//** KDomPipe class
class KDomPipe : public KAsyncQueue<KDomPipeQueuedWriteOp, 1>
{
    K_FORCE_SHARED_WITH_INHERITANCE(KDomPipe);

private:
    // Hide some of KAsyncQueue's public interface
    using KAsyncQueue::Create;
    using KAsyncQueue::Enqueue;
    using KAsyncQueue::CancelEnqueue;
    using KAsyncQueue::CreateDequeueOperation;

public:
    //* Factory for creation of KDomPipe uService instances.
    //
    //  Parameters:
    //      Result                          - SPtr that points to an allocated KDomPipe<IType> instance
    //      AllocationTag, Allocator        - Standard memory allocation component and tag
    //
    //  Returns:
    //      STATUS_SUCCESS                  - Context points to an allocated KDomPipe instance
    //      STATUS_INSUFFICIENT_RESOURCES   - Out of memory
    //
    //  NOTE: See KAsyncQueue::Activate() and Deactivate() to control the life cycle of a KDomPipe
    //
    static ktl::StatusCode
    Create(/* [out] */ KDomPipe::SPtr& Result, /* [in] */ KAllocator& Allocator, /* [in] */ std::uint32_t AllocationTag);

    //* Start the write of a KIDomNode into a KDomPipe
    //
    //  Parameters:
    //      Dom                             - SPtr of the Dom to be queued thru the pipe
    //      ParentAsyncContext, CallbackPtr - Standard KAsync arrangment
    //
    //  Returns:
    //      STATUS_SUCCESS:                 - Dom is queued into the pipe
    //      STATUS_INSUFFICIENT_RESOURCES   - Out of memory
    //
    //  Completion status:
    //      STATUS_SUCCESS:                 - Dom was/is being consumed
    //      K_STATUS_SHUTDOWN_PENDING       - Write did not occur - the pipe has been deactivated
    //
    ktl::StatusCode
    StartWrite(
        /* [in] */ KIDomNode& Dom,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ CompletionCallback CallbackPtr);

    //* KDomPipe specific dequeue operations
    class DequeueOperation : public KAsyncQueue::DequeueOperation
    {
        K_FORCE_SHARED(DequeueOperation);

    private:
        // Hide some of the KAsyncQueue::DequeueOperation public API
        using KAsyncQueue::DequeueOperation::GetDequeuedItem;

    public:
        //* See KAsyncQueue::StartDequeue() to understand the dequeue cycle - including the completion
        //  status'
        //
        //  NOTE: At the time the completion callback provided to StartDequeue() is invoked, the related
        //        StartWrite operation has been scheduled for completion.

        __inline KIDomNode::SPtr
        GetDom()
        {
            return _Dom;
        }

    private:
        friend class KDomPipe;
        DequeueOperation(KDomPipe& Owner, std::uint32_t const OwnerVersion);

        void    /* override */
        CompleteDequeue(KDomPipeQueuedWriteOp& ItemDequeued);

        void
        OnReuse();

    private:
        KIDomNode::SPtr             _Dom;
    };

    //* DequeueOperation Factory
    //
    //  Parameters:
    //      Result                          - SPtr that points to the allocated DequeueOperation instance
    //
    //  Returns:
    //      STATUS_SUCCESS                  - Context points to an allocated DequeueOperation instance
    //      STATUS_INSUFFICIENT_RESOURCES   - Out of memory
    //
    //  NOTE: Instances of DequeueOperation created by this factory are bound to the producing KDomPipe
    //        instance AND the specific Activation-version of that KDomPipe and may only be used with
    //        that binding.
    //
    ktl::StatusCode
    CreateDequeueOperation(/* [out] */ KDomPipe::DequeueOperation::SPtr& Result);
};

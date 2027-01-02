/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    opensf.ktl.queues

    Description:
      Kernel Template Library (KTL): Async Queue Support Definitions

    History:
      richhas          16-Feb-2011         Initial version.

--*/

export module opensf.ktl.queues;
import std;
export import opensf.ktl.coroutines;

export template<class IType, typename OType>
class KAsyncOrderedGate;

//** KAsyncQueue class
//
// Description:
//      This template is used to generate a strongly typed queue class for items of type IType. It is a Service
//      in its own right and as such follows the Activate()/Deactivate() pattern. The is an optional template
//      parameter (NPriorities) that can be used to specify the number of priorities supported by Enqueue().
//
//      Any items that have been queued before Deactivate() is called will be processed normally (drained)
//      by default. However optional behavior is provided during deactivation where any queued items at that
//      time are dropped but passed thru a KDelegate provided to Deactivate().
//
//      Enqueuing IType instances is accomplished in sync fashion via Enqueue(). Dequeuing is accomplished
//      in an async fashion using instances of DequeueOperation (a KAsyncContext) and its StartDequeue() method.
//
//      Any number of consumers (DequeueOperation instances) can be started. They Complete when either there
//      is a corresponding IType instance enqueued, the hosting KAsyncQueue is being deactivated, or a given
//      DequeueOperation instance itself is Cancel()'d. These conditions are indicated with a corresponding
//      DequeueOperation completion Status() of STATUS_SUCCESS, K_STATUS_SHUTDOWN_PENDING, or STATUS_CANCELLED.
//      Once the in a Deactivating state, any items that have been queued before Deactivate() is called will be
//      processed normally (drained) or dropped and any pending DequeueOperations will Complete with a Status() of
//      K_STATUS_SHUTDOWN_PENDING.
//
//      KAsyncQueue and DequeueOperation instances may both be Reuse()'d. A KAsyncQueue instance may be Reuse()'d
//      only after Deactivation on that instance has finished - each Activate/Deactivation cycle causes a new
//      version of that KAsyncQueue to be established. A DequeueOperation instance may only be reused within the
//      same KAsyncQueue version that it was created under.
//
export template<class IType, std::uint32_t NPriorities = 1>
class KAsyncQueue : public KAsyncContextBase
{
    static_assert(NPriorities > 0);
    friend class KShared<KAsyncQueue>;
    friend void ::_delete<KAsyncQueue>(KAsyncQueue*);

protected:
    KAsyncQueue() = delete;
    KAsyncQueue(KAsyncQueue const&) = delete;
    KAsyncQueue& operator=(KAsyncQueue const&) = delete;
    ~KAsyncQueue() override;

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<KAsyncQueue>;
    using CSPtr = KSharedPtr<KAsyncQueue const>;

    //* Factory for creation of KAsyncQueue Service instances.
    //
    //  Parameters:
    //      AllocationTag, Allocator        - Standard memory allocation component and tag
    //      ITypeLinkOffset                 - offsetof(IType, Links) - where Links is a KListEntry
    //                                        data member in IType to be used for queuing instances
    //      Context                         - SPtr that points to an allocated KAsyncQueue<IType> instance
    //
    //  Returns:
    //      STATUS_SUCCESS                  - Context points to an allocated KAsyncQueue<IType> instance
    //      STATUS_INSUFFICIENT_RESOURCES   - Out of memory
    //
    static ktl::StatusCode
    Create(
        /* [in] */ std::uint32_t AllocationTag,
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t const ITypeLinkOffset,
        /* [out] */ SPtr& Context);


    //* Delegate for processing dropped IType instances during deactivation
    //
    typedef KDelegate<void(
        KAsyncQueue<IType, NPriorities>&     DeactivatingQueue,
        IType&                  DroppedItem
    )> DroppedItemCallback;


    //* Activate an instance of a KAsyncQueue<> Service.
    //
    // KAsyncQueue Service instances that are useful are an KAsyncContext in the operational state.
    // This means that the supplied callback (Callback) will be invoked once Deactivate() is called
    // and the instance has finished its shutdown process - meaning any queued item have been dispatched
    // for processing by a DequeueOperation instance - meaning the completion process started on the
    // corresponding DequeueOperation. NOTE: This means that the final successful DequeueOperation completion
    // can race with the completion of the owning KAsyncQueue triggered by Deactivate().
    //
    // Returns: STATUS_PENDING - Service successful started. Once this status is returned, that
    //                           instance will accept other operations until Deactive() is called.
    //
    ktl::StatusCode
    Activate(
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback Callback);


    //* Trigger shutdown on an active KAsyncQueue<> Service instance.
    //
    // Once called, a Deactivated (or deactivating) KAsyncQueue will reject any further operations with
    // a Status or result of K_STATUS_SHUTDOWN_PENDING. Any existing queued items will be drained via
    // DequeueOperation completions unless an optional DroppedItemCallback is provided. If such a callback
    // is provided, that callback will be called for any and all IType items that are still queued at that
    // time BEFORE completion occurs on the KAsyncQueue.
    //
    // Parameters:
    //      Callback - optional callback that is invoked for each dropped IType item.
    //
    void
    Deactivate(/* [in][optional] */ DroppedItemCallback Callback = nullptr);


    //* Enqueue an IType instance for async processing
    //
    //  Parameters:
    //      Priority                    - Indicates the priority of the enqueued IType. Valid values
    //                                    are 0-(NPriorities - 1); with 0 being the highest in that
    //                                    items at priority 0 will be dequeued before any items at
    //                                    lower level priorities.
    //
    // Returns:
    //      STATUS_SUCCESS              - Item is queued
    //      K_STATUS_SHUTDOWN_PENDING   - Queue is in the process of shutting down
    //
    ktl::StatusCode
    Enqueue(IType& ItemToQueue, std::uint32_t Priority = (NPriorities - 1));

    //* Attempt to cancel a previously enqueued IType instance
    //
    //  Parameters:
    //      ItemToCancel - Reference to the IType to attempt to cancel
    //
    //  Returns:
    //      TRUE        - ItemToCancel was removed from the queue before it was dispatched
    //      FALSE       - ItemToCancel was (or will) be processed - the CancelEnqueue() call
    //                    lost the race with the queue's dequeuing facility OR the KAsyncQueue
    //                    instance is in the process of being shutdown.
    //
    bool
    CancelEnqueue(IType& ItemToCancel);

    //* Drop any enqueued items; calling a caller provided callback for each item dropped
    //
    //	Can be used with Deactivate() to force drop any unconsumed items allowing the two
    //  forms of Deactivate() to be differienated
    //
    //
    // Parameters:
    //      Callback - callback that is invoked for each dropped IType item.
    //
    //  Returns:
    //      STATUS_SUCCESS                  - All items dropped
    //      STATUS_INSUFFICIENT_RESOURCES   - Out of memory
    //
    ktl::StatusCode
    CancelAllEnqueued(/* [in][optional] */ DroppedItemCallback Callback);

    //* Pauses dequeue operations.
    //
    //  Dequeue operations waiting in the queue are not processed while dequeue is in paused state.
    //  Dequeue operations that are posted while dequeue is paused are added to the waiting list.
    //
    void
    PauseDequeue();

    //* Resumes dequeue operations.
    //
    //  Dequeue operations from the waiting list are processed until there are no more items in
    //  the queue or until there are no more waiting dequeue operations.
    //
    void
    ResumeDequeue();

    //* Async dequeue operation
    class DequeueOperation : public KAsyncContextBase
    {
        friend class KShared<DequeueOperation>;
        friend void ::_delete<DequeueOperation>(DequeueOperation*);
        template<class, typename> friend class KAsyncOrderedGate;

    protected:
        DequeueOperation() = delete;
        DequeueOperation(DequeueOperation const&) = delete;
        DequeueOperation& operator=(DequeueOperation const&) = delete;
        ~DequeueOperation() override;

    public:
        static constexpr bool KIsSharedClassImp = true;
        using SPtr = KSharedPtr<DequeueOperation>;
        using CSPtr = KSharedPtr<DequeueOperation const>;

        // Post a Async Dequeue Operation
        //
        // Parameters:  Std KAsyncContext arrangement
        //
        // When the completion callback is called the Status() of the completing
        // DequeueOperation instance will indicate if GetDequeuedItem() will return a reference
        // to an instance of IType for processing - STATUS_SUCCESS. If Status() returns
        // K_STATUS_SHUTDOWN_PENDING, the KAsyncQueue is being deactivated. If STATUS_CANCELLED
        // is return from Status(), Cancel() was called.
        //
        void
        StartDequeue(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

        ktl::Awaitable<ktl::StatusCode> StartDequeueAsync(
            /* [in][optional] */ KAsyncContextBase* const Parent) noexcept
        {
            ktl::kasync::StartAwaiter::SPtr awaiter;

            ktl::StatusCode status = ktl::kasync::StartAwaiter::Create(
                GetThisAllocator(),
                GetThisAllocationTag(),
                *this,
                awaiter,
                Parent,
                nullptr);

            if (!ktl::status::succeeded(status))
            {
                co_return status;
            }

            status = co_await *awaiter;
            co_return status;
        }

        // Accessor method for the dequeued IType instance reference - must only be
        // called when Status() == STATUS_SUCCESS.
        IType& GetDequeuedItem();

    protected:
        friend class KAsyncQueue;

        DequeueOperation(KAsyncQueue<IType, NPriorities>& Owner, std::uint32_t const OwnerVersion);

        void
        OnStart() override;

        void
        OnReuse() override;

        void
        OnCancel() override;

        virtual void
        CompleteDequeue(IType& ItemDequeued);

        virtual void
        CompleteDequeue(ktl::StatusCode Status);

    protected:
        KSharedPtr<KAsyncQueue<IType, NPriorities>> _Owner;
        std::uint32_t                                   _OwnerVersion;
        IType*                                  _Result;
        KListEntry                              _Links;
    };

    //* DequeueOperation Factory
    //
    //  Parameters:
    //      Context                         - SPtr that points to the allocated DequeueOperation instance
    //
    //  Returns:
    //      STATUS_SUCCESS                  - Context points to an allocated DequeueOperation instance
    //      STATUS_INSUFFICIENT_RESOURCES   - Out of memory
    //
    //  NOTE: Instances of DequeueOperation created by this factory are bound to the producing KAsyncQueue
    //        instance AND the specific Activation-version of that KAsyncQueue and may only be used with
    //        that binding.
    //
    ktl::StatusCode
    CreateDequeueOperation(/* [out] */ KSharedPtr<DequeueOperation>& Context);

    //* Test support methods
    std::uint32_t
    GetNumberOfQueuedItems();

    std::uint32_t
    GetNumberOfWaiters();

    ktl::Awaitable<ktl::StatusCode> StartDequeueAsync(
        /* [out] */ IType& Result,
        /* [in][optional] */ KAsyncContextBase* const Parent) noexcept
    {
        typename DequeueOperation::SPtr  dqEntry;

        ktl::StatusCode status = CreateDequeueOperation(dqEntry);
        if (ktl::status::succeeded(status))
        {
            status = co_await dqEntry->StartDequeueAsync(Parent);
            if (ktl::status::succeeded(status))
            {
                Result = dqEntry->GetDequeuedItem();
            }
        }
        co_return{ status };
    }

protected:
    //* Derivation support interface
    KAsyncQueue(/* [in] */ std::uint32_t const AllocationTag, /* [in] */ std::uint32_t const ITypeLinkOffset);

    bool
    UnsafeTryAcquireActivity();

    void
    UnsafeReleaseActivity(std::uint32_t ByCountOf = 1);

    DequeueOperation* UnsafeRemoveWaiter()
    {
        return _IsDequeuePaused ? nullptr : _Waiters.RemoveHead();
    }

    std::uint32_t CurrentVersion()
    {
        auto guard = LockForRead();
        return _ThisVersion;
    }

    //* Attempt to cancel a previously enqueued IType instance - _ThisLock is assumed to be held
    //
    //  Parameters:
    //      ItemToCancel - Reference to the IType to attempt to cancel
    //      ForPriority - Priority Queue that ItemToCancel is on
    //
    void __inline
    UnsafeCancelEnqueuedItem(std::uint32_t ForPriority, IType& ItemToCancel);

    //* Enqueue an IType instance for async processing - _ThisLock is assumed to be held
    //
    //  Parameters:
    //      Priority                    - Indicates the priority of the enqueued IType. Valid values
    //                                    are 0-(NPriorities - 1); with 0 being the highest in that
    //                                    items at priority 0 will be dequeued before any items at
    //                                    lower level priorities.
    //      ItemToQueue                 - Item to enqueue
    //
    void __inline
    UnsafeEnqueue(IType& ItemToQueue, std::uint32_t Priority = (NPriorities - 1));

protected:
    //* Derivation extension interface
    virtual void
    InvokeDroppedItemCallback(IType& DroppedItem);

    virtual IType*
    UnsafeGetNextEnqueuedItem(/* [in][optional] */ std::uint32_t *const PriorityOfDequeuedItem = nullptr);

    // This method is called under lock (_ThisLock) just before a DequeueOperation instance
    // is to completed with DequeuedItem as its completion results. The item has been dequeued
    // from _EnqueuedItemLists[PriorityOfDequeuedItem]. Typical use of overrides of this method
    // are for implementing starvation avoidance algorithms by a KAsyncQueue derivation. By
    // default this implementation does nothing.
    //
    // NOTE: It is assumed that a derivation overriding this method will not keep the thread
    //       for very long periods.
    virtual void
    OnUnsafeItemDequeued(IType& DequeuedItem, std::uint32_t DequeuedItemPriority);

    // This method is called under lock (_ThisLock) just after an IType instance is enqueued.
    // The item has been enqueued at the tail of _EnqueuedItemLists[EnqueuedItemPriority].
    // Typical use of overrides of this method are for implementing starvation avoidance
    // algorithms by a KAsyncQueue derivation where this method can be used to do such things
    // as timestamping the EnqueuedItem. By default this implementation does nothing.
    //
    // NOTE: It is assumed that a derivation overriding this method will not keep the thread
    //       for very long periods.
    virtual void
    OnUnsafeItemEnqueued(IType& EnqueuedItem, std::uint32_t EnqueuedItemPriority);

    virtual void
    OnUnsafeDequeuePaused();

    virtual void
    OnUnsafeDequeueResumed();

private:
    using KAsyncContextBase::Cancel;

    void
    OnStart() override;

    void
    OnCancel() override;

    void
    OnReuse() override;

    void
    UnsafePostWait(DequeueOperation& Waiter);

    bool UnsafeDispatchItem(DequeueOperation* postedWaiter);

    // Derivation hooks can inspect queue state while already holding the lock.
    auto LockForRead()
    {
        std::unique_lock guard(_ThisLock, std::defer_lock);
        if (!_ThisLock.owned_by_current_thread()) { guard.lock(); }
        return guard;
    }

    void
    PostWait(DequeueOperation& Waiter);

    void
    CancelPostedWait(DequeueOperation& Waiter);

    DequeueOperation*
    UnsafeEnqueueOrGetWaiter(IType& ItemToQueue, std::uint32_t Priority);

protected:
    class NodeList : public KNodeList<IType>
    {
    public:
        void
        SetOffset(std::uint32_t LinkOffset)
        {
            this->_LinkOffset = LinkOffset;
        }
    };

    std::uint32_t const                 _AllocationTag;
    DroppedItemCallback         _DroppedItemCallback;

    ktl::TrackedMutex                   _ThisLock;          // Protects:
    std::uint32_t                       _ThisVersion;       // Incremented on each Completion
    bool                                _IsActive;

    // NOTE: Each item on these queues is represented by a count on _ActivityCount
    NodeList                    _EnqueuedItemLists[NPriorities];
    KNodeList<DequeueOperation> _Waiters;
private:
    std::uint32_t                       _ActivityCount;
    bool                                _IsDequeuePaused;
};


//*** KAsyncQueue Implementation
template<class IType, std::uint32_t NPriorities>
KAsyncQueue<IType, NPriorities>::KAsyncQueue(/* [in] */ std::uint32_t const AllocationTag, /* [in] */ std::uint32_t const ITypeLinkOffset)
    :   _AllocationTag(AllocationTag),
        _ThisVersion(1),
        _IsActive(false),
        _ActivityCount(0),
        _IsDequeuePaused(false)
{
    for (std::uint32_t ix = 0; ix < NPriorities; ix++)
    {
        _EnqueuedItemLists[ix].SetOffset(ITypeLinkOffset);
    }
}

template<class IType, std::uint32_t NPriorities>
KAsyncQueue<IType, NPriorities>::~KAsyncQueue()
{
    ktl::DebugAssert([&] { return !_IsActive; });
    ktl::DebugAssert([&] { return _Waiters.IsEmpty(); });
    for (std::uint32_t ix = 0; ix < NPriorities; ix++)
    {
        ktl::DebugAssert([&] { return _EnqueuedItemLists[ix].IsEmpty(); });
    }
}

template<class IType, std::uint32_t NPriorities>
ktl::StatusCode
KAsyncQueue<IType, NPriorities>::Create(
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t const ITypeLinkOffset,
    /* [out] */ SPtr& Context)
{
    Context = new (AllocationTag, Allocator) KAsyncQueue(AllocationTag, ITypeLinkOffset);
    if (!Context)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode status = Context->Status();
    if (!ktl::status::succeeded(status))
    {
        Context.Reset();
    }
    return status;
}

template<class IType, std::uint32_t NPriorities>
bool
KAsyncQueue<IType, NPriorities>::UnsafeTryAcquireActivity()
//
// Try and acquire the right to use this instance. Once _ActivityCount reaches zero, no
// such right will be granted as the instance is in a deactivating state.
//
// Returns: FALSE - iif _ActivityCount has been latched at zero - only another Activate()
//                  will allow TRUE to be returned beyond that point.
//          TRUE  - _ActivityCount has been incremented safely and zero was not been touched
{
    if (!_IsActive || _ActivityCount == 0)
    {
        return false;
    }

    _ActivityCount++;

    return true;
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::UnsafeReleaseActivity(std::uint32_t ByCountOf)
//
// Release the right of usage acquired via UnsafeTryAcquireActivity().
//
// Completes operation cycle when _ActivityCount goes to zero.
//
{
    ktl::DebugAssert([&] { return _ActivityCount >= ByCountOf; });
    _ActivityCount -= ByCountOf;

    if (_ActivityCount == 0)
    {
        bool completing = Complete(ktl::status::success);
        ktl::Invariant(completing, "completing");

        _ThisVersion++;             // Invalidate the current version of this instance as viewed by
                                    // existing DequeueOperation instances produced by this Queue.
    }
}

template<class IType, std::uint32_t NPriorities>
ktl::StatusCode
KAsyncQueue<IType, NPriorities>::Activate(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    {
        std::lock_guard guard(_ThisLock);
        ktl::DebugAssert([&] { return !_IsActive; });
        ktl::DebugAssert([&] { return _ActivityCount == 0; });
        _IsActive = true;
        _ActivityCount++;                       // #2
    }

    Start(ParentAsyncContext, CallbackPtr);
    return ktl::status::pending;
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::OnStart()
{
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::Deactivate(/* [in][optional] */ DroppedItemCallback Callback)
{
    {
        std::lock_guard guard(_ThisLock);
        ktl::DebugAssert([&] { return static_cast<bool>(_IsActive); });
        _IsActive = false;              // Lock the API
    }

    _DroppedItemCallback = Callback;
    Cancel();
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::InvokeDroppedItemCallback(IType& DroppedItem)
{
    _DroppedItemCallback(*this, DroppedItem);
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::OnCancel()
{
    // trap Cancel calls not from Deactivate()
    ktl::Invariant(!_IsActive, "!_IsActive");

    // Wake up any suspended waiters with a status of K_STATUS_SHUTDOWN_PENDING
    while (true)
    {
        _ThisLock.lock();
             DequeueOperation* nextWaiter = _Waiters.RemoveHead();
        _ThisLock.unlock();

        if (nextWaiter == nullptr)
        {
            break;
        }

        nextWaiter->CompleteDequeue(K_STATUS_SHUTDOWN_PENDING);
    }

    KNodeList<IType>    itemsToBeDropped(_EnqueuedItemLists[0].GetLinkOffset());
    IType*              item;

    {
        std::lock_guard guard(_ThisLock);
        if (_DroppedItemCallback)
        {
            for (auto& items : _EnqueuedItemLists)
            {
                itemsToBeDropped.AppendTail(items);
            }
        }

        UnsafeReleaseActivity();                            // Allow eventual Complete(); reverse #2 in Activate()
    }

    std::uint32_t itemCountDropped = itemsToBeDropped.Count();

    if (itemCountDropped > 0)
    {
        while ((item = itemsToBeDropped.RemoveHead()) != nullptr)
        {
            InvokeDroppedItemCallback(*item);
        }

        {
            std::lock_guard guard(_ThisLock);
             UnsafeReleaseActivity(itemCountDropped);       // allow eventual Complete();
                                                            // reverse #1 in UnsafeEnqueueOrGetWaiter() for
                                                            // any dropped items
        }
    }
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::OnReuse()
{
    ktl::DebugAssert([&] { return !_IsActive; });
    for (std::uint32_t ix = 0; ix < NPriorities; ix++)
    {
        ktl::DebugAssert([&] { return _EnqueuedItemLists[ix].IsEmpty(); });
    }
    ktl::DebugAssert([&] { return _Waiters.IsEmpty(); });
    ktl::DebugAssert([&] { return _ActivityCount == 0; });
}

template<class IType, std::uint32_t NPriorities>
typename KAsyncQueue<IType, NPriorities>::DequeueOperation*
    KAsyncQueue<IType, NPriorities>::UnsafeEnqueueOrGetWaiter(IType& ItemToQueue, std::uint32_t Priority)
{
    ktl::DebugAssert([&] { return Priority < NPriorities; });
    ktl::DebugAssert([&] { return _ThisLock.owned_by_current_thread() && _IsActive; });

    DequeueOperation* nextWaiter = UnsafeRemoveWaiter();

    if (nextWaiter == nullptr)
    {
        // No pending waiter - just queue the item - represented as an activity count
        bool acquired = UnsafeTryAcquireActivity();  // #1
        ktl::DebugAssert([&] { return static_cast<bool>(acquired); });
#if !DBG
        static_cast<void>(acquired);
#endif

        _EnqueuedItemLists[Priority].AppendTail(&ItemToQueue);
        OnUnsafeItemEnqueued(ItemToQueue, Priority);
    }

    return nextWaiter;
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::UnsafeEnqueue(IType& ItemToQueue, std::uint32_t Priority)
{
    ktl::Invariant(Priority < NPriorities, "Priority < NPriorities");
    ktl::Invariant(_ThisLock.owned_by_current_thread() && _IsActive,
        "_ThisLock.owned_by_current_thread() && _IsActive");
    DequeueOperation* nextWaiter = UnsafeEnqueueOrGetWaiter(ItemToQueue, Priority);

    if (nextWaiter != nullptr)
    {
        // Have waiter - dequeue dispatch will occur below - inform the derivation
        OnUnsafeItemDequeued(ItemToQueue, Priority);

        // just dispatch the enqueued item directly to waiter (UnsafeEnqueueOrGetWaiter)
        nextWaiter->CompleteDequeue(ItemToQueue);
    }
}

template<class IType, std::uint32_t NPriorities>
ktl::StatusCode
KAsyncQueue<IType, NPriorities>::Enqueue(IType& ItemToQueue, std::uint32_t Priority)
{
    ktl::Invariant(Priority < NPriorities, "Priority < NPriorities");
    DequeueOperation* nextWaiter = nullptr;

    {
        std::lock_guard guard(_ThisLock);
        if (!_IsActive)
        {
            return K_STATUS_SHUTDOWN_PENDING;
        }

        nextWaiter = UnsafeEnqueueOrGetWaiter(ItemToQueue, Priority);
        if (nextWaiter != nullptr)
        {
            // Have waiter - dequeue dispatch will occur below - inform the derivation
            OnUnsafeItemDequeued(ItemToQueue, Priority);
        }
    }

    if (nextWaiter != nullptr)
    {
        // just dispatch the enqueued item directly to waiter - just removed from _Waiters above
        // from UnsafeEnqueueOrGetWaiter
        nextWaiter->CompleteDequeue(ItemToQueue);
    }

    return ktl::status::success;
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::UnsafeCancelEnqueuedItem(std::uint32_t ForPriority, IType& ItemToCancel)
{
    ktl::DebugAssert([&] { return _ThisLock.owned_by_current_thread() && _IsActive; });
    ktl::Invariant(ForPriority < NPriorities, "ForPriority < NPriorities");
    IType* removedItem = _EnqueuedItemLists[ForPriority].Remove(&ItemToCancel);

    bool wasRemoved = (removedItem != nullptr);
    ktl::Invariant(wasRemoved, "wasRemoved");

    // release corresponding activity count #1 - see UnsafeEnqueueOrGetWaiter()
    UnsafeReleaseActivity();
}

template<class IType, std::uint32_t NPriorities>
bool
KAsyncQueue<IType, NPriorities>::CancelEnqueue(IType& ItemToCancel)
{
    {
        std::lock_guard guard(_ThisLock);
        if (!_IsActive)
        {
            return false;
        }

        for (std::uint32_t ix = 0; ix < NPriorities; ix++)
        {
            if (_EnqueuedItemLists[ix].IsOnList(&ItemToCancel))
            {
                UnsafeCancelEnqueuedItem(ix, ItemToCancel);
                return true;
            }
        }
    }

    return false;
}

template<class IType, std::uint32_t NPriorities>
ktl::StatusCode
KAsyncQueue<IType, NPriorities>::CancelAllEnqueued(/* [in] */ DroppedItemCallback Callback)
{
    if (ScopedActivity activity{*this})
    {
        KNodeList<IType>    itemsToBeDropped(_EnqueuedItemLists[0].GetLinkOffset());
        IType*              item;

        {
            std::lock_guard guard(_ThisLock);
            for (auto& items : _EnqueuedItemLists)
            {
                itemsToBeDropped.AppendTail(items);
            }
        }

        std::uint32_t itemCountDropped = itemsToBeDropped.Count();

        if (itemCountDropped > 0)
        {
            while ((item = itemsToBeDropped.RemoveHead()) != nullptr)
            {
                Callback(*this, *item);
            }

            {
                std::lock_guard guard(_ThisLock);
                 UnsafeReleaseActivity(itemCountDropped);       // allow eventual Complete();
                                                                // reverse #1 in UnsafeEnqueueOrGetWaiter() for
                                                                // any dropped items
            }
        }

        return ktl::status::success;
    }

    return K_STATUS_NOT_STARTED;
}

template<class IType, std::uint32_t NPriorities>
IType*
KAsyncQueue<IType, NPriorities>::UnsafeGetNextEnqueuedItem(/* [in][optional] */ std::uint32_t *const PriorityOfDequeuedItem)
{
    for (std::uint32_t ix = 0; ix < NPriorities; ix++)
    {
        if (!_EnqueuedItemLists[ix].IsEmpty())
        {
            if (PriorityOfDequeuedItem != nullptr)
            {
                *PriorityOfDequeuedItem = ix;
            }
            return _EnqueuedItemLists[ix].RemoveHead();
        }
    }

    return nullptr;
}

template<class IType, std::uint32_t NPriorities>
bool KAsyncQueue<IType, NPriorities>::UnsafeDispatchItem(DequeueOperation* postedWaiter)
{
    std::uint32_t priority = 0;
    auto item = UnsafeGetNextEnqueuedItem(&priority);
    if (!item) { return false; }

    // Resume takes the oldest waiter only after finding an eligible item.
    auto waiter = postedWaiter ? postedWaiter : _Waiters.RemoveHead();
    OnUnsafeItemDequeued(*item, priority);
    UnsafeReleaseActivity();
    waiter->CompleteDequeue(*item);
    return true;
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::UnsafePostWait(DequeueOperation& Waiter)
{
    if (Waiter._OwnerVersion == _ThisVersion)
    {
        // Drain existing items even when deactivation has stopped new enqueues.
        if (!_IsDequeuePaused && UnsafeDispatchItem(&Waiter)) { return; }
        if (_IsActive)
        {
            _Waiters.AppendTail(&Waiter, &DequeueOperation::_Links);
            return;
        }
    }
    Waiter.CompleteDequeue(K_STATUS_SHUTDOWN_PENDING);
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::PostWait(DequeueOperation& Waiter)
{
    {
        std::lock_guard guard(_ThisLock);
        UnsafePostWait(Waiter);
    }
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::CancelPostedWait(DequeueOperation& Waiter)
{
    bool doComplete = false;

    {
        std::lock_guard guard(_ThisLock);
        doComplete = (_Waiters.Remove(&Waiter) != nullptr);
    }

    if (doComplete)
    {
        Waiter.CompleteDequeue(ktl::status::cancelled);
    }
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::OnUnsafeItemDequeued(
    IType&,
    std::uint32_t)
{
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::OnUnsafeItemEnqueued(
    IType&,
    std::uint32_t)
{
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::PauseDequeue(
    )
{
    {
        std::lock_guard guard(_ThisLock);
        if (!_IsDequeuePaused)
        {
            _IsDequeuePaused = true;

            OnUnsafeDequeuePaused();
        }
    }
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::ResumeDequeue(
    )
{
    {
        std::lock_guard guard(_ThisLock);
        if (_IsDequeuePaused)
        {
            _IsDequeuePaused = false;

            while (!_Waiters.IsEmpty())
            {
                // An ordered gate can have queued items but still be missing the next key.
                if (!UnsafeDispatchItem(nullptr)) { break; }
            }

            OnUnsafeDequeueResumed();
        }
    }
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::OnUnsafeDequeuePaused()
{
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::OnUnsafeDequeueResumed()
{
}

//* Test support methods
template<class IType, std::uint32_t NPriorities>
std::uint32_t
KAsyncQueue<IType, NPriorities>::GetNumberOfQueuedItems()
{
    auto guard = LockForRead();
    std::uint32_t result = 0;

    for (std::uint32_t ix = 0; ix < NPriorities; ix++)
    {
        result += _EnqueuedItemLists[ix].Count();
    }
    return result;
}

template<class IType, std::uint32_t NPriorities>
std::uint32_t
KAsyncQueue<IType, NPriorities>::GetNumberOfWaiters()
{
    auto guard = LockForRead();
    return _Waiters.Count();
}


//** DequeueOperation imp
template<class IType, std::uint32_t NPriorities>
ktl::StatusCode
KAsyncQueue<IType, NPriorities>::CreateDequeueOperation(/* [out] */ KSharedPtr<DequeueOperation>& Context)
{
    ktl::StatusCode status = ktl::status::success;

    Context = new (_AllocationTag, GetThisAllocator()) DequeueOperation(*this, CurrentVersion());
    if (!Context)
    {
        return ktl::status::insufficient_resources;
    }

    status = Context->Status();
    if (!ktl::status::succeeded(status))
    {
        Context.Reset();
    }

    return status;
}

template<class IType, std::uint32_t NPriorities>
KAsyncQueue<IType, NPriorities>::DequeueOperation::DequeueOperation(KAsyncQueue<IType, NPriorities>& Owner, std::uint32_t const OwnerVersion)
    :   _Owner(&Owner),
        _OwnerVersion(OwnerVersion),
        _Result(nullptr)
{
}

template<class IType, std::uint32_t NPriorities>
KAsyncQueue<IType, NPriorities>::DequeueOperation::~DequeueOperation()
{
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::DequeueOperation::StartDequeue(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    Start(ParentAsyncContext, CallbackPtr);
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::DequeueOperation::OnStart()
{
    _Owner->PostWait(*this);
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::DequeueOperation::CompleteDequeue(IType& ItemDequeued)
{
    _Result = &ItemDequeued;

    bool didComplete = Complete(ktl::status::success);
    ktl::DebugAssert([&] { return static_cast<bool>(didComplete); });
#if !DBG
    static_cast<void>(didComplete);
#endif
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::DequeueOperation::CompleteDequeue(ktl::StatusCode Status)
{
    bool didComplete = Complete(Status);
    ktl::DebugAssert([&] { return static_cast<bool>(didComplete); });
#if !DBG
    static_cast<void>(didComplete);
#endif
}

template<class IType, std::uint32_t NPriorities>
IType&
KAsyncQueue<IType, NPriorities>::DequeueOperation::GetDequeuedItem()
{
    ktl::Invariant(_Result != nullptr, "_Result != nullptr");
    return *_Result;
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::DequeueOperation::OnCancel()
{
    _Owner->CancelPostedWait(*this);
}

template<class IType, std::uint32_t NPriorities>
void
KAsyncQueue<IType, NPriorities>::DequeueOperation::OnReuse()
{
    _Result = nullptr;
}



//** KAsyncOrderedGate class
//
// Description:
//      This template is used to generate a strongly typed ordered gate (queue) class for items of type IType
//      and with an order key of type OType. It is a Service in its own right and as such follows the Activate()
//      and Deactivate() pattern. This implementation builds off of KAsyncQueue's but hides part of that public
//      interface and augments with a bit of different flavor such that items of IType will only be dequeued in
//      a defined order. The initial value (the first expected) for this order (aka Order Slot) is supplied at
//      Activation time. Only a enqueued item with the next expected order value will be allowed to be dequeued;
//      all others (greater than) this next expected order value will stay queued reguardless of available
//      number of OrderedDequeueOperations that are outstanding. To support this notion of order values, IType's
//      implementation must supply two methods that abstract these values. One is GetAsyncOrderedGateKey() which
//      is used to obtain a OType& for the order value of a given instance of IType. GetNextAsyncOrderedGateKey()
//      is used by KAsyncOrderedGate to obtain the next logical order value from and IType instance. Specifically
//      the following MUST be implemented by an KAsyncOrderedGate IType:
//
//           OType IType::GetAsyncOrderedGateKey()
//           OType IType::GetNextAsyncOrderedGateKey()
//
//      The other requirement is that the implementation of OType must include the standard set of comparison
//      operators.
//
//      In all aspects this class behaves the same as KAsyncQueue on the consumption (dequeue side).
//
export template <class IType, typename OType>
class KAsyncOrderedGate final : public KAsyncQueue<IType>
{
    friend class KShared<KAsyncOrderedGate>;
    friend void ::_delete<KAsyncOrderedGate>(KAsyncOrderedGate*);
    KAsyncOrderedGate() = delete;
    KAsyncOrderedGate(KAsyncOrderedGate const&) = delete;
    KAsyncOrderedGate& operator=(KAsyncOrderedGate const&) = delete;
    ~KAsyncOrderedGate() override;

private:
    // Hide KAsyncQueue's public interface
    using KAsyncQueue<IType>::Create;
    using typename KAsyncQueue<IType>::DroppedItemCallback;
    using KAsyncQueue<IType>::Activate;
    using KAsyncQueue<IType>::Deactivate;
    using KAsyncQueue<IType>::Enqueue;
    using KAsyncQueue<IType>::CancelEnqueue;
    using typename KAsyncQueue<IType>::DequeueOperation;
    using KAsyncQueue<IType>::CreateDequeueOperation;

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<KAsyncOrderedGate>;
    using CSPtr = KSharedPtr<KAsyncOrderedGate const>;

    //* Factory for creation of KAsyncOrderedGate Service instances.
    //
    //  Parameters:
    //      AllocationTag, Allocator        - Standard memory allocation component and tag
    //      ITypeLinkOffset                 - offsetof(IType, Links) - where Links is a KListEntry
    //                                        data member in IType to be used for queuing instances
    //      Context                         - SPtr that points to an allocated KAsyncOrderedGate<IType> instance
    //
    //  Returns:
    //      STATUS_SUCCESS                  - Context points to an allocated KAsyncOrderedGate<IType> instance
    //      STATUS_INSUFFICIENT_RESOURCES   - Out of memory
    //
    static ktl::StatusCode
    Create(
        /* [in] */ std::uint32_t AllocationTag,
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t const ITypeLinkOffset,
        /* [out] */ KSharedPtr<KAsyncOrderedGate<IType, OType>>& Context);

    //* Delegate for processing dropped IType instances during deactivation
    //
    typedef KDelegate<void(
        KAsyncOrderedGate<IType, OType>&    DeactivatingGate,
        IType&                              DroppedItem
    )> DroppedGateItemCallback;


    //* Activate an instance of a KAsyncOrderedGate<> Service.
    //
    // KAsyncOrderedGate Service instances that are useful are an KAsyncContext in the operational state.
    // This means that the supplied callback (Callback) will be invoked once DeactivateGate() is called
    // and the instance has finished its shutdown process - meaning any queued item have been dispatched
    // for processing by a OrderedDequeueOperation instance - meaning the completion process started on the
    // corresponding DequeueOperation. NOTE: This means that the final successful OrderedDequeueOperation
    // completion can race with the completion of the owning KAsyncOrderedGate triggered by DeactivateGate().
    //
    // Returns: STATUS_PENDING - Service successful started. Once this status is returned, that
    //                           instance will accept other operations until Deactive() is called.
    //
    ktl::StatusCode
    ActivateGate(
        /* [in] */ OType InitialOrderedValue,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback Callback);

    //* Trigger shutdown on an active KAsyncOrderedGate<> Service instance.
    //
    // Once called, a Deactivated (or deactivating) KAsyncOrderedGate will reject any further operations with
    // a Status or result of K_STATUS_SHUTDOWN_PENDING. Any existing queued items will be drained via
    // OrderedDequeueOperation completions unless an optional DroppedGateItemCallback is provided. If such a
    // callback is provided, that callback will be called for any and all IType items that are still queued at that
    // time BEFORE completion occurs on the KAsyncOrderedGate.
    //
    // Parameters:
    //      Callback - optional callback that is invoked for each dropped IType item.
    //
    void
    DeactivateGate(/* [in][optional] */ DroppedGateItemCallback Callback = nullptr);

    //* Enqueue an IType instance for async processing in the order defined by the OType returned
    //  by the method, IType::GetAsyncOrderedGateKey(), required to be implemented on type IType. Once
    //  the enqueued item is dequeued for processing, it establishes the next expected order value via
    //  the method IType::GetNextAsyncOrderedGateKey().
    //
    // Returns:
    //      STATUS_SUCCESS                  - Item is queued
    //      K_STATUS_SHUTDOWN_PENDING       - Queue is in the process of shutting down
    //      STATUS_OBJECT_NAME_COLLISION    - The item's order value (GetAsyncOrderedGateKey()) is not
    //                                        unique.
    //      STATUS_OBJECT_NAME_INVALID      - The OType order value of ItemToQueue is lower than the next
    //                                        expected order slot for the Gate.
    //
    ktl::StatusCode
    EnqueueOrdered(IType& ItemToQueue);

    //* Override the current next-value of the gate.
    //
    //  NOTE: This method may only be called when there are no enqueued items.
    //
    void
    SetNextOrderedItemValue(OType Value);

    //* KAsyncOrderedGate specific DequeueOperation
    class OrderedDequeueOperation : public KAsyncQueue<IType>::DequeueOperation
    {
        friend class KShared<OrderedDequeueOperation>;
        friend void ::_delete<OrderedDequeueOperation>(OrderedDequeueOperation*);
        OrderedDequeueOperation() = delete;
        OrderedDequeueOperation(OrderedDequeueOperation const&) = delete;
        OrderedDequeueOperation& operator=(OrderedDequeueOperation const&) = delete;
        ~OrderedDequeueOperation() override;

    public:
        static constexpr bool KIsSharedClassImp = true;
        using SPtr = KSharedPtr<OrderedDequeueOperation>;
        using CSPtr = KSharedPtr<OrderedDequeueOperation const>;

    private:
        friend class KAsyncOrderedGate;
        OrderedDequeueOperation(KAsyncOrderedGate<IType, OType>& Owner, std::uint32_t const OwnerVersion);
    };

    //* OrderedDequeueOperation Factory
    //
    //  Parameters:
    //      Context                         - SPtr that points to the allocated OrderedDequeueOperation instance
    //
    //  Returns:
    //      STATUS_SUCCESS                  - Context points to an allocated OrderedDequeueOperation instance
    //      STATUS_INSUFFICIENT_RESOURCES   - Out of memory
    //
    //  NOTE: Instances of OrderedDequeueOperation created by this factory are bound to the producing KAsyncOrderedGate
    //        instance AND the specific Activation-version of that KAsyncOrderedGate and may only be used with
    //        that binding.
    //
    ktl::StatusCode
    CreateOrderedDequeueOperation(/* [out] */ KSharedPtr<OrderedDequeueOperation>& Context);

private:
    KAsyncOrderedGate(/* [in] */ std::uint32_t const AllocationTag, /* [in] */ std::uint32_t const ITypeLinkOffset);

    void
    UnsafeSetNextOrderedItemValue(IType& FromItem);

    void
    InvokeDroppedItemCallback(IType& DroppedItem) override;

    IType*
    UnsafeGetNextEnqueuedItem(/* [in][optional] */ std::uint32_t *const PriorityOfDequeuedItem) override;

private:
    OType               _NextOrderedItemValue;          // Protected by _ThisLock in KAsyncQueue
};


//** KAsyncOrderedGate<> Implementation
template<class IType, typename OType>
KAsyncOrderedGate<IType, OType>::KAsyncOrderedGate(/* [in] */ std::uint32_t const AllocationTag, /* [in] */ std::uint32_t const ITypeLinkOffset)
    :   KAsyncQueue<IType>(AllocationTag, ITypeLinkOffset)
{
}

template<class IType, typename OType>
KAsyncOrderedGate<IType, OType>::~KAsyncOrderedGate()
{
}

template<class IType, typename OType>
ktl::StatusCode
KAsyncOrderedGate<IType, OType>::Create(
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t const ITypeLinkOffset,
    /* [out] */ KSharedPtr<KAsyncOrderedGate<IType, OType>>& Context)
{
    Context = new (AllocationTag, Allocator) KAsyncOrderedGate(AllocationTag, ITypeLinkOffset);
    if (!Context)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode status = Context->Status();
    if (!ktl::status::succeeded(status))
    {
        Context.Reset();
    }
    return status;
}

template<class IType, typename OType>
void
KAsyncOrderedGate<IType, OType>::UnsafeSetNextOrderedItemValue(IType& FromItem)
{
    OType nextOrderValue = FromItem.GetNextAsyncOrderedGateKey();
    ktl::Invariant(nextOrderValue > _NextOrderedItemValue, "nextOrderValue > _NextOrderedItemValue");
    _NextOrderedItemValue = nextOrderValue;
}

template<class IType, typename OType>
ktl::StatusCode
KAsyncOrderedGate<IType, OType>::ActivateGate(
    /* [in] */ OType InitialOrderedValue,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _NextOrderedItemValue = InitialOrderedValue;
    return Activate(ParentAsyncContext, CallbackPtr);
}

template<class IType, typename OType>
void
KAsyncOrderedGate<IType, OType>::DeactivateGate(/* [in][optional] */ DroppedGateItemCallback Callback)
{
    if (!Callback) { this->Deactivate(); return; }
    this->Deactivate(DroppedItemCallback([this, callback = std::move(Callback)](KAsyncQueue<IType>&, IType& item) {
        callback(*this, item);
    }));
}

template<class IType, typename OType>
ktl::StatusCode
KAsyncOrderedGate<IType, OType>::EnqueueOrdered(IType& ItemToQueue)
{
    DequeueOperation*           nextWaiter = nullptr;
    OType                       insertKey = ItemToQueue.GetAsyncOrderedGateKey();

    {
        std::lock_guard guard(this->_ThisLock);
        if (!this->_IsActive)
        {
            return K_STATUS_SHUTDOWN_PENDING;
        }

        if (insertKey < _NextOrderedItemValue)
        {
            // Have progressed further in the order then ItemToQueue's order slot
            return ktl::status::object_name_invalid;
        }

        if (insertKey == _NextOrderedItemValue)
        {
            // Item being enqueued is the next expected item in the order - attempt to schedule it
            nextWaiter = this->UnsafeRemoveWaiter();
            if (nextWaiter != nullptr)
            {
                UnsafeSetNextOrderedItemValue(ItemToQueue);
            }
        }

        if (nextWaiter == nullptr)
        {
            // no pending waiter or not the next in expected order - insert it in _EnqueuedItemLists in order
            IType* listItem = this->_EnqueuedItemLists[0].PeekTail();
            OType  listItemKey;
            OType& listItemKeyRef = listItemKey;  // Access this to avoid warning C4701

            while ((listItem != nullptr) && ((listItemKeyRef = listItem->GetAsyncOrderedGateKey()) > insertKey))
            {
                listItem = this->_EnqueuedItemLists[0].Predecessor(listItem);
            }

            if (listItem != nullptr)
            {
                if (insertKey == listItemKeyRef)
                {
                    // No dups allowed
                    return ktl::status::object_name_collision;
                }
                ktl::DebugAssert([&] { return insertKey > listItemKeyRef; });

                this->_EnqueuedItemLists[0].InsertAfter(&ItemToQueue, listItem);
            }
            else
            {
                // just put at top of list
                this->_EnqueuedItemLists[0].InsertHead(&ItemToQueue);
            }

            bool acquired = this->UnsafeTryAcquireActivity();  // see KAsynQueue #1
            ktl::DebugAssert([&] { return static_cast<bool>(acquired); });

            static_cast<void>(acquired);
        }
    }

    if (nextWaiter != nullptr)
    {
        // just dispatch the enqueued item directly to waiter - just removed from _Waiters above
        nextWaiter->CompleteDequeue(ItemToQueue);

        // While there are available waiters AND queued items of the expected order slots - dispatch...
        do
        {
            nextWaiter = nullptr;
            IType* itemToProcess = nullptr;

            {
                std::lock_guard guard(this->_ThisLock);
                itemToProcess = this->_EnqueuedItemLists[0].PeekHead();
                if ((itemToProcess != nullptr) && (itemToProcess->GetAsyncOrderedGateKey() == _NextOrderedItemValue))
                {
                    // Next enqueued item is the next expected item in the order - attempt to schedule it
                    nextWaiter = this->UnsafeRemoveWaiter();
                    if (nextWaiter != nullptr)
                    {
                        itemToProcess = this->_EnqueuedItemLists[0].RemoveHead();
                        UnsafeSetNextOrderedItemValue(*itemToProcess);
                        this->UnsafeReleaseActivity();
                    }
                }
            }

            if (nextWaiter != nullptr)
            {
                ktl::DebugAssert([&] { return itemToProcess != nullptr; });
                nextWaiter->CompleteDequeue(*itemToProcess);
            }
        } while (nextWaiter != nullptr);
    }

    return ktl::status::success;
}

template<class IType, typename OType>
void
KAsyncOrderedGate<IType, OType>::SetNextOrderedItemValue(OType Value)
{
    {
        std::lock_guard guard(this->_ThisLock);
        ktl::Invariant(this->_EnqueuedItemLists[0].Count() == 0, "this->_EnqueuedItemLists[0].Count() == 0");
        _NextOrderedItemValue = Value;
    }
}

template<class IType, typename OType>
void
KAsyncOrderedGate<IType, OType>::InvokeDroppedItemCallback(IType& DroppedItem)
// Called by KAsyncQueue::OnCancel() (Deactivation)
{
    this->_DroppedItemCallback(*this, DroppedItem);
}

template<class IType, typename OType>
IType*
KAsyncOrderedGate<IType, OType>::UnsafeGetNextEnqueuedItem(/* [in][optional] */ std::uint32_t *const PriorityOfDequeuedItem)
// Called by KAsyncQueue::PostWait()
{
    if (PriorityOfDequeuedItem != nullptr)
    {
        *PriorityOfDequeuedItem = 0;
    }

    IType* head = this->_EnqueuedItemLists[0].PeekHead();
    if (head != nullptr)
    {
        if (head->GetAsyncOrderedGateKey() == _NextOrderedItemValue)
        {
            // top item is the next expected in the order; update the next expected in that order
            IType* item = this->_EnqueuedItemLists[0].RemoveHead();
            ktl::DebugAssert([&] { return item == head; });

            UnsafeSetNextOrderedItemValue(*item);
         }
        else
        {
            head = nullptr;
        }
    }

    return head;
}


//** OrderedDequeueOperation imp
template<class IType, typename OType>
ktl::StatusCode
KAsyncOrderedGate<IType, OType>::CreateOrderedDequeueOperation(/* [out] */ KSharedPtr<OrderedDequeueOperation>& Context)
{
    ktl::StatusCode status = ktl::status::success;

    Context = new (this->_AllocationTag, this->GetThisAllocator()) OrderedDequeueOperation(*this, this->CurrentVersion());
    if (!Context)
    {
        return ktl::status::insufficient_resources;
    }

    status = Context->Status();
    if (!ktl::status::succeeded(status))
    {
        Context.Reset();
    }

    return status;
}

template<class IType, typename OType>
KAsyncOrderedGate<IType, OType>::OrderedDequeueOperation::OrderedDequeueOperation(
    KAsyncOrderedGate<IType, OType>& Owner,
    std::uint32_t const OwnerVersion)
    :   KAsyncQueue<IType>::DequeueOperation(Owner, OwnerVersion)
{
}

template<class IType, typename OType>
KAsyncOrderedGate<IType, OType>::OrderedDequeueOperation::~OrderedDequeueOperation()
{
}

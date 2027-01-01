/*++

    (c) 2011 by Microsoft Corp. All Rights Reserved.

    opensf.ktl.events

    Description:
      Kernel Template Library (KTL): Async Event Support Definitions

    History:
      richhas          15-Apr-2011         Initial version.

--*/

export module opensf.ktl.events;
import std;
export import opensf.ktl.coroutines;

//** KAsyncEvent class
//
// Description:
//      This class is a simple async for of KEvent with only a couple of minor extensions. Specifically
//      it provides the ability to change its mode of operation between Manual and Auto reset. The user
//      allocates one or more instances of KAsyncEvent::WaitContext via the CreateWaitContext() factory
//      method. Async waits are then requested via KAsyncEvent::WaitContext::StartWaitUntilSet()
//      which follows the KAsyncContext patterns for callback, completion, reuse, and cancelation.
//
//      NOTE: The user of this class is responsible for making sure that there are no pending
//            WaitContext operations at time of destruction. Not doing so will result in a fail-fast.
//            Calling Cancel() on outstanding WaitContexts is the means for doing this sort of clean up.
//            Typically the container for KAsyncEvents will be a KAsyncContextBase derivation supporting
//            it's own notion of shutdown. As such the WaitContexts that are active will have that
//            container as their parent KAsyncContext and will thus keep a ref count of that parent
//            while active. This boils down to being very careful when trying to use KAsyncEvent instances
//            in cases where there is not a shutdown notion for KAsyncEvent containers.
//
export class KAsyncEvent
{
    KAsyncEvent(KAsyncEvent const&) = delete;
    KAsyncEvent& operator=(KAsyncEvent const&) = delete;

public:
    KAsyncEvent(/* [in] */ bool IsManualReset = false, /* [in] */ bool InitialState = false);
    ~KAsyncEvent();

    // Signal an event.
    //
    // In auto-reset mode if there is a pending waiter, that waiter will be released (completed) and
    // the event's state automatically reset to not signaled. If there is not a pending waiter, the
    // event is left in a signaled state. In manual-reset mode any pending and future waiters will
    // be released and the event left in a signaled state until ResetEvent() is called.
    //
    void
    SetEvent();

    // Clear the state of the event to not-signaled.
    void
    ResetEvent();

    void
    ChangeMode(bool IsManualReset);

    bool
    IsSignaled() const;

    bool
    IsManualResetMode();

    std::uint32_t
    CountOfWaiters();

    // Class representing an (one) async wait operation on a KAsyncEvent instance
    class WaitContext : public KAsyncContextBase
    {
        friend class KShared<WaitContext>;
        friend void ::_delete<WaitContext>(WaitContext*);

    protected:
        WaitContext() = delete;
        WaitContext(WaitContext const&) = delete;
        WaitContext& operator=(WaitContext const&) = delete;
        ~WaitContext() override;

    public:
        static constexpr bool KIsSharedClassImp = true;
        using SPtr = KSharedPtr<WaitContext>;
        using CSPtr = KSharedPtr<WaitContext const>;

        // Schedule an async wait callback.
        //
        // This method will result in *CallbackPtr being invoked when either the
        // related KAsyncEvent is in a signaled state or Cancel() is called. If
        // Cancel() is called, a value of STATUS_CANCELLED will be returned from
        // Status() to indicate the completion is a result of that cancel. Otherwise
        // STATUS_SUCCESS is always returned.
        void
        StartWaitUntilSet(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

        ktl::Awaitable<ktl::StatusCode> StartWaitUntilSetAsync(/* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) noexcept;
        bool
        IsOwner(KAsyncEvent& WouldBeOwner)	{ return &WouldBeOwner == _OwningAsyncEvent; }

    protected:
        WaitContext(KAsyncEvent* const Owner);

    private:
        friend class KAsyncEvent;

        void
        OnStart() override;

        void
        OnCancel() override;

        void
        OnReuse() override;

    private:
        KListEntry          _Links;
        KAsyncEvent* const  _OwningAsyncEvent;
    };

    ktl::StatusCode
    CreateWaitContext(
        /* [in] */ std::uint32_t AllocationTag,
        /* [in] */ KAllocator& Allocator,
        /* [out] */ WaitContext::SPtr& Context);

private:
    void
    Wait(WaitContext* const NewWaiter);

    void
    CancelWait(WaitContext* const Waiter);

private:
    mutable std::mutex          _ThisLock;
    bool                        _IsSignaled;
    bool                        _IsManualReset;
    KNodeList<WaitContext>      _Waiters;
};

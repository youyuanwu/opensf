/*++

    (c) 2011 by Microsoft Corp. All Rights Reserved.

    KAsyncEvent.cpp

    Description:
      Kernel Template Library (KTL): Async Event Implementation

    History:
      richhas          15-Apr-2010         Initial version.

--*/

module opensf.ktl.events;
import std;

//** KAsyncEvent implementation
KAsyncEvent::KAsyncEvent(/* [in] */ bool IsManualReset, /* [in] */ bool InitialState)
    :   _IsSignaled(InitialState),
        _IsManualReset(IsManualReset)
{
}

KAsyncEvent::~KAsyncEvent()
{
    ktl::Invariant(_Waiters.Count() == 0, "_Waiters.Count() == 0");
}

void
KAsyncEvent::SetEvent()
{
    WaitContext* waiter = nullptr;

    {
        std::lock_guard guard(_ThisLock);
        if (!_IsSignaled)
        {
            if (_IsManualReset)
            {
                // BUG, richhas, xxxxx, Consider adding a primitive to KNodeList to allow moving the entire contents of
                //                      one list to another VERY QUICKLY
                _IsSignaled = true;
                while (_Waiters.Count() > 0)
                {
                    WaitContext* nextWaiter = _Waiters.RemoveHead();
                    nextWaiter->Complete(ktl::status::success);
                }
            }
            else    // Auto Reset mode
            {
                waiter = _Waiters.RemoveHead();
                _IsSignaled = (waiter == nullptr);  // Leave in the signaled state if no pending waiters
            }
        }
    }

    if (waiter != nullptr)
    {
        // Let first waiter go
        waiter->Complete(ktl::status::success);
    }
}

void
KAsyncEvent::ResetEvent()
{
    {
        std::lock_guard guard(_ThisLock);
        _IsSignaled = false;
    }
}

bool
KAsyncEvent::IsSignaled() const
{
    // Service open publishes its completion status through this gate.
    std::lock_guard guard(_ThisLock);
    return _IsSignaled;
}

bool
KAsyncEvent::IsManualResetMode()
{
    std::lock_guard guard(_ThisLock);
    return _IsManualReset;
}

std::uint32_t
KAsyncEvent::CountOfWaiters()
{
    std::uint32_t       result = 0;
    {
        std::lock_guard guard(_ThisLock);
        result = _Waiters.Count();
    }
    return result;
}

void
KAsyncEvent::Wait(WaitContext* const NewWaiter)
{
    ktl::DebugAssert([&] { return (NewWaiter->_Links.Blink == nullptr) && (NewWaiter->_Links.Flink == nullptr); });  // Not on a list
    bool completeNewWaiter = false;

    {
        std::lock_guard guard(_ThisLock);
        completeNewWaiter = _IsSignaled;
        if (completeNewWaiter)
        {
            if (!_IsManualReset)
            {
                // Auto-reset
                _IsSignaled = false;
            }
        }
        else
        {
            // Must suspend NewWaiter
            _Waiters.AppendTail(NewWaiter, &WaitContext::_Links);
        }
    }

    if (completeNewWaiter)
    {
        NewWaiter->Complete(ktl::status::success);
    }
}

void
KAsyncEvent::CancelWait(WaitContext* const Waiter)
{
    WaitContext* waiterRemoved = nullptr;

    {
        std::lock_guard guard(_ThisLock);
        waiterRemoved = _Waiters.Remove(Waiter);
    }

    if (waiterRemoved != nullptr)
    {
        ktl::DebugAssert([&] { return Waiter == waiterRemoved; });
        bool completeAccepted = Waiter->Complete(ktl::status::cancelled);
        ktl::Invariant(completeAccepted, "completeAccepted");
    }
}

void
KAsyncEvent::ChangeMode(bool IsManualReset)
{
    {
        std::lock_guard guard(_ThisLock);
        _IsManualReset = IsManualReset;
    }
}

ktl::StatusCode
KAsyncEvent::CreateWaitContext(
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ KAllocator& Allocator,
    /* [out] */ WaitContext::SPtr& Context)
{
    Context = new (AllocationTag, Allocator) WaitContext(this);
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

KAsyncEvent::WaitContext::WaitContext(KAsyncEvent* const Owner)
    :   _OwningAsyncEvent(Owner)
{
}

KAsyncEvent::WaitContext::~WaitContext()
{
}

void
KAsyncEvent::WaitContext::StartWaitUntilSet(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    Start(ParentAsyncContext, CallbackPtr);
}

void
KAsyncEvent::WaitContext::OnStart()
{
    _OwningAsyncEvent->Wait(this);
}

void
KAsyncEvent::WaitContext::OnCancel()
{
    _OwningAsyncEvent->CancelWait(this);
}

void
KAsyncEvent::WaitContext::OnReuse()
{
    ktl::DebugAssert([&] { return (_Links.Blink == nullptr) && (_Links.Flink == nullptr); });  // Not on a list
}

ktl::Awaitable<ktl::StatusCode> KAsyncEvent::WaitContext::StartWaitUntilSetAsync(/* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) noexcept
{
    // DEBUG: Trap promise corruption
    auto& myPromise = *co_await ktl::CorHelper::GetCurrentPromise<ktl::Awaitable<ktl::StatusCode>::promise_type>();
    auto myState = myPromise.GetState();
    ktl::Invariant(myState.IsUnusedBitsValid(), "myState.IsUnusedBitsValid()");
    ktl::Invariant(!myState.IsReady(), "!myState.IsReady()");
    ktl::Invariant(!myState.IsSuspended(), "!myState.IsSuspended()");
    ktl::Invariant(!myState.IsFinalHeld(), "!myState.IsFinalHeld()");
    ktl::Invariant(!myState.IsCalloutOnFinalHeld(), "!myState.IsCalloutOnFinalHeld()");

    ktl::kasync::StartAwaiter::SPtr awaiter;

    ktl::StatusCode status = ktl::kasync::StartAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this,
        awaiter,
        ParentAsyncContext,
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    // DEBUG: Trap promise corruption
    myState = myPromise.GetState();
    ktl::Invariant(myState.IsUnusedBitsValid(), "myState.IsUnusedBitsValid()");
    ktl::Invariant(!myState.IsReady(), "!myState.IsReady()");
    ktl::Invariant(!myState.IsFinalHeld(), "!myState.IsFinalHeld()");

    status = co_await *awaiter;

    // DEBUG: Trap promise corruption
    myState = myPromise.GetState();
    ktl::Invariant(myState.IsUnusedBitsValid(), "myState.IsUnusedBitsValid()");
    ktl::Invariant(!myState.IsReady(), "!myState.IsReady()");
    ktl::Invariant(!myState.IsFinalHeld(), "!myState.IsFinalHeld()");
    co_return status;
}

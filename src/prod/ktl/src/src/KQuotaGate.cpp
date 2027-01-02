/*++

    (c) 2011 by Microsoft Corp. All Rights Reserved.

    KQuotaGate.cpp

    Description:
      Kernel Template Library (KTL): Async QuotaGate/Semaphore Implementation

    History:
      richhas          27-May-2010         Initial version.

--*/

module opensf.ktl.quota;
import std;

//** KQuotaGate implementation
KQuotaGate::KQuotaGate()
    :   _ThisVersion(1),
        _IsActive(false),
        _FreeQuanta(0),
        _ActivityCount(0)
{
}

KQuotaGate::~KQuotaGate()
{
    ktl::DebugAssert([&] { return !_IsActive; });
    ktl::DebugAssert([&] { return _Waiters.IsEmpty(); });
}

ktl::StatusCode
KQuotaGate::Create(
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ KAllocator& Allocator,
    /* [out] */ KSharedPtr<KQuotaGate>& Context)
{
    Context = new (AllocationTag, Allocator) KQuotaGate();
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


void
KQuotaGate::UnsafeAcquireActivity()
//
// Acquire the right to use this instance. Once _ActivityCount reaches zero, no
// such right will be granted as the instance is in a deactivating state.
//
{
    ktl::DebugAssert([&] { return _ThisLock.owned_by_current_thread(); });
    ktl::DebugAssert([&] { return _IsActive && (_ActivityCount > 0); });
    _ActivityCount++;
}

void
KQuotaGate::UnsafeReleaseActivity(std::uint32_t ByCountOf)
//
// Release the right of usage acquired via UnsafeTryAcquireActivity().
//
// Completes operation cycle when _ActivityCount goes to zero.
//
{
    ktl::DebugAssert([&] { return _ThisLock.owned_by_current_thread(); });
    ktl::DebugAssert([&] { return _ActivityCount >= ByCountOf; });
    _ActivityCount -= ByCountOf;

    if (_ActivityCount == 0)
    {
        bool completing = Complete(ktl::status::success);
        ktl::Invariant(completing, "completing");

        _ThisVersion++;             // Invalidate acquire contexts from this activation.
    }
}

ktl::StatusCode
KQuotaGate::Activate(
    /* [in] */ std::uint64_t InitialFreeQuanta,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    {
        std::lock_guard guard(_ThisLock);
        ktl::DebugAssert([&] { return !_IsActive; });
        ktl::DebugAssert([&] { return _ActivityCount == 0; });
        _IsActive = true;
        _FreeQuanta = InitialFreeQuanta;
        _ActivityCount++;                       // #2
    }

    Start(ParentAsyncContext, CallbackPtr);
    return ktl::status::pending;
}

void
KQuotaGate::OnStart()
{
}

void
KQuotaGate::Deactivate()
{
    {
        std::lock_guard guard(_ThisLock);
        ktl::DebugAssert([&] { return static_cast<bool>(_IsActive); });
        _IsActive = false;              // Lock the API
    }

    Cancel();
}

void
KQuotaGate::OnCancel()
{
    // trap Cancel calls not from Deactivate()
    ktl::Invariant(!_IsActive, "!_IsActive");

    // Wake up any suspended waiters with a status of K_STATUS_SHUTDOWN_PENDING
    std::uint32_t                           totalActivityToRelease = 1;      // Allow eventual Complete(); reverse #2 in Activate()

    _ThisLock.lock();
        KNodeList<AcquireContext>   waiters(std::move(_Waiters));
    _ThisLock.unlock();

    AcquireContext* currentWaiter = waiters.PeekHead();

    while (currentWaiter != nullptr)
    {
        AcquireContext* nextWaiter = waiters.Successor(currentWaiter);
        waiters.Remove(currentWaiter);

        totalActivityToRelease++;
        currentWaiter->Complete(K_STATUS_SHUTDOWN_PENDING);

        currentWaiter = nextWaiter;
    }

    {
        std::lock_guard guard(_ThisLock);
        UnsafeReleaseActivity(totalActivityToRelease);      // allow eventual Complete(); 
                                                            // reverse #1 in StartWait() 
    }
}

void
KQuotaGate::OnReuse()
{
    ktl::DebugAssert([&] { return !_IsActive; });
    ktl::DebugAssert([&] { return _Waiters.IsEmpty(); });
    ktl::DebugAssert([&] { return _ActivityCount == 0; });
}

void
KQuotaGate::StartWait(AcquireContext& Waiter)
{
    bool waitSatisfied = false;
    ktl::StatusCode        statusToCompleteWith = ktl::status::success;
    std::uint64_t       quantaAllocated = 0;

    {
        std::lock_guard guard(_ThisLock);
        if (!_IsActive || (Waiter._OwnerVersion != _ThisVersion))
        {
            statusToCompleteWith = K_STATUS_SHUTDOWN_PENDING;
            waitSatisfied = true;
        }
        else
        {
            if (_Waiters.IsEmpty() && (_FreeQuanta >= Waiter._DesiredQuanta))
            {
                _FreeQuanta -= (quantaAllocated = Waiter._DesiredQuanta);
                waitSatisfied = true;
            }
            else
            {
                // Not enough remaining quota or others waiting - put item on the end of the wait list
                _Waiters.AppendTail(&Waiter, &AcquireContext::_Links);
                UnsafeAcquireActivity();
            }
        }
    }

    if (waitSatisfied)
    {
        bool didComplete = Waiter.Complete(statusToCompleteWith);
        if (!didComplete && (statusToCompleteWith == ktl::status::success))
        {
            // For some reason another Complete() call raced ahead of this call...
            // put back the allocated quanta
            ReleaseQuanta(quantaAllocated);
        }
    }
}

void
KQuotaGate::CancelWait(AcquireContext& Waiter)
{
    bool cancelSatisfied = false;
    AcquireContext*     topWaiter = nullptr;

    {
        std::lock_guard guard(_ThisLock);
        topWaiter = _Waiters.PeekHead();
        cancelSatisfied = (_Waiters.Remove(&Waiter) != nullptr);
    }

    if (cancelSatisfied)
    {
        bool didComplete = Waiter.Complete(ktl::status::cancelled);
        ktl::Invariant(didComplete, "didComplete");

        _ThisLock.lock();
            UnsafeReleaseActivity();
        _ThisLock.unlock();

        if (topWaiter == &Waiter)
        {
            // The top of list waiter was canceled, cause re-eval of new top of list waiters 
            // in case they can make progress now that the current top wait is removed.
            ReleaseQuanta(0);           
        }
    }
}

std::uint64_t KQuotaGate::GetFreeQuanta()
{
    std::unique_lock guard(_ThisLock, std::defer_lock);
    if (!_ThisLock.owned_by_current_thread()) { guard.lock(); }
    return _FreeQuanta;
}

void
KQuotaGate::ReleaseQuanta(std::uint64_t QuantaToRelease)
{
    {
        std::lock_guard guard(_ThisLock);
        std::uint32_t           releasedActivity = 0;

        _FreeQuanta += QuantaToRelease;

        AcquireContext*     topWaiter;
        while (((topWaiter = _Waiters.PeekHead()) != nullptr) && (topWaiter->_DesiredQuanta <= _FreeQuanta))
        {
            _FreeQuanta -= topWaiter->_DesiredQuanta;
            void* t = _Waiters.RemoveHead();
            ktl::Invariant(t != nullptr, "t != nullptr");

            releasedActivity++;
            topWaiter->Complete(ktl::status::success);
        }
        
        if (releasedActivity > 0)
        {
            UnsafeReleaseActivity(releasedActivity);
        }
    }
}

ktl::StatusCode
KQuotaGate::CreateAcquireContext(AcquireContext::SPtr& Context)
{
    std::uint32_t version;

    {
        std::lock_guard guard(_ThisLock);
        if (!_IsActive)
        {
            Context.Reset();
            return K_STATUS_SHUTDOWN_PENDING;
        }
        version = _ThisVersion;
    }

    Context = new (GetThisAllocationTag(), GetThisAllocator()) AcquireContext(*this, version);
    if (!Context)
    {
        return ktl::status::insufficient_resources;
    }

    auto status = Context->Status();
    if (!ktl::status::succeeded(status))
    {
        Context.Reset();
    }

    return status;
}

ktl::Awaitable<ktl::StatusCode> KQuotaGate::StartAcquireAsync(
    std::uint64_t DesiredQuanta, KAsyncContextBase* const Parent) noexcept
{
    AcquireContext::SPtr context;
    auto status = CreateAcquireContext(context);
    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }
    co_return co_await context->StartAcquireAsync(DesiredQuanta, Parent);
}

KQuotaGate::AcquireContext::AcquireContext(KQuotaGate& Owner, std::uint32_t OwnerVersion)
    :   _OwningQuotaGate(&Owner),
        _OwnerVersion(OwnerVersion)
{
}

KQuotaGate::AcquireContext::~AcquireContext()
{
}

void
KQuotaGate::AcquireContext::StartAcquire(
    /* [in] */ std::uint64_t DesiredQuanta,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _DesiredQuanta = DesiredQuanta;
    Start(ParentAsyncContext, CallbackPtr);
}

void
KQuotaGate::AcquireContext::OnStart()
{
    _OwningQuotaGate->StartWait(*this);
}

ktl::Awaitable<ktl::StatusCode> KQuotaGate::AcquireContext::StartAcquireAsync(
    std::uint64_t DesiredQuanta, KAsyncContextBase* const Parent) noexcept
{
    _DesiredQuanta = DesiredQuanta;
    co_return co_await ktl::kasync::InplaceStartAwaiter(*this, Parent, nullptr);
}

void
KQuotaGate::AcquireContext::OnCancel()
{
    _OwningQuotaGate->CancelWait(*this);
}

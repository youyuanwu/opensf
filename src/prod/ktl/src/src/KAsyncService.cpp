/*++

    (c) 2012 by Microsoft Corp. All Rights Reserved.

    KAsyncService.cpp

    Description:
      Kernel Template Library (KTL): Async Service Implementation

    History:
      richhas          25-Jun-2012        Initial version.

--*/

#include "ktl.h"
#include "KAsyncService.h"

//*** Utility class used for internal Open and Close operations
class KAsyncServiceBase::OpenCloseContext : public KAsyncContextBase
{
    K_FORCE_SHARED(OpenCloseContext);
    
    void
    OnStart() override
    {
        // Override the automatic completion
    }

protected:
    friend class KAsyncServiceBase;
};

KAsyncServiceBase::OpenCloseContext::OpenCloseContext() {}
KAsyncServiceBase::OpenCloseContext::~OpenCloseContext() {}



//*** KAsyncServiceBase imp
KAsyncServiceBase::KAsyncServiceBase()
    :   _IsOpen(false),
        _OpenStatus(ktl::status::success),
        _CloseParent(nullptr),
        _IsOpenedGate(true, false),
        _OpenCompleted(false)
{
}

KAsyncServiceBase::~KAsyncServiceBase()
{
    KInvariant(_DeferredCloseState.load()._PendingActivities == 0);
}

//** Service Open logic
ktl::StatusCode
KAsyncServiceBase::StartOpen(      
    KAsyncContextBase* const ParentAsyncContext,
    OpenCompletionCallback CallbackPtr,
    KAsyncGlobalContext* const GlobalContextOverride)
{
    // Allocate all resources needed to succeed both an Open and Close - or fail the StartOpen
    OpenCloseContext::SPtr  closeContext;
    OpenCloseContext::SPtr  openContext = _new(KTL_TAG_ASYNC_SERVICE, GetThisAllocator()) OpenCloseContext();
    if (openContext == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode                status = openContext->Status();
    if (ktl::status::succeeded(status))
    {
        closeContext = _new(KTL_TAG_ASYNC_SERVICE, GetThisAllocator()) OpenCloseContext();
        if (closeContext == nullptr)
        {
            return ktl::status::insufficient_resources;
        }

        status = closeContext->Status();
    }

    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    K_LOCK_BLOCK(_ThisLock)
    {
        if (_IsOpen)
        {
            return ktl::status::sharing_violation;
        }
        _IsOpen = true;
    }
        
    KAssert(_OpenContext == nullptr);
    KAssert(_CloseContext == nullptr);
    KAssert(!_IsOpenedGate.IsSignaled());       // Closes will be held

    _OpenContext = std::move(openContext);
    _CloseContext = std::move(closeContext);
    _OpenCallback = CallbackPtr;
        
    // Start the open op - comps in parent's appt - see OnOpenCallback()
    _OpenContext->Start(ParentAsyncContext, KAsyncContextBase::CompletionCallback(this, &KAsyncServiceBase::OnOpenCallback));   
    AddRef();                   // #3 - Keep this svc instance alive until OnOpenCallback is called. 

    // Start the service
    KAsyncContextBase::Start(
        nullptr, 
        KAsyncContextBase::CompletionCallback(this, &KAsyncServiceBase::OnInternalCompletion), 
        GlobalContextOverride);

    return ktl::status::pending;
}

void
KAsyncServiceBase::OnStart()
{
    AcquireActivities(2);       // #1 hold actual completion until CompleteClose() is called or open fails
                                // #2 hold actual completion until CompleteOpen() is called 

    OnServiceOpen();            // Inform derivation it is being opened

    // Continues at CompleteOpen()
}

void
KAsyncServiceBase::OnServiceOpen()
{
    //* Default Imp
    CompleteOpen(ktl::status::success);
}

std::uint8_t
KAsyncServiceBase::CompleteOpen(ktl::StatusCode OpenStatus, void* OpenCompleteCtx)
{
    // May be called multiple times - first wins
    std::uint8_t     result = false;

    K_LOCK_BLOCK(_ThisLock)
    {
        if (_OpenCompleted)
        {
            return false;
        }

        _OpenCompleted = true;
    }

    // Can be called from any thread
    if (!ktl::status::succeeded(OpenStatus))
    {
        // Open failed - trigger completion of this service - prop status to OnInternalCompletion()

        // NOTE: OnInternalCompletion() will detect open is still pending (implying an open failure) and
        //       trigger completion of that open; continuing @ OnOpenCallback()

        result = KAsyncContextBase::Complete(
            CompletingCallback(this, &KAsyncServiceBase::OnUnsafeOpenCompleteCalled), 
            OpenCompleteCtx, 
            OpenStatus);

        ReleaseActivities();                // Reverse #1 in OnStart() - CompleteClose will not be called
    }
    else
    {
        // Open worked - inform continuation of StartOpen() caller of open completion (successfully)
        result = _OpenContext->Complete(
            CompletingCallback(this, &KAsyncServiceBase::OnUnsafeOpenCompleteCalled), 
            OpenCompleteCtx, 
            OpenStatus);

        // Continued @ OnOpenCallback()
    }

    KInvariant(result);             // Complete()s must succeed; API is locked

    ReleaseActivities();        // Reverse #2 in OnStart() - allow actual completion of this instance
    return true;
}

void
KAsyncServiceBase::OnOpenCallback(KAsyncContextBase* const Parent, KAsyncContextBase& OpenContext)
{
    // Continued from CompleteOpen() or OnInternalCompletion() because open failed

    KAssert(_OpenCompleted);

    // Open the API gate, set open status state, and call optional callback in StartOpen()'s Parent apt
    _OpenStatus = OpenContext.Status();
    if (ktl::status::succeeded(_OpenStatus))
    {
        _OpenStatus = ktl::status::success;
    }

    KInvariant(!_IsOpenedGate.IsSignaled());
    _IsOpenedGate.SetEvent();   // Unlock the API

    if (_OpenCallback)
    {
        _OpenCallback(Parent, *this, _OpenStatus);
    }

    Release();                      // reverse #3 in StartOpen() 

    // Warning: This instance state cannot be considered stable after this point
}   



//** Service Close logic
ktl::StatusCode
KAsyncServiceBase::StartClose(      
    KAsyncContextBase* const ParentAsyncContext,
    CloseCompletionCallback CallbackPtr)
{
    K_LOCK_BLOCK(_ThisLock)
    {
        if(!_IsOpen)
        {
            return ktl::status::unsuccessful;
        }
        _IsOpen = false;
    }

    AddRef();           // #4 Hold dtor'ing until OnCloseCallback() is completed - or an error (below)
    _CloseCallback = CallbackPtr;
    _CloseParent = ParentAsyncContext;

    if (GetOpenStatus() == ktl::status::pending)
    {
        // Open still active - delay the Close logic until open completes
        KAsyncEvent::WaitContext::SPtr      waitCtx;
        ktl::StatusCode        status = _IsOpenedGate.CreateWaitContext(KTL_TAG_ASYNC_SERVICE, GetThisAllocator(), waitCtx);
        if (ktl::status::succeeded(status))
        {
            waitCtx->StartWaitUntilSet(nullptr, KAsyncContextBase::CompletionCallback(this, &KAsyncServiceBase::OnCloseContinuation));
        }
        else
        {
            Release();      // reverse #4 - above
            return status;
        }

        return ktl::status::pending;
        // Continued @ OnCloseContinuation()
    }

    if (!KAsyncContextBase::Cancel())
    {
        // Open must have (or is in the process of being) failed
        ktl::StatusCode        status = GetOpenStatus();
        KInvariant(!ktl::status::succeeded(status));
        
        Release();      // reverse #4 - above
        return status;
    }

    return ktl::status::pending;
}

void
KAsyncServiceBase::OnCloseContinuation(KAsyncContextBase* const, KAsyncContextBase&)
{
    // Continued from StartClose()
    if (!KAsyncContextBase::Cancel())
    {
        // Open must have failed
        ktl::StatusCode        status = GetOpenStatus();
        KInvariant(!ktl::status::succeeded(status));

        // Cause open failure status to prop to the close callback
        _CloseContext->Start(_CloseParent, KAsyncContextBase::CompletionCallback(this, &KAsyncServiceBase::OnCloseCallback));
        KInvariant(_CloseContext->Complete(status));    // Cause OnCloseCallback to be invoked in closer's
                                                    // apt
        // Continued @ OnCloseCallback()

        // Warning: This instance state cannot be considered stable after this point
        return;
    }

    // Continued @ OnCancel()
}

void
KAsyncServiceBase::OnCancel()
{
    // Continued from StartClose() or OnCloseContinuation()

    if (_DeferredCloseState.load()._IsDeferredCloseEnabled)
    {
        OnDeferredClosing();        // Inform the derivation that it may start its internal deferred closure steps
    }

    _CloseContext->Start(_CloseParent, KAsyncContextBase::CompletionCallback(this, &KAsyncServiceBase::OnCloseCallback));

    ScheduleOnServiceClose();       // Inform the derivation to shutdown

    // Continued @ CompleteClose()
}

void KAsyncServiceBase::OnDeferredClosing()     // default
{
}

void
KAsyncServiceBase::OnServiceClose()             // default
{
    // Default Imp...
    CompleteClose(ktl::status::success);
}

std::uint8_t
KAsyncServiceBase::CompleteClose(ktl::StatusCode CloseStatus, void* CloseCompleteCtx)
{
    // Continued from OnCancel() or OnCloseContinuation()
    
    auto state = _DeferredCloseState.load();
    KInvariant((_CloseContext->Status() == ktl::status::pending) &&
               (!state._IsDeferredCloseEnabled || state._IsClosePending));

    // Can be called from any thread; also allows for multiple calls - first wins
    std::uint8_t     result = KAsyncContextBase::Complete(
        CompletingCallback(this, &KAsyncServiceBase::OnUnsafeCloseCompleteCalled), 
        CloseCompleteCtx, 
        CloseStatus);

    if (result)
    {
        ReleaseActivities();        // Reverse #1 in OnStart() - Enable continuation @ OnInternalCompletion()
    }

    return result;
}

void
KAsyncServiceBase::OnCloseCallback(KAsyncContextBase* const Parent, KAsyncContextBase& CloseContext)
{
    // Continued from OnInternalCompletion() or OnCloseContinuation()

    // Set open status state, call optional callback in StartOpen() Parent apt, and open the API gate
    if (_CloseCallback)
    {
        _CloseCallback(Parent, *this, CloseContext.Status());
    }

    Release();              // reverse #4 in StartClose()

    // Warning: This instance state cannot be considered stable after this point
}   


//** Common completion logic for the service instance
void
KAsyncServiceBase::OnInternalCompletion(KAsyncContextBase* const Parent, KAsyncContextBase& This)
{
    static_cast<void>(Parent);
    
    // Continued from CompleteClose() or CompleteOpen() because of a failed open
    KAssert(_OpenCompleted);
    KAssert(&This == this);
#if !DBG
    static_cast<void>(This);
#endif        

    // This logic guarentees (plus OnCloseCallback() and OnOpenCallback()) that this KAsyncServiceBase 
    // instance will be completed before the supplied Open/Close passed callback is called

    if (GetOpenStatus() == ktl::status::pending)
    {
        // Open is failing - complete the open context with status of failed service open
        KInvariant(_OpenContext->Complete(Status()));
        return;

        // Continued @ OnOpenCallback()
    }
    else
    {
        // Normal Close triggered completion
        // Inform continuation of StartClose() caller via OnCloseCallback()
        KInvariant(_CloseContext->Complete(Status()));
        return;

        // Continued @ OnCloseCallback()
    }
}

//** Service Reuse() imp
void
KAsyncServiceBase::OnReuse()
{
    _IsOpenedGate.ResetEvent();
    _CloseContext = nullptr;
    _OpenContext = nullptr;
    _IsOpen = false;
    _OpenCompleted = false;
    KInvariant(_DeferredCloseState.load()._PendingActivities == 0);
    _DeferredCloseState.store({});
    OnServiceReuse();
}

void
KAsyncServiceBase::OnServiceReuse()
{
}

ktl::StatusCode
KAsyncServiceBase::GetOpenStatus()
{
    return (!_IsOpenedGate.IsSignaled()) ? ktl::status::pending : _OpenStatus;
}

std::uint8_t
KAsyncServiceBase::IsOpen()
{
    std::uint8_t     result = false;

    K_LOCK_BLOCK(_ThisLock)
    {
        ktl::StatusCode    openStatus = GetOpenStatus();

        result = (openStatus != ktl::status::pending) && ktl::status::succeeded(openStatus) && _IsOpen;
    }

    return result;
}

void
KAsyncServiceBase::SetDeferredCloseBehavior()
{
    DeferredCloseState expected{};
    DeferredCloseState enabled{};
    enabled._IsDeferredCloseEnabled = true;
    KInvariant(_DeferredCloseState.compare_exchange_strong(expected, enabled));
}

// Test (DEBUG) only 
#if DBG
    std::int32_t volatile KAsyncServiceBase::Test_TryAcquireServiceActivitySpinCount = 0;
    std::int32_t volatile KAsyncServiceBase::Test_ScheduleOnServiceCloseSpinCount = 0;
    std::int32_t volatile KAsyncServiceBase::Test_ReleaseServiceActivitySpinCount = 0;
#endif


std::uint8_t
KAsyncServiceBase::TryAcquireServiceActivity()
{
    KInvariant(_DeferredCloseState.load()._IsDeferredCloseEnabled);

    if (TryAcquireActivities())
    {
        if (!IsOpen())
        {
            ReleaseActivities();
            return false;
        }

        // Try acquire ServiceActivity by incrementing _PendingActivities
        auto currentValue = _DeferredCloseState.load();
        for (;;)
        {
            if (currentValue._IsClosePending)
            {
                // Close is occuring
                ReleaseActivities();
                return false;
            }

            DeferredCloseState  newValue(currentValue);
            newValue._PendingActivities++;
            KAssert(newValue._PendingActivities > 0);

            if (_DeferredCloseState.compare_exchange_strong(currentValue, newValue)) { return true; }
#if DBG
            ++std::atomic_ref(Test_TryAcquireServiceActivitySpinCount);
#endif
        }
    }

    return false;
}

std::uint8_t
KAsyncServiceBase::ReleaseServiceActivity()
{
    auto currentValue = _DeferredCloseState.load();
    KInvariant(currentValue._IsDeferredCloseEnabled);

    // Release Service Activity by decrementing _PendingActivities; calling OnServiceClosed when
    // last release is done while _IsClosePending

    for (;;)
    {
        KInvariant(currentValue._PendingActivities > 0);

        DeferredCloseState  newValue(currentValue);
        newValue._PendingActivities--;

        if (_DeferredCloseState.compare_exchange_strong(currentValue, newValue)) { break; }
#if DBG
        ++std::atomic_ref(Test_ReleaseServiceActivitySpinCount);
#endif
    }

    ReleaseActivities();

    if (currentValue._IsClosePending && (currentValue._PendingActivities == 1))
    {
        OnServiceClose();
    }
    return (currentValue._PendingActivities == 1);
}

void
KAsyncServiceBase::ScheduleOnServiceClose()
{
    auto currentValue = _DeferredCloseState.load();
    if (currentValue._IsDeferredCloseEnabled)
    {
        // Set _IsClosePending; calling OnServiceClose() if no outstanding activities
        for (;;)
        {
            KInvariant(!currentValue._IsClosePending);

            DeferredCloseState  newValue(currentValue);
            newValue._IsClosePending = true;

            if (_DeferredCloseState.compare_exchange_strong(currentValue, newValue)) { break; }
#if DBG
            ++std::atomic_ref(Test_ScheduleOnServiceCloseSpinCount);
#endif
        }

        if (currentValue._PendingActivities > 0)
        {
            return;
        }
    }

    OnServiceClose();
}


//
// Service open/close synchronization implementation
//
KServiceSynchronizer::KServiceSynchronizer(std::uint8_t IsManualReset)
    :   _Event(IsManualReset, false),
        _CompletionStatus(ktl::status::success)
{
    _Callback.Bind(this, &KServiceSynchronizer::AsyncCompletion);
    SetConstructorStatus(_Event.Status());
}

KServiceSynchronizer::~KServiceSynchronizer() 
{
}

KAsyncServiceBase::OpenCompletionCallback
KServiceSynchronizer::OpenCompletionCallback()
{
    return _Callback;
}    

KAsyncServiceBase::CloseCompletionCallback
KServiceSynchronizer::CloseCompletionCallback()
{
    return _Callback;
}    

ktl::StatusCode
KServiceSynchronizer::WaitForCompletion(
    std::uint32_t TimeoutInMilliseconds,
    std::uint8_t* IsCompleted
    )
{
    std::uint8_t b = _Event.WaitUntilSet(TimeoutInMilliseconds);
    
    if (!b)
    {
        if (IsCompleted)
        {
            *IsCompleted = false;
        }
        
        return ktl::status::io_timeout;
    }
    else
    {        
        if (IsCompleted)
        {
            *IsCompleted = true;
        }
        
        return _CompletionStatus;
    }
}

void
KServiceSynchronizer::Reset()
{
    _Event.ResetEvent();
    _CompletionStatus = ktl::status::success;
}

void
KServiceSynchronizer::OnCompletion(
    KAsyncContextBase* const Parent,
    KAsyncServiceBase& CompletingOperationService)
{
    static_cast<void>(Parent);
    static_cast<void>(CompletingOperationService);
}

void
KServiceSynchronizer::AsyncCompletion(
    KAsyncContextBase* const Parent,
    KAsyncServiceBase& Service,
    ktl::StatusCode Status)
{
    _CompletionStatus = Status;
    OnCompletion(Parent, Service);
    
    _Event.SetEvent();
}    

#if defined(K_UseResumable)
//** CTOR/DTOR for Open/CloseAwaiter
namespace ktl
{
    namespace kservice
    {
        OpenAwaiter::OpenAwaiter() {}
        OpenAwaiter::~OpenAwaiter()
        {
            KInvariant(!_awaiterHandle);
        }

        CloseAwaiter::CloseAwaiter() {}
        CloseAwaiter::~CloseAwaiter()
        {
            KInvariant(!_awaiterHandle);
        }
    }
}
#endif

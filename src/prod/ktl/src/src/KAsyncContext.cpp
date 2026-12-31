/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    KAsyncContext.cpp

    Description:
      Kernel Template Library (KTL): Async Continuation and Lock Support Implementation

    History:
      richhas          23-Sep-2010         Initial version.

--*/

#include "ktl.h"
#include "KLinkList.h"
#include "KAsyncLock.h"
#include "KAsyncContext.h"

import std;

//*** KAsyncContextBase Implementation
//
// Non-inline implementation
bool
KAsyncContextBase::UnsafeCancelPendingAcquireLock() // TRUE if canceled
{
    // KAssert(_ThisLock.IsHeld());
    return ((_LockPtr != nullptr) && _LockPtr->CancelAcquire(this));
}

NOFAIL
KAsyncContextBase::KAsyncContextBase()
{
    _CurrentStateDispatcher = &KAsyncContextBase::InitializedStateDispatcher;
    KObject<KAsyncContextBase>::SetStatus(K_STATUS_NOT_STARTED);
    _PendingWorkCount = 0;
    _LocksHeld = 0;
    _LockPtr = nullptr;
    _ParentAsyncContextPtr = nullptr;
    InitializeWaitListEntry();
    this->_CurrentDispatchThreadId = std::thread::id{};
    {
        _ApartmentState = nullptr;
        _ExecutionState._KtlUsingSystemThreadPool = GetThisKtlSystem().GetDefaultSystemThreadPoolUsage();
        _ExecutionState._UsingSystemThreadPool = _ExecutionState._KtlUsingSystemThreadPool;
        _ExecutionState._DetachThreadOnCompletion = false;
    }
}

KAsyncContextBase::~KAsyncContextBase()
{
    KInvariant(IsReusable());
    {
        KInvariant(_ApartmentState == nullptr);
    }

}


//* Public API
ktl::StatusCode
KAsyncContextBase::Status()
{
    // Only expose real status when the instance is actually in a reuseable state - not active
    ktl::StatusCode result;

    {
        std::lock_guard guard(_ThisLock);
        if (IsReusable())
        {
            result = KObject<KAsyncContextBase>::Status();
        }
        else
        {
            result = ktl::status::pending;
        }
    }

    return result;
}

bool
KAsyncContextBase::Cancel()
{
    return ScheduleCancel();
}

void
KAsyncContextBase::Reuse()
{
    {
        std::lock_guard guard(_ThisLock);
        KInvariant(IsReusable());
        KInvariant(!IsAcquiringLock());
        KInvariant(!WaitListEntry().IsLinked());
        KInvariant(_ExecutionState.IsClear());
        KInvariant(_CompletionQueue.IsEmpty());
        KInvariant(_PendingWorkCount == 0);
        KInvariant(_ParentAsyncContextPtr == nullptr);

        // ** ChangeState
        _CurrentStateDispatcher = &KAsyncContextBase::InitializedStateDispatcher;
        KObject<KAsyncContextBase>::SetStatus(K_STATUS_NOT_STARTED);
        {
            KInvariant(_ApartmentState == nullptr);
            _ExecutionState._UsingSystemThreadPool = _ExecutionState._KtlUsingSystemThreadPool;
            _ExecutionState._DetachThreadOnCompletion = false;
        }
    }

    _CurrentDispatchThreadId = std::this_thread::get_id();
    OnReuse();
    _CurrentDispatchThreadId = std::thread::id{};
}

bool
KAsyncContextBase::IsInApartment()
{
    return std::this_thread::get_id() == _CurrentDispatchThreadId.load();
}

void
KAsyncContextBase::SetDefaultSystemThreadPoolUsage(bool OnOrOff)
{
    {
        std::lock_guard guard(_ThisLock);
        KInvariant(IsReusable());
        _ExecutionState._UsingSystemThreadPool = OnOrOff;
    }
}

bool
KAsyncContextBase::GetDefaultSystemThreadPoolUsage()
{
    return _ExecutionState._UsingSystemThreadPool;
}

void
KAsyncContextBase::SetDetachThreadOnCompletion(bool OnOrOff)
{
    {
        std::lock_guard guard(_ThisLock);
        KInvariant(IsInitializedState() || IsStarting() || IsOperatingState());
        _ExecutionState._DetachThreadOnCompletion = OnOrOff;
    }
}

bool
KAsyncContextBase::GetDetachThreadOnCompletion()
{
    return _ExecutionState._DetachThreadOnCompletion;
}


//* Derivation support API
void
KAsyncContextBase::Start(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ CompletionCallback CallbackPtr,
    /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride)
{
    KInvariant(KObject<KAsyncContextBase>::Status() == K_STATUS_NOT_STARTED);
    KAsyncGlobalContext* globalContext = GlobalContextOverride;

    AddRef();       // #1: As long as this instance is busy (not completed), keep it alive
    if (ParentAsyncContext != nullptr)
    {
        // Inform owner that a new sub op has started - down counted when Complete is called (indirectly)
        ParentAsyncContext->SubOpStarted();
        if (globalContext == nullptr)
        {
            // No Global context override supplied by caller - use the parent's global context
            globalContext = ParentAsyncContext->_GlobalContext.RawPtr();
        }
    }
    ScheduleStart(ParentAsyncContext, CallbackPtr, globalContext);
}

bool
KAsyncContextBase::Complete(/* [in] */ ktl::StatusCode Status)
{
    return ScheduleComplete(Status, nullptr, nullptr);
}

bool
KAsyncContextBase::Complete(
    /* [in][optional] */ CompletingCallback Callback,
    /* [in][optional] */ void* CallbackContext,
    /* [in] */ ktl::StatusCode Status)
{
    return ScheduleComplete(Status, Callback, CallbackContext);
}

void
KAsyncContextBase::AcquireLock(/* [in] */ KAsyncLock& LockRef, /* [in] */ LockAcquiredCallback AcquiredCallback)
{
    bool doScheduleComplete;

    {
        std::lock_guard guard(_ThisLock);
        KInvariant(IsOperatingState() || IsCompletingState());
        KInvariant(!IsAcquiringLock());
        KInvariant(!WaitListEntry().IsLinked());                    // WaitList entry must be used to queue
                                                                // this kasync on LockRef
        _LockPtr = &LockRef;
        _AcquiredLockCallback = AcquiredCallback;

        KInvariant(!_ExecutionState._AcquireLockRequested);
        _PendingWorkCount++;
        if ((doScheduleComplete = _LockPtr->AcquireLock(this)) == false)
        {
            _ExecutionState._AcquireLockRequested = true;       // Record we have posted an acquire lock
        }
    }

    if (doScheduleComplete)
    {
        // Got the lock during Acquire - must schedule our own completion.
        ScheduleLockAcquireCompletion();
        // BUG, richhas, xxxxxx, Consider adding an optional short circuit where AcquiredCallback is
        //                       dispatched directly from here when sync acquired happens.
    }
}

void
KAsyncContextBase::ReleaseLock(/* [in] */ KAsyncLock& LockRef)
{
    LockRef.ReleaseLock(this);
    std::int32_t result = --_LocksHeld;
    KInvariant(result >= 0);        // NOTE: this test assumes that the corresponding inc (#1) in
                                //       ScheduleLockAcquireCompletion() is done before
                                //       actually scheduling the lock completion in the SM.
}

bool
KAsyncContextBase::IsLockOwner(/* [in] */ KAsyncLock& LockRef)
{
    return LockRef.IsLockOwner(this);
}

bool
KAsyncContextBase::TryAcquireActivities(std::uint32_t NumberToAcquire)
{
    bool activityAcquired = false;

    {
        std::lock_guard guard(_ThisLock);
        if (IsOperatingState() || IsCompletingState() || IsStarting())
        {
            _PendingWorkCount += NumberToAcquire;
            activityAcquired = true;

        }
    }

    return activityAcquired;
}

void
KAsyncContextBase::AcquireActivities(std::uint32_t NumberToAcquire)
{
    bool activityAcquired = TryAcquireActivities(NumberToAcquire);
    KInvariant(activityAcquired);
}

bool
KAsyncContextBase::ReleaseActivities(std::uint32_t NumberToRelease)
{
    bool scheduleThread = false;
    bool result = false;

    {
        std::lock_guard guard(_ThisLock);
        KInvariant(IsOperatingState() || IsCompletingState() || IsStarting());
        KInvariant(_PendingWorkCount >= NumberToRelease);
        _PendingWorkCount -= NumberToRelease;
        result = (_PendingWorkCount == 0);

        // iif the sm (only in CompletingState) could be waiting for _PendingWorkCount -> 0;
        if (result && IsCompletingState())
        {
            // NOTE: Results (at least) in a NoEvent return from UnsafeGetNextEvent() in the
            //       CompletingStateDispatcher
            scheduleThread = UnsafeEnsureThread();
        }
    }

    if (scheduleThread)
    {
        ScheduleThreadPoolThread();
    }

    return result;
}

std::uint32_t
KAsyncContextBase::QueryActivityCount()
{
    return _PendingWorkCount;
}

KAsyncGlobalContext::SPtr&
KAsyncContextBase::GetGlobalContext()
{
    return _GlobalContext;
}

void
KAsyncContextBase::SetGlobalContext(KAsyncGlobalContext::SPtr GlobalContext)
{
    KInvariant( !_GlobalContext );
    _GlobalContext = std::move(GlobalContext);
}

KActivityId
KAsyncContextBase::GetActivityId()
{
    return KAsyncGlobalContext::GetActivityId(_GlobalContext);
}

// ReleaseApartment()  -- See in the dispatcher section


//* Derivation extension API: default implementation
void
KAsyncContextBase::OnStart()
{
    // Default to completeting as success
    Complete(ktl::status::success);
}

void
KAsyncContextBase::OnCancel()
{
}

void
KAsyncContextBase::OnReuse()
{
}

void
KAsyncContextBase::OnCompleted()
{
}

//* Private implementation
KAsyncContextBase::EventFlags::EventFlags()
{
    _StartPending = false;
    _CompletePending = false;
    _CancelPending = false;
    _WaitCompletePending = false;
    _AlertCompletePending = false;
    _CompletionDonePending = false;
}

KAsyncContextBase::ExecutionState::ExecutionState()
{
    _DispatcherState = Idle;
    _AcquireLockRequested = false;
    {
        _UsingSystemThreadPool = false;
        _KtlUsingSystemThreadPool = false;
        _DetachThreadOnCompletion = false;
    }
}

// scheduling primitives
void
KAsyncContextBase::ScheduleStart(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in] */ CompletionCallback CallbackPtr,
    /* [in][optional] */ KAsyncGlobalContext* const GlobalContext)
{
    bool scheduleThread = false;

    {
        std::lock_guard guard(_ThisLock);
        KInvariant(IsInitializedState());
        KInvariant(!_ExecutionState._StartPending);

        _ExecutionState._StartPending = true;
        SetStatus(ktl::status::pending);
        _ParentAsyncContextPtr = ParentAsyncContext;
        _CallbackPtr = CallbackPtr;
        if (!_GlobalContext)
        {
            _GlobalContext = GlobalContext;
        }

        scheduleThread = UnsafeEnsureThread();
    }
    if (scheduleThread)
    {
        ScheduleThreadPoolThread();
    }
}

bool
KAsyncContextBase::ScheduleCancel()
{
    bool scheduleThread = false;
    bool result = false;

    {
        std::lock_guard guard(_ThisLock);
        if (IsOperatingState() || IsStarting())
        {
            // Cancel can arrive after Start() but before the transition to Operating.
            result = true;
            _ExecutionState._CancelPending = true;
            scheduleThread = UnsafeEnsureThread();
        }
    }

    if (scheduleThread)
    {
        ScheduleThreadPoolThread();
    }

    return result;
}

bool
KAsyncContextBase::ScheduleComplete(
    /* [in] */ ktl::StatusCode CompletionStatus,
    /* [in][optional] */ CompletingCallback Callback,
    /* [in] */ void* CallbackContext)
{
    bool scheduleThread = false;
    bool result = false;

    {
        std::lock_guard guard(_ThisLock);
        if ((IsOperatingState() || IsStarting()) && !_ExecutionState._CompletePending)
        {
            // Only allow first Complete - ignore the rest
            _ExecutionState._CompletePending = true;
            SetStatus(CompletionStatus);
            scheduleThread = UnsafeEnsureThread();
            result = true;

            if (Callback)
            {
                Callback(CallbackContext);
            }
        }
    }

    if (scheduleThread)
    {
        ScheduleThreadPoolThread();
    }

    return result;
}

bool
KAsyncContextBase::ScheduleCompletionDone()
{
    bool scheduleThread = false;

    {
        std::lock_guard guard(_ThisLock);
        KInvariant(IsCompletionPendingState());
        KInvariant(!_ExecutionState._CompletionDonePending);
        _ExecutionState._CompletionDonePending = true;
        scheduleThread = UnsafeEnsureThread();
    }

    if (scheduleThread)
    {
        // Special case: The caller's thread is used to dispatch to the last state. This is always a
        // parent KAsyncContextBase because calls to this method by the current instance's state machine
        // would not cause thread scheduling because it would be in a Running state. This effectivly
        // makes the call to this method by a parent sync. This is due to the fact that the parent is
        // not informed of a sub-op completion until that sub-op is in an Idle state - see
        // CompletingStateDispatcher().

        {
            Dispatcher();
        }
    }
    return scheduleThread;
}

void
KAsyncContextBase::ScheduleLockAcquireCompletion()
{
    bool scheduleThread = false;

    ++_LocksHeld;          // (#1) See ReleaseLock()

    {
        std::lock_guard guard(_ThisLock);
        KInvariant(!_ExecutionState._WaitCompletePending);
        _ExecutionState._WaitCompletePending = true;
        if (_ExecutionState._DispatcherState == WaitingOnAcquireLock)
        {
            _ExecutionState._DispatcherState = Idle;
        }
        scheduleThread = UnsafeEnsureThread();
    }

    if (scheduleThread)
    {
        ScheduleThreadPoolThread();
    }
}

void
KAsyncContextBase::ScheduleSubOpCompletion(/* [in] */ KAsyncContextBase& CompletedSubOpContext)
{
    bool scheduleThread = false;

    {
        std::lock_guard guard(_ThisLock);
        KInvariant(!CompletedSubOpContext.WaitListEntry().IsLinked());
        _CompletionQueue.InsertBottom(CompletedSubOpContext.WaitListEntry());
        scheduleThread = UnsafeEnsureThread();
    }

    if (scheduleThread)
    {
        ScheduleThreadPoolThread();
    }
}

inline
KThreadPool&
KAsyncContextBase::GetThreadPool()
{
    {
        KtlSystem&  sys = GetThisKtlSystem();
        return (_ExecutionState._UsingSystemThreadPool ? sys.DefaultSystemThreadPool() : sys.DefaultThreadPool());
    }
}

void
KAsyncContextBase::ScheduleThreadPoolThread()
{
    // NOTE: The storage at _WaitListEntrySpace is overload between two different data structures
    //       - LinkListEntry and WorkItem. The space is used as a WorkItem only as long as the
    //       KAsyncContextBase instance is on the ThreadPool work item list waiting for a thread.
    //       To that end, this method formats _WaitListEntrySpace as a WorkItem just before the
    //       instance is queued as a work item (QueueWorkItem()) and then put back into a LinkListEntry
    //       format as the first action when the thread pool dispatches a thread - see Execute() below.

    // Free LinkListEntry stored in _WaitListEntrySpace
    KInvariant(!WaitListEntry().IsLinked());
    FreeWaitListEntry();

    // Format (construct) a WorkItem stored in _WaitListEntrySpace for use by thread pool
    InitializeWorkItemEntry();

    GetThreadPool().QueueWorkItem(WorkItemEntry(), true);
}

// Entry point from threadpool dispatch
void
KAsyncContextBase::WorkItem::Execute()
{
    KAsyncContextBase* thisPtr = KAsyncContextBase::KAsyncContextBasePtrFromWorkItemEntry(this);

    // Put LinkListEntry storage back - see ScheduleThreadPoolThread - and then dispatch
    thisPtr->FreeWorkItemEntry();
    thisPtr->InitializeWaitListEntry();
    KInvariant(!thisPtr->WaitListEntry().IsLinked());

    thisPtr->Dispatcher();
    // *** Access to 'this' is not safe from this point on given Dispatcher can
    //     indirectly cause destruction of the underlying instance.
}

// Main dispatcher for a KAsyncContextBase instance
void
KAsyncContextBase::Dispatcher()
{

    bool continueDispatching = false;
    do
    {
        continueDispatching = (this->*_CurrentStateDispatcher)(continueDispatching);
    } while (continueDispatching);

    // *** Access to 'this' is not safe from this point on given CompletedStateDispatcher() can
    //     indirectly cause destruction of the underlying instance.
}

//** A private imp class used by ReleaseApartment() to communicate that a dispatched thread
//   was hijacked out of the apartment - telling the thread that it has been relieved of
//   it dispatch duties - and that other threads may and can race with it.
class KAsyncContextBase::ApartmentState
{
private:
    friend class KAsyncContextBase;
    bool _ApartmentReleased;
    KAsyncContextBase*  _This;

public:
    __inline ApartmentState(KAsyncContextBase& This)
        :   _This(&This)
    {
        _ApartmentReleased = false;

        // Stuff a pointer to this - so ReleaseApartment() can indicate that it has been called
        KInvariant(This._ApartmentState == nullptr);
        This._ApartmentState = this;
    }

    __inline bool
    ApartmentWasReleased()
    {
        if (!_ApartmentReleased)
        {
            KInvariant(_This->_ApartmentState == this);
            _This->_ApartmentState = nullptr;
        }

        _This = nullptr;
        return _ApartmentReleased;
    }

    __inline
    ~ApartmentState()
    {
        KInvariant(_This == nullptr);
    }

private:
    ApartmentState();
};


// API to disassociate the current thread from the current asyn's appt
void
KAsyncContextBase::ReleaseApartment()
{
    bool scheduleThread = false;

    {
        std::lock_guard guard(_ThisLock);
        KInvariant(IsOperatingState() || IsCompletingState());
        KInvariant(IsInApartment());
        KInvariant(_ExecutionState._DispatcherState == Running);
        KInvariant((_ApartmentState != nullptr) && (_ApartmentState->_This == this) && !_ApartmentState->_ApartmentReleased);

        // Indicate ReleaseApartment() has been called
        _ApartmentState->_ApartmentReleased = true;

        // Free the appt use
        _ApartmentState = nullptr;
        _ExecutionState._DispatcherState = Idle;
        _CurrentDispatchThreadId = std::thread::id{};

        // if work to do, try and schedule a thread
        if (IsWorkPending())
        {
            scheduleThread = UnsafeEnsureThread();
            KInvariant(scheduleThread);
        }
    }

    KInvariant(GetThreadPool().DetachCurrentThread());      // Remove any pending work from the thread - now a free thread

    if (scheduleThread)
    {
        ScheduleThreadPoolThread();
    }
}


// Dispatchers for each possible state.
bool
KAsyncContextBase::InitializedStateDispatcher(/* [in] */ bool Continued)
{
    EventType       currentEvent;
    bool doOnStart = false;

    static_cast<void>(Continued);

    do
    {
        {
            std::lock_guard guard(_ThisLock);
            _ExecutionState._DispatcherState = Running;
            switch (currentEvent = UnsafeGetNextEvent())
            {
                case NoEvent:
                    break;

                case StartEvent:
                    //** Change State
                    doOnStart = true;
                    _CurrentStateDispatcher = &KAsyncContextBase::OperatingStateDispatcher;
                    break;

                default:
                    FailFast();     // Invalid Event type for this state
            }
        }

        if (doOnStart)
        {
            //** Start event received - dispatch to derivation
            _CurrentDispatchThreadId = std::this_thread::get_id();
            {
                ApartmentState  as(*this);
                OnStart();
                if (as.ApartmentWasReleased())
                {
                    // NOTE: "this" can't be assumed to be stable if the appt was released. The state of "this"
                    //       could have change many times
                    return false;
                }
            }
            _CurrentDispatchThreadId = std::thread::id{};

            return true;
        }
    } while (currentEvent != NoEvent);

    return false;
}

bool
KAsyncContextBase::OperatingStateDispatcher(/* [in] */ bool Continued)
{
    EventType       currentEvent;

    static_cast<void>(Continued);

    do
    {
        KAsyncLock*             lockPtr = nullptr;
        LockAcquiredCallback    acquiredLockCallback = nullptr;
        ktl::StatusCode                waitCompletionStatus = ktl::status::success;
        KAsyncContextBase*      completedSubOpContextPtr = nullptr;
        bool lockAcquireComplete = false;

        {
            std::lock_guard guard(_ThisLock);
            _ExecutionState._DispatcherState = Running;
            switch (currentEvent = UnsafeGetNextEvent())
            {
                case NoEvent:
                    break;

                case CancelEvent:
                    break;

                case CompleteEvent:
                    //** Change State
                    _CurrentStateDispatcher = &KAsyncContextBase::CompletingStateDispatcher;

                    // ensure any pending lock acquire is canceled (!if not owned or pending already!). This has imapct of eating
                    // a would-be alert if this was any event other than a Complete(). The app will not see a callback and thus
                    // won't re-issue what would be a violating Acquire(). This is the right behavior given no lock has been
                    // and we are leaving the operating state.
                    lockAcquireComplete = UnsafeCancelPendingAcquireLock();

                    _ExecutionState._CancelPending = false; // make sure no cancels get into the state machine past this state
                    break;

                case WaitAlertEvent:
                    KInvariant(IsAcquiringLock());
                    lockAcquireComplete = true;
                    waitCompletionStatus = ktl::status::alerted;
                    break;

                case WaitCompleteEvent:
                    KInvariant(IsAcquiringLock());
                    lockAcquireComplete = true;
                    waitCompletionStatus = ktl::status::success;
                    break;

                case SubOpCompleteEvent:
                {
                    // ensure any pending lock acquire is canceled (if not owned or pending already)
                    lockAcquireComplete = UnsafeCancelPendingAcquireLock();
                    if (lockAcquireComplete)
                    {
                        // Ignore sub-op completion - it will be picked up again - let the acquire process first
                        waitCompletionStatus = ktl::status::alerted;
                        currentEvent = WaitCompleteEvent;
                    }
                    else
                    {
                        KInvariant(!_CompletionQueue.IsEmpty());
                        completedSubOpContextPtr = KAsyncContextBasePtrFromWaitListEntry(&(_CompletionQueue.GetTop().Remove()));
                        KInvariant(_PendingWorkCount > 0);
                        _PendingWorkCount--;
                    }
                    break;
                }

                default:
                    FailFast();     // Invalid Event type for this state
            }

            if (lockAcquireComplete)
            {
                KInvariant((currentEvent == WaitAlertEvent) || (currentEvent == WaitCompleteEvent) || (currentEvent == CompleteEvent));

                // Snap lock acquire completion state locally - and release instance state
                lockPtr = _LockPtr;
                _LockPtr = nullptr;

                acquiredLockCallback = _AcquiredLockCallback;
                _AcquiredLockCallback.Reset();

                KInvariant(_PendingWorkCount > 0);
                _PendingWorkCount--;
            }
        }

        switch (currentEvent)
        {
            case CancelEvent:
                //** Dispatch OnCancel()
                _CurrentDispatchThreadId = std::this_thread::get_id();
                {
                    ApartmentState  as(*this);
                    OnCancel();
                    if (as.ApartmentWasReleased())
                    {
                        // NOTE: "this" can't be assumed to be stable if the appt was released. The state of "this"
                        //       could have change many times
                        return false;
                    }
                }
                _CurrentDispatchThreadId = std::thread::id{};
                break;

            case CompleteEvent:
                return true;         // continue with CompletingStateDispatcher

            case WaitAlertEvent:
            case WaitCompleteEvent:
            {
                if (acquiredLockCallback)
                {
                    //** Invoke derivation callback for lock acquire
                    _CurrentDispatchThreadId = std::this_thread::get_id();
                    {
                        ApartmentState  as(*this);
#pragma prefast(push)
#pragma prefast(disable:6011, "lockPtr must be non-null given AcquireLock()")
                        acquiredLockCallback(waitCompletionStatus == ktl::status::success, *lockPtr);
#pragma prefast(pop)
                        if (as.ApartmentWasReleased())
                        {
                            // NOTE: "this" can't be assumed to be stable if the appt was released. The state of "this"
                            //       could have change many times
                            return false;
                        }
                    }
                    acquiredLockCallback.Reset();
                    _CurrentDispatchThreadId = std::thread::id{};
                }

            break;
            }

            case SubOpCompleteEvent:
            {
                KInvariant(!acquiredLockCallback);

                _CurrentDispatchThreadId = std::this_thread::get_id();   // #1

                // Snap local completion refs and finish completion of the sub operation - must hold ref count past
                // ScheduleCompletionDone() call as it will cause the completing sub operation to release its self-
                // ref count.
#pragma prefast(push)
#pragma prefast(disable:6011, "completedSubOpContextPtr must be non-null given SubOpCompleteEvent logic in above switch statement")
                CompletionCallback      callbackPtr = completedSubOpContextPtr->_CallbackPtr;
#pragma prefast(pop)
                SPtr                    completedSubOpContextSPtr(completedSubOpContextPtr);

#pragma prefast(push)
#pragma prefast(disable:6011, "completedSubOpContextPtr must be non-null given SubOpCompleteEvent logic in above switch statement")
                if (!completedSubOpContextPtr->ScheduleCompletionDone())
#pragma prefast(pop)
                {
                    // For some reason the state machine (SM) of completedSubOpContextPtr was not in the right state and thus
                    // the ScheduleCompletionDone did not execute and guarantee that SM IsCompletedState() - meaning it would
                    // not be valid to call the callback.
                    FailFast();
                }

                completedSubOpContextPtr->OnCompleted();
                if (callbackPtr)
                {
                    {
                        ApartmentState  as(*this);
                        callbackPtr(this, *completedSubOpContextPtr);
                        if (as.ApartmentWasReleased())
                        {
                            // NOTE: "this" can't be assumed to be stable if the appt was released. The state of "this"
                            //       could have change many times
                            return false;
                        }
                    }
                }

                completedSubOpContextPtr = nullptr;
                completedSubOpContextSPtr.Reset();

                _CurrentDispatchThreadId = std::thread::id{};        // #1
                break;
            }
        }
    } while (currentEvent != NoEvent);

    return false;
}

bool
KAsyncContextBase::CompletingStateDispatcher(/* [in] */ bool Continued)
{
    // NOTE: This state behaves just like the OperatingState in terms of completion
    //       callbacks being invoked. The difference is Complete() and Cancel() calls
    //       will not be accepted while in this state.
    //
    //       This state is only exit when _PendingWorkCount == 0.
    //
    EventType           currentEvent;

    static_cast<void>(Continued);

    do
    {
        bool doStateChange = false;
        ktl::StatusCode                waitCompletionStatus = ktl::status::success;
        bool lockAcquireComplete = false;
        KAsyncLock*             lockPtr = nullptr;
        KAsyncContextBase*      completedSubOpContextPtr = nullptr;
        LockAcquiredCallback    acquiredLockCallback = nullptr;

        {
            std::lock_guard guard(_ThisLock);
            _ExecutionState._DispatcherState = Running;
            switch (currentEvent = UnsafeGetNextEvent())
            {
                case NoEvent:
                    if ((doStateChange = (_PendingWorkCount == 0)) == true)
                    {
                        // Override UnsafeGetNextEvent and keep the dispatcher locked
                        _ExecutionState._DispatcherState = Running;

                        //** Change State
                        _CurrentStateDispatcher = &KAsyncContextBase::CompletionPendingStateDispatcher;
                    }
                    break;

                case WaitCompleteEvent:
                    KInvariant(IsAcquiringLock());
                    lockAcquireComplete = true;
                    waitCompletionStatus = ktl::status::success;
                    break;

                case SubOpCompleteEvent:
                {
                    // ensure any pending lock acquire is canceled (if not owned or pending already)
                    lockAcquireComplete = UnsafeCancelPendingAcquireLock();
                    if (lockAcquireComplete)
                    {
                        // Ignore sub-op completion - it will be picked up again - let the acquire process first
                        waitCompletionStatus = ktl::status::alerted;
                        currentEvent = WaitCompleteEvent;
                    }
                    else
                    {
                        KInvariant(!_CompletionQueue.IsEmpty());
                        completedSubOpContextPtr = KAsyncContextBasePtrFromWaitListEntry(&(_CompletionQueue.GetTop().Remove()));
                        KInvariant(_PendingWorkCount > 0);
                        _PendingWorkCount--;
                    }
                    break;
                }

                default:
                    FailFast();     // Invalid Event type for this state
            }

            if (lockAcquireComplete)
            {
                KInvariant(currentEvent == WaitCompleteEvent);

                // Snap lock acquire completion state locally - and release instance state
                lockPtr = _LockPtr;
                _LockPtr = nullptr;

                acquiredLockCallback = _AcquiredLockCallback;
                _AcquiredLockCallback.Reset();

                KInvariant(_PendingWorkCount > 0);
                _PendingWorkCount--;
            }
        }

        switch (currentEvent)
        {
            case WaitCompleteEvent:
                if (acquiredLockCallback)
                {
                    //** Invoke derivation callback for lock acquire
                    _CurrentDispatchThreadId = std::this_thread::get_id();
                    {
                        ApartmentState  as(*this);
#pragma prefast(push)
#pragma prefast(disable:6011, "lockPtr must be non-null given AcquireLock()")
                        acquiredLockCallback(waitCompletionStatus == ktl::status::success, *lockPtr);
#pragma prefast(pop)
                        if (as.ApartmentWasReleased())
                        {
                            // NOTE: "this" can't be assumed to be stable if the appt was released. The state of "this"
                            //       could have change many times
                            return false;
                        }
                    }
                    acquiredLockCallback.Reset();
                    _CurrentDispatchThreadId = std::thread::id{};
                }
                break;

            case SubOpCompleteEvent:
            {
                KInvariant(!acquiredLockCallback);

                _CurrentDispatchThreadId = std::this_thread::get_id();   // #1

                // Snap local completion refs and finish completion of the sub operation - must hold ref count past
                // ScheduleCompletionDone() call as it will cause the completing sub operation to release its self-
                // ref count.
#pragma prefast(push)
#pragma prefast(disable:6011, "completedSubOpContextPtr must be non-null given SubOpCompleteEvent logic in above switch statement")
                CompletionCallback      callbackPtr = completedSubOpContextPtr->_CallbackPtr;
#pragma prefast(pop)
                SPtr                    completedSubOpContextSPtr(completedSubOpContextPtr);

                if (!completedSubOpContextPtr->ScheduleCompletionDone())
                {
                    // For some reason the state machine (SM) of completedSubOpContextPtr was not in the right state and thus
                    // the ScheduleCompletionDone did not execute and guarantee that SM IsCompletedState() - meaning it would
                    // not be valid to call the callback.
                    FailFast();
                }

                completedSubOpContextPtr->OnCompleted();
                if (callbackPtr)
                {
                    {
                        ApartmentState  as(*this);
                        callbackPtr(this, *completedSubOpContextPtr);
                        if (as.ApartmentWasReleased())
                        {
                            // NOTE: "this" can't be assumed to be stable if the appt was released. The state of "this"
                            //       could have change many times
                            return false;
                        }
                    }
                }

                completedSubOpContextPtr = nullptr;
                completedSubOpContextSPtr.Reset();

                _CurrentDispatchThreadId = std::thread::id{};        // #1
                break;
            }
        }

        if (doStateChange)
        {
            KInvariant(_PendingWorkCount == 0);
            KInvariant(_ExecutionState._DispatcherState == Running);

            if (_LocksHeld > 0)
            {
                // Derivation must have released all held KAsyncLocks at this point
                HandleOutstandingLocksHeldAtComplete(); // Defaults to fail fast
            }

            if (_ParentAsyncContextPtr == nullptr)
            {
                // For the case where there is no associated parent AsyncContext
                if (ScheduleCompletionDone())
                {
                    // ScheduleCompletionDone() indicated that it dispatched the CompletionDone event - which should
                    // never happen given that _ExecutionState._DispatcherState == Running (see NoEvent case above).
                    FailFast();
                }
            }
            return true;        // do state change but keep dispatching
        }
    } while (currentEvent != NoEvent);

    return false;
}

void
KAsyncContextBase::HandleOutstandingLocksHeldAtComplete()
{
    // NOTE: Only intented to be overridden by KAsyncLockContext implementation
    FailFast();
}

bool
KAsyncContextBase::CompletionPendingStateDispatcher(/* [in] */ bool Continued)
{
    EventType       currentEvent;
    do
    {
        {
            std::lock_guard guard(_ThisLock);
            _ExecutionState._DispatcherState = Running;
            switch (currentEvent = UnsafeGetNextEvent())
            {
                case NoEvent:
                    break;

                case CompletionDoneEvent:
                    //** Change State
                    _CurrentStateDispatcher = &KAsyncContextBase::CompletedStateDispatcher;
                    break;

                default:
                    FailFast();         // Invalid Event type for this state
            }
        }

        if (currentEvent == CompletionDoneEvent)
        {
            return true;                // do state change but keep dispatching
        }
    } while (currentEvent != NoEvent);

    if (Continued && (_ParentAsyncContextPtr != nullptr))
    {
        // We have drained the "event queue" on entry into this state and we now inform the parent AsyncContext this
        // sub-op is complete. By delaying this call till this point, we guarentee that the parent AsyncContext will
        // provide its thread to finish the completion sequence on this sub-op before the parent's completion callback
        // for this sub-op is called.
        // See: ScheduleCompletionDone()
        _ParentAsyncContextPtr->ScheduleSubOpCompletion(*this);
    }

    return false;
}

bool
KAsyncContextBase::CompletedStateDispatcher(/* [in] */ bool Continued)
{
    // NOTE: The only way out of this state is via a Reuse() call
    EventType       currentEvent;

    do
    {
        {
            std::lock_guard guard(_ThisLock);
            _ExecutionState._DispatcherState = Running;
            switch (currentEvent = UnsafeGetNextEvent())
            {
                case NoEvent:
                    break;

                default:
                    FailFast();     // Invalid Event type for this state
            }
        }

    } while (currentEvent != NoEvent);

    if (Continued)
    {
        // On entry to this state (Continued == true)...
        if (_ParentAsyncContextPtr == nullptr)
        {
            //** No parent KAsyncContextBase - allow for simple completion callback
            CompletionCallback  callbackPtr = _CallbackPtr;
            _CallbackPtr.Reset();

            std::thread::id currentThreadId = std::this_thread::get_id();
            _CurrentDispatchThreadId    = currentThreadId;

            OnCompleted();
            _GlobalContext.Reset();

            if (callbackPtr)
            {
                {
                    if (_ExecutionState._DetachThreadOnCompletion)
                    {
                        KInvariant(GetThreadPool().DetachCurrentThread());      // Remove any pending work from the thread - now a free thread
                    }
                }

                callbackPtr(nullptr, *this);
            }

            // Only invalidate the current Apt thread if the callbackPtr() call above did not cause a new thread to
            // be dispatched into this instance due to a Reuse(), Start*() sequence in that callback.
            _CurrentDispatchThreadId.compare_exchange_strong(currentThreadId, std::thread::id{});
        }
        else
        {
            // Parent will handle any callbacks... See: (Operating/Completing)StateDispatcher::SubOpCompleteEvent
            _ParentAsyncContextPtr = nullptr;
            _CallbackPtr.Reset();
            _GlobalContext.Reset();
        }

        PrivateOnFinalize();    // Finish completion sequence allowing a friend derivation to override.
                                // Such a friend derivation MUST call __super::PrivateOnFinalize().

        // ** NOTE: 'this' can't be assumed to be valid beyond this point given the underlying
        //          instance could have been destructed indirectly by PrivateOnFinalize().
    }
    return false;
}

void
KAsyncContextBase::PrivateOnFinalize()
{
    Release();          // See #1 in Start()
}

KAsyncContextBase::EventType
KAsyncContextBase::UnsafeGetNextEvent()
{
    // KAssert(_ThisLock.IsHeld());
    if (_ExecutionState._StartPending)                  // NOTE: StartPending MUST be decoded before all other
    {                                                   //       to guarentee the SM is in the Operating state
        _ExecutionState._StartPending = false;          //       before any other events will be processed
        return StartEvent;
    }
    else if (_ExecutionState._CompletePending)
    {
        _ExecutionState._CompletePending = false;
        return CompleteEvent;
    }
    else if (!_CompletionQueue.IsEmpty())
    {
        return SubOpCompleteEvent;
    }
    else if (_ExecutionState._WaitCompletePending)
    {
        _ExecutionState._WaitCompletePending = false;
        _ExecutionState._AcquireLockRequested = false;      // We saw a quick lock acquire
        return WaitCompleteEvent;
    }
    else if (_ExecutionState._AlertCompletePending)
    {
        _ExecutionState._AlertCompletePending = false;
        return WaitAlertEvent;
    }
    else if (_ExecutionState._CancelPending)
    {
        _ExecutionState._CancelPending = false;
        return CancelEvent;
    }
    else if (_ExecutionState._CompletionDonePending)
    {
        _ExecutionState._CompletionDonePending = false;
        return CompletionDoneEvent;
    }

    // All events drained - move the Dispatcher state to either waiting for acquire OR Idle
    if (_ExecutionState._AcquireLockRequested)
    {
        _ExecutionState._AcquireLockRequested = false;
        _ExecutionState._DispatcherState = WaitingOnAcquireLock;
    }
    else
    {
        _ExecutionState._DispatcherState = Idle;
    }
    return NoEvent;
}

ktl::StatusCode
KAsyncContextBase::CallbackAsyncContext(
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ CompletionCallback Completion)
/*++
 *
 * Routine Description:
 *      This routine generates a callback in the current KAsyncContextBase apartment.
 *      It allocates and starts an empty context which completes immedately.
 *
 * Arguments:
 *      Completion - The requestors callback routine.
 *
 * Return Value:
 *      Normally STATUS_PENDING
 *
 * Note:
 *
-*/
{
    KAsyncContextBase::SPtr context = _new(AllocationTag, GetThisAllocator()) KAsyncContextBase;

    if (!context)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        context.Reset();     // Cause destruction of object just created.
        return status;
    }

    //
    // This context will complete immediately
    //
    context->Start(this, Completion);
    return(ktl::status::pending);
}

//* Common support methods
void
KAsyncContextBase::FailFast()
{
    // BUG, richhas, xxxxxx, use real FailFast primitive
    KInvariant(false);
    std::uint8_t f = *((std::uint8_t*)0);
    f++;
}


//*** KAsyncLock implemenation
KAsyncLock::KAsyncLock()
{
}

KAsyncLock::~KAsyncLock()
{
    KInvariant(!_OwnerSPtr);
}

bool
KAsyncLock::AcquireLock(/* [in] */ KAsyncContextBase* RequesterPtr)
{
    bool acquired = false;

    {
        std::lock_guard guard(_ThisLock);
        if (_OwnerSPtr)
        {
            KInvariant(_OwnerSPtr.RawPtr() != RequesterPtr);   // Re-acquire not allowed
            _Waiters.InsertBottom(RequesterPtr->WaitListEntry());
            RequesterPtr->AddRef();             // #1
        }
        else
        {
            _OwnerSPtr = RequesterPtr;
            acquired = true;
        }
    }

    return acquired;
}

void
KAsyncLock::ReleaseLock(/* [in] */ KAsyncContextBase* RequesterPtr)
{
    KAsyncContextBase::SPtr oldOwner;
    KAsyncContextBase* newOwner = nullptr;

    {
        std::lock_guard guard(_ThisLock);
        // BUG, richhas, xxxxx, these next two lines should be replaced by an Detach/Attach() when available
        oldOwner = _OwnerSPtr;
        _OwnerSPtr.Reset();
        KInvariant(oldOwner.RawPtr() == RequesterPtr);     // Requester must be the owner
        #if !DBG
        static_cast<void>(RequesterPtr);
        #endif
        if (!_Waiters.IsEmpty())
        {
            // Take ref to listed waiter: see #1 in Acquire()
            // BUG, richhas, xxxxx, these next two lines should be replaced by an Attach() when available
            _OwnerSPtr = KAsyncContextBase::KAsyncContextBasePtrFromWaitListEntry(&(_Waiters.GetTop().Remove()));
            newOwner = _OwnerSPtr.RawPtr();
        }
    }

    if (newOwner)
    {
        // Inform new owner that it now owns the Lock - complete it's Acquire
        newOwner->ScheduleLockAcquireCompletion();

        // Release the ref at #1 in Acquire()
        newOwner->Release();
    }
}

bool
KAsyncLock::IsLockOwner(/* [in] */ KAsyncContextBase* RequesterPtr)
{
    bool isOwner = false;

    {
        std::lock_guard guard(_ThisLock);
        if (_OwnerSPtr.RawPtr() == RequesterPtr)
        {
            isOwner = true;
        }
        else
        {
            isOwner = false;
        }
    }

    return isOwner;
}

bool
KAsyncLock::CancelAcquire(/* [in] */ KAsyncContextBase* RequesterPtr)     // Returns TRUE if *RequesterPtr was Canceled
{
    // ASSUMPTION: RequesterPtr->_ThisLock is held by caller
    LinkListEntry*  requesterLinkEntryPtr = &RequesterPtr->WaitListEntry();
    bool doCancel = false;

    {
        std::lock_guard guard(_ThisLock);
        if ((((doCancel = RequesterPtr->UnsafeIsPendingLockAcquire(*this)) == true)
            && !(_OwnerSPtr && (_OwnerSPtr.RawPtr() == RequesterPtr))))

        {
            // RequesterPtr has pending lock acquire to this instance and this instance is not yet
            // owned by RequesterPtr - pull from the waiters list.
            KInvariant(requesterLinkEntryPtr->IsLinked());
            requesterLinkEntryPtr->Remove();
        }
    }

    if (doCancel)
    {
        // Release ref to listed waiter: see #1 in Acquire()
        RequesterPtr->Release();
        RequesterPtr = nullptr;
    }

    return doCancel;
}


//** KSharedAsyncLock::Handle implementation
KSharedAsyncLock::Handle::Handle()
{
}

KSharedAsyncLock::Handle::~Handle()
{
}

// Private imp class for KSharedAsyncLock::Handle
class KAsyncLockHandleImp : public KSharedAsyncLock::Handle
{
    K_FORCE_SHARED(KAsyncLockHandleImp);

public:
    KAsyncLockHandleImp(KSharedAsyncLock::SPtr Lock);

    void
    StartAcquireLock(
        KAsyncContextBase* const Parent,
        KAsyncContextBase::CompletionCallback Callback,
        KAsyncGlobalContext* const GlobalContext);

    void ReleaseLock();

private:
    void OnStart();
    void OnReuse();
    void LocalLockAcquiredCallback(std::uint8_t IsAcquired, KAsyncLock& Lock);
    void HandleOutstandingLocksHeldAtComplete();

private:
    KSharedAsyncLock::SPtr  _Lock;
    volatile bool _LockIsHeld;
    LockAcquiredCallback    _Callback;
};

ktl::StatusCode
KSharedAsyncLock::Create(/* [in] */ std::uint32_t AllocationTag, /* [in] */ KAllocator& Allocator, /* [out] */ KSharedAsyncLock::SPtr& Result)
//
// Public API - KAsyncLock.h - KSharedAsyncLock Factory
//
{
    Result = _new(AllocationTag, Allocator) KSharedAsyncLock();
    if (!Result)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode status = Result->Status();
    if (!ktl::status::succeeded(status))
    {
        Result.Reset();     // Cause destruction of object just created.
    }

    return status;
}

KSharedAsyncLock::KSharedAsyncLock()
{
}

KSharedAsyncLock::~KSharedAsyncLock()
{
}

ktl::StatusCode
KSharedAsyncLock::CreateHandle(
    /* [in] */ std::uint32_t AllocationTag,
    /* [out] */ Handle::SPtr& Result)
//
// Public API - KAsyncLock.h - KSharedAsyncLock::Handle Factory
//
{
    Result = _new(AllocationTag, GetThisAllocator()) KAsyncLockHandleImp(KSharedAsyncLock::SPtr(this));
    if (!Result)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode status = Result->Status();
    if (!ktl::status::succeeded(status))
    {
        Result.Reset();     // Cause destruction of object just created.
    }

    return status;
}

//* KAsyncLockHandleImp implementation
KAsyncLockHandleImp::KAsyncLockHandleImp(KSharedAsyncLock::SPtr Lock)
    :   _Lock(std::move(Lock)),
        _LockIsHeld(false)
{
    _Callback.Bind(this, &KAsyncLockHandleImp::LocalLockAcquiredCallback);
}

KAsyncLockHandleImp::~KAsyncLockHandleImp()
{
    KInvariant(!_LockIsHeld);
    _Lock.Reset();
}

void
KAsyncLockHandleImp::HandleOutstandingLocksHeldAtComplete()
//
// NOTE: This override allows this class to complete with locks still being held.
//       See KAsyncContextBase. Only this class is allowed to override
//       HandleOutstandingLocksHeldAtComplete().
{
}

void
KAsyncLockHandleImp::StartAcquireLock(
    KAsyncContextBase* const Parent,
    KAsyncContextBase::CompletionCallback Callback,
    KAsyncGlobalContext* const GlobalContext)
//
// Public API - KAsyncLock.h
//
{
    Start(Parent, Callback, GlobalContext);
}

void
KAsyncLockHandleImp::OnStart()
//
// Continuation from StartAcquireLock()
//
{
    KInvariant(!_LockIsHeld);                       // Caller did not call ReleaseLock();
    AcquireLock(*_Lock, _Callback);
}

void
KAsyncLockHandleImp::LocalLockAcquiredCallback(std::uint8_t IsAcquired, KAsyncLock& Lock)
//
// Continuation from OnStart()
//
// Called either because the _Lock was acquired OR Cancel() was called. A call to
// Cancel() (even without an OnCancel() imp) will cause a pending acquire to be
// alerted and thus IsAcquired will be FALSE.
//
{
    KAssert(&Lock == static_cast<KAsyncLock*>(&(*_Lock)));
#if !DBG
    static_cast<void>(Lock);
#endif

    KAssert(!_LockIsHeld);

    _LockIsHeld = IsAcquired;
    if (IsAcquired)
    {
        Complete(ktl::status::success);
    }
    else
    {
        // Would be caused because Cancel() was called when we are waiting for the lock
        Complete(ktl::status::cancelled);
    }
}

void
KAsyncLockHandleImp::OnReuse()
{
    // Caller did not call ReleaseLock();
    KInvariant(!_LockIsHeld);
}

void
KAsyncLockHandleImp::ReleaseLock()
//
// Public API - KAsyncLock.h
//
{
    KAssert(_LockIsHeld);
    KAsyncContextBase::ReleaseLock(*_Lock);     // KAsyncContextBase::ReleaseLock will FF if lock not held
    _LockIsHeld = false;
}


//*** KAsyncGlobalContext imp
KAsyncGlobalContext::KAsyncGlobalContext()
    : _ActivityId(0)
{
}

KAsyncGlobalContext::KAsyncGlobalContext( KActivityId ActivityId)
    : _ActivityId(ActivityId)

{
}

KActivityId
KAsyncGlobalContext::GetActivityId(
    /* [in][optional] */ KAsyncGlobalContext::SPtr GlobalContext
    )
/*++
 *
 * Routine Description:
 *      Gets the activity id an KAsyncGlobalContext.
 *
 * Arguments:
 *      GlobalContext - Pointer to an KGlobalContext which may be null.
 *
 * Return Value:
 *      Returns the Activity id in the global context or zero.
 *
 * Note:
 *      This is a static method becuase the GlobalContext can be null.
-*/
{

    if(GlobalContext == nullptr)
    {
        return(0);
    }

    return(GlobalContext->_ActivityId);
}

KAsyncGlobalContext::~KAsyncGlobalContext()
{
}


//*** KAsyncContextInterceptor implementation
ktl::StatusCode
KAsyncContextInterceptor::Create(
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ KAllocator& Allocator,
    /* [out] */ KSharedPtr<KAsyncContextInterceptor>& Context)
{
    Context = _new(AllocationTag, Allocator) KAsyncContextInterceptor();
    if (Context == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    return ktl::status::success;
}

KAsyncContextInterceptor::KAsyncContextInterceptor()
{
}

KAsyncContextInterceptor::~KAsyncContextInterceptor()
{
    KInvariant(_InterceptedAsync == nullptr);
}


ktl::TrackedMutex KAsyncContextInterceptor::gs_GlobalLock;

// Implement a "global" list of KAsyncContextInterceptors
KNodeList<KAsyncContextInterceptor>*
KAsyncContextInterceptor::UnsafeGetKAsyncContextInterceptors()
{
    KAssert(gs_GlobalLock.owned_by_current_thread());

    static bool volatile     isInitialized = false;
    static std::byte                   listStorage[sizeof(KNodeList<KAsyncContextInterceptor>)];

    KNodeList<KAsyncContextInterceptor>*   result = (KNodeList<KAsyncContextInterceptor>*)&listStorage[0];

    if (!isInitialized)
    {
        // Ctor in-place the list header first time thru
        result->KNodeList<KAsyncContextInterceptor>::KNodeList(FIELD_OFFSET(KAsyncContextInterceptor, _InterceptorsListEntry));
        isInitialized = true;
    }

    return result;
}

KAsyncContextInterceptor*
KAsyncContextInterceptor::FindInterceptor(KAsyncContextBase& ForIntercepted)
{
    KNodeList<KAsyncContextInterceptor>*    list = nullptr;
    KAsyncContextInterceptor*               nextEntry = nullptr;

    K_LOCK_BLOCK(gs_GlobalLock)
    {
        list = UnsafeGetKAsyncContextInterceptors();
        nextEntry = list->PeekHead();
        while (nextEntry != nullptr)
        {
            if (nextEntry->_InterceptedAsync == &ForIntercepted)
            {
                return nextEntry;
            }
            nextEntry = list->Successor(nextEntry);
        }
    }

    return nullptr;
}

void
KAsyncContextInterceptor::EnableIntercept(KAsyncContextBase& OnAsync)
{
    KInvariant(OnAsync.Status() == K_STATUS_NOT_STARTED);


    AddRef();           // #1 - Keep the instance alive while interception is active
    K_LOCK_BLOCK(gs_GlobalLock)
    {
        KInvariant((_InterceptorsListEntry.Flink == nullptr) && (_InterceptorsListEntry.Blink == nullptr));

        // Save OnAsync's v-table ptr; and insert this class's in it's place
        _SavedInterceptedVTablePtr = *((void**)(&OnAsync));
        *((void**)(&OnAsync)) = *((void**)this);

        _InterceptedAsync = &OnAsync;
        UnsafeGetKAsyncContextInterceptors()->AppendTail(this);
    }

	//
	// Extract callback addresses for the underlying async so we can forward calls to them
	//
	void** vtableArray = (void**)_SavedInterceptedVTablePtr;

	void* onStartCallback = (vtableArray[OnStartVtableOffset]);
	_OnStartCallback = (OnStartCallback)onStartCallback;

	void* onCancelCallback = (vtableArray[OnCancelVtableOffset]);
	_OnCancelCallback = (OnCancelCallback)onCancelCallback;

	void* onReuseCallback = (vtableArray[OnReuseVtableOffset]);
	_OnReuseCallback = (OnReuseCallback)onReuseCallback;

	void* onCompletedCallback = (vtableArray[OnCompletedVtableOffset]);
	_OnCompletedCallback = (OnStartCallback)onCompletedCallback;
}

void
KAsyncContextInterceptor::DisableIntercept()
{
    KInvariant(_InterceptedAsync->Status() != ktl::status::pending);

    // Put back the intercepted async's vtable ptr and remove this interceptor from the global list
    K_LOCK_BLOCK(gs_GlobalLock)
    {
        KInvariant((_InterceptorsListEntry.Flink != nullptr) && (_InterceptorsListEntry.Blink != nullptr));

        *((void**)_InterceptedAsync.RawPtr()) = _SavedInterceptedVTablePtr;
        _SavedInterceptedVTablePtr = nullptr;
        _InterceptedAsync = nullptr;

        UnsafeGetKAsyncContextInterceptors()->Remove(this);
    }
    Release();      // Reverse #1 in EnableIntercept
}

void
KAsyncContextInterceptor::ForwardOnStart()
{
	KAsyncContextBase* async = _InterceptedAsync.RawPtr();
	(_OnStartCallback)(async);
}

void
KAsyncContextInterceptor::ForwardOnCancel()
{
	KAsyncContextBase* async = _InterceptedAsync.RawPtr();
	(_OnCancelCallback)(async);
}

void
KAsyncContextInterceptor::ForwardOnReuse()
{
	KAsyncContextBase* async = _InterceptedAsync.RawPtr();
	(_OnReuseCallback)(async);
}

void
KAsyncContextInterceptor::ForwardOnCompleted()
{
	KAsyncContextBase* async = _InterceptedAsync.RawPtr();
	(_OnCompletedCallback)(async);
}

void
KAsyncContextInterceptor::OnStart()
{
    // NOTE: the 'this' is not pointing to a KAsyncContextInterceptor
    // Find the real "this"
    KAsyncContextInterceptor*   realThis = FindInterceptor(*this);
    KInvariant(realThis != nullptr);
    KAssert(this == realThis->_InterceptedAsync.RawPtr());

    realThis->OnStartIntercepted();
}

void
KAsyncContextInterceptor::OnCancel()
{
    // NOTE: the 'this' is not pointing to a KAsyncContextInterceptor
    // Find the real "this"
    KAsyncContextInterceptor*   realThis = FindInterceptor(*this);
    KInvariant(realThis != nullptr);
    KAssert(this == realThis->_InterceptedAsync.RawPtr());

    realThis->OnCancelIntercepted();
}

void
KAsyncContextInterceptor::OnCompleted()
{
    // NOTE: the 'this' is not pointing to a KAsyncContextInterceptor
    // Find the real "this"
    KAsyncContextInterceptor*   realThis = FindInterceptor(*this);
    KInvariant(realThis != nullptr);
    KAssert(this == realThis->_InterceptedAsync.RawPtr());

    realThis->OnCompletedIntercepted();
}

void
KAsyncContextInterceptor::OnReuse()
{
    // NOTE: the 'this' is not pointing to a KAsyncContextInterceptor
    // Find the real "this"
    KAsyncContextInterceptor*   realThis = FindInterceptor(*this);
    KInvariant(realThis != nullptr);
    KAssert(this == realThis->_InterceptedAsync.RawPtr());

    realThis->OnReuseIntercepted();
}

void
KAsyncContextInterceptor::HandleOutstandingLocksHeldAtComplete()
{
    // NOTE: the 'this' is not pointing to a KAsyncContextInterceptor
    KAsyncContextInterceptor*   realThis = FindInterceptor(*this);
    KInvariant(realThis != nullptr);
    KAssert(this == realThis->_InterceptedAsync.RawPtr());

    AddRef();
    {
        K_LOCK_BLOCK(gs_GlobalLock)
        {
            if (realThis->_SavedInterceptedVTablePtr != nullptr)
            {
                *((void**)this) = realThis->_SavedInterceptedVTablePtr;
            }
        }
        this->HandleOutstandingLocksHeldAtComplete();

        K_LOCK_BLOCK(gs_GlobalLock)
        {
            if (realThis->_SavedInterceptedVTablePtr != nullptr)
            {
                *((void**)this) = *((void**)realThis);
            }
        }
    }
    Release();
}

// This method support any "special" classes that trap PrivateOnFinalize - very few.
void
KAsyncContextInterceptor::PrivateOnFinalize()
{
    // NOTE: the 'this' is not pointing to a KAsyncContextInterceptor
    KAsyncContextInterceptor*   realThis = FindInterceptor(*this);

    // NOTE: the call to this method can race with calls to DisableIntercept() so realThis
    //       could be null
    AddRef();
    {
        K_LOCK_BLOCK(gs_GlobalLock)
        {
            if ((realThis != nullptr) && (realThis->_SavedInterceptedVTablePtr != nullptr))
            {
                KAssert(this == realThis->_InterceptedAsync.RawPtr());
                *((void**)this) = realThis->_SavedInterceptedVTablePtr;
            }
        }
        this->PrivateOnFinalize();

        K_LOCK_BLOCK(gs_GlobalLock)
        {
            if ((realThis != nullptr) && (realThis->_SavedInterceptedVTablePtr != nullptr))
            {
                *((void**)this) = *((void**)realThis);
            }
        }
    }
    Release();
}

//** KTL++ Support
#if defined(K_UseResumable)
//** CTOR/DTOR for StartAwaiter
namespace ktl 
{
    namespace kasync 
    {
        InplaceStartAwaiter::~InplaceStartAwaiter()
        {
            KInvariant(!_awaiterHandle);
        }

        StartAwaiter::~StartAwaiter()
        {
        }
    }

#if defined(K_UseResumableDbgExt)
    std::mutex      Task::promise_type::gs_GlobalLock;
    LinkListHeader              Task::promise_type::gs_List;

    std::mutex      PromiseCommon::gs_GlobalLock;
    LinkListHeader              PromiseCommon::gs_List;

    void Task::EnumActiveTasks(EnumCallback Callback)
    {
        K_LOCK_BLOCK(promise_type::gs_GlobalLock)
        {
            LinkListEntry*  next = &promise_type::gs_List.GetTop();
            while (!promise_type::gs_List.IsEndOfList(*next))
            {
                promise_type* pt = (promise_type*)(((char*)next) - offsetof(promise_type, _ListEntry));
                Callback(*pt);
                next = &next->GetNext();
            }
        }
    }

    void PromiseCommon::EnumActiveAwaitables(EnumCallback Callback)
    {
        K_LOCK_BLOCK(PromiseCommon::gs_GlobalLock)
        {
            LinkListEntry*  next = &PromiseCommon::gs_List.GetTop();
            while (!PromiseCommon::gs_List.IsEndOfList(*next))
            {
                PromiseCommon* pt = (PromiseCommon*)next;
                Callback(*pt);
                next = &next->GetNext();
            }
        }
    }
#endif
}
#endif

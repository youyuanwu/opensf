/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    KAsyncContext.cpp

    Description:
      Kernel Template Library (KTL): Async Continuation and Lock Support Implementation

    History:
      richhas          23-Sep-2010         Initial version.

--*/

module opensf.ktl.async;
import std;

bool K_ASYNC_SUCCESS(ktl::StatusCode status)
{
    if (!ktl::status::succeeded(status)) { return false; }
    ktl::Invariant(status == ktl::status::pending, "status == ktl::status::pending");
    return true;
}

// Private dispatcher helpers
bool
KAsyncContextBase::EventFlags::IsClear()
{
    return !(_StartPending
        || _CompletePending
        || _CancelPending
        || _WaitCompletePending
        || _AlertCompletePending
        || _CompletionDonePending);
}

bool
KAsyncContextBase::ExecutionState::IsClear()
{
    return !_AcquireLockRequested && EventFlags::IsClear();
}

bool
KAsyncContextBase::IsWorkPending()
{
    return _ExecutionState.IsWorkPending() || !_CompletionQueue.IsEmpty();
}

bool
KAsyncContextBase::UnsafeEnsureThread()
{
    bool threadNeeded = (_ExecutionState._DispatcherState != Runnable)
                        && (_ExecutionState._DispatcherState != Running);

    if (threadNeeded)
    {
        if ((_ExecutionState._DispatcherState == WaitingOnAcquireLock) && UnsafeCancelPendingAcquireLock())
        {
            ktl::Invariant(!_ExecutionState._AlertCompletePending, "!_ExecutionState._AlertCompletePending");
            _ExecutionState._AlertCompletePending = true;
        }

        ktl::Invariant(!WaitListEntry().IsLinked(), "!WaitListEntry().IsLinked()");    // Must not be linked
        _ExecutionState._DispatcherState = Runnable;
    }

    return threadNeeded;
}

// SubOps report in here as they Start()
void
KAsyncContextBase::SubOpStarted()
{
    _ThisLock.lock();
    {
        // Sub-ops can be started in any of the following states:
        ktl::Invariant(IsStarting() || IsOperatingState() || IsCompletingState(),
            "IsStarting() || IsOperatingState() || IsCompletingState()");
        _PendingWorkCount++;
    }
    _ThisLock.unlock();
}

// NOTE: This is "called" (inlined) only by KAsyncLock::CancelAcquire to which is ONLY called by
//       UnsafeCancelPendingAcquireLock(). This is done for the sake of modularity and lock order.
bool
KAsyncContextBase::UnsafeIsPendingLockAcquire(/* [in] */ KAsyncLock& ForLock)
{
    return IsAcquiringLock() && !_ExecutionState._WaitCompletePending && (_LockPtr == &ForLock);
}

bool
KAsyncContextBase::IsInitializedState()
{
    return _CurrentStateDispatcher == &KAsyncContextBase::InitializedStateDispatcher;
}

bool
KAsyncContextBase::IsStarting()
{
    return (IsInitializedState() && _ExecutionState._StartPending);
}

bool
KAsyncContextBase::IsOperatingState()
{
    return _CurrentStateDispatcher == &KAsyncContextBase::OperatingStateDispatcher;
}

bool
KAsyncContextBase::IsCompletingState()
{
    return _CurrentStateDispatcher == &KAsyncContextBase::CompletingStateDispatcher;
}

bool
KAsyncContextBase::IsCompletionPendingState()
{
    return _CurrentStateDispatcher == &KAsyncContextBase::CompletionPendingStateDispatcher;
}

bool
KAsyncContextBase::IsCompletedState()
{
    return _CurrentStateDispatcher == &KAsyncContextBase::CompletedStateDispatcher;
}

bool
KAsyncContextBase::IsReusable()
{
    return IsInitializedState() || IsCompletedState();
}

KAsyncContextBase*
KAsyncContextBase::KAsyncContextBasePtrFromWaitListEntry(/* [in] */ LinkListEntry* WaitListEntryPtr)
{
    static const std::size_t offsetOfWaitListEntry = (std::size_t)&(((KAsyncContextBase*)nullptr)->_WaitListEntrySpace);
    return (KAsyncContextBase*)(((std::byte*)WaitListEntryPtr) - offsetOfWaitListEntry);
}

KAsyncContextBase*
KAsyncContextBase::KAsyncContextBasePtrFromWorkItemEntry(/* [in] */ WorkItem* WorkItemEntryPtr)
{
    static const std::size_t offsetOfWorkItemEntry = (std::size_t)&(((KAsyncContextBase*)nullptr)->_WaitListEntrySpace);
    return (KAsyncContextBase*)(((std::byte*)WorkItemEntryPtr) - offsetOfWorkItemEntry);
}

bool
KAsyncContextBase::IsAcquiringLock()
{
    return _LockPtr != nullptr;
}

LinkListEntry&
KAsyncContextBase::WaitListEntry()
{
    return *reinterpret_cast<LinkListEntry*>(&_WaitListEntrySpace[0]);
}

KAsyncContextBase::WorkItem&
KAsyncContextBase::WorkItemEntry()
{
    return (*reinterpret_cast<KAsyncContextBase::WorkItem*>(&_WaitListEntrySpace[0]));
}

void
KAsyncContextBase::InitializeWaitListEntry()
{
    new(&_WaitListEntrySpace[0]) LinkListEntry();
}

void
KAsyncContextBase::FreeWaitListEntry()
{
    WaitListEntry().~LinkListEntry();
}

void
KAsyncContextBase::InitializeWorkItemEntry()
{
    new(&_WaitListEntrySpace[0]) WorkItem();
}

void
KAsyncContextBase::FreeWorkItemEntry()
{
    WorkItemEntry().~WorkItem();
}


bool
KAsyncContextBase::UnsafeCancelPendingAcquireLock() // TRUE if canceled
{
    return ((_LockPtr != nullptr) && _LockPtr->CancelAcquire(this));
}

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
    ktl::Invariant(IsReusable(), "IsReusable()");
    {
        ktl::Invariant(_ApartmentState == nullptr, "_ApartmentState == nullptr");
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
        ktl::Invariant(IsReusable(), "IsReusable()");
        ktl::Invariant(!IsAcquiringLock(), "!IsAcquiringLock()");
        ktl::Invariant(!WaitListEntry().IsLinked(), "!WaitListEntry().IsLinked()");
        ktl::Invariant(_ExecutionState.IsClear(), "_ExecutionState.IsClear()");
        ktl::Invariant(_CompletionQueue.IsEmpty(), "_CompletionQueue.IsEmpty()");
        ktl::Invariant(_PendingWorkCount == 0, "_PendingWorkCount == 0");
        ktl::Invariant(_ParentAsyncContextPtr == nullptr, "_ParentAsyncContextPtr == nullptr");

        // ** ChangeState
        _CurrentStateDispatcher = &KAsyncContextBase::InitializedStateDispatcher;
        KObject<KAsyncContextBase>::SetStatus(K_STATUS_NOT_STARTED);
        {
            ktl::Invariant(_ApartmentState == nullptr, "_ApartmentState == nullptr");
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
        ktl::Invariant(IsReusable(), "IsReusable()");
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
        ktl::Invariant(IsInitializedState() || IsStarting() || IsOperatingState(),
            "IsInitializedState() || IsStarting() || IsOperatingState()");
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
    ktl::Invariant(KObject<KAsyncContextBase>::Status() == K_STATUS_NOT_STARTED,
        "KObject<KAsyncContextBase>::Status() == K_STATUS_NOT_STARTED");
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
        ktl::Invariant(IsOperatingState() || IsCompletingState(), "IsOperatingState() || IsCompletingState()");
        ktl::Invariant(!IsAcquiringLock(), "!IsAcquiringLock()");
        ktl::Invariant(!WaitListEntry().IsLinked(), "!WaitListEntry().IsLinked()");                    // WaitList entry must be used to queue
                                                                // this kasync on LockRef
        _LockPtr = &LockRef;
        _AcquiredLockCallback = AcquiredCallback;

        ktl::Invariant(!_ExecutionState._AcquireLockRequested, "!_ExecutionState._AcquireLockRequested");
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
    ktl::Invariant(result >= 0, "result >= 0");        // NOTE: this test assumes that the corresponding inc (#1) in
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
    ktl::Invariant(activityAcquired, "activityAcquired");
}

bool
KAsyncContextBase::ReleaseActivities(std::uint32_t NumberToRelease)
{
    bool scheduleThread = false;
    bool result = false;

    {
        std::lock_guard guard(_ThisLock);
        ktl::Invariant(IsOperatingState() || IsCompletingState() || IsStarting(),
            "IsOperatingState() || IsCompletingState() || IsStarting()");
        ktl::Invariant(_PendingWorkCount >= NumberToRelease, "_PendingWorkCount >= NumberToRelease");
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
    ktl::Invariant(!_GlobalContext, "!_GlobalContext");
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
        ktl::Invariant(IsInitializedState(), "IsInitializedState()");
        ktl::Invariant(!_ExecutionState._StartPending, "!_ExecutionState._StartPending");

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
        ktl::Invariant(IsCompletionPendingState(), "IsCompletionPendingState()");
        ktl::Invariant(!_ExecutionState._CompletionDonePending, "!_ExecutionState._CompletionDonePending");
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
        ktl::Invariant(!_ExecutionState._WaitCompletePending, "!_ExecutionState._WaitCompletePending");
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
        ktl::Invariant(!CompletedSubOpContext.WaitListEntry().IsLinked(),
            "!CompletedSubOpContext.WaitListEntry().IsLinked()");
        _CompletionQueue.InsertBottom(CompletedSubOpContext.WaitListEntry());
        scheduleThread = UnsafeEnsureThread();
    }

    if (scheduleThread)
    {
        ScheduleThreadPoolThread();
    }
}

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
    ktl::Invariant(!WaitListEntry().IsLinked(), "!WaitListEntry().IsLinked()");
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
    ktl::Invariant(!thisPtr->WaitListEntry().IsLinked(), "!thisPtr->WaitListEntry().IsLinked()");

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
        ktl::Invariant(This._ApartmentState == nullptr, "This._ApartmentState == nullptr");
        This._ApartmentState = this;
    }

    __inline bool
    ApartmentWasReleased()
    {
        if (!_ApartmentReleased)
        {
            ktl::Invariant(_This->_ApartmentState == this, "_This->_ApartmentState == this");
            _This->_ApartmentState = nullptr;
        }

        _This = nullptr;
        return _ApartmentReleased;
    }

    __inline
    ~ApartmentState()
    {
        ktl::Invariant(_This == nullptr, "_This == nullptr");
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
        ktl::Invariant(IsOperatingState() || IsCompletingState(), "IsOperatingState() || IsCompletingState()");
        ktl::Invariant(IsInApartment(), "IsInApartment()");
        ktl::Invariant(_ExecutionState._DispatcherState == Running, "_ExecutionState._DispatcherState == Running");
        ktl::Invariant((_ApartmentState != nullptr) && (_ApartmentState->_This == this) && !_ApartmentState->_ApartmentReleased,
            "(_ApartmentState != nullptr) && (_ApartmentState->_This == this) && !_ApartmentState->_ApartmentReleased");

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
            ktl::Invariant(scheduleThread, "scheduleThread");
        }
    }

    ktl::Invariant(GetThreadPool().DetachCurrentThread(), "GetThreadPool().DetachCurrentThread()");      // Remove any pending work from the thread - now a free thread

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
                    ktl::Invariant(IsAcquiringLock(), "IsAcquiringLock()");
                    lockAcquireComplete = true;
                    waitCompletionStatus = ktl::status::alerted;
                    break;

                case WaitCompleteEvent:
                    ktl::Invariant(IsAcquiringLock(), "IsAcquiringLock()");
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
                        ktl::Invariant(!_CompletionQueue.IsEmpty(), "!_CompletionQueue.IsEmpty()");
                        completedSubOpContextPtr = KAsyncContextBasePtrFromWaitListEntry(&(_CompletionQueue.GetTop().Remove()));
                        ktl::Invariant(_PendingWorkCount > 0, "_PendingWorkCount > 0");
                        _PendingWorkCount--;
                    }
                    break;
                }

                default:
                    FailFast();     // Invalid Event type for this state
            }

            if (lockAcquireComplete)
            {
                ktl::Invariant((currentEvent == WaitAlertEvent) || (currentEvent == WaitCompleteEvent) || (currentEvent == CompleteEvent),
                    "(currentEvent == WaitAlertEvent) || (currentEvent == WaitCompleteEvent) || (currentEvent == CompleteEvent)");

                // Snap lock acquire completion state locally - and release instance state
                lockPtr = _LockPtr;
                _LockPtr = nullptr;

                acquiredLockCallback = _AcquiredLockCallback;
                _AcquiredLockCallback.Reset();

                ktl::Invariant(_PendingWorkCount > 0, "_PendingWorkCount > 0");
                _PendingWorkCount--;
            }
        }

        switch (currentEvent)
        {
            case NoEvent:
                break;

            case StartEvent:
            case CompletionDoneEvent:
                FailFast();
                break;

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
                ktl::Invariant(!acquiredLockCallback, "!acquiredLockCallback");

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
                    ktl::Invariant(IsAcquiringLock(), "IsAcquiringLock()");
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
                        ktl::Invariant(!_CompletionQueue.IsEmpty(), "!_CompletionQueue.IsEmpty()");
                        completedSubOpContextPtr = KAsyncContextBasePtrFromWaitListEntry(&(_CompletionQueue.GetTop().Remove()));
                        ktl::Invariant(_PendingWorkCount > 0, "_PendingWorkCount > 0");
                        _PendingWorkCount--;
                    }
                    break;
                }

                default:
                    FailFast();     // Invalid Event type for this state
            }

            if (lockAcquireComplete)
            {
                ktl::Invariant(currentEvent == WaitCompleteEvent, "currentEvent == WaitCompleteEvent");

                // Snap lock acquire completion state locally - and release instance state
                lockPtr = _LockPtr;
                _LockPtr = nullptr;

                acquiredLockCallback = _AcquiredLockCallback;
                _AcquiredLockCallback.Reset();

                ktl::Invariant(_PendingWorkCount > 0, "_PendingWorkCount > 0");
                _PendingWorkCount--;
            }
        }

        switch (currentEvent)
        {
            case NoEvent:
                break;

            case StartEvent:
            case CompleteEvent:
            case CancelEvent:
            case WaitAlertEvent:
            case CompletionDoneEvent:
                FailFast();
                break;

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
                ktl::Invariant(!acquiredLockCallback, "!acquiredLockCallback");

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
            ktl::Invariant(_PendingWorkCount == 0, "_PendingWorkCount == 0");
            ktl::Invariant(_ExecutionState._DispatcherState == Running,
                "_ExecutionState._DispatcherState == Running");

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
                        ktl::Invariant(GetThreadPool().DetachCurrentThread(),
                            "GetThreadPool().DetachCurrentThread()");      // Remove any pending work from the thread - now a free thread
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
    KAsyncContextBase::SPtr context = new (AllocationTag, GetThisAllocator()) KAsyncContextBase;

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
    ktl::Invariant(false, "false");
    std::abort();
}


//*** KAsyncLock implemenation
KAsyncLock::KAsyncLock()
{
}

KAsyncLock::~KAsyncLock()
{
    ktl::Invariant(!_OwnerSPtr, "!_OwnerSPtr");
}

bool
KAsyncLock::AcquireLock(/* [in] */ KAsyncContextBase* RequesterPtr)
{
    bool acquired = false;

    {
        std::lock_guard guard(_ThisLock);
        if (_OwnerSPtr)
        {
            ktl::Invariant(_OwnerSPtr.RawPtr() != RequesterPtr, "_OwnerSPtr.RawPtr() != RequesterPtr");   // Re-acquire not allowed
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
        ktl::Invariant(oldOwner.RawPtr() == RequesterPtr, "oldOwner.RawPtr() == RequesterPtr");     // Requester must be the owner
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
            ktl::Invariant(requesterLinkEntryPtr->IsLinked(), "requesterLinkEntryPtr->IsLinked()");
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

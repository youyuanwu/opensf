/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    opensf.ktl.async

    Description:
      Kernel Template Library (KTL): Async Continuation Support Definitions

    History:
      richhas          23-Sep-2010         Initial version.
      richhas          01-Aug-2016         Added Co-routine support

--*/

export module opensf.ktl.async;
import std;
export import opensf.ktl.system;

// These test derivations are defined outside the module.
extern "C++" {
    class KAsyncLockContext;
    class KAsyncContextTestDerivation;
}

export {

class KAsyncLock;


//
// The following class defines the type used to identify transactions or related
// events accross components.
//

class KActivityId : public KStrongType<KActivityId, std::uint64_t>
{
public:
    using KStrongType::KStrongType;

    KActivityId()
    {
        _Value = 0;
    }
};

//** KAsyncContextBase related definitions

inline constexpr std::uint64_t KAsyncGlobalContextTypeName = K_MAKE_TYPE_TAG('txtG', 'nysA');

class KAsyncGlobalContext : public KObject<KAsyncGlobalContext>, public KShared<KAsyncGlobalContext>, public KTagBase<KAsyncGlobalContext, KAsyncGlobalContextTypeName>
{
    friend class KShared<KAsyncGlobalContext>;
    friend void ::_delete<KAsyncGlobalContext>(KAsyncGlobalContext*);

protected:
    KAsyncGlobalContext();
    KAsyncGlobalContext(KAsyncGlobalContext const&) = delete;
    KAsyncGlobalContext& operator=(KAsyncGlobalContext const&) = delete;
    virtual ~KAsyncGlobalContext();

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<KAsyncGlobalContext>;
    using CSPtr = KSharedPtr<KAsyncGlobalContext const>;

private:
    const KActivityId _ActivityId;

protected:

    KAsyncGlobalContext( KActivityId ActitityId);

public:

    //
    // Becuase GlobalContext is generally optional and therefore sometimes NULL
    // ActivityId must be accessed via this static function.
    //

    static KActivityId
    GetActivityId( /* [in][optional] */ KAsyncGlobalContext::SPtr const GlobalContext );

};

inline constexpr std::uint64_t KAsyncContextBaseTypeName = K_MAKE_TYPE_TAG('esaB', 'nysA');

class KAsyncContextBase : public KObject<KAsyncContextBase>, public KShared<KAsyncContextBase>, public KTagBase<KAsyncContextBase, KAsyncContextBaseTypeName>
{
    friend class KShared<KAsyncContextBase>;
    friend void ::_delete<KAsyncContextBase>(KAsyncContextBase*);

protected:
    KAsyncContextBase();
    KAsyncContextBase(KAsyncContextBase const&) = delete;
    KAsyncContextBase& operator=(KAsyncContextBase const&) = delete;
    virtual ~KAsyncContextBase();

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<KAsyncContextBase>;
    using CSPtr = KSharedPtr<KAsyncContextBase const>;

    // Override of KObject<>Status()
    //
    // Returns: Status of the object. If some status other than K_STATUS_NOT_STARTED or STATUS_PENDING,
    //          means that the instance is guarenteed to be in a Completed state. This guarentee allows
    //          for reliable Status() polling scenarios.
    //
    ktl::StatusCode
    Status();

    // Send a OnCancel() "signal" to the derivation implementation
    //
    // Only useful while in a non-completing state - ignored in all other states.
    // This can cause an outstanding AcquireLock() to be completed with !LockAcquiredCallback.IsAcquired.
    //
    // Returns: TRUE if the cancel request was accepted by the internal state machine.
    //
    // Can be called from any thread
    //
    bool
    Cancel();

    // Reset the instance for another operation
    //
    // Only valid while in a completed state - failfast in all other states.
    //
    // Can be called from any thread
    //
    void
    Reuse();

    typedef KDelegate<void(
        KAsyncContextBase* const,           // Parent; can be nullptr
        KAsyncContextBase&                  // CompletingSubOp
        )> CompletionCallback;

    // Return the (optional) KAsyncGlobalContext associated with the current KAsyncContextBase instance.
    //
    // Returns either the parent's KAsyncGlobalContext or the override passed to Start()
    //
    // NOTE: will return an empty SPtr once completion has occured.
    //
    KAsyncGlobalContext::SPtr&
    GetGlobalContext();

    // Override the KAsyncGlobalContext associated with a KAsyncContextBase instance
    void
    SetGlobalContext(KAsyncGlobalContext::SPtr GlobalContext);

    // Return the activity id from the KAsyncGlobalContext if there is one.
    KActivityId
    GetActivityId();

    // Determine if calling thread is executing within the current KAsyncContextBase apartment
    bool
    IsInApartment();

    // Generate a callback in the current KAsyncContextBase apartment.
    ktl::StatusCode
    CallbackAsyncContext(/* [in] */ std::uint32_t AllocationTag, /* [in] */ CompletionCallback Completion);


    //* Advanced threading behavior control API

    // Control which Thread Pool the current async uses to schedule worker threads for itself.
    //
    //      By default an async obtains its thread pool (ktl-dedicated or system) from the KtlSystem instance with
    //      which it resides - see KtlSystem::SetDefaultSystemThreadPoolUsage(). Typically, if needed, the default
    //      thread pool is set just before calling a derivation's Start*() method or by the derivation during Reuse().
    //
    //      The KtlSystem::SetDefaultSystemThreadPoolUsage() value is captured during ctor of a KAsyncContextBase.
    //
    //  NOTE: Only valid while in a Initialized state - failfast in all other states.
    //
    void
    SetDefaultSystemThreadPoolUsage(bool OnOrOff);

    bool
    GetDefaultSystemThreadPoolUsage();

    // Control the detachment behavior of the completion callback thread
    //
    // KTL defaults to the assumption completion callbacks (see Start()) will do very little work and not block the thread.
    // This default favors performance. There are cases where the behavior of the callback is not known or the user of an async
    // which supplies the callback knows it will keep the thread for its extended use. By using this API the default behavior
    // can be changed by the derivation or user of an async. When set TRUE the callback (system TP only) thread is detached
    // from the threadpool and the async (like ReleaseApartment()) just before the callback.
    //
    //  Default value: FALSE; set FALSE on each Reuse().
    //
    //  NOTES:
    //      - This feature only works for non-parent bound cycles (Start-Complete-Reuse). Parent provided completion callbacks
    //        can use ReleaseApartment() to free up the callback thread for abritrary use.
    //      - This option can only be used with the system thread pool or a fail fast will occur.
    //        See: KThreadPool::DetachCurrentThread()
    //      - Can only be set while in a Initialized or Operating states - failfast in all other states
    //
    void
    SetDetachThreadOnCompletion(bool OnOrOff);

    bool
    GetDetachThreadOnCompletion();


protected:
    // Derivation support API

    typedef KDelegate<void(
        std::uint8_t,                            // IsAcquired
        KAsyncLock&                         // LockAttempted
        )> LockAcquiredCallback;

    typedef KDelegate<void(
        void*                               // Context
        )> CompletingCallback;

    // Start the state machine for a new operation
    //
    // Only useful while in an initialized state - failfast in all other states.
    // This will result in an eventual OnStart() call to the derivation.
    //
    // Parameters:
    //      ParentAsyncContext    - A pointer to an optional parent KAsyncContextBase instance that is to
    //                              receive and dispatch completions thru. The value of this parameter
    //                              may be nullptr to disable the parent relationship. A referenced parent
    //                              will not complete as long as any reference child (aka SubOp) instances
    //                              are not completed.
    //
    //      CallbackPtr           - Optional completion callback. This function will be called when the instance enters
    //                              the completed state. NOTE: even if CallbackAsyncContext is empty, this callback will
    //                              still be called.
    //
    //      GlobalContextOverride - Optional pointer to a KAsyncGlobalContext derivation for the current operation. If one
    //                              is not supplied and their is a Parent, that parent's global context pointer will be
    //                              used. Access to the current operation's KAsyncGlobalContext is made available to the
    //                              derivation via GetGlobalContext - see below.
    //
    // Can be called from any thread. The object is Addref()'d to support an independent instance model. This self ref-count is
    // released immediately after parent (or independent) completion callback is called.
    //
    void
    Start(
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ CompletionCallback CallbackPtr,
        /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr);

    // Signal current operation completion
    //
    // Only useful while in an operating state.
    // This call will result in an eventual call to *CallbackPtr once all sub-operations referencing this instance are complete.
    // Also if a AcquireLock() is outstanding (not observed by the derivation), it will be canceled and if needed Signaled
    // automatically.
    //
    // Parameters:
    //      Status - resulting status - stored in _Status
    //
    // Returns:
    //      TRUE  - Call caused completion
    //      FALSE - Already completing - call ignored
    //
    // Can be called from any thread
    //
    bool
    Complete(/* [in] */ ktl::StatusCode Status);

    // Additional Parameters:
    //      Callback - called iif a TRUE would be returned
    //      CallbackContext - value pass to Callback if called
    //
    //      NOTE: When Callback is invoked, an internal spinlock is being held within the Complete() logic - use at your own risk
    //
    bool
    Complete(/* [in][optional] */ CompletingCallback Callback, /* [in][optional] */ void* CallbackContext, /* [in] */ ktl::StatusCode Status);

    // Attempt to acquire ownership of an KAsyncLock instance
    //
    // Only useful while in an operational OR completing state - failfast in all other states.
    // This will result in an eventual callback to the derivation indicating if the lock was acquired. Several conditions can cause
    // completion of an acquire attempt indicating that the lock was not acquired: Cancel(), Complete(), or any sub-operation
    // completion. Only one AcquireLock() attempt may be outstanding at a time.
    //
    // Parameters:
    //      LockRef          - Reference to lock to be acquired.
    //      AcquiredCallback     - completion callback - callback is only called from a "safe thread"
    //
    // Can be called from any thread BUT from within the apartment of the current KAsyncContextBase instance.
    //
    void
    AcquireLock(/* [in] */ KAsyncLock& LockRef, /* [in] */ LockAcquiredCallback AcquiredCallback);

    // Release ownership of an KAsyncLock instance
    //
    // Parameters:
    //      LockRef          - Reference to lock to be released.
    //
    // Can be called from any thread
    //
    void
    ReleaseLock(/* [in] */ KAsyncLock& LockRef);

    // Test if this KAsyncContextBase instance is the owner of a KAsyncLock instance
    //
    // Parameters:
    //      LockRef          - Reference to lock to be tested.
    //
    // Returns:
    //      TRUE  - This KAsyncContextBase instance owns the specified lock.
    //      FALSE - This KAsyncContextBase instance does not own the specified lock.
    //
    // Can be called from any thread
    //
    bool
    IsLockOwner(/* [in] */ KAsyncLock& LockRef);

    // Try to increment the outstanding Activity Count for the instance
    //
    // If this instance is in an operational, completing, or starting state, the desired Activity Count will be acquired and this method returns TRUE.
    // In all other cases, this method returns FALSE.
    //
    // Parameters:
    //      NumberToAcquire     - Value to increment outstanding Activity Count by
    //
    // Can be called from any thread
    //
    bool
    TryAcquireActivities(std::uint32_t NumberToAcquire = 1);

    // Increment the outstanding Activity Count for the instance
    //
    // Only useful while in an operational, completing, or starting state - failfast in all other states.
    //
    // Parameters:
    //      NumberToAcquire     - Value to increment outstanding Activity Count by
    //
    // Can be called from any thread
    //
    void
    AcquireActivities(std::uint32_t NumberToAcquire = 1);

    // Decrement the outstanding Activity Count for the instance
    //
    // Only useful while in an operational, completing, or starting state - failfast in all other states.
    //
    // Parameters:
    //      NumberToRelease     - Value to decrement outstanding Activity Count by
    //
    // Returns:
    //      TRUE                - If the outstanding Activity Count reached zero during this operation
    //
    // Can be called from any thread
    //
    bool
    ReleaseActivities(std::uint32_t NumberToRelease = 1);

    // Keep completion pending across a synchronous operation, including early returns.
    class ScopedActivity
    {
    public:
        explicit ScopedActivity(KAsyncContextBase& owner)
            : _Owner(owner.TryAcquireActivities() ? &owner : nullptr) {}
        ScopedActivity(ScopedActivity const&) = delete;
        ScopedActivity& operator=(ScopedActivity const&) = delete;
        ~ScopedActivity() { if (_Owner) { _Owner->ReleaseActivities(); } }
        explicit operator bool() const { return _Owner != nullptr; }

    private:
        KAsyncContextBase* _Owner;
    };

    // Return the current value of the outstanding Activity Count for the instance
    std::uint32_t
    QueryActivityCount();

    // Release the current KAsync's apartment.
    //
    //      After this call returns, the calling thread is no longer executing within the async's
    //      single threaded apartment. This implies a logic fork where the another thread may be
    //      executing in parallel to the current thread. When used in combination with the ability
    //      to use the System thread pool - see SetDefaultSystemThreadPoolUsage() - aribitrary actions
    //      such as suspending of the thread on sync objects.
    //
    //      Releasing an async's appartment implies detaching the caller's thread from the thread pool
    //      if using the system thread pool - See: KThreadPool::DetachCurrentThread().
    //
    //  NOTE: It is only valid to call this method while the current async is in the Operating or Completing
    //        states (e.g. OnStart(), OnCancel(), LockAcquiredCallback, or sub-op completion) or
    //        a FAILFAST will occur.
    //
    void
    ReleaseApartment();

protected:
    // Derivation extension API: These methods and any callbacks provided to sub-operations and AcquireLock() are dispatched
    // one-at-a-time. Meaning that the derivation implementation does not have to be concerned with race conditions.

    // Derivation should start its current operational activity (eg sub-ops, low-level system service usage, acquiring locks,...).
    //
    // Default Behavior: Complete(STATUS_SUCCESS) is called.
    //
    virtual void
    OnStart();

    // Derivation should stop and complete its current operational activity at fast as possible.
    //
    // Default Behavior: None.
    //
    virtual void
    OnCancel();

    // Reuse() has been called.
    //
    // The derivation should release all internal resources related to its last operation and prepare
    // for another operation. The instance should be in the same state upon return from this call as
    // if a freshly constructed instance.
    //
    // Default Behavior: none.
    //
    virtual void
    OnReuse();

    // Inform the derivation that the current instance has entered its Completed state.
    //
    // The derivation can use this optional method to do any final cleanup work related to the current
    // operation cycle. This method is called just before a Start()-supplied completion callback
    // is called. This means that the implementation of this method has full access to the current
    // instance's state.
    //
    // NOTE: This method is called in the Apartment of the parent if one was supplied and the
    //       current instance. In either case it is safe to access the current instance's state.
    //
    virtual void
    OnCompleted();

private:
    //** Friend Derivation Class Extension API
    //   Only these special friend classes should override these private virtual methods.
    //   They are not for general use!!!
    friend class KAsyncLockContext;
    friend class KAsyncContextTestDerivation;

    virtual void
    FailFast();

    virtual void
    HandleOutstandingLocksHeldAtComplete();

    virtual void
    PrivateOnFinalize();

private:
    friend class KAsyncLock;
    using KObject<KAsyncContextBase>::Status;           // Trap calls to KObject::Status() into KAsyncContextBase::Status()
    using KObject<KAsyncContextBase>::SetStatus;        // Disallow derivation use of SetStatus() - must use Complete()

    // The KAsyncContextBase state machine defines the following event types:
    enum EventType : std::uint8_t
    {
        NoEvent,
        StartEvent,                 // Start() is called
        CompleteEvent,              // Complete() is called
        CancelEvent,                // Cancel() is called
        WaitCompleteEvent,          // Lock was acquired - because the derivation called AcquireLock()
        WaitAlertEvent,             // Lock acquire (wait) interrupted - because a Schedule*() method was called
        SubOpCompleteEvent,         // A sub-operation (another KAsyncContextBase instance) is completing
        CompletionDoneEvent         // This instance is internally complete - and w/Parent KAsyncContextBase
    };

    // At any moment the instance level dispatcher is in one of the following states:
    enum DispatcherState : std::uint8_t
    {
        WaitingOnAcquireLock,       // The instance is queued waiting for ownership of one (only) KAsyncLock
        Runnable,                   // The instance is waiting for thread assignment by the ThreadPool
        Running,                    // A thread is actively processing events (one-at-a-time) for the instance
        Idle                        // No work is pending; being processed; lock being acquired, and no thread is assigned
    };

    // holds pending one-shot event indications:
    struct EventFlags
    {
    public:
        std::uint8_t _StartPending           : 1;
        std::uint8_t _CompletePending        : 1;
        std::uint8_t _CancelPending          : 1;
        std::uint8_t _WaitCompletePending    : 1;
        std::uint8_t _AlertCompletePending   : 1;
        std::uint8_t _CompletionDonePending  : 1;

        bool
        IsClear();

        bool
        IsWorkPending()
        {
            return _StartPending ||
                   _CompletePending ||
                   _CancelPending ||
                   _WaitCompletePending ||
                   _AlertCompletePending ||
                   _CompletionDonePending;
        }

    protected:
        EventFlags();
    };

    // All pending work (except for queued sub-op completions) and DispatcherState are combined for size considerations.
    // The other data representing pending work for an instance is _CompletionQueue.
    struct ExecutionState : public EventFlags
    {
    public:
        ExecutionState();

        bool
        IsClear();

        DispatcherState _DispatcherState : 8;
        std::uint8_t         _AcquireLockRequested : 1;
        std::uint8_t         _DetachThreadOnCompletion : 1;              // Thread will be detached before completion callback
        std::uint8_t         _UsingSystemThreadPool : 1;                 // Captures the default thread pool for this instance
        std::uint8_t         _KtlUsingSystemThreadPool : 1;              // Captures the default thread pool for ThisKtlSystem
    };

    // Data structure types for the overloaded _WaitListEntrySpace storage space
    class WorkItem : public KThreadPool::WorkItem
    {
    public:
        void Execute() override;
    };

    // Routines to schedule various events from ANY thread - does not cause direct dispatch. Intutative view: Each of these
    // methods "sends" the input parameters as a logical "message" (event) to the internal KAsyncContextBase instance level
    // state machine for processing on a safe thread - thread scheduling is done as needed. Concrete View: Most of these
    // scheduling primitives only support one event (message) per type to be outstanding. The exceptions to this rule are
    // Cancel and Sub-Operation completions. It is expected that Cancels can be done at any time and the state machine is very
    // supportive of this by ignoring dup cancels. Sub-Operations are kept on a list and thus don't have this "one-shot"
    // limitation.

    // BUG, richhas, xxxxx, Consider: if running at PASSIVE_LEVEL - hyjack calling thread for dispatch; else schedule at
    //                                hiPri if thread not scheduled already for the current context.
    void
    ScheduleStart(
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in] */ CompletionCallback CallbackPtr,
        /* [in][optional] */ KAsyncGlobalContext* const GlobalContext);

    bool
    ScheduleCancel();

    // BUG, richhas, xxxxx, Consider: If not running at PASSIVE_LEVEL, hyjack calling thread for dispatch; else
    //                                schedule dispatcher on existing if thread not scheduled already for the
    //                                current context.
    //
    // TRUE returned if completion actually scheduled
    bool
    ScheduleComplete(
        /* [in] */ ktl::StatusCode CompletionStatus,
        /* [in][optional] */ CompletingCallback Callback,
        /* [in] */ void* CallbackContext);

    bool
    ScheduleCompletionDone();                               // TRUE - if completion executed (not just scheduled)

    void
    ScheduleLockAcquireCompletion();

    void
    ScheduleSubOpCompletion(/* [in] */ KAsyncContextBase& CompletedSubOpContext);

    bool
    UnsafeEnsureThread();

    KThreadPool& GetThreadPool();

    void
    ScheduleThreadPoolThread();

    // Instance Level Dispatcher and State Machine.
    //
    // Return true to continue dispatching after a state change.
    using StateSpecificDispatcher = bool (KAsyncContextBase::*)(/* [in] */ bool Continued);

    // Concretely there are five formal states with fixed set of allowed event types for each:
    //State: Event-> StartEvent CompleteEvent CancelEvent WaitCompleteEvent SubOpCompleteEvent CompletionDoneEvent WaitAlertEvent
    //  Initalized       -  y          Y1           Y1              N                   N                   N            N
    //  Operating        -  N          y            Y               Y                   Y                   N            Y
    //  Completing       -  N          Y1           Y1              Y                   Y                   N            Y
    //  CompletionPending-  N          Y1           Y1              N                   N                   y            N
    //  Completed*       -  N          Y1           Y1              N                   N                   N            N
    //
    //  y  - Event is accepted and may/will cause change of state to the next state
    //  Y  - Event is accpeted
    //  N  - Event causes system fault
    //  1  - Event is dropped - not observed by the derivation
    //  2  - Event is dropped after releasing the lock (Signal) - not observed by the derivation
    //  *  - Only way to change to Initalized state is via Reuse() call

    // Entry point for ThreadPool dispatch
    void
    Dispatcher();

    // Dispatchers for each possible state.
    bool
    InitializedStateDispatcher(/* [in] */ bool Continued);

    bool
    OperatingStateDispatcher(/* [in] */ bool Continued);

    bool
    CompletingStateDispatcher(/* [in] */ bool Continued);

    bool
    CompletionPendingStateDispatcher(/* [in] */ bool Continued);

    bool
    CompletedStateDispatcher(/* [in] */ bool Continued);

    EventType
    UnsafeGetNextEvent();

    void
    SubOpStarted();

    bool
    UnsafeCancelPendingAcquireLock();

    bool
    UnsafeIsPendingLockAcquire(/* [in] */ KAsyncLock& ForLock);

    bool
    IsInitializedState();

    bool
    IsOperatingState();

    bool
    IsStarting();

    bool
    IsCompletingState();

    bool
    IsCompletionPendingState();

    bool
    IsCompletedState();

    bool
    IsReusable();

    bool
    IsWorkPending();

    static KAsyncContextBase*
    KAsyncContextBasePtrFromWaitListEntry(/* [in] */ LinkListEntry* WaitListEntryPtr);

    static KAsyncContextBase*
    KAsyncContextBasePtrFromWorkItemEntry(/* [in] */ WorkItem* WorkItemEntryPtr);

    bool
    IsAcquiringLock();

    LinkListEntry&
    WaitListEntry();

    WorkItem&
    WorkItemEntry();

    void
    InitializeWaitListEntry();

    void
    FreeWaitListEntry();

    void
    InitializeWorkItemEntry();

    void
    FreeWorkItemEntry();

private:
    std::mutex                   _ThisLock;
    ExecutionState              _ExecutionState;
    LinkListHeader              _CompletionQueue;   // BUG, richhas, xxxxx, consider only fwd link - saves 8 bytes
    std::uint32_t                       _PendingWorkCount;  // Includes all sub-ops that are not complete;
                                                    // a pending lock acquire (if outstanding); and additionally
                                                    // includes count events via AcquireActivity()/ReleaseActivities()
    std::atomic<std::int32_t>           _LocksHeld;
    std::atomic<std::thread::id> _CurrentDispatchThreadId{};

    // State to support ReleaseApartment() behavior
    class ApartmentState;
    friend class ApartmentState;
    ApartmentState* volatile    _ApartmentState;

    // Current State:
    StateSpecificDispatcher     _CurrentStateDispatcher;

    // The use of the _WaitListEntrySpace storage is overloaded:
    //  _ExecutionState._DispatcherState == WaitingOnAcquireLock        -- ListListEntry owned by the wait object (_WaitObject) - queued
    //                                                                     waiting for signal
    //                                   == Runnable                    -- WorkItem owned by the ThreadPool - queued as work item
    //                                                                     awaiting a worker thread
    //  *_CurrentStateDispatcher         == CompletingStateDispatcher   -- ListListEntry owned by *_CallbackAsyncContext - instance
    //                                                                     awaiting completion dispatch - see _CompletionQueue
    //
    static const int            _WaitListEntrySpacePVoidCount = 3;
    void*                       _WaitListEntrySpace[_WaitListEntrySpacePVoidCount];
    static const int            _SizeofWaitListEntry = _WaitListEntrySpacePVoidCount * sizeof(void*);

    static_assert(sizeof(LinkListEntry) <= _SizeofWaitListEntry, "_WaitListEntrySpace too small");
    static_assert(sizeof(WorkItem) <= _SizeofWaitListEntry, "_WaitListEntrySpace too small");

    // WaitingOnAcquireLock related state
    KAsyncLock*                 _LockPtr;
    LockAcquiredCallback        _AcquiredLockCallback;

    // Operation completion callback related state (see Start())
    KAsyncContextBase::SPtr     _ParentAsyncContextPtr;
    CompletionCallback          _CallbackPtr;

    // Global Context support related state
    KAsyncGlobalContext::SPtr   _GlobalContext;
};

//** KAsyncLock Definitions
class KAsyncLock
{
    KAsyncLock(KAsyncLock const&) = delete;
    KAsyncLock& operator=(KAsyncLock const&) = delete;

public:
    KAsyncLock();
    ~KAsyncLock();

private:
    friend class KAsyncContextBase;
    friend class KAsyncContextTestDerivation;

    bool
    AcquireLock(/* [in] */ KAsyncContextBase* RequesterPtr);

    void
    ReleaseLock(/* [in] */ KAsyncContextBase* RequesterPtr);

    bool
    IsLockOwner(/* [in] */ KAsyncContextBase* RequesterPtr);

    bool
    CancelAcquire(/* [in] */ KAsyncContextBase* RequesterPtr);

private:
    std::mutex                       _ThisLock;
    KSharedPtr<KAsyncContextBase>   _OwnerSPtr;
    LinkListHeader                  _Waiters;
};

// A successful start must return pending and deliver its result by callback.
bool K_ASYNC_SUCCESS(ktl::StatusCode status);
}

// Copyright (c) 2012 Microsoft Corporation
// KSynchronizer converts asynchronous completion callbacks to blocking waits.
//
// Example:
//
// KSynchronizer syncObject;
// ayncContext->StartOperation(
//      ...,
//      syncObject,     // CompletionCallback
//      parentAsync,
//      ...
//      );
//
// status = syncObject.WaitForCompletion();
// ...
//
// Example:
//
// KSynchronizer syncObject;
// ayncContext->StartOperation(
//      ...,
//      syncObject,     // CompletionCallback
//      parentAsync,
//      ...
//      );
//
// bool isCompleted = false;
// status = syncObject.WaitForCompletion(5000, &isCompleted);
//
// if (!isCompleted)
// {
//      ktl::DebugAssert([&] { return status == ktl::status::io_timeout; });
//      asyncContext->Cancel();
// }
//
// status = syncObject.WaitForCompletion();
//
// The default bahavior is to use auto-reset event. So the same synchronizer object
// can be easily reused.
//
// Example:
//
// KSynchronizer syncObject;
//
// ayncContext1->StartOperation(
//      ...,
//      syncObject,     // CompletionCallback
//      parentAsync,
//      ...
//      );
//
// status = syncObject.WaitForCompletion();
// ...
//
// ayncContext2->StartOperation(
//      ...,
//      syncObject,     // CompletionCallback
//      parentAsync,
//      ...
//      );
//
// status = syncObject.WaitForCompletion();
// ...
//

export class KSynchronizer : public KObject<KSynchronizer>
{
    KSynchronizer(KSynchronizer const&) = delete;
    KSynchronizer& operator=(KSynchronizer const&) = delete;

public:

    KSynchronizer(
        /* [in] */ bool IsManualReset = false
        );

    virtual ~KSynchronizer();

    //
    // Use the returned KDelegate as the async completion callback.
    // Then wait for completion using WaitForCompletion().
    //

    KAsyncContextBase::CompletionCallback
    AsyncCompletionCallback();

    //
    // Cast this KSynchronizer object to a KAsyncContextBase::CompletionCallback object.
    // Then wait for completion using WaitForCompletion().
    //

    operator KAsyncContextBase::CompletionCallback();

    //
    // Wait for the async operation to complete or until it times out.
    //
    // If TimeoutInMilliseconds is not KEvent::Infinite, and the return status is STATUS_IO_TIMEOUT,
    // the user should test IsCompleted. If IsCompleted is FALSE, the user can optionally cancel
    // the pending async operation. But it must continue calling WaitForCompletion()
    // with infinite timeout or until IsCompleted is TRUE. The synchronizer object must remain valid
    // until the async operation completes.
    //

    ktl::StatusCode
    WaitForCompletion(
        /* [in][optional] */ std::uint32_t TimeoutInMilliseconds = KEvent::Infinite,
        /* [out][optional] */ bool* IsCompleted = nullptr
        );

    //
    // If IsManualReset is TRUE, call this method to reset the event after the async operation completes.
    // If IsManualReset is FALSE (the default), this is a no op.
    //

    void Reset();

    //
    // Extension API for derivation.
    // It gets invoked when the async operation completes.
    //

    virtual void
    OnCompletion(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingOperation
        );

protected:

    void
    AsyncCompletion(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingOperation
        );

    KEvent _Event;
    ktl::StatusCode _CompletionStatus;
    KAsyncContextBase::CompletionCallback _Callback;
};

/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    KTimer.h

    Description:
      Kernel Template Library (KTL): One shot Timer

    History:
      richhas          21-Oct-2010         Initial version.

--*/

#pragma once

#include <chrono>
#include <memory>
#include <mutex>

namespace opensf::timer_service { struct timer; }

//** KTimer Definitions
static const std::uint64_t KTimerTypeName = K_MAKE_TYPE_TAG('  re', 'miTK');

class KTimer : public KAsyncContextBase, public KTagBase<KTimer, KTimerTypeName>
{
    K_FORCE_SHARED_WITH_INHERITANCE(KTimer);

public:
    // Factory's for KTimer instances
    static ktl::StatusCode
    Create(KTimer::SPtr& Result, KAllocator& Allocator, std::uint32_t Tag);

    // Start a timer operation
    //
    // Parameters:
    //     MSecsToWait - Minimum number of msecs to delay before this instance completes.
    //                   A completion status of STATUS_SUCCESS indicates the timer fired.
    //     Parent      - optional parent async context - see KAsyncContext.h
    //     Callback    - optional completion callback delegate - see KAsyncContext.h
    //
    // Notes:
    //      A current operation may be aborted via a call to Cancel(). In that case a completion
    //      status of STATUS_CANCELLED could occur.
    void
    StartTimer(
        std::uint32_t MSecsToWait,
        KAsyncContextBase* const Parent,
        KAsyncContextBase::CompletionCallback Callback);

#if defined(K_UseResumable)
	// Start an awaitable timer operation
	//
	// Parameters:
	//     MSecsToWait - Minimum number of msecs to delay before this instance completes.
	//                   A completion status of STATUS_SUCCESS indicates the timer fired.
	//     Parent      - optional parent async context - see KAsyncContext.h
	//
	// Notes:
	//      A current operation may be aborted via a call to Cancel(). In that case a completion
	//      status of STATUS_CANCELLED could occur.
	//
	//	Usage:
	//			NTSTATUS status = co_await myTimer->StartTimeAsync(4500, nullptr);		// wait for 4.5 secs
	//				-OR-
	//			NTSTATUS status = co_await KTimer::StartTimeAsync(allocator, allocTag, 200, nullptr);		// wait for 200 msecs
	//
	//

    ktl::Awaitable<ktl::StatusCode> StartTimerAsync(
        /* [in] */ std::uint32_t MSecsToWait,
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in][optional] */ KAsyncGlobalContext* const GlobalContext = nullptr) noexcept
    {
        // DEBUG: Trap promise corruption
        auto& myPromise = *co_await ktl::CorHelper::GetCurrentPromise<ktl::Awaitable<ktl::StatusCode>::promise_type>();
        auto myState = myPromise.GetState();
        KInvariant(myState.IsUnusedBitsValid());
        KInvariant(!myState.IsReady());
        KInvariant(!myState.IsSuspended());
        KInvariant(!myState.IsFinalHeld());
        KInvariant(!myState.IsCalloutOnFinalHeld());

        _MSecsToWait = MSecsToWait;

        ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), Parent, GlobalContext);

        ktl::StatusCode status = co_await awaiter;

        // DEBUG: Trap promise corruption
        myState = myPromise.GetState();
        KInvariant(myState.IsUnusedBitsValid());
        KInvariant(!myState.IsReady());
        KInvariant(!myState.IsFinalHeld());

        co_return status;
    }

    static ktl::Awaitable<ktl::StatusCode> StartTimerAsync(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t Tag,
        /* [in] */ std::uint32_t MSecsToWait,
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in][optional] */ KAsyncGlobalContext* const GlobalContext = nullptr) noexcept
    {
        // DEBUG: Trap promise corruption
        auto& myPromise = *co_await ktl::CorHelper::GetCurrentPromise<ktl::Awaitable<ktl::StatusCode>::promise_type>();
        auto myState = myPromise.GetState();
        KInvariant(myState.IsUnusedBitsValid());
        KInvariant(!myState.IsReady());
        KInvariant(!myState.IsSuspended());
        KInvariant(!myState.IsFinalHeld());
        KInvariant(!myState.IsCalloutOnFinalHeld());
        
        KTimer::SPtr	timer;

        ktl::StatusCode status = KTimer::Create(timer, Allocator, Tag);
        if (!ktl::status::succeeded(status))
        {
            co_return status;
        }

        auto timerAsync = timer->StartTimerAsync(MSecsToWait, Parent, GlobalContext);
        status = co_await timerAsync;

        // DEBUG: Trap promise corruption
        myState = myPromise.GetState();
        KInvariant(myState.IsUnusedBitsValid());
        KInvariant(!myState.IsReady());
        KInvariant(!myState.IsFinalHeld());

        co_return status;
    }

    #endif

    // Reset a timer operation
    //
    // Parameters:
    //     MSecsToWait - Minimum number of msecs to delay before this instance completes.
    //
    // Notes:
    //      Reset will only succeed if a current operation is in progress and hasn't fired.
    bool
    ResetTimer(std::uint32_t MSecsToWait);

protected:
    //** Derivation extension interface
    // Default behavior: ScheduleTimer() is called. It is the responsibility of the overridden implementation
    //                   to start the underlying timer - see ScheduleTimer().
    virtual void
    OnStart() override;

    // Default behavior: CancelTimerAndComplete(STATUS_CANCELLED) is called. It is the responsibility of
    //                   the overridden implementation to cancel the underlying timer - see CancelTimer()
    //                   and CancelTimerAndComplete().
    virtual void
    OnCancel() override;

    // Default behavior: Ensures the underlying timer is cancelled, so the timer can be safely reused.
    virtual void
    OnCompleted() override;

    // Default behavior: Prepares the timer for reuse.
    virtual void
    OnReuse() override;

    // Overridable derivation method that is called each time the underlying system timer associated
    // with a KTimer is fired. This call is made prior to the KTimer instance's Complete() method
    // being invoked. In other words once control is received at this method, the callee is guarenteed
    // that the completion of the subject KTimer instance will be held until control is returned from
    // this method.
    //
    // Default behavior: Complete(STATUS_SUCCESS) is called. It is the responsibility of the overridden
    //                   implementation to call Complete().
    virtual void
    UnsafeOnTimerFiring();

protected:
    //** Derivation support interface

    // Starts the underlying system timer with _MSecsToWait being the duration.
    void
    ScheduleTimer();

    // Cancels the underlying system timer and will attempt to complete the current
    // operation with the passed Status value.
    void
    CancelTimerAndComplete(ktl::StatusCode Status);

    // The caller must call Complete() only if it claimed the pending expiry.
    bool
    CancelTimer();

    std::uint32_t               _MSecsToWait;

private:
    std::shared_ptr<opensf::timer_service::timer> _Timer;
    KThreadPool::ParameterizedWorkItem<KTimer*> _ExpiryWork;
    std::mutex _StartLock;
    bool _Scheduled = false;
};

//
// The KAdaptiveTimer class implements a adaptive timer which adjusts the time out
// value based on how long previous times took.  Basically the timer maintains a
// running average of the previous time intervals.
//
// The timer is implemented as two separate objects, the first is the Root or Base
// part of which holds the default parameters and the running or average interval
// time. The second is an actual per instance timer. This object maintains the time
// the operation took as well as the last timeout value that was used.  When a
// timeout occurs the timer will used a larger timeout for the next interation.
//
// The adaptive timer has a large number of configurable parameters which control its
// behavior:
//  MaximumTimeout - Specifies the maximum timeout in milliseconds that will be used
//      regardless of the number of retries.
//
//  MimimumTimeout - Specifies the minimum timeout in milliseconds that will be
//      used regardless of the previous interval times.
//
//  InitialTimeInterval - Specifies the initial time interval in milliseconds when
//      first starting.  This is used to calculate the initial timesout values
//
//  WeightOfExistingTime - Specifies the numerator of the ratio over 256 to use
//      when adding a new interval time to the previous time.  PreviousTime =
//      ((PreviousTime WeightOfExistingTime) + (NewTime * (256 -
//      WeightOfExistingTime))/256. Typically 224 (7/8) is used.
//
//  TimeToTimeoutMultipler - Used to calculate the initial timeout value based on
//      previous times.  InitialTimeOut = PreviousTIme * TimeToTimeoutMultipler.
//      Typically 4 is used.
//
//  BackoffMultipler - Used to calculate the how much longer to wait after a time
//      a timeout. Typically 2 is used.
//
//  The default values are filled in from the Parameters structure and canbe modified
//  by command line strings.
//

static const std::uint64_t KAdaptiveTimerRootTypeName = K_MAKE_TYPE_TAG('tRmi', 'TpdA');

class KAdaptiveTimerRoot :
    public KShared<KAdaptiveTimerRoot>,
    public KObject<KAdaptiveTimerRoot>,
    public KTagBase<KAdaptiveTimerRoot, KAdaptiveTimerRootTypeName>
{
    K_FORCE_SHARED(KAdaptiveTimerRoot);

public:

    class Parameters
    {
        std::uint32_t _MaximumTimeout;
        std::uint32_t _MinimumTimeout;
        std::uint32_t _InitialTimeInterval;
        std::uint32_t _WeightOfExistingTime;
        std::uint32_t _TimeToTimeoutMultipler;
        std::uint32_t _BackoffMultipler;

        friend class KAdaptiveTimerRoot;

    public:

        //
        // This routine is used to set reasonable default parameters.  This used
        // rather than a constructor so the parameters class be used in a driver
        // global.
        //

        void InitializeParameters();

        void
        ModifyParameters(
            /* [in] */ std::uint32_t Count,
            /* [in][size_is(Count)] */ const wchar_t* ModifyStrings[]
            );
    };

    static const std::uint64_t AdaptiveTimerInstanceTypeName = K_MAKE_TYPE_TAG('nImi', 'TpdA');

    class TimerInstance : public KTimer, public KTagBase<TimerInstance, AdaptiveTimerInstanceTypeName>
    {
        K_FORCE_SHARED(TimerInstance);

        //
        // Make the orignal timer routines private.
        //

        using KTimer::StartTimer;
        using KTimer::Cancel;

    public:

        //
        // Starts the timer.  The time out value is based on the previous history of
        // the timer.
        //

        void StartTimer(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase::CompletionCallback Callback
            );

        //
        // Indicates the end of a timed interval.  Must be called before the timer is
        // started again or freed.
        //

        void StopTimer();

        bool IsTimeIntervalStarted() const { return _StartTime.load() != Clock::time_point{}; }

        void SetTimerRoot(
            /* [in] */ KAdaptiveTimerRoot::SPtr NewTimerRoot
            );

    private:
        friend class KAdaptiveTimerRoot;

        TimerInstance(
            /* [in] */ KAdaptiveTimerRoot* TimerRoot
            );

        using Clock = std::chrono::steady_clock;
        std::atomic<Clock::time_point> _StartTime{};
        std::uint32_t _PreviousTimeout;

        KSharedPtr<KAdaptiveTimerRoot> _TimerRoot;

    };

    //
    // Factory for KAdaptiveTimerRoot instances
    //

    static ktl::StatusCode
    Create(
        /* [out] */ KSharedPtr<KAdaptiveTimerRoot>& TimerRoot,
        /* [in] */ Parameters const& InitialParameters,
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t Tag
        );

    //
    // Factory for TimerInstance associated with the root.
    //

    ktl::StatusCode
    AllocateTimerInstance(
        /* [out] */ KSharedPtr<TimerInstance>& Timer
        );

    std::uint32_t GetCurrentTimeInterval() { return(_CurrentTimeInterval); };

    static const std::uint32_t Denominator = 256;

private:

    KAdaptiveTimerRoot(
        Parameters const& InitialParamers,
        KAllocator& Allocator,
        std::uint32_t Tag
        );

    void
    ApplyNewTime(
        std::uint32_t TimeInterval
        );

    std::uint32_t
    GetTimeout(
       std::uint32_t PreviousTimeout
        );

    std::atomic<std::uint32_t> _CurrentTimeInterval;

    const std::uint32_t _MaximumTimeout;
    const std::uint32_t _MinimumTimeout;
    const std::uint32_t _WeightOfExistingTime;
    const std::uint32_t _TimeToTimeoutMultipler;
    const std::uint32_t _BackoffMultipler;

    const std::uint32_t _Tag;
};

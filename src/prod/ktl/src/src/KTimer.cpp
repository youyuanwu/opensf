/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    KTimer.cpp

    Description:
      Kernel Template Library (KTL): Timer Implementation

    History:
      richhas          21-Oct-2010         Initial version.

--*/

#include "TimerService.h"
#include "ktl.h"
#include "string.h"

import std;

#define _wtoi(str) wcstod(str, nullptr);

//** KTimer Implementation
//
// KAsyncContextBase retains the timer until Complete(). Expiry and cancellation
// compete for the same callback, so only the winner can complete this operation.
//
ktl::StatusCode
KTimer::Create(KTimer::SPtr& Result, KAllocator& Allocator, std::uint32_t Tag)
{
    KTimer* result = _new(Tag, Allocator) KTimer();
    Result = result;
    if (result == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode status = result->Status();
    if (!ktl::status::succeeded(status))
    {
        result = nullptr;
        Result.Reset();     // Should do a release and cause destruction of failed instance
    }
    return status;
}

KTimer::KTimer()
    : _ExpiryWork(this, [](KTimer* timer) { timer->UnsafeOnTimerFiring(); })
{
    try
    {
        _Timer = opensf::timer_service::create();
    }
    catch (std::exception const &)
    {
        SetConstructorStatus(ktl::status::insufficient_resources);
    }
}

KTimer::~KTimer() = default;

void
KTimer::StartTimer(
    std::uint32_t MSecsToWait,
    KAsyncContextBase* const Parent,
    KAsyncContextBase::CompletionCallback Callback)
{
    _MSecsToWait = MSecsToWait;
    Start(Parent, Callback);
}

bool
KTimer::ResetTimer(std::uint32_t MSecsToWait)
{
    if (TryAcquireActivities())
    {
        KFinally([&]() { ReleaseActivities(); });

        // Start() makes the operation pending before dispatching OnStart().
        {
            std::lock_guard guard(_StartLock);
            if (!_Scheduled)
            {
                _MSecsToWait = MSecsToWait;
                return true;
            }
        }

        if (MSecsToWait != 0)
        {
            return opensf::timer_service::reset(*_Timer, std::chrono::milliseconds(MSecsToWait));
        }
        if (CancelTimer())
        {
            UnsafeOnTimerFiring();
            return true;
        }
    }

    return false;
}

void
KTimer::OnStart()
{
    ScheduleTimer();
}

void
KTimer::OnCancel()
{
    // Cancel the timer
    CancelTimerAndComplete(ktl::status::cancelled);
}

void
KTimer::OnReuse()
{
    _Scheduled = false;
}

void
KTimer::OnCompleted()
{
    CancelTimer();
}

void
KTimer::CancelTimerAndComplete(ktl::StatusCode Status)
{
    if (CancelTimer())
    {
        Complete(Status);
    }
}

bool
KTimer::CancelTimer()
{
    return opensf::timer_service::cancel(*_Timer);
}

void
KTimer::ScheduleTimer()
{
    {
        std::lock_guard guard(_StartLock);
        _Scheduled = true;
        if (_MSecsToWait != 0)
        {
            opensf::timer_service::arm(*_Timer, std::chrono::milliseconds(_MSecsToWait), [this]
            {
                // Expiry has claimed completion. The async context stays alive
                // until the worker runs the virtual hook and calls Complete().
                GetThisKtlSystem().DefaultSystemThreadPool().QueueWorkItem(_ExpiryWork);
            });
            return;
        }
    }
    UnsafeOnTimerFiring();
}

void
KTimer::UnsafeOnTimerFiring()
{
    Complete(ktl::status::success);
}

ktl::StatusCode
KAdaptiveTimerRoot::Create(
    /* [out] */ KSharedPtr<KAdaptiveTimerRoot>& TimerRoot,
    /* [in] */ KAdaptiveTimerRoot::Parameters const& InitialParameters,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t Tag
    )
/*++
 *
 * Routine Description:
 *      This function allocates and initializes the KAdaptiveTimerRoot object
 *
 * Arguments:
 *      TimerRoot - Returns the new object if the allocation was successful.
 *
 *      InitialParameters - Supplies the Parameters that should be used for this
 *          timer.
 *
 *       Allocator - Supplies the allocator to use for memory allocations.
 *
 *       Tag - Supplies the allocation tag to use for memory allocations.
 *
 * Return Value:
 *      Returns the status of the operation.
 *
 * Note:
 *
-*/
{

    TimerRoot = _new(Tag, Allocator) KAdaptiveTimerRoot( InitialParameters, Allocator, Tag );
    if (TimerRoot == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode status = TimerRoot->Status();
    if (!ktl::status::succeeded(status))
    {
        TimerRoot.Reset();     // Should do a release and cause destruction of failed instance
    }
    return status;
}

KAdaptiveTimerRoot::KAdaptiveTimerRoot(
    KAdaptiveTimerRoot::Parameters const& InitialParameters,
    KAllocator& Allocator,
    std::uint32_t Tag
    ) :
    _CurrentTimeInterval(InitialParameters._InitialTimeInterval),
    _MaximumTimeout(InitialParameters._MaximumTimeout),
    _MinimumTimeout(InitialParameters._MinimumTimeout),
    _WeightOfExistingTime(InitialParameters._WeightOfExistingTime),
    _TimeToTimeoutMultipler(InitialParameters._TimeToTimeoutMultipler),
    _BackoffMultipler(InitialParameters._BackoffMultipler),
    _Tag(Tag)
/*++
 *
 * Routine Description:
 *      This function initializes the KAdaptiveTimerRoot object
 *
 * Arguments:
 *      InitialParameters - Supplies the Parameters that should be used for this
 *          timer.
 *
 *       Allocator - Supplies the allocator to use for memory allocations.
 *
 *       Tag - Supplies the allocation tag to use for memory allocations.
 *
 * Return Value:
 *      None
 *
 * Note:
 *
-*/
{
    static_cast<void>(Allocator);
}

ktl::StatusCode
KAdaptiveTimerRoot::AllocateTimerInstance(
    /* [out] */ KSharedPtr<KAdaptiveTimerRoot::TimerInstance>& Timer
    )
/*++
 *
 * Routine Description:
 *      This function allocates and initializes an TimerInstance object
 *
 * Arguments:
 *      TimerInstanse - Returns the _new object if the allocation was successful.
 *
 * Return Value:
 *      Returns the status of the operation.
 *
 * Note:
 *
-*/
{
    Timer = _new(_Tag, GetThisAllocator()) TimerInstance( this );
    if (Timer == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode status = Timer->Status();
    if (!ktl::status::succeeded(status))
    {
        Timer.Reset();     // Should do a release and cause destruction of failed instance
    }
    return status;
}

void
KAdaptiveTimerRoot::ApplyNewTime(
    std::uint32_t TimeInterval
    )
/*++
 *
 * Routine Description:
 *      This routine incorperates the new time interval into the running estimate.
 *      The calculation is done with a 64 bit value.
 *
 * Arguments:
 *      TimeInterval - Supplies the next time interval
 *
 * Return Value:
 *      None.
 *
 * Note:
 *      This routine ignores races since the effect is to just drop one update.
-*/
{
    std::uint64_t Total = _CurrentTimeInterval;

    Total *= _WeightOfExistingTime;
    Total += ((std::uint64_t) TimeInterval * (Denominator - _WeightOfExistingTime));
    Total = Total/Denominator;

    _CurrentTimeInterval = (std::uint32_t) Total;
}

std::uint32_t
KAdaptiveTimerRoot::GetTimeout(
    std::uint32_t PreviousTimeout
    )
/*++
 *
 * Routine Description:
 *      This routine returns  timeout that a timer instance should use.   It
 *      is based off the _CurrentTimeInterval or the PreviousTimeout
 *
 * Arguments:
 *      PreviousTimeout - Supplies the previously used timeout or zero if this is the
 *      first time.
 *
 * Return Value:
 *      Returns the initial timeout value in milliseconds.
 *
 * Note:
 *
-*/
{
    std::uint32_t Timeout;

    Timeout = PreviousTimeout == 0 ? _CurrentTimeInterval * _TimeToTimeoutMultipler :
        PreviousTimeout * _BackoffMultipler;

    if (Timeout > _MaximumTimeout)
    {
        Timeout = _MaximumTimeout;
    }
    else if (Timeout <  _MinimumTimeout )
    {
        Timeout =  _MinimumTimeout;
    }

    return(Timeout);
}

KAdaptiveTimerRoot::~KAdaptiveTimerRoot() {};

KAdaptiveTimerRoot::TimerInstance::TimerInstance(
    /* [in] */ KAdaptiveTimerRoot* TimerRoot
    ) :
    _PreviousTimeout(0),
    _TimerRoot(TimerRoot)
{
}

void
KAdaptiveTimerRoot::TimerInstance::StartTimer(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase::CompletionCallback Callback
    )
/*++
 *
 * Routine Description:
 *      This routine starts the timer at the begining of time interval.  The timer
 *      will use use a timeout value from the TimerRoot.
 *
 * Arguments:
 *      Parent - Passed to the KTimer start.
 *
 *      Callback - Passed to the KTimer start.
 *
 * Return Value:
 *      None
 *
 * Note:
 *
-*/
{
    std::uint32_t Timeout = _TimerRoot->GetTimeout(_PreviousTimeout);

    _PreviousTimeout = Timeout;

    if (!IsTimeIntervalStarted())
    {
        _StartTime = Clock::now();
    }

    KTimer::StartTimer( _PreviousTimeout, Parent, Callback );

}

void
KAdaptiveTimerRoot::TimerInstance::StopTimer()
/*++
 *
 * Routine Description:
 *      This routine stops the timer if it was operating and updates the root time
 *      interval.
 *
 * Arguments:
 *      None
 *
 * Return Value:
 *      None
 *
 * Note:
 *
-*/
{
    auto const start = _StartTime.exchange({});
    if (start == Clock::time_point{})
    {
        //
        // The time interval was not started or has already been stopped. Note
        // originally there was a an assert here that timer status was not
        // STATUS_PENDING, but the assert would sometimes fire becuase the cancel
        // was still pending.
        //

        return;
    }

    //
    // Reset the _PreviousTimeout value.
    //

    _PreviousTimeout = 0;

    //
    // Calculate the time delta and convert to Milliseconds.
    //

    auto const elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start);
    KAssert(std::in_range<std::uint32_t>(elapsed.count()));
    _TimerRoot->ApplyNewTime(static_cast<std::uint32_t>(elapsed.count()));

    //
    // If the timer is still running cancel it now.
    //
    // Do this after this instance finishes all interactions with _TimerRoot.
    // By the time the timer callback fires, this instance will no longer
    // need the timer root. The user can safely call SetTimerRoot().
    //

    Cancel();
}

void
KAdaptiveTimerRoot::TimerInstance::SetTimerRoot(
    /* [in] */ KAdaptiveTimerRoot::SPtr NewTimerRoot
    )
/*++
 *
 * Routine Description:
 *      This routine sets a new timer root for this instance.
 *      This timer instance should be in a reusable state.
 *
 * Arguments:
 *      NewTimerRoot - Supplies the new timer root.
 *
 * Return Value:
 *      None
 *
 * Note:
 *
-*/
{
    KAssert(Status() == K_STATUS_NOT_STARTED);
    _TimerRoot = std::move(NewTimerRoot);
}

KAdaptiveTimerRoot::TimerInstance::~TimerInstance() {}

void
KAdaptiveTimerRoot::Parameters::InitializeParameters()
/*++
 *
 * Routine Description:
 *      This routine initializes the AdaptiveTimer parameter class to a resonable set
 *      of default parameters.  It is an function rather than a constructor so the
 *      parameters struction can be a global in a driver where a constructor would
 *      not be allowed.
 *
 *      Becuase the timers are adpative the initial settings are not critical.
 *
 * Arguments:
 *      None.
 *
 * Return Value:
 *
 *
 * Note:
 *
-*/
{
    _MaximumTimeout = 10 * 1000; /* 10 Seconds*/
    _MinimumTimeout = 20;         /* 20 Milliseconds */
    _InitialTimeInterval = 250;  /* 250 Milliseconds */
    _WeightOfExistingTime = (7 * Denominator)/8;  /* 7/8 */
    _TimeToTimeoutMultipler = 4;
    _BackoffMultipler = 2;
}

void
KAdaptiveTimerRoot::Parameters::ModifyParameters(
    /* [in] */ std::uint32_t Count,
    /* [in][size_is(Count)] */ const wchar_t* ModifyStrings[]
    )
/*++
 *
 * Routine Description:
 *      This function is used modify the parameters for an adaptive timer.  The
 *      changes are passed in as a set of Name, Value strings which are applied to
 *      parameters.  After the changes are applied a minimal sanity check is
 *      performed.
 *
 * Arguments:
 *      Count - Indicates the number of strings in being passed in. This should be
 *          even.
 *
 *      ModifyStrings - Pointer to an array of unicode strings pairs. The first
 *          string is the name of the parameter to modify and the second string is the
 *          new value to apply.
 *
 * Return Value:
 *      None
 *
 * Note:
 *
-*/
{
    std::uint32_t i;
    std::uint32_t TempParameter;

    //
    // Loop through the name strings, skipping the values.
    //

    if (Count % 2)
    {
        KAssert((Count % 2) == 0 );

        //
        // Make sure there is always a i and i+1 string.
        //

        Count--;
    }

    for (i = 0; i < Count - 1; i += 2)
    {
        if (wcscasecmp(ModifyStrings[i], L"MaximumTimeout") == 0)
        {
            TempParameter = _wtoi( ModifyStrings[i+1] );
            if (TempParameter != 0)
            {
                _MaximumTimeout = TempParameter;
            }

            continue;
        }

        if (wcscasecmp(ModifyStrings[i], L"MinimumTimeout") == 0)
        {
            TempParameter = _wtoi( ModifyStrings[i+1] );
            if (TempParameter != 0)
            {
                _MinimumTimeout = TempParameter;
            }

            continue;
        }
        if (wcscasecmp(ModifyStrings[i], L"InitialTimeInterval") == 0)
        {
            TempParameter = _wtoi( ModifyStrings[i+1] );
            if (TempParameter != 0)
            {
                _InitialTimeInterval = TempParameter;
            }

            continue;
        }
        if (wcscasecmp(ModifyStrings[i], L"WeightOfExistingTime") == 0)
        {
            TempParameter = _wtoi( ModifyStrings[i+1] );
            if (TempParameter != 0)
            {
                _WeightOfExistingTime = TempParameter;
            }

            continue;
        }
        if (wcscasecmp(ModifyStrings[i], L"TimeToTimeoutMultipler") == 0)
        {
            TempParameter = _wtoi( ModifyStrings[i+1] );
            if (TempParameter != 0)
            {
                _TimeToTimeoutMultipler = TempParameter;
            }

            continue;
        }
        if (wcscasecmp(ModifyStrings[i], L"BackoffMultipler") == 0)
        {
            TempParameter = _wtoi( ModifyStrings[i+1] );
            if (TempParameter != 0)
            {
                _BackoffMultipler = TempParameter;
            }

            continue;
        }
    }

    //
    // Preform a few sanity checks.  A parameter is never set to zero so those cases
    // are not an issue.  Check that MinimumTimeout is less than MaximumTimeout and
    // that WeightOfExistingTime is less than or equal to Denominator.
    //

    if (_MinimumTimeout > _MaximumTimeout)
    {
        KAssert(_MinimumTimeout <= _MaximumTimeout);
        _MaximumTimeout = _MinimumTimeout + 1;
    }

    if (_WeightOfExistingTime > KAdaptiveTimerRoot::Denominator )
    {
        KAssert(_WeightOfExistingTime <= KAdaptiveTimerRoot::Denominator);
        _WeightOfExistingTime = KAdaptiveTimerRoot::Denominator;
    }
}

#undef _wtoi

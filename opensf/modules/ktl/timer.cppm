/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    opensf.ktl.timer

    Description:
      Kernel Template Library (KTL): One shot Timer

    History:
      richhas          21-Oct-2010         Initial version.

--*/

export module opensf.ktl.timer;
import std;
export import opensf.ktl.coroutines;

extern "C++" {
    namespace opensf::timer_service { struct timer; }
}

//** KTimer Definitions
export inline constexpr std::uint64_t KTimerTypeName = K_MAKE_TYPE_TAG('  re', 'miTK');

export class KTimer : public KAsyncContextBase, public KTagBase<KTimer, KTimerTypeName>
{
    friend class KShared<KTimer>;
    friend void ::_delete<KTimer>(KTimer*);

protected:
    KTimer();
    KTimer(KTimer const&) = delete;
    KTimer& operator=(KTimer const&) = delete;
    ~KTimer() override;

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<KTimer>;
    using CSPtr = KSharedPtr<KTimer const>;

    // Factory's for KTimer instances
    static ktl::StatusCode
    Create(KTimer::SPtr& Result, KAllocator& Allocator, std::uint32_t Tag);

    // Start a timer operation
    //
    // Parameters:
    //     MSecsToWait - Minimum number of msecs to delay before this instance completes.
    //                   A completion status of STATUS_SUCCESS indicates the timer fired.
    //     Parent      - optional parent async context - see KAsyncContextBase::Start
    //     Callback    - optional completion callback delegate - see KAsyncContextBase::Start
    //
    // Notes:
    //      A current operation may be aborted via a call to Cancel(). In that case a completion
    //      status of STATUS_CANCELLED could occur.
    void
    StartTimer(
        std::uint32_t MSecsToWait,
        KAsyncContextBase* const Parent,
        KAsyncContextBase::CompletionCallback Callback);

    // The static overload owns a new timer until completion.
    ktl::Awaitable<ktl::StatusCode> StartTimerAsync(
        /* [in] */ std::uint32_t MSecsToWait,
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in][optional] */ KAsyncGlobalContext* const GlobalContext = nullptr) noexcept;

    static ktl::Awaitable<ktl::StatusCode> StartTimerAsync(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t Tag,
        /* [in] */ std::uint32_t MSecsToWait,
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in][optional] */ KAsyncGlobalContext* const GlobalContext = nullptr) noexcept;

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

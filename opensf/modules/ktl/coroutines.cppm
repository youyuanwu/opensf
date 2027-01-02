/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    opensf.ktl.coroutines

    Description:
      Kernel Template Library (KTL): Async Continuation Support Definitions

    History:
      richhas          23-Sep-2010         Initial version.
      richhas          01-Aug-2016         Added Co-routine support

--*/

module;
#include <cstddef>

export module opensf.ktl.coroutines;
import std;
export import opensf.ktl.async;

// KTL++    Support for C++ co-routine support (co_await and co_yield)
//
// Describtion:
//		The new version of KTL supporting C++ async co-routines is called KTL++. This description will
//		cover basic notions of this new KTL++ support. The fundemental goals of the new support are to
//		integrate the proven high speed and efficient KTL scheduling facilities used in the KAsyncContextBase
//		implementation with a set of waitable and awaitable contexts that are supported directly by modern
//		C++ compilers' "co_await", "co_yield", and "co_return" keywords.
//
//		To declare an async function:
//			<Continuance-Type> FunctionName(...) {}
//
//			where <Continuance-Type> := { Task | Awaitable<> | kasync::StartAwaiter | KCoService$Open/CloseAwaiter }
//
//		Task - This a fire and forget co_routine without KTL++ provide caller sync facilities
//		Awaitable<_RetT> -  This type of co_routine supports an co_await for any of the other type of "calling" co_routines.
//								WHERE _RetT := {void | anyType}
//		kasync::StartAwaiter -	This type of Continuance is a wrapper Awaiter for Start*Async() methods on KAsyncContextBase
//								derivations. It allows the starting and waiting for completion via co_await keyword. Such an
//								co_await will yield the completion NTSTATUS the kasync's last op. By introducing simpile Start*Async()
//								kasync::StartAwaiter<> methods on the _AsyncType KAsyncContextBase derivation - see KTimer.cpp for
//								example of both instance and static StartTimerAsync() patterns.
//								NOTE: There are many returning-of-results approaches. A few are:
//										- The caller keeps a SPtr and extracts results from the subject kasync after co_wait on it
//										- Output parameters are passed to the API and before returning NTSTATUS, those outputs populated
//                              NOTE: StartAwaiter is a KShared<> derivation. Use the static factory Create(). StartAwaiter instances
//                                    are the equiv of a co_routine frame but with a ref count controlled life time. It leaves open the
//                                    the reuse possibility.
//
//		<TODO: richhas: Add: KCoService$Open/CloseAwaiter docs
//
//		System Structure and Runtime Context:
//			An instance of a KTL runtime is represented by, and logically contained in, an instance of the KtlSystemBase class. Typically the class is
//			derived from to house application specific bootstrap and shutdown behaviors. Most of the heavy lifting wrt startup and shutdown is managed
//			by the the base class itself. Typically there is one derived instance of KAsyncServiceBase representing the entire application runtime
//			paired with the application startup/shutdown behaviors in the application derivation of KtlSystemBase. This singular application KService is
//			Opened and Closed by application logic; so typically the application logic will tell the KtlSystem to start and shutdown. In the case of shutdown
//			once all application memory is released from all heaps the shutdown can complete and return to the application KSystemBase derived code.
//			This approach demands that all dynamic memory be allocated on the heaps of the subject KtlSystem and that all async OS operations be represent
//			by a corresponding KAsync instances. It is the job of the application's main service logic to trigger closure in all sub services and those
//			in-turn canceling as needed KAsync's wait for OS async activity and such.
//
//

export namespace ktl
{
#if defined(OPENSF_KTL_COROUTINE_TESTS)
    namespace coroutine_test
    {
        extern thread_local bool failTaskAllocation;
        extern thread_local bool failAwaitableAllocation;
        extern std::atomic<std::size_t> liveFrames;
        extern std::atomic<unsigned> retries, readyRetries, suspendRetries, finalizeRetries;
        extern std::atomic<bool> eitherReadyFastPath;
        extern std::atomic<unsigned> eitherReadyDelayMs;
    }
#endif

    // Fire and forget async forked coroutine
    //
    // Function Usage:
    //
    //   /* As a static or global function */
    //   Task MyGlobalTask(...)
    //   {
    //   ...
    //   }
    //
    //   /* As an instance method in a KShared<> derivation
    //   class MyShared : public KShared<MyShared>
    //   {
    //       Task MySharedTask(...)
    //       {
    //           KCoShared$ApiEntry();   // Required to keep MyShared from dtor'ing until MySharedTask()
    //                                   // goes out of scope.
    //           ...
    //       }
    //   };
    //
    //   /* As an instance method on an active KAsyncContext */
    //   class MyAsync : public KAsyncContextBase...
    //   {
    //       Task MyAsyncTaskApi(...)
    //       {
    //           KCoAsync$TaskEntry();       // Required to keep MyAsync from completing until MyAsyncTaskApi()
    //                                       // goes out of scope.
    //           ...
    //       }
    //   };
    //
    struct Task final
    {
        struct promise_type
        {
            void* operator new(std::size_t size) noexcept;
            void operator delete(void* frame) noexcept;

            static Task get_return_object_on_allocation_failure() { return Task(true); }
            Task get_return_object() { return Task(false); }
            void return_void() {}
            auto initial_suspend() { return std::suspend_never{}; }
            auto final_suspend() noexcept { return std::suspend_never{}; }
            void unhandled_exception() noexcept
            {
                ktl::Invariant(false, "false");
            }

            promise_type(promise_type const&) noexcept = delete;
            promise_type& operator=(promise_type const&) noexcept = delete;

        #if defined(K_UseResumableDbgExt)
            // Debug extension support
            promise_type()
            {
                {
                    std::lock_guard guard(gs_GlobalLock);
                    gs_List.InsertBottom(_ListEntry);
                }
            }

            ~promise_type()
            {
                {
                    std::lock_guard guard(gs_GlobalLock);
                    _ListEntry.Remove();
                }
            }

            LinkListEntry                   _ListEntry;
            static std::mutex   gs_GlobalLock;
            static LinkListHeader           gs_List;
        #else
            promise_type() {}
        #endif
        };

        // Used to detect if a Task's co_routine frame was allocated
        bool IsTaskStarted() { return !_AllocationFailureTask; }

#if defined(K_UseResumableDbgExt)
        // Debug extension support
        using EnumCallback = void (*)(promise_type&);
        static void EnumActiveTasks(EnumCallback Callback);
#endif

    private:
        friend promise_type;
        bool        _AllocationFailureTask = false;

        Task(/* [in] */ bool FailedAllocation) : _AllocationFailureTask(FailedAllocation) {}
    };

    // Alias for typeless exception state variable
    typedef std::exception_ptr ExceptionHandle;

    // Common state-machine state helper for Awaitable<> implementations
    class AwaitableState
    {
        static constexpr std::uint32_t ReadyBit = 1u << 0;
        static constexpr std::uint32_t SuspendedBit = 1u << 1;
        static constexpr std::uint32_t FinalHeldBit = 1u << 2;
        static constexpr std::uint32_t CalloutBit = 1u << 3;
        static constexpr std::uint32_t AwaitSuspendBit = 1u << 4;
        static constexpr std::uint32_t ResumedBit = 1u << 5;
        static constexpr std::uint32_t UnusedBits = ~(ReadyBit | SuspendedBit | FinalHeldBit |
            CalloutBit | AwaitSuspendBit | ResumedBit);
        std::atomic<std::uint32_t> _StateValue{0};

        explicit AwaitableState(std::uint32_t bits) : _StateValue(bits) {}

        bool TrySetBitsWhileNot(std::uint32_t bits, std::uint32_t excluded, AwaitableState* ResultOnTrue = nullptr)
        {
#if defined(OPENSF_KTL_COROUTINE_TESTS)
            bool didSpin = false;
#endif
            auto current = _StateValue.load();
            for (;;)
            {
                ktl::Invariant((current & UnusedBits) == 0, "(current & UnusedBits) == 0");
                ktl::Invariant((current & bits) == 0, "(current & bits) == 0"); // Each transition is a one-shot.
                if (current & excluded) { return false; }
                if (_StateValue.compare_exchange_strong(current, current | bits)) { break; }
#if defined(OPENSF_KTL_COROUTINE_TESTS)
                ++coroutine_test::retries;
                didSpin = true;
#endif
            }

#if defined(OPENSF_KTL_COROUTINE_TESTS)
            if (didSpin)
            {
                if (bits == ReadyBit)
                    ++coroutine_test::readyRetries;
                else if (bits == SuspendedBit)
                    ++coroutine_test::suspendRetries;
                else if (bits == FinalHeldBit)
                    ++coroutine_test::finalizeRetries;
            }
#endif

            if (ResultOnTrue != nullptr)
            {
                ResultOnTrue->_StateValue = current | bits;
            }
            return true;
        }

    public:
        AwaitableState() = default;
        AwaitableState(const AwaitableState& other) : _StateValue(other._StateValue.load()) {}
        AwaitableState& operator=(/* [in] */ const AwaitableState& other)
        {
            _StateValue = other._StateValue.load();
            return *this;
        }

        inline void Reuse() { _StateValue = 0; }

        inline void ResultReady()
        {
            // Indicate Ready: Result (void, value, or exception yielded)
            TrySetBitsWhileNot(ReadyBit, 0);
        }

        inline bool TryToSuspend()
        {
            // Set Suspended iif TryToFinalize() has not raced ahead
            return TrySetBitsWhileNot(SuspendedBit, FinalHeldBit);
        }

        inline bool TryToFinalize(AwaitableState* ResultOnTrue = nullptr)
        {
            // Set _FinalHeld iif TryToSuspend() has not raced ahead
            return TrySetBitsWhileNot(FinalHeldBit, SuspendedBit, ResultOnTrue);
        }

        inline bool TryToScheduleCalloutOnFinalHeld()
        {
            // Set _CalloutOnFinalHeld iif TryToFinalize() has not raced ahead
            return TrySetBitsWhileNot(CalloutBit, FinalHeldBit);
        }

        inline void SetAwaitSuspendActive()
        {
            // Indicate suspend_await (co_await) is active and must be completed before another call to is is valid
            TrySetBitsWhileNot(AwaitSuspendBit, 0);
        }

        inline void SetResumed()
        {
            // Indicate that continuation occured async via resume()
            TrySetBitsWhileNot(ResumedBit, 0);
        }

        bool IsUnusedBitsValid() const { return !(GetValue() & UnusedBits); }
        bool IsReady() const { return GetValue() & ReadyBit; }
        bool IsSuspended() const { return GetValue() & SuspendedBit; }
        bool IsFinalHeld() const { return GetValue() & FinalHeldBit; }
        bool IsCalloutOnFinalHeld() const { return GetValue() & CalloutBit; }
        bool IsAwaitSuspendActive() const { return GetValue() & AwaitSuspendBit; }
        bool IsResumed() const { return GetValue() & ResumedBit; }
        std::uint64_t GetValue() const { return _StateValue.load(); }

        static AwaitableState Make_ResultReady() { return AwaitableState(ReadyBit); }
        static AwaitableState Make_Suspended() { return AwaitableState(SuspendedBit); }
        static AwaitableState Make_FinalHeld() { return AwaitableState(FinalHeldBit); }
        static AwaitableState Make_CalloutOnFinalHeld() { return AwaitableState(CalloutBit); }
        static AwaitableState Make_AwaitSuspendActive() { return AwaitableState(AwaitSuspendBit); }
        static AwaitableState Make_Resumed() { return AwaitableState(ResumedBit); }
        static AwaitableState Make_None() { return AwaitableState(UnusedBits); }

        bool ResetCalloutOnFinalHeld()
        {
            return _StateValue.fetch_and(~CalloutBit) & CalloutBit;
        }
    };

    // Special exceptions from underlying co_routine allocation plumbing
    struct FrameNotBoundException {};

    // Common base type of Awaitable<>::promise_type
    struct PromiseCommon
    {
    #if defined(K_UseResumableDbgExt)
        static std::mutex   gs_GlobalLock;
        static LinkListHeader           gs_List;
        LinkListEntry                   _ListEntry;
        void*                           _ReturnAddress;

        using EnumCallback = void(*)(PromiseCommon&);
        static void EnumActiveAwaitables(EnumCallback Callback);
    #endif

        using AwaitableCompletedCallback = void(*)(void* Ctx);

        AwaitableCompletedCallback  _CompletedCallback = nullptr;
        void*                       _CompletedCallbackCtx = nullptr;
        std::coroutine_handle<>          _awaiterHandle = nullptr;
        std::exception_ptr          _exception = nullptr;
        AwaitableState              _state;

        void* operator new(std::size_t size) noexcept;
        void operator delete(void* frame) noexcept;

        AwaitableState GetState() { return _state; }

        // Guarentee co_routines execute sync until first co_await is called
        auto initial_suspend() noexcept { return std::suspend_never{}; }

        void unhandled_exception() noexcept
        {
            _exception = std::current_exception();
            std::atomic_thread_fence(std::memory_order_seq_cst);

            // Safely mark as return value ready
            _state.ResultReady();
        }

    };

    #if defined(K_UseResumableDbgExt)
        static_assert(offsetof(PromiseCommon, _ListEntry) == 0, "_ListEntry must be at offset 0");
    #endif

    template <typename _RetT>
    struct Awaitable;

    template <typename _PromiseT>
    struct FinalAwaiter
    {
        bool await_ready() noexcept { return false; }
        void await_resume() noexcept {}

        static void await_suspend(/* [in] */ std::coroutine_handle<_PromiseT> h) noexcept
        {
            ktl::Invariant(h.promise()._state.IsReady(), "h.promise()._state.IsReady()");

            // Defer continuance thru await_suspend() if this completion path raced ahead
            AwaitableState      finalizedState;
            if (h.promise()._state.TryToFinalize(&finalizedState))
            {
                // NOTE: Once here "this" nor h can be considered stable because await_suspend() is allowed to
                //       cause continuance on another thread.

                if (finalizedState.IsCalloutOnFinalHeld())
                {
                    // Callout scheduled; reset state and do the callout; h is stable
                    if (h.promise()._state.ResetCalloutOnFinalHeld())
                    {
                        h.promise()._CompletedCallback(h.promise()._CompletedCallbackCtx);
                    }
                }

                return;     // continuance will occur via await_suspend()
            }

            // await_suspend() raced ahead - we'll resume on this path
            ktl::Invariant(!h.promise()._awaiterHandle.done(), "!h.promise()._awaiterHandle.done()");

#if defined(K_UseResumableDbgExt)
            // Untrack this awaiting promise
            h.promise()._ReturnAddress = nullptr;
            {
                std::lock_guard guard(PromiseCommon::gs_GlobalLock);
                h.promise()._ListEntry.Remove();
            }
#endif

            h.promise()._awaiterHandle.resume();
        }
    };

    template <typename _RetT>
    struct Promise : public PromiseCommon
    {
        _RetT value() const
        {
            return _returnValue;
        }

        void return_value(/* [in] */ const _RetT& Value)
        {
            _returnValue = Value;
            std::atomic_thread_fence(std::memory_order_seq_cst);

            // Safely mark as return value ready
            _state.ResultReady();
        }

        Awaitable<_RetT> get_return_object();
        // Called when allocation fails in operator new above
        static Awaitable<_RetT> get_return_object_on_allocation_failure();

        FinalAwaiter<Promise> final_suspend() noexcept { return FinalAwaiter<Promise>{}; }

        Promise() = default;
        Promise(Promise const&) noexcept = delete;
        Promise& operator=(Promise const&) noexcept = delete;
    private:
        _RetT _returnValue;
    };

    template <>
    struct Promise<void> : public PromiseCommon
    {
        using PromiseCommon::_CompletedCallback;

        void value() const
        {
        }

        void return_void()
        {
            // Safely mark as return void yielded (ready)
            _state.ResultReady();
        }

        Awaitable<void> get_return_object();
        // Called when allocation fails in operator new above
        static Awaitable<void> get_return_object_on_allocation_failure();

        FinalAwaiter<Promise> final_suspend() noexcept { return FinalAwaiter<Promise>{}; }

        Promise() = default;
        Promise(Promise const&) noexcept = delete;
        Promise& operator=(Promise const&) noexcept = delete;
    };

    template <typename _RetT>
    struct Awaitable
    {
        typedef Promise<_RetT> promise_type;
        std::coroutine_handle<promise_type> _myHandle = nullptr;          // nullptr indicates allocation failure

        explicit Awaitable(/* [in] */ std::coroutine_handle<promise_type> Handle) noexcept
            :  _myHandle(Handle)
        {
        };

        Awaitable() = default;

        Awaitable(/* [in] */ const Awaitable& Other) = delete;
        Awaitable& operator=(/* [in] */ const Awaitable& Other) = delete;

        Awaitable(/* [in] */ Awaitable&& Other) noexcept
        {
            _myHandle = Other._myHandle;
            Other._myHandle = nullptr;
        }

        Awaitable& operator=(/* [in] */ Awaitable&& Other) noexcept
        {
            if (&Other != this)
            {
                DestroyHandle();
                _myHandle = Other._myHandle;
                Other._myHandle = nullptr;
            }
            return *this;
        }

        ~Awaitable() noexcept
        {
            DestroyHandle();
        }

        void DestroyHandle()
        {
            if (_myHandle)
            {
                ktl::Invariant(_myHandle.promise()._state.IsResumed(), "_myHandle.promise()._state.IsResumed()");   // Can't leak uncompleted Awaitables - use ktl::Task or add co_await
                                                                      // This occurs when an Awaitable<> is active and has not been completed
                                                                      // via a co_wait before dtor'd. Sometimes the application really whats
                                                                      // to start a fire-and-forget async co_routine. In such cases ktl::Task
                                                                      // is the right form of awaitable to use. In all other cases, it is an
                                                                      // Application BUG to not co_wait an active Awaitable<>.

                _myHandle.destroy();
                _myHandle = nullptr;
            }
        }

        // Detect if actual co_routine is assigned to this awaitable; false could indicate an allocation failure
        explicit operator bool() const noexcept
        {
            return (_myHandle) ? true : false;
        }

        // Waitable behaviors
        bool await_ready() noexcept
        {
            if (!_myHandle)
            {
                return true;        // treat non-co_routine_bound situation as completed (e.g. co_routine Allocation failure)
            }
            return false;           // Always force await_suspend() and FinalAwaiter::await_suspend()
                                    // to settle their race
        }

        bool IsReady()
        {
            if (!_myHandle)
            {
                return true;
            }

            return _myHandle.promise()._state.IsReady();
        }

        bool IsComplete()
        {
            if (!_myHandle)
            {
                return true;                // treat non-co_routine_bound situation as completed (e.g. co_routine Allocation failure)
            }
            return _myHandle.done();
        }

        _RetT await_resume()
        {
            if (!_myHandle)
            {
                throw FrameNotBoundException{};         // Most likely a co_routine frame allocation failure
            }

            if (!_myHandle.promise()._state.IsResumed())
            {
                ktl::Invariant(_myHandle.done(), "_myHandle.done()");               // Must be done if resumption is being attempted
                _myHandle.promise()._state.SetResumed();    // done this way to help catch illegal parallel callers
            }

            if ((bool)(_myHandle.promise()._exception))
            {
                std::rethrow_exception(_myHandle.promise()._exception);
            }

            return _myHandle.promise().value();
        }

        bool await_suspend(/* [in] */ std::coroutine_handle<> Handle) noexcept
        {
            if (!_myHandle)
            {
                return false;       // treat non-co_routine_bound situation as completed (e.g. co_routine Allocation failure)
            }

            if (_myHandle.promise()._state.IsResumed())
            {
                // allow for extra calls suspension sequences after completion - given await_ready() always rets false
                return false;
            }

            // Assert if await_suspended has been called and we have reached this point. Protect promise state from a buggy
            // app with racing co_await.
            _myHandle.promise()._state.SetAwaitSuspendActive();

            _myHandle.promise()._awaiterHandle = Handle;    // to be undone if not suspended
#if defined(K_UseResumableDbgExt)
                                                            // Record our suspension address and track this awaiting promise - to be undone if not suspended
            _myHandle.promise()._ReturnAddress = __builtin_return_address(0);
            {
                std::lock_guard guard(PromiseCommon::gs_GlobalLock);
                PromiseCommon::gs_List.InsertTop(_myHandle.promise()._ListEntry);
            }
#endif
            std::atomic_thread_fence(std::memory_order_seq_cst);

            ktl::DebugAssert([&] { return !_myHandle.promise()._state.IsCalloutOnFinalHeld(); });     // Application fault: Callout can't be scheduled and co_await issued
            if (_myHandle.promise()._state.TryToSuspend())
            {
                // Ok - suspending - this suspension path raced ahead of the completion path;
                // defer continuance to FinalAwaiter::await_suspend()
                return true;
            }

            // Not suspending - completion path has raced ahead but of course did not attempt to resume
            ktl::Invariant(_myHandle.promise()._state.IsReady(), "_myHandle.promise()._state.IsReady()");
            _myHandle.promise()._awaiterHandle = nullptr;

#if defined(K_UseResumableDbgExt)
            // UNDO: Untrack this awaiting promise
            _myHandle.promise()._ReturnAddress = nullptr;
            {
                std::lock_guard guard(PromiseCommon::gs_GlobalLock);
                _myHandle.promise()._ListEntry.Remove();
            }
#endif

            return false;
        }

        // Try and schedule a completion callback; returns true is callback set; false Awaitable was completed already
        //
        // CalloutOnFinalHeld is auto cleared by a completing thread just before callback is made
        bool TrySetFinalHeldCallback(PromiseCommon::AwaitableCompletedCallback Callback, void* Ctx)
        {
            ktl::Invariant(_myHandle && !_myHandle.promise()._state.IsCalloutOnFinalHeld(),
                "_myHandle && !_myHandle.promise()._state.IsCalloutOnFinalHeld()");

            _myHandle.promise()._CompletedCallback = Callback;
            _myHandle.promise()._CompletedCallbackCtx = Ctx;
            return _myHandle.promise()._state.TryToScheduleCalloutOnFinalHeld();
        }

        // returns true iif FinalHeldCallback was set and was cleared by this call
        bool ClearFinalHeldCallback()
        {
            ktl::Invariant(static_cast<bool>(_myHandle), "_myHandle");
            return _myHandle.promise()._state.ResetCalloutOnFinalHeld();
        }

        bool IsExceptionCompletion()
        {
            if (!_myHandle)
            {
                return true;                // treat non-co_routine_bound situation as completed (e.g. co_routine Allocation failure)
            }
            ktl::Invariant(_myHandle.done(), "_myHandle.done()");
            return (bool)(_myHandle.promise()._exception);
        }

        ExceptionHandle GetExceptionHandle()
        {
            if (!_myHandle)
            {
                return std::make_exception_ptr<FrameNotBoundException>(FrameNotBoundException{});
            }
            ktl::Invariant((bool)(_myHandle.promise()._exception), "(bool)(_myHandle.promise()._exception)");
            return _myHandle.promise()._exception;
        }

        AwaitableState GetState() { return _myHandle.promise()._state; }
    };

    static_assert((sizeof(Awaitable<int>) == 8), "ktl::Awaitable<T> too large");
    static_assert((sizeof(Awaitable<void>) == 8), "ktl::Awaitable<void> too large");
}

namespace ktl
{
    template <typename T>
    inline Awaitable<T> Promise<T>::get_return_object()
    {
        return Awaitable<T>(std::coroutine_handle<Promise<T>>::from_promise(*this));
        // NOTE: The ctor'd Awaitable is done in-place inside of the calling coroutine's supplied memory
        //       -- typically as a local
    }

    // Called when allocation fails in operator new above
    template <typename T>
    inline Awaitable<T> Promise<T>::get_return_object_on_allocation_failure()
    {
        return Awaitable<T>();
    }

    inline Awaitable<void> Promise<void>::get_return_object()
    {
        return Awaitable<void>(std::coroutine_handle<Promise<void>>::from_promise(*this));
        // NOTE: The ctor'd Awaitable is done in-place inside of the calling coroutine's supplied memory
        //       -- typically as a local
    }

    // Called when allocation fails in operator new above
    inline Awaitable<void> Promise<void>::get_return_object_on_allocation_failure()
    {
        return Awaitable<void>();
    }


}

export namespace ktl
{
    //* Coroutine optimized async lock
    //
    // Description: In a pure coroutine environment when running mostly on ktl threads or you have a known worst case recursion limit,
    // this async lock imp will be better perf and result in fewer heap objects being allocated.
    //
    struct KCoLock
    {
    private:
        // Stall continuance until Callback() or Continuation::Execute()
        static ktl::Awaitable<void> Staller();

    public:
        KCoLock(/* [in] */ KtlSystem& Sys) : _system(Sys) {}

        ~KCoLock()
        {
            ktl::Invariant(!_isOwned && _awaiters.IsEmpty(), "!_isOwned && _awaiters.IsEmpty()");
        }

        //* Acquire Lock
        ktl::Awaitable<void> AcquireAsync();

        // Release a lock that was acquired via AcquireAsync() - returns false on OOM condition
        //
        // Paramemters: AllowRecursion (optional): Defaults to false. When true, resumption of the next
        //                                         awaiting coroutine will occur sync to the caller's thread.
        //                                         As such recursion can occur and thus stack overflow could occur
        //                                         unless the caller can guarantee max depth. This mode, if such
        //                                         a guarantee can be made is very performant.
        //
        //                                         When runing on a KTL thread, there is a very little perf value
        //                                         to be had by passing true.
        //
        bool Release(/* [in][optional] */ bool AllowRecursion = false);

    private:
        struct Continuation : public KThreadPool::WorkItem, public LinkListEntry
        {
            std::coroutine_handle<>  _crHandle = nullptr;

            void Execute() override
            {
                _crHandle.resume();
            }
        };

    private:
        KCoLock() = delete;

        // continue from a sys TP worker thread
        static void Callback(void* Param)
        {
            ((Continuation*)Param)->_crHandle.resume();
        }

    private:
        std::mutex       _myLock;
        LinkListHeader  _awaiters;
        bool            _isOwned = false;
        KtlSystem&      _system;
    };


    //* General helper to await for either of two Awaitables to be in a completed (ready) state
    //
    //	Usage: co_await EitherReady(Awaitable<T|void>& Aw1, Awaitable<T|void>& Aw2);
    //         if (Aw1.IsReady()) co_wait Aw1; ...;
    //         if (Aw2.IsReady()) co_wait Aw2; ...;
    //
    template <typename _AwrT1, typename _AwrT2>
    ktl::Awaitable<void> EitherReady(KtlSystem& Sys, _AwrT1& Awaiter1, _AwrT2& Awaiter2)
    {
        bool ready[] = { Awaiter1.IsReady(), Awaiter2.IsReady() };
        if (std::any_of(std::begin(ready), std::end(ready), [](bool b) {return b; }))
        {
#if defined(OPENSF_KTL_COROUTINE_TESTS)
            if (coroutine_test::eitherReadyFastPath)
#endif
            {
                co_return;
            }
        }

        // Dummy coroutine that works as a stall point
        static auto SuspendUntil = []() -> ktl::Awaitable<void>
        {
            co_await std::suspend_always();
            co_return;
        };

        ktl::Awaitable<void>    staller = SuspendUntil();           // Start a suspended coroutine
        std::atomic<bool>       firstAwaiter{false};

                                                                    // Callback Binding w/callback handler
        struct CallbackBinding
        {
            std::coroutine_handle<>      _stallerCRHandle = nullptr;
            KCoLock                 _awaiterCallbackDone;
            std::atomic<bool>&      _firstAwaiter;

            CallbackBinding() = delete;

            CallbackBinding(KtlSystem& Sys, std::coroutine_handle<> Stallerhandle, std::atomic<bool>& FirstAwaiter)
                : _stallerCRHandle(Stallerhandle),
                _awaiterCallbackDone(Sys),
                _firstAwaiter(FirstAwaiter)
            {
            }

            static void Callback(void* Ctx)         // Awaitable<> ready callback - see TrySetFinalHeldCallback()
            {
                CallbackBinding&       _this = *((CallbackBinding*)Ctx);

                bool wasSet = _this._firstAwaiter.exchange(true);
                if (!wasSet)
                {
                    // First thru - cause staller to unstall pending co_await
                    _this._stallerCRHandle.resume();
                }
                ktl::Invariant(_this._awaiterCallbackDone.Release(true), "_this._awaiterCallbackDone.Release(true)");       // signal this callback is done with "*_this" and local frame state
            }
        };

        CallbackBinding     bindings[] =
        {
            {Sys, staller._myHandle, firstAwaiter},
            {Sys, staller._myHandle, firstAwaiter}
        };

        for (auto& binding : bindings)
        {
            co_await binding._awaiterCallbackDone.AcquireAsync();      // preacquire; done so lock (_awaiterCallbackDone) can be used as an event
        }

        // Attempt to schedule completion-held callbacks on passed Awaitable<>s
        bool awaiterHeldCallbackScheduled[] =
        {
            Awaiter1.TrySetFinalHeldCallback(bindings[0].Callback, &bindings[0]),
            Awaiter2.TrySetFinalHeldCallback(bindings[1].Callback, &bindings[1])
        };

        bool awaitStaller = false;
        bool resume = false;
        // At this point each awaiter can: 1) be complete already (!awaiterXHeldCallbackScheduled), or 2) racing to call its callback once completed
        if (std::all_of(std::begin(awaiterHeldCallbackScheduled), std::end(awaiterHeldCallbackScheduled), [](bool b) {return b; }))
        {
            // Both were scheduled; wait for first one to callback
            co_await staller;
            ktl::DebugAssert([&] { return static_cast<bool>(firstAwaiter); });
        }
        else
        {
            awaitStaller = true;
            resume = true;
        }

        bool awaiterWasHeld[] =
        {
            awaiterHeldCallbackScheduled[0] ? Awaiter1.ClearFinalHeldCallback() : false,
            awaiterHeldCallbackScheduled[1] ? Awaiter2.ClearFinalHeldCallback() : false
        };

        // Let any in-progress callback finish (with bound locals)
        for (int i = 0; i < 2; ++i)
        {
            if (awaiterHeldCallbackScheduled[i])
            {
#if defined(OPENSF_KTL_COROUTINE_TESTS)
                if (auto delay = coroutine_test::eitherReadyDelayMs.load(); awaitStaller && delay > 0)
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(delay));
                }
#endif
                if (!awaiterWasHeld[i])
                {
                    // awaiter did/is going to call back - wait until callback done -- test path #2
                    co_await bindings[i]._awaiterCallbackDone.AcquireAsync();
                    ktl::DebugAssert([&] { return static_cast<bool>(firstAwaiter); });                  // required: callback resumed staller()
                    resume = false;
                }
            }
        }

        if (resume)
        {
            ktl::DebugAssert([&] { return !firstAwaiter; });                 // callback did not resume staller()
                                                    // both awaiters completed before we could set the held-callbacks
            staller._myHandle.resume();             // make sure we can fall thru the co_await below
        }

        // undo preacquire
        for (auto& binding : bindings)
        {
            ktl::Invariant(binding._awaiterCallbackDone.Release(true), "binding._awaiterCallbackDone.Release(true)");    // undo preacquires
        }

        if (awaitStaller)
        {
            co_await staller;
        }

        ktl::DebugAssert([&] { return !Awaiter1.GetState().IsCalloutOnFinalHeld() && !Awaiter2.GetState().IsCalloutOnFinalHeld(); });
        co_return;
    }

    //* General helper to convert an Awaitable to a Task at runtime
    //      Provides a means to hand off completion to a background Task
    //
    //	Usage: ToTask(Awaitable<T|void>(...));
    //
    template <typename _AwrT>
    Task ToTask(_AwrT&& A)
    {
        auto awaitable = std::move(A);      // Take the contents of A
        if (awaitable)
        {
            try
            {
                co_await awaitable;
            }
            catch (...)
            {
                // Todo: Consider what if anything to do.
            }
        }
    }

    //* General thread sync awaitor function - Thanks Gor (gorn)!
    //
    //	Usage: T|void x = SyncWait(Awaitable<T|void>(...))
    //
    template <typename _AwrT>
    auto SyncAwait(_AwrT&& A)
    {
        ktl::DebugAssert([&] { return !KtlSystem::IsCurrentThreadOwned(); });
        if (!A.await_ready())
        {
            KEvent taskJoinedEvent;

            auto AwaitAsync = [&]() -> Task
            {
                try
                {
                    co_await A;
                }
                catch (...)
                {
                    // Will be rethrown at #1 below
                }

                taskJoinedEvent.SetEvent();
            };

            Task t = AwaitAsync();
            ktl::Invariant(t.IsTaskStarted(), "t.IsTaskStarted()");
            taskJoinedEvent.WaitUntilSet();
        }
        return A.await_resume();      // #1
    }

    //** Static co_routine helpers
    class CorHelper
    {
    public:
        //* Helper to gain access to a current coroutine's own Promise
        //
        //  usage: auto&  myPromise = co_await CorHelper::GetCurrentPromise();
        //
        template <typename TPromise>
        struct GetCurrentPromiseAwaiter
        {
            TPromise* me;
            bool await_ready() { return false; }
            void await_suspend(/* [in] */ std::coroutine_handle<TPromise> h) {
                me = &h.promise();
                h.resume();
            }
            TPromise* await_resume() { return me; }
        };

        template <typename TPromise>
        static GetCurrentPromiseAwaiter<TPromise> GetCurrentPromise()
        {
            return GetCurrentPromiseAwaiter<TPromise>();
        }

        //* Helper to guarantee after continuance on a non-ktl thread.
        //
        //	Usage: bool worked = co_await ktl::ContinueOnNonKtlThread(myKtlSystem);
        //
        // Returns: true    - on non-ktl thread
        //          false   - could not schedule non-ktl thread for continuance
        //
        static Awaitable<bool> ContinueOnNonKtlThread(KtlSystem& Sys);

        //* Helper to continue the current coroutine execution after being
        //  dispatched via a thread supplied by the passed KThreadPool
        //
        //  usage example:
        //      co_await CorHelper::ThreadPoolThread(GetThisKtlSystem().DefaultSystemThreadPool());
        //
        struct ThreadPoolThreadAwaitable;
        static __declspec(noinline) ThreadPoolThreadAwaitable ThreadPoolThread(KThreadPool& ThreadPoolToUse)
        {
            return ThreadPoolThreadAwaitable(ThreadPoolToUse);
        }

        struct ThreadPoolThreadAwaitable : private KThreadPool::WorkItem
        {
        private:
            std::coroutine_handle<>  _myHandle = nullptr;
            KThreadPool*        _threadPoolToUse = nullptr;

            __declspec(noinline) void Execute() override
            {
                std::coroutine_handle<> handle = _myHandle;
                _myHandle = nullptr;
                std::atomic_thread_fence(std::memory_order_seq_cst);

                handle.resume();
            }

            // No default or copy ctor, or copy/move ops
            ThreadPoolThreadAwaitable() = delete;
            ThreadPoolThreadAwaitable(ThreadPoolThreadAwaitable&) = delete;
            ThreadPoolThreadAwaitable& operator=(ThreadPoolThreadAwaitable const&) = delete;
            ThreadPoolThreadAwaitable& operator=(ThreadPoolThreadAwaitable const&&) = delete;

        public:
            __declspec(noinline) ThreadPoolThreadAwaitable(KThreadPool& ThreadPoolToUse)
            {
                _threadPoolToUse = &ThreadPoolToUse;
            }

            __declspec(noinline) ~ThreadPoolThreadAwaitable()
            {
                ktl::Invariant(!_myHandle, "!_myHandle");			// must be co_awaited on
            }

            __declspec(noinline) ThreadPoolThreadAwaitable(ThreadPoolThreadAwaitable&& Source)
            {
                _threadPoolToUse = Source._threadPoolToUse;
                _myHandle = Source._myHandle;
                Source._threadPoolToUse = nullptr;
                Source._myHandle = nullptr;
            }

            // co_await contract
            bool await_ready() { return false; }

            __declspec(noinline) void await_suspend(/* [in] */ std::coroutine_handle<> h)
            {
                _myHandle = h;
                std::atomic_thread_fence(std::memory_order_seq_cst);

                _threadPoolToUse->QueueWorkItem(*this);
            }

            void await_resume() {}
        };
    };

    namespace kasync
    {
        //* Common KAsyncContextBase derivation co_routine support class. See KTimer.cpp for usage example.
        class InplaceStartAwaiter : public KObject<InplaceStartAwaiter>
        {
        public:
            InplaceStartAwaiter(
                /* [in] */ KAsyncContextBase& Async,
                /* [in][optional] */ KAsyncContextBase* const Parent,
                /* [in][optional] */ KAsyncGlobalContext* const GlobalContext)
            {
                Reuse(Async, Parent, GlobalContext);
            }

            InplaceStartAwaiter()
            {
                ktl::Invariant(!_awaiterHandle, "!_awaiterHandle");
                _async = nullptr;
                _parentAsync = nullptr;
                _globalContext = nullptr;
                _status = ktl::status::success;
                _doStart = true;
            }

            ~InplaceStartAwaiter();

            void SetDoStart(bool DoStart)
            {
                _doStart = DoStart;
            }

            void Reuse(
                /* [in] */ KAsyncContextBase& Async,
                /* [in][optional] */ KAsyncContextBase* const Parent,
                /* [in][optional] */ KAsyncGlobalContext* const GlobalContext)
            {
                ktl::Invariant(!_awaiterHandle, "!_awaiterHandle");
                _async = &Async;
                _parentAsync = Parent;
                _globalContext = GlobalContext;
                _status = ktl::status::success;
                _doStart = true;
                _state.Reuse();
            }

            bool await_ready() { return false; }

            ktl::StatusCode await_resume()
            {
                return _status;
            }

            bool await_suspend(/* [in] */ std::coroutine_handle<> CrHandle)
            {
                return DoAwaitSuspend(CrHandle);
            }

            KAsyncContextBase::CompletionCallback GetInternalCallback()
            {
                KAsyncContextBase::CompletionCallback callback;
                callback.Bind(this, &InplaceStartAwaiter::OnCompletionCallback);

                return callback;
            }

        protected:
            bool DoAwaitSuspend(/* [in] */ std::coroutine_handle<> CrHandle);

        private:
            void OnCompletionCallback(
                /* [in][optional] */ KAsyncContextBase* const,           // Parent Async Awaiter; can be nullptr
                /* [in] */ KAsyncContextBase& CompletingAsync) noexcept;

        private:
            KAsyncContextBase*      _async;
            KAsyncContextBase*      _parentAsync;
            KAsyncGlobalContext*    _globalContext;
            std::coroutine_handle<>      _awaiterHandle = nullptr;
            AwaitableState          _state;
            ktl::StatusCode                _status;
            bool                    _doStart;
        };

        class StartAwaiter : public InplaceStartAwaiter, public KShared<StartAwaiter>
        {
            friend class KShared<StartAwaiter>;
            friend void ::_delete<StartAwaiter>(StartAwaiter*);
            StartAwaiter() = delete;
            StartAwaiter(StartAwaiter const&) = delete;
            StartAwaiter& operator=(StartAwaiter const&) = delete;
            ~StartAwaiter();

        public:
            static constexpr bool KIsSharedClassImp = true;
            using SPtr = KSharedPtr<StartAwaiter>;
            using CSPtr = KSharedPtr<StartAwaiter const>;

            // Add static factory
            static __declspec(noinline)
            ktl::StatusCode Create(/* [in] */ KAllocator& Allocator,
                    /* [in] */ std::uint32_t Tag,
                    /* [in] */ KAsyncContextBase& Async,
                    /* [out] */ StartAwaiter::SPtr& Result,
                    /* [in][optional] */ KAsyncContextBase* const Parent = nullptr,
                    /* [in][optional] */ KAsyncGlobalContext* const GlobalContext = nullptr)
            {
                Result = new (Tag, Allocator) StartAwaiter(Async, Parent, GlobalContext);
                if (!Result)
                {
                    return ktl::status::insufficient_resources;
                }

                if (!ktl::status::succeeded(Result->Status()))
                {
                    return (std::move(Result))->Status();
                }

                return ktl::status::success;
            }

            bool await_suspend(/* [in] */ std::coroutine_handle<> CrHandle)
            {
                StartAwaiter::SPtr      thisPtr = this;         // keep stable until return
                return DoAwaitSuspend(CrHandle);
            }

        private:
            StartAwaiter(
                /* [in] */ KAsyncContextBase& Async,
                /* [in][optional] */ KAsyncContextBase* const Parent,
                /* [in][optional] */ KAsyncGlobalContext* const GlobalContext)
                : InplaceStartAwaiter(Async, Parent, GlobalContext)
            {
            }
        };
    }
}

// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

module;
#include <cstddef>

module opensf.ktl.coroutines;
import std;

namespace ktl
{
#if defined(OPENSF_KTL_COROUTINE_TESTS)
    namespace coroutine_test
    {
        thread_local bool failTaskAllocation = false;
        thread_local bool failAwaitableAllocation = false;
        std::atomic<std::size_t> liveFrames{0};
        std::atomic<unsigned> retries{0}, readyRetries{0}, suspendRetries{0}, finalizeRetries{0};
        std::atomic<bool> eitherReadyFastPath{true};
        std::atomic<unsigned> eitherReadyDelayMs{0};
    }
#endif

    static void* AllocateFrame(std::size_t size) noexcept
    {
        auto frame = ::operator new(size, std::nothrow);
#if defined(OPENSF_KTL_COROUTINE_TESTS)
        if (frame) { ++coroutine_test::liveFrames; }
#endif
        return frame;
    }

    static void FreeFrame(void* frame) noexcept
    {
#if defined(OPENSF_KTL_COROUTINE_TESTS)
        ktl::Invariant(coroutine_test::liveFrames.fetch_sub(1) > 0, "coroutine_test::liveFrames.fetch_sub(1) > 0");
#endif
        ::operator delete(frame);
    }

    void* Task::promise_type::operator new(std::size_t size) noexcept
    {
#if defined(OPENSF_KTL_COROUTINE_TESTS)
        if (coroutine_test::failTaskAllocation) { return nullptr; }
#endif
        return AllocateFrame(size);
    }

    void Task::promise_type::operator delete(void* frame) noexcept { FreeFrame(frame); }

    void* PromiseCommon::operator new(std::size_t size) noexcept
    {
#if defined(OPENSF_KTL_COROUTINE_TESTS)
        if (coroutine_test::failAwaitableAllocation) { return nullptr; }
#endif
        return AllocateFrame(size);
    }

    void PromiseCommon::operator delete(void* frame) noexcept { FreeFrame(frame); }

    ktl::Awaitable<void> KCoLock::Staller()
    {
        co_await std::suspend_always{};
        co_return;
    }

    ktl::Awaitable<void> KCoLock::AcquireAsync()
    {
        Continuation            continuation;
        ktl::Awaitable<void>    staller;

        {
            std::lock_guard guard(_myLock);
            if (!_isOwned)
            {
                ktl::DebugAssert([&] { return _awaiters.IsEmpty(); });
                _isOwned = true;
                co_return;
            }

            // Suspend this acquire until it is its turn
            _awaiters.InsertBottom(continuation);

            // capture std::coroutine_handle<> for Staller()
            staller = Staller();
            continuation._crHandle = staller._myHandle;
        }

        co_await staller;           // Stall
        co_return;
    }

    bool KCoLock::Release(/* [in][optional] */ bool AllowRecursion)
    {
        Continuation*       nextOwner = nullptr;
        bool                doScheduleOnSysTP = ((!AllowRecursion) && (!_system.IsCurrentThreadOwned()));

        {
            std::lock_guard guard(_myLock);
            ktl::Invariant(_isOwned, "_isOwned");
            _isOwned = false;
            if (_awaiters.IsEmpty())
            {
                // No awaiters
                return true;
            }

            // Let next _awaiter run
            nextOwner = static_cast<Continuation*>(&_awaiters.GetTop().Remove());
            _isOwned = true;

        }

        if (AllowRecursion)
        {
            nextOwner->_crHandle.resume();
            return true;
        }

        // continue from top of stack
        if (!doScheduleOnSysTP)
        {
            // Defer to top of this ktl thread stack
            _system.DefaultSystemThreadPool().QueueWorkItem(*nextOwner, true);
        }
        else if (!KThreadPool::TrySubmit(Callback, nextOwner))
        {
            // Ownership was reserved, so new waiters can only have joined the tail.
            {
                std::lock_guard guard(_myLock);
                _awaiters.InsertTop(*nextOwner);
            }
            return false;
        }

        return true;
    }

    Awaitable<bool> CorHelper::ContinueOnNonKtlThread(KtlSystem& Sys)
    {
        struct DeferredCallback : public KThreadPool::WorkItem
        {
        public:
            std::coroutine_handle<>  _coToContinue = nullptr;
            bool                _WasScheduled = false;
            std::mutex           _callbackThreadHold;
            void (*_startFunc)(void*);

            // Guarenteeded to be called after the current ktl thread has returned from QueueUserWorkItem
            // because of co_await suspension
            void Execute() override
            {
                // We must schedule a system TP thread to resume activity and get that indication
                // before it is allowed to run
                _callbackThreadHold.lock();

                bool scheduled = KThreadPool::TrySubmit(_startFunc, this);
                _WasScheduled = scheduled;
                _callbackThreadHold.unlock();      // let _startFunc() run
                if (!scheduled)
                {
                    // Could not schedule the sys TP work item - force resumption
                    _coToContinue.resume();
                }
            }

        } deferedCallback;

        static auto callback = [](void* Param) -> void
        {
            DeferredCallback&       callbackState = *((DeferredCallback*)Param);

            // Sync to Execute() realizing result of QueueUserWorkItem();
            callbackState._callbackThreadHold.lock();
            callbackState._callbackThreadHold.unlock();

            callbackState._coToContinue.resume();               // Continue at #1
        };

        static auto SuspendUntil = []() -> ktl::Awaitable<void>
        {
            co_await std::suspend_always();
            co_return;
        };

        //* If already on non-ktl thread - don't bother
        if (!Sys.IsCurrentThreadOwned())
        {
            // Already on non-ktl thread
            co_return true;
        }

        // Start stalled co_routine; only completes when callback() does explicit resumption
        // after co_await below has returned this caller's thread
        ktl::Awaitable<void> x = SuspendUntil();

        // callback() and deferedCallback::Execute() Params
        deferedCallback._coToContinue = x._myHandle;
        deferedCallback._startFunc = callback;

        // deferedCallback::Execute() is guaranteeed to NOT to be called until after the currect KTL thread
        // returns from within the co_await below - in suspension
        Sys.DefaultSystemThreadPool().QueueWorkItem(deferedCallback, true);
        co_await x;
        //* Continued from #1: On TP worker thread

        co_return deferedCallback._WasScheduled;
    }

    bool kasync::InplaceStartAwaiter::DoAwaitSuspend(/* [in] */ std::coroutine_handle<> CrHandle)
    {
        // Assert if await_suspended has been called and we have reached this point. Protect promise state from a buggy
        // app with racing co_await.
        _state.SetAwaitSuspendActive();

        ktl::Invariant(!_awaiterHandle, "!_awaiterHandle");
        _awaiterHandle = CrHandle;                  // Assume we are going to suspend

        if (_doStart)
        {
            class PrivateAsyncDef : public KAsyncContextBase
            {
            public:
                using KAsyncContextBase::Start;
            };

            // Access the protected base member without downcasting the actual operation.
            auto start = &PrivateAsyncDef::Start;
            (_async->*start)(_parentAsync, GetInternalCallback(), _globalContext);
        }

        // NOTE: "this" must (will) stay stable until return from this function
        if (_state.TryToSuspend())
        {
            // Ok - suspending - this suspension path raced ahead of the completion path;
            // defer continuance to OnCompletionCallback()
            return true;
        }

        // The OnCompletionCallback() path raced ahead - we are completing sync
        _awaiterHandle = nullptr;           // Undo the suspension assumption
        return false;
    }

    void kasync::InplaceStartAwaiter::OnCompletionCallback(
        /* [in][optional] */ KAsyncContextBase* const,           // Parent Async Awaiter; can be nullptr
        /* [in] */ KAsyncContextBase& CompletingAsync) noexcept
    {
        _status = CompletingAsync.Status();
        ktl::Invariant((!_doStart) || !_awaiterHandle.done(), "(!_doStart) || !_awaiterHandle.done()");      // !_doStart can indicate that _awaiterHandle has not been set yet
                                                                // we depend on _state to order access
        _async = nullptr;
        _parentAsync = nullptr;
        _globalContext = nullptr;

        // Defer continuance thru await_suspend() if this completion path raced ahead
        if (_state.TryToFinalize())
        {
            return;     // continuance will occur via await_suspend()
        }

        // await_suspend() raced ahead and suspended - we'll resume on this path
        ktl::DebugAssert([&] { return !_awaiterHandle.done(); });

        std::coroutine_handle<>      awaiterHandle = _awaiterHandle;
        _awaiterHandle = nullptr;
        awaiterHandle.resume();             // continue sync @ this->await_resume()
                                            // !NOTE: 'this' not valid from this point
    }

    namespace kasync
    {
        InplaceStartAwaiter::~InplaceStartAwaiter()
        {
            ktl::Invariant(!_awaiterHandle, "!_awaiterHandle");
        }

        StartAwaiter::~StartAwaiter() = default;
    }

#if defined(K_UseResumableDbgExt)
    std::mutex      Task::promise_type::gs_GlobalLock;
    LinkListHeader              Task::promise_type::gs_List;

    std::mutex      PromiseCommon::gs_GlobalLock;
    LinkListHeader              PromiseCommon::gs_List;

    void Task::EnumActiveTasks(EnumCallback Callback)
    {
        {
            std::lock_guard guard(promise_type::gs_GlobalLock);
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
        {
            std::lock_guard guard(PromiseCommon::gs_GlobalLock);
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

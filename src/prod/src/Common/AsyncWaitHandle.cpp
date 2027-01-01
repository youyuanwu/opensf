// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AsyncWaitHandle.h"
#include "Common/AsyncOperation.h"
#include "Common/Global.h"
#include "Common/Threadpool.h"
#include "Common/TimedAsyncOperation.h"

import std;
import opensf.common.tracing;
import opensf.os.ipc_event;

using namespace Common;
namespace ipc = opensf::os::ipc_event;

namespace
{
    ipc::service & WaitService()
    {
        static auto service = make_global<ipc::service>();
        return *service;
    }

    struct Waiter
    {
        AsyncOperationSPtr op;
        std::stop_source nativeWait{std::nostopstate};
    };

    struct Completions
    {
        std::vector<AsyncOperationSPtr> ready;
        std::deque<Waiter> failed;
        std::error_code error;

        void Finish() const
        {
            for (auto const & op : ready) { op->FinishComplete(op); }
            for (auto const & waiter : failed)
                waiter.op->TryComplete(waiter.op, ErrorCode::FromWin32Error(error.value()));
        }

        void Post()
        {
            if (ready.empty() && failed.empty()) { return; }
            Threadpool::Post([ops = std::move(*this)] { ops.Finish(); });
        }
    };
}

template<bool ManualReset>
struct AsyncWaitHandle<ManualReset>::WaitState : std::enable_shared_from_this<WaitState>
{
    explicit WaitState(AsyncWaitHandle & handle) : owner(&handle)
    {
        if constexpr (!WaitHandle<ManualReset>::UsesNativeEvent)
        {
            auto created = ipc::create();
            if (!created) { throw std::system_error(created.error()); }
            event = *created;
        }
    }

    std::mutex lock;
    // Only access the owner under lock. Close detaches it before releasing the event.
    AsyncWaitHandle * owner;
    ipc::handle event = ipc::invalid_handle;
    std::deque<Waiter> waiters;
    std::stop_source pending{std::nostopstate};

    void CancelWait()
    {
        pending.request_stop();
        pending = std::stop_source{std::nostopstate};
    }

    void Remove(AsyncOperationSPtr const & op)
    {
        std::lock_guard guard(lock);
        auto it = std::ranges::find(waiters, op, &Waiter::op);
        if (it == waiters.end()) { return; }
        it->nativeWait.request_stop();
        waiters.erase(it);
        if (waiters.empty()) { CancelWait(); }
    }

    void Claim(Completions & ops, bool all)
    {
        while (!waiters.empty())
        {
            auto waiter = std::move(waiters.front());
            waiters.pop_front();
            waiter.nativeWait.request_stop();
            if (!waiter.op->TryStartComplete()) { continue; }
            ops.ready.push_back(std::move(waiter.op));
            if (!all) { break; }
        }
    }

    void Add(AsyncOperationSPtr const & op, Completions & ops)
    {
        waiters.push_back({op});
        if (!owner)
        {
            Claim(ops, true);
            return;
        }
        if constexpr (WaitHandle<ManualReset>::UsesNativeEvent)
        {
            // Register against the current handle, not the original one before a swap.
            // A delayed notification belongs only to this wait, even across Reset().
            ops.error = Arm(owner->GetHandle(), waiters.back().nativeWait, op);
            if (ops.error)
            {
                ops.failed.push_back(std::move(waiters.back()));
                waiters.pop_back();
            }
        }
        else { Update(ops); }
    }

    // On POSIX the notification only wakes us to compete with synchronous waiters.
    void Update(Completions & ops) requires (!WaitHandle<ManualReset>::UsesNativeEvent)
    {
        {
            std::lock_guard guard(owner->mutex_);
            if (owner->closed_) { Claim(ops, true); }
            else if (owner->signaled_)
            {
                Claim(ops, ManualReset);
                if (!ManualReset && !ops.ready.empty()) { owner->signaled_ = false; }
            }
        }

        if (waiters.empty()) { CancelWait(); return; }
        if (pending.stop_possible()) { return; }

        ops.error = Arm(event, pending, nullptr);
        if (ops.error)
        {
            pending = std::stop_source{std::nostopstate};
            ops.failed.swap(waiters);
        }
    }

    std::error_code Arm(ipc::handle handle, std::stop_source & source, AsyncOperationSPtr const & op)
    try
    {
        source = std::stop_source{};
        auto token = source.get_token();
        return WaitService().async_wait(handle,
            [self = this->shared_from_this(), token, op](std::error_code error) { self->Notify(token, op, error); }, token);
    }
    catch (std::system_error const & error) { return error.code(); }
    catch (std::bad_alloc const &) { return std::make_error_code(std::errc::not_enough_memory); }

    void Notify(std::stop_token token, AsyncOperationSPtr const & op, std::error_code error)
    {
        Completions ops;
        {
            std::lock_guard guard(lock);
            // An old completion can arrive after the last waiter left and another registered.
            if (token.stop_requested()) { return; }
            if constexpr (WaitHandle<ManualReset>::UsesNativeEvent)
            {
                auto it = std::ranges::find(waiters, op, &Waiter::op);
                if (it == waiters.end()) { return; }
                if (error)
                {
                    ops.error = error;
                    ops.failed.push_back(std::move(*it));
                }
                else if (op->TryStartComplete()) { ops.ready.push_back(op); }
                waiters.erase(it);
            }
            else
            {
                pending = std::stop_source{std::nostopstate};
                if (error)
                {
                    ops.error = error;
                    ops.failed.swap(waiters);
                }
                else { Update(ops); }
            }
        }
        ops.Post();
    }
};

template<bool ManualReset>
class AsyncWaitHandle<ManualReset>::WaitAsyncOperation : public TimedAsyncOperation
{
public:
    WaitAsyncOperation(std::shared_ptr<WaitState> const & state, TimeSpan timeout,
        AsyncCallback const & callback, AsyncOperationSPtr const & parent)
        : TimedAsyncOperation(timeout, callback, parent), state_(state) {}

private:
    void OnStart(AsyncOperationSPtr const & self) override
    {
        Completions ops;
        {
            std::lock_guard guard(state_->lock);
            if (IsCancelRequested) { return; }
            state_->Add(self, ops);
            if (!state_->waiters.empty() && state_->waiters.back().op == self)
                StartTimerCallerHoldsLock(self);
        }
        ops.Finish();
    }

    void OnTimeout(AsyncOperationSPtr const & self) override { state_->Remove(self); }
    void OnCancel() override { state_->Remove(shared_from_this()); }

    std::shared_ptr<WaitState> state_;
};

template<bool ManualReset>
AsyncWaitHandle<ManualReset>::AsyncWaitHandle(bool initialState, std::wstring const & eventName)
    : WaitHandle<ManualReset>(initialState, eventName), state_(std::make_shared<WaitState>(*this))
{
}

template<bool ManualReset>
AsyncWaitHandle<ManualReset>::~AsyncWaitHandle()
{
    this->Close();
}

template<bool ManualReset>
void AsyncWaitHandle<ManualReset>::OnSetEvent()
{
    // WaitHandle::Set holds its mutex, so do not acquire the wait queue lock here.
    if (auto error = ipc::signal(state_->event))
        this->WriteError("AsyncWaitHandle", "Signal failed: {0}", error.value());
}

template<bool ManualReset>
void AsyncWaitHandle<ManualReset>::OnClose()
{
    Completions ops;
    {
        std::lock_guard guard(state_->lock);
        state_->owner = nullptr;
        state_->CancelWait();
        state_->Claim(ops, true);
        if constexpr (!WaitHandle<ManualReset>::UsesNativeEvent) { ipc::close(state_->event); }
    }
    ops.Post();
}

template<bool ManualReset>
AsyncOperationSPtr AsyncWaitHandle<ManualReset>::BeginWaitOne(
    TimeSpan const timeout, AsyncCallback const & callback, AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<WaitAsyncOperation>(state_, timeout, callback, parent);
}

template<bool ManualReset>
ErrorCode AsyncWaitHandle<ManualReset>::EndWaitOne(AsyncOperationSPtr const & operation)
{
    return WaitAsyncOperation::End(operation);
}

namespace Common
{
    template class AsyncWaitHandle<false>;
    template class AsyncWaitHandle<true>;
}

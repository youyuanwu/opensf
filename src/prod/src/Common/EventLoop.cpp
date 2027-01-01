// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/EventLoop.h"
#include "Common/AssertWF.h"
#include "Common/CommonConfig.h"
#include "Common/Environment.h"
#include "Common/ErrorCode.h"
#include "Common/Global.h"
#include "Common/LogLevel.h"
#include "Common/RwLock.h"
#include "Common/StringLiteral.h"
#include "Common/Threadpool.h"
#include "Common/Utility.h"
#include "Common/TracePointer.h"

import std;
import opensf.common.tracing;
import opensf.os.descriptor_loop;

using namespace Common;

namespace
{
    StringLiteral const TraceLoop("EventLoop");
    StringLiteral const TracePool("EventLoopPool");
}

EventLoopPool* EventLoopPool::GetDefault()
{
    static auto defaultPool = make_global<EventLoopPool>(L"Default");
    return defaultPool.get();
}

EventLoopPool::EventLoopPool(std::wstring const & tag, unsigned int concurrency)
    : id_(tag.empty()? wformatString("{0}", TextTraceThis) : wformatString("{0}.{1}", tag, TextTraceThis))
    , assignmentIndex_(0)
{
    if (concurrency == 0)
    {
        concurrency = CommonConfig::GetConfig().EventLoopConcurrency; 
    }

    if (concurrency == 0)
    {
        concurrency = Environment::GetNumberOfProcessors();
    }

    //Need at least 2 loops to seperate input and output events for a given socket
    if (concurrency < 2) concurrency = 2;

    EventLoopPool::WriteInfo(TracePool, id_, "create: concurrency = {0}", concurrency);

    pool_.reserve(concurrency);
    for(unsigned int i = 0; i < concurrency; ++i)
    {
        pool_.emplace_back(std::make_unique<EventLoop>());
    }
}

void EventLoopPool::SetSchedParam(int policy, int priority)
{
    WriteInfo(TracePool, id_, "setting sched param on loop threads: policy = {0}, priority = {1}", policy, priority); 
    for(auto const & loop : pool_)
    {
        loop->SetSchedParam(policy, priority);
    }
}

EventLoop* EventLoopPool::Assign_CallerHoldingLock()
{
    auto* result = &(*(pool_[assignmentIndex_]));
    assignmentIndex_ = (++assignmentIndex_) % pool_.size();
    return result;
}

EventLoop& EventLoopPool::Assign()
{
    EventLoop* result = nullptr;
    {
        AcquireWriteLock grab(lock_);
        result = Assign_CallerHoldingLock();
    }

    WriteNoise(TracePool, id_, "EventLoopPool::Assign: {0} assigned", TextTracePtr(result));
    return *result;
}

void EventLoopPool::AssignPair(EventLoop** inLoop, EventLoop** outLoop)
{
    {
        AcquireWriteLock grab(lock_);

        *inLoop = Assign_CallerHoldingLock();
        *outLoop = Assign_CallerHoldingLock();
        Invariant(*inLoop != *outLoop);
    }

    WriteNoise(TracePool, id_, "EventLoopPool::AssignPair: ({0}, {1}) assigned", TextTracePtr(*inLoop), TextTracePtr(*outLoop));
}


class EventLoop::FdContext : public std::enable_shared_from_this<FdContext>
{
    DENY_COPY(FdContext);
public:
    typedef std::shared_ptr<FdContext> SPtr;

    FdContext(std::uint64_t token, int fd, unsigned int events, Callback const & cb, bool dispatchEventAsync);

    std::uint64_t Token() const { return token_; }
    int Fd() const;
    unsigned int Events() const;
    void BeginCallback() { ++cbRunning_; }
    void FireEvent(unsigned int event);
    void Close(bool waitForCallback);

    void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

private:
    void RunCallback(unsigned int event);

    const std::uint64_t token_;
    const int fd_;
    const unsigned int events_;
    const Callback cb_;
    const bool dispatchEventAsync_;
    std::atomic_uint cbRunning_{0};
};

EventLoop::EventLoop()
    : id_(wformatString("{0}", TextTraceThis))
    , loop_([this](std::error_code error, std::uint64_t token, unsigned events) { Dispatch(error, token, events); })
{
}

EventLoop::~EventLoop()
{
    decltype(fdMap_) pending;
    {
        AcquireWriteLock grab(lock_);
        pending.swap(fdMap_);
    }
    for (auto const & entry : pending) { entry.second->Close(true); }
}

void EventLoop::SetSchedParam(int policy, int priority)
{
    if (auto error = loop_.set_schedule(policy, priority))
    {
        WriteWarning(
            TraceLoop,
            id_,
            "failed to set sched param on loop thread: policy = {0}, priority = {1}, error = {2}",
            policy,
            priority,
            error.value());
    }
}

void EventLoop::Dispatch(std::error_code error, std::uint64_t token, unsigned events)
{
    if (error)
    {
        WriteError(TraceLoop, id_, "descriptor wait failed: {0}", error.value());
        return;
    }

    FdContext::SPtr ctx;
    auto terminal = IsFdClosedOrInError(events);
    {
        AcquireReadLock grab(lock_);
        auto iter = fdMap_.find(token);
        if (iter == fdMap_.end()) { return; }
        ctx = iter->second;
        // Reserve the callback before unregister can remove the registration and wait.
        ctx->BeginCallback();
        if (terminal) { loop_.remove(ctx->Fd()); }
    }

    WriteTrace(terminal ? LogLevel::Info : LogLevel::Noise, TraceLoop, id_,
        "events {0:x} reported on {1}", events, *ctx);
    ctx->FireEvent(events);
}

EventLoop::FdContext* EventLoop::RegisterFd(int fd, unsigned int events, bool dispatchEventAsync, Callback const & cb)
{
    FdContext::SPtr ctx;
    {
        AcquireWriteLock grab(lock_);

        ctx = std::make_shared<FdContext>(++lastToken_, fd, events, cb, dispatchEventAsync);
        fdMap_.emplace(ctx->Token(), ctx);
        auto error = loop_.add(fd, ctx->Token());
        ASSERT_IF(error, "descriptor registration failed: {0}", error.value());
    }

    WriteInfo(TraceLoop, id_, "RegisterFd: ctx={0}", *ctx);
    return ctx.get();
}

ErrorCode EventLoop::Activate(FdContext* fdc)
{
    WriteNoise(TraceLoop, id_, "Activate({0})", *fdc);

    AcquireReadLock grab(lock_);
    auto iter = fdMap_.find(fdc->Token());
    if (iter == fdMap_.end() || iter->second.get() != fdc) { return ErrorCodeValue::ObjectClosed; }
    if (auto error = loop_.arm(fdc->Fd(), fdc->Token(), fdc->Events()))
    {
        WriteWarning(TraceLoop, id_, "descriptor activation failed: {0}", error.value());
        return ErrorCode::FromErrno(error.value());
    }

    return ErrorCode::Success();
}

void EventLoop::UnregisterFd(FdContext* fdc, bool waitForCallback)
{
    WriteInfo(TraceLoop, id_, "UnregisterFd({0}), waitForCallback={1}", *fdc, waitForCallback);
    FdContext::SPtr ctx;
    {
        AcquireWriteLock grab(lock_);

        auto iter = fdMap_.find(fdc->Token());
        if (iter == fdMap_.end() || iter->second.get() != fdc) { return; }
        ctx = std::move(iter->second);
        fdMap_.erase(iter);
        loop_.remove(ctx->Fd());
    }
    ctx->Close(waitForCallback);
}

EventLoop::FdContext::FdContext(std::uint64_t token, int fd, unsigned int events, Callback const & cb, bool dispatchEventAsync)
    : token_(token), fd_(fd), events_(events), cb_(cb), dispatchEventAsync_(dispatchEventAsync)
{
    WriteInfo(TraceLoop, "FdContext ctor: {0}", *this);
}

int EventLoop::FdContext::Fd() const
{
    return fd_;
}

unsigned int EventLoop::FdContext::Events() const
{
    return events_;
}

void EventLoop::FdContext::FireEvent(unsigned int events)
{
    if (dispatchEventAsync_ || EventLoop::IsFdClosedOrInError(events))
    {
        Threadpool::Post([events, self = shared_from_this()] { self->RunCallback(events); });
        return;
    }

    RunCallback(events);
}

void EventLoop::FdContext::RunCallback(unsigned int events)
{
    cb_(fd_, events);
    if (--cbRunning_ == 0) { cbRunning_.notify_all(); }
}

void EventLoop::FdContext::Close(bool waitForCallback)
{
    WriteInfo(TraceLoop, "FdContext({0}): closing {1}", TextTraceThis, *this);

    if (!waitForCallback) return;

    // After removal from fdMap_ no new callbacks can be reserved.
    while (auto running = cbRunning_.load()) { cbRunning_.wait(running); }
}

void EventLoop::FdContext::WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
{
    w.Write("(fdc={0},fd={1:x}, events={2:x}, dispatchEventAsync={3})", TextTraceThis, fd_, events_, dispatchEventAsync_);
}    

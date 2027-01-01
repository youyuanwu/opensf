// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ProcessWait.h"
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "Common/AssertWF.h"
#include "Common/AsyncOperation.h"
#include "Common/AsyncOperationFwd.h"
#include "Common/CommonConfig.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/EventLoop.h"
#include "Common/Global.h"
#include "Common/Handle.h"
#include "Common/RwLock.h"
#include "Common/Stopwatch.h"
#include "Common/StopwatchTime.h"
#include "Common/StringLiteral.h"
#include "Common/Threadpool.h"
#include "Common/TimedAsyncOperation.h"
#include "Common/TimeSpan.h"
#include "Common/TraceTaskCodes.h"
#include "Common/FabricSignal.h"
#include <sys/syscall.h>
#include "Common/TracePointer.h"

import std;
import opensf.common.tracing;
import opensf.os.error;
import opensf.os.process;

using namespace Common;

static StringLiteral const TraceType = "ProcessWait";

namespace Common
{
    class ProcessExitCache : public std::enable_shared_from_this<ProcessExitCache>, TextTraceComponent<TraceTaskCodes::Common>
    {
    public:
        void AddEvent(pid_t pid, int status);
        bool FindEvent(pid_t pid, int& status);
        void RemoveEvent(pid_t pid);

        std::size_t Test_Size() const;
        void Test_Reset();

    private:
        void PurgeIfOverSizeLimit();
        void ScheduleToPurgeOldEvents();
        void PurgeOldEvents();
        void PurgeEvent();
        void ReconstructPurgeQueue();

        struct ProcessExitEvent
        {
            ProcessExitEvent(pid_t pid, int status, StopwatchTime time) : Pid(pid), Status(status), Time(time) {}
            pid_t Pid;
            int Status;
            StopwatchTime Time;
        };
        std::map<pid_t, ProcessExitEvent> exitEvents_;

        struct CompareExitByTime
        {
            bool operator() (ProcessExitEvent const & e1, ProcessExitEvent const & e2)
            {
                return e1.Time > e2.Time;
            }
        };
        using ProcessEventPair = std::pair<pid_t, ProcessExitEvent>;
        using PurgeQueue = std::priority_queue<ProcessExitEvent, std::vector<ProcessExitEvent>, CompareExitByTime>;
        PurgeQueue purgeQueue_; 
    };

    class ProcessWaitImpl : public TimedAsyncOperation, TextTraceComponent<TraceTaskCodes::Common>
    {
    public:
        ProcessWaitImpl(Handle && handle, pid_t pid, ProcessWait::WaitCallback const & waitCallback, TimeSpan timeout);
        void TryCompleteAsync(AsyncOperationSPtr const & thisSPtr, int exitCode);

        static void InitOnce();
        static Global<RwLock> Lock;

        static std::size_t Test_CacheSize();
        static void Test_Reset();

    protected:
        void OnStart(AsyncOperationSPtr const & thisSPtr) override;
        void OnCompleted() override;

    private:
        static void InitWaitLoop();
        static void* WaitLoop(void*);

        static void SigChildHandler(int sig, siginfo_t *si, void*);
        static int pipeFd_[2];

        static std::error_code TryGetExitCode(pid_t pid, int & status);
        static void AddWaiter(pid_t pid, AsyncOperationSPtr const & thisSPtr);
        static void RemoveWaiter(pid_t pid, AsyncOperationSPtr const & thisSPtr);
        static std::size_t CompleteRegisteredWaiters(pid_t pid, int status);
        static std::size_t TryCompleteWaiters();
        static Global<std::map<pid_t, std::set<AsyncOperationSPtr>>> waiters_;
        static Global<ProcessExitCache> processExitCache_;

        Handle handle_;
        pid_t pid_;
        ProcessWait::WaitCallback callback_;
        int exitCode_;
        int pidFd_ = -1;
        EventLoop * eventLoop_ = nullptr;
        EventLoop::FdContext * pidContext_ = nullptr;
    };

#if DBG
    struct SigChildInfo
    {
        int signo;
        int code;
        int status;
        pid_t pid;
    };
#else
    typedef BYTE SigChildInfo;
#endif

    int ProcessWaitImpl::pipeFd_[2];
    decltype(ProcessWaitImpl::waiters_) ProcessWaitImpl::waiters_ = make_global<std::map<pid_t, std::set<AsyncOperationSPtr>>>();
    Global<ProcessExitCache> ProcessWaitImpl::processExitCache_ = make_global<ProcessExitCache>();
    Global<RwLock> ProcessWaitImpl::Lock = make_global<RwLock>();
}

std::size_t ProcessExitCache::Test_Size() const
{
    Invariant(exitEvents_.size() == purgeQueue_.size());
    return exitEvents_.size();
}

void ProcessExitCache::Test_Reset()
{
    Invariant(exitEvents_.size() == purgeQueue_.size());
    exitEvents_.clear();
    purgeQueue_ = PurgeQueue();  
}

bool ProcessExitCache::FindEvent(pid_t pid, int& status)
{
    auto match = exitEvents_.find(pid);
    if (match == exitEvents_.cend()) return false;

    status = match->second.Status;
    return true;
}

void ProcessExitCache::PurgeEvent()
{
    auto pid = purgeQueue_.top().Pid;
    purgeQueue_.pop();

    auto iter = exitEvents_.find(pid);
    ASSERT_IF(iter == exitEvents_.cend(), "purgeQueue_.size() = {0}, exitEvents_.size() = {1}", purgeQueue_.size(), exitEvents_.size());
    exitEvents_.erase(iter);
    WriteNoise.Fmt(TraceType, "PurgeEvent: remove process {}", pid);
}

void ProcessExitCache::AddEvent(pid_t pid, int status)
{
    WriteNoise.Fmt(TraceType, "AddEvent: pid = {}, status = {}", pid, status);

    bool wasEmpty = exitEvents_.empty();

    ProcessExitEvent evt(pid, status, Stopwatch::Now());
    auto added = exitEvents_.emplace(pid, evt);
    if(!added.second)
    {
        WriteInfo.Fmt(TraceType, "AddEvent: found duplicate of pid {}, replacing status {} with {}", pid, added.first->second.Status, status);
        added.first->second = evt; 

        // Need to reconstruct purgeQueue_ as the event time changed for existing pid
        ReconstructPurgeQueue();
   }
    else
    {
        purgeQueue_.emplace(evt);
    }

    Invariant(exitEvents_.size() == purgeQueue_.size());
    PurgeIfOverSizeLimit();

    if (wasEmpty)
    {
        ScheduleToPurgeOldEvents();
    }
}

void ProcessExitCache::RemoveEvent(pid_t pid)
{
    WriteInfo.Fmt(TraceType, "RemoveEvent: pid = {}", pid);
    auto erased = exitEvents_.erase(pid);
    Invariant(erased == 1);
    ReconstructPurgeQueue();
}

void ProcessExitCache::ReconstructPurgeQueue()
{
    PurgeQueue newQueue;
    for(auto const & e : exitEvents_)
    {
        newQueue.emplace(e.second);
    }

    purgeQueue_ = std::move(newQueue);
}

void ProcessExitCache::PurgeIfOverSizeLimit()
{
    auto sizeLimit = CommonConfig::GetConfig().ProcessExitCacheSizeLimit;
    while (exitEvents_.size() > sizeLimit)
    {
        WriteInfo.Fmt(
            TraceType, "remove process {} from ProcessExitCache, cacheSize = {}, limit = {}",
            purgeQueue_.top().Pid, exitEvents_.size(), sizeLimit);

        PurgeEvent();
    }
}

void ProcessExitCache::PurgeOldEvents()
{
    auto ageLimit = CommonConfig::GetConfig().ProcessExitCacheAgeLimit;
    AcquireWriteLock grab(*ProcessWaitImpl::Lock);

    while(!purgeQueue_.empty() && (purgeQueue_.top().Time + ageLimit) <= Stopwatch::Now())
    {
        WriteInfo.FmtWide(
            TraceType,
            L"remove process {} from ProcessExitCache, age limit = {}, exit time = {}",
            purgeQueue_.top().Pid, ageLimit, purgeQueue_.top().Time);
        PurgeEvent();
    }

    Invariant(exitEvents_.size() == purgeQueue_.size());
    ScheduleToPurgeOldEvents();
}

void ProcessExitCache::ScheduleToPurgeOldEvents()
{
    if (exitEvents_.empty()) return;

    auto delay = CommonConfig::GetConfig().ProcessExitCacheAgeLimit;
    WriteInfo.FmtWide(TraceType, L"schedule purging in {}", delay);
    Threadpool::Post([this] { PurgeOldEvents(); }, delay);
}

ProcessWaitImpl::ProcessWaitImpl(Handle && handle, pid_t pid, ProcessWait::WaitCallback const & waitCallback, TimeSpan timeout)
    : TimedAsyncOperation(timeout, nullptr, nullptr), handle_(std::move(handle)), pid_(pid), callback_(waitCallback), exitCode_(0)
{
    Invariant(pid_ > 0);
}

std::size_t ProcessWaitImpl::Test_CacheSize()
{
    AcquireReadLock grab(*Lock);
    return processExitCache_->Test_Size();
}

void ProcessWaitImpl::Test_Reset()
{
    AcquireWriteLock grab(*Lock);
    return processExitCache_->Test_Reset();
}

void ProcessWaitImpl::TryCompleteAsync(AsyncOperationSPtr const& thisSPtr, int exitCode)
{
    if (!TryStartComplete()) return;

    Threadpool::Post([thisSPtr, this, exitCode]
    {
        Invariant(exitCode_ == 0);
        exitCode_ = exitCode;
        FinishComplete(thisSPtr);
    });
}

void* ProcessWaitImpl::WaitLoop(void*)
{
    SigUtil::BlockSignalOnCallingThread(SIGCHLD); //block SIGCHLD signal in pipe reading thread to avoid deadlock when pipe is full

    WriteInfo(TraceType, "start wait loop");
    SigChildInfo si[1024];
    for(;;)
    {
        auto retval = read(pipeFd_[0], si, sizeof(si)); 
        if (retval < 0)
        {
            auto error = opensf::os::errno_code();
            ASSERT_IF(error != std::errc::interrupted, "{0}: read failed with errno = {1:x}", __FUNCTION__, error.value());
            continue;
        }

        if (retval == 0)
        {
            WriteInfo(TraceType, "WaitLoop: read returned 0, stop loop");
            break;
        }

        Invariant((retval % sizeof(SigChildInfo)) == 0);
#if DBG
        for (unsigned int i = 0; i < retval/sizeof(SigChildInfo); ++i)
        {
            WriteInfo(
                TraceType,
                "SIGCHLD reported: si_signo = {0}, si_code = {1}, si_pid = {2}, si_status = {3}",
                si[i].signo, si[i].code, si[i].pid, si[i].status);
            Invariant(si[i].signo == SIGCHLD);
        }
#endif

        std::size_t completed = 0;
        {
            AcquireWriteLock grab(*Lock);
            completed = TryCompleteWaiters();
        }
        WriteInfo(TraceType, "completed {0} waiters", completed);
    }

    return nullptr;
}

void ProcessWaitImpl::AddWaiter(pid_t pid, AsyncOperationSPtr const & thisSPtr)
{
    auto iter = waiters_->find(pid);
    if (iter != waiters_->cend())
    {
        iter->second.emplace(thisSPtr);
        WriteNoise(TraceType, "added {0} as waiter for process {1}, {2} waiters in total", TextTracePtr(thisSPtr.get()), pid, iter->second.size());
        return;
    }

    std::set<AsyncOperationSPtr> opSet;
    opSet.emplace(thisSPtr);
    waiters_->emplace(pid, std::move(opSet));
    WriteNoise(TraceType, "added {0} as waiter for process {1}, new waiter set", TextTracePtr(thisSPtr.get()), pid);
}

void ProcessWaitImpl::RemoveWaiter(pid_t pid, AsyncOperationSPtr const & thisSPtr)
{
    auto iter = waiters_->find(pid);
    if (iter == waiters_->cend())
    {
        WriteNoise(TraceType, "process {0} not found in waiters_", pid);
        return;
    }

    auto erased = iter->second.erase(thisSPtr);
    Invariant(erased == 1);
    if (iter->second.empty())
    {
        waiters_->erase(iter);
        WriteNoise(TraceType, "removed waiter set for process {0}", pid);
    }
    else
    {
        WriteNoise(TraceType, "removed waiter {0} from waiter set for process {1}", TextTracePtr(thisSPtr.get()), pid);
    }
}

std::size_t ProcessWaitImpl::CompleteRegisteredWaiters(pid_t pid, int status)
{
    // Both reaping paths hold Lock. Only the first waitpid can collect the exit status.
    auto pending = waiters_->extract(pid);
    if (pending.empty()) return 0;

    for (auto const & waiter : pending.mapped())
    {
        AsyncOperation::Get<ProcessWaitImpl>(waiter)->TryCompleteAsync(waiter, status);
    }
    return pending.mapped().size();
}

std::size_t ProcessWaitImpl::TryCompleteWaiters()
{
    // Need to go through all entries as there may be SIGCHLD loss
    std::size_t completed = 0;
    for(auto iter = waiters_->cbegin(); iter != waiters_->cend(); )
    {
        auto pid = iter->first;
        ++iter; // Completing the waiters removes this PID from the map.
        int status = 0;
        if (!TryGetExitCode(pid, status))
        {
            completed += CompleteRegisteredWaiters(pid, status);
        }
    }

    return completed;
}

void ProcessWaitImpl::SigChildHandler(int sig, siginfo_t *si, void*)
{
    opensf::os::errno_guard guard;

#if DBG
    SigChildInfo sigInfo = { .signo = si->si_signo, .code = si->si_code, .pid = si->si_pid, .status = si->si_status };
#else
    SigChildInfo sigInfo = 0;
#endif

    auto written = write(pipeFd_[1], &sigInfo, sizeof(sigInfo));
    Invariant(written == sizeof(sigInfo));
}

void ProcessWaitImpl::InitWaitLoop()
{
    ProcessWait::WriteInfo(TraceType, "enter InitWaitLoop");

    ZeroRetValAssert(pipe2(pipeFd_, O_CLOEXEC));
    pthread_t tid;
    pthread_attr_t pthreadAttr;
    ZeroRetValAssert(pthread_attr_init(&pthreadAttr));
    ZeroRetValAssert(pthread_attr_setdetachstate(&pthreadAttr, PTHREAD_CREATE_DETACHED));
    ZeroRetValAssert(pthread_create(&tid, nullptr, &WaitLoop, nullptr));
    pthread_attr_destroy(&pthreadAttr);

    struct sigaction sa = {};
    sa.sa_flags = SA_NOCLDSTOP | SA_SIGINFO | SA_RESTART; //LINUXTODO should we also report stop events?
    sa.sa_sigaction = SigChildHandler;
    sigemptyset(&sa.sa_mask);
    ZeroRetValAssert(sigaction(SIGCHLD, &sa, nullptr));

    sigset_t mask = {};
    sigemptyset(&mask);
    sigaddset(&mask, SIGCHLD);
    ZeroRetValAssert(sigprocmask(SIG_UNBLOCK, &mask, nullptr));

    ProcessWait::WriteInfo(TraceType, "leave InitWaitLoop");
}

void ProcessWaitImpl::InitOnce()
{
    static std::once_flag once;
    std::call_once(once, InitWaitLoop);
}

void ProcessWaitImpl::OnStart(AsyncOperationSPtr const & thisSPtr)
{
    InitOnce();

    auto self = static_cast<pid_t>(opensf::os::process_id());
    WriteNoise(TraceType, "{0}: {1} starts waiting for process {2}", TextTracePtr(thisSPtr.get()), self, pid_);
    if (self == pid_)
    {
        // Self-wait can happen in FabricTest
        WriteInfo(TraceType, "getpid() == pid == {0}, self wait is no-op", pid_);
        TimedAsyncOperation::OnStart(thisSPtr);
        return;
    }

    {
        AcquireWriteLock grab(*Lock);

        int cachedStatus = 0;
        bool foundInCache = processExitCache_->FindEvent(pid_, cachedStatus);
        if (foundInCache)
        {
            WriteNoise(TraceType, "{0}: found {1} in cache, status = {2}", TextTracePtr(thisSPtr.get()), pid_, cachedStatus);
        }

        // process exit is either reported by the following TryGetExitCode call, or it will be
        // reported by WaitLoop, as this operation wll be added to waiters_ below under *Lock.
        int status = 0;
        auto err = TryGetExitCode(pid_, status);
        if (!err)
        {
            WriteNoise(TraceType, "{0}: reaped process {1} during registration", TextTracePtr(thisSPtr.get()), pid_);
            CompleteRegisteredWaiters(pid_, status);
            TryCompleteAsync(thisSPtr, status);
            return;
        }

#ifdef SYS_pidfd_open
        // A non-activated host and Fabric monitor each other but need not be
        // parent and child. A pidfd signals exit without reaping the process.
        if (err == std::errc::no_child_process && handle_.Value && !foundInCache)
        {
            pidFd_ = static_cast<int>(syscall(SYS_pidfd_open, pid_, 0));
            if (pidFd_ < 0)
            {
                auto error = ErrorCode::FromErrno();
                WriteError(TraceType, "pidfd_open({0}) failed: {1}", pid_, error);
                Threadpool::Post([thisSPtr, error] { thisSPtr->TryComplete(thisSPtr, error); });
                return;
            }

            eventLoop_ = &EventLoopPool::GetDefault()->Assign();
            pidContext_ = eventLoop_->RegisterFd(pidFd_, EventLoop::Readable, false, [thisSPtr](int, unsigned int events)
            {
                if (events & (EventLoop::Readable | EventLoop::Hangup))
                {
                    // Linux does not expose a non-child's wait status.
                    AsyncOperation::Get<ProcessWaitImpl>(thisSPtr)->TryCompleteAsync(thisSPtr, -1);
                }
                else
                {
                    Threadpool::Post([thisSPtr] { thisSPtr->TryComplete(thisSPtr, ErrorCodeValue::OperationFailed); });
                }
            });
            TimedAsyncOperation::OnStart(thisSPtr);
            auto error = eventLoop_->Activate(pidContext_);
            if (!error.IsSuccess())
            {
                Threadpool::Post([thisSPtr, error] { thisSPtr->TryComplete(thisSPtr, error); });
            }
            return;
        }
#endif
        if (foundInCache)
        {
            if (err == std::errc::no_child_process)
            {
                // pid_ is not reused yet
                // Must complete async while holding *Lock, which is acquired in OnCompleted
                TryCompleteAsync(thisSPtr, cachedStatus);
                return;
            }

            // pid_ is already reused, so the cached event is obsolete
            processExitCache_->RemoveEvent(pid_);
        }
        else if (err == std::errc::no_child_process)
        {
            WriteError(TraceType, "process {0} doesn't exist or isn't a child of current process {1}", pid_, self);
            // Must complete async while holding *Lock, which is acquired in OnCompleted
            Threadpool::Post([thisSPtr] { thisSPtr->TryComplete(thisSPtr, ErrorCodeValue::InvalidArgument); });
            return;
        }

        // cannot complete in OnStart()
        AddWaiter(pid_, thisSPtr);
    }

    TimedAsyncOperation::OnStart(thisSPtr);
}

std::error_code ProcessWaitImpl::TryGetExitCode(pid_t pid, int& status)
{
    auto retval = waitpid(pid, &status, WNOHANG);
    if (retval < 0)
    {
        auto error = opensf::os::errno_code();
        WriteNoise(TraceType, "TryGetExitCode({0}): errno = {1}", pid, error.value());
        Invariant(error != std::errc::invalid_argument);
        Invariant(error);
        return error;
    }

    if (retval == 0)
    {
        WriteNoise(TraceType, "TryGetExitCode({0}): no state change", pid);
        return std::make_error_code(std::errc::resource_unavailable_try_again);
    }

    WriteNoise(TraceType, "TryGetExitCode: waitpid returned {0}", retval);
    Invariant(pid == retval);
    processExitCache_->AddEvent(pid, status);
    return {};
}

void ProcessWaitImpl::OnCompleted()
{
    if (pidFd_ >= 0)
    {
        // An already exiting process can signal during registration.
        AcquireWriteLock grab(*Lock);
        TimedAsyncOperation::OnCompleted();
        eventLoop_->UnregisterFd(pidContext_, true);
        close(pidFd_);
    }
    else if (!Error.IsSuccess())
    {
        // In case of failure (timeout/cancel), need to remove this op from waiters_
        WriteNoise(TraceType, "remove unsuccessful wait {0} on process {1}", TextTracePtr((AsyncOperation*)this), pid_);
        AcquireWriteLock grab(*Lock);
        RemoveWaiter(pid_, shared_from_this()); 
   }

    callback_(pid_, this->Error, exitCode_);
    callback_ = nullptr;
}

ProcessWaitSPtr ProcessWait::Create()
{
    return std::make_shared<ProcessWait>();
}

ProcessWaitSPtr ProcessWait::CreateAndStart(pid_t pid, WaitCallback const & callback, TimeSpan timeout)
{
    return CreateAndStart(Handle(NULL), pid, callback, timeout);
}

ProcessWaitSPtr ProcessWait::CreateAndStart(Handle&& handle, pid_t pid, WaitCallback const & callback, TimeSpan timeout)
{
    auto pw = std::make_shared<ProcessWait>(std::move(handle), pid, callback, timeout);
    pw->StartWait();
    return pw;
}

ProcessWait::ProcessWait()
{
}

ProcessWait::ProcessWait(pid_t pid, WaitCallback const & waitCallback, TimeSpan timeout)
{
    CreateImpl(Handle(NULL), pid, waitCallback, timeout);
}

ProcessWait::ProcessWait(Handle && handle, pid_t pid, WaitCallback const & waitCallback, TimeSpan timeout)
{
    CreateImpl(std::move(handle), pid, waitCallback, timeout);
}

ProcessWait::~ProcessWait()
{
    Cancel();
}

void ProcessWait::StartWait(pid_t pid, WaitCallback const & callback, Common::TimeSpan timeout)
{
    CreateImpl(Handle(NULL), pid, callback, timeout);
    StartWait();
}

void ProcessWait::StartWait(Handle && handle, pid_t pid, WaitCallback const & callback, Common::TimeSpan timeout)
{
    CreateImpl(std::move(handle), pid, callback, timeout);
    StartWait();
}

void ProcessWait::CreateImpl(Handle && handle, pid_t pid, WaitCallback const & callback, Common::TimeSpan timeout)
{
    Invariant(!impl_);
    impl_ = std::make_shared<ProcessWaitImpl>(std::move(handle), pid, callback, timeout);
}

void ProcessWait::StartWait()
{
    Invariant(impl_);
    impl_->Start(impl_);
}

void ProcessWait::Cancel()
{
    if (impl_)
    {
        impl_->Cancel();
    }
}

void ProcessWait::Setup()
{
    ProcessWaitImpl::InitOnce();
}

std::size_t ProcessWait::Test_CacheSize()
{
    return ProcessWaitImpl::Test_CacheSize();
}

void ProcessWait::Test_Reset()
{
    ProcessWaitImpl::Test_Reset();
}

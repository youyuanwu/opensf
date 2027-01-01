// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <opensf/descriptor_loop.h>
#include "Common/RwLock.h"
#include "Common/TextTraceComponent.h"
#include "Common/TraceTaskCodes.h"

namespace Common
{
    class ErrorCode;

    class EventLoop : public Common::TextTraceComponent<Common::TraceTaskCodes::Common>
    {
    public:
        typedef std::function<void(int fd, unsigned int event)> Callback;
        static constexpr unsigned Readable = opensf::os::descriptor_loop::readable;
        static constexpr unsigned Writable = opensf::os::descriptor_loop::writable;
        static constexpr unsigned Error = opensf::os::descriptor_loop::error;
        static constexpr unsigned Hangup = opensf::os::descriptor_loop::hangup;

        EventLoop();
        ~EventLoop();

        class FdContext;
        FdContext* RegisterFd(int fd, unsigned int events, bool dispatchEventAsync, Callback const & cb);
        void UnregisterFd(FdContext* fdc, bool waitForCallback);

        Common::ErrorCode Activate(FdContext* fdc);

        static bool IsFdClosedOrInError(unsigned int events) { return events & (Error | Hangup); }

        void SetSchedParam(int policy, int priority);

    private:
        void Dispatch(std::error_code error, std::uint64_t token, unsigned events);

        Common::RwLock lock_;
        std::wstring id_;
        std::uint64_t lastToken_ = 0;
        std::unordered_map<std::uint64_t, std::shared_ptr<FdContext>> fdMap_;
        // Join the worker before destroying the registration table.
        opensf::os::descriptor_loop loop_;
    };

    class EventLoopPool : public Common::TextTraceComponent<Common::TraceTaskCodes::Common>
    {
    public:
        EventLoopPool(
            std::wstring const & tag = L"",
            unsigned int concurrency = 0);

        EventLoop& Assign();
        void AssignPair(EventLoop** inLoop, EventLoop** outLoop);

        void SetSchedParam(int policy, int priority);

        static EventLoopPool* GetDefault(); 

    private:
        EventLoop* Assign_CallerHoldingLock();

        Common::RwLock lock_;
        std::wstring id_;
        std::vector<std::unique_ptr<EventLoop>> pool_;
        unsigned int assignmentIndex_;
    };
}

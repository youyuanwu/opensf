// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <atomic>
#include <functional>
#include "Common/Global.h"

namespace opensf { class worker_pool; }

namespace Common
{
    class TimeSpan;
    using ThreadpoolCallback = std::function<void()>;

    class Threadpool
    {
    public:
        static void Post(ThreadpoolCallback const & callback);
        static void Post(ThreadpoolCallback const & callback, TimeSpan delay, bool allowSyncCall = false);

        static Global<Threadpool> CreateCustomPool(unsigned minThreads = 0, unsigned maxThreads = 0);
        void Submit(ThreadpoolCallback const & callback) const;
        void Submit(ThreadpoolCallback const & callback, TimeSpan delay, bool allowSyncCall = false) const;

        static int ActiveCallbackCount() { return activeCallbackCount_.load(); }

        class CallbackScope
        {
        public:
            CallbackScope() { ++activeCallbackCount_; }
            ~CallbackScope() { --activeCallbackCount_; }
            CallbackScope(CallbackScope const &) = delete;
            CallbackScope & operator=(CallbackScope const &) = delete;
        };

    private:
        // Custom pools have process lifetime. A null scheduler selects the shared pool lazily.
        opensf::worker_pool * scheduler_ = nullptr;
        static std::atomic<int> activeCallbackCount_;
    };
}

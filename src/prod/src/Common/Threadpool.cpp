// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Threadpool.h"
#include "Common/OneShotTimer.h"
#include "Common/TimeSpan.h"
#include "WorkerPool.h"

import std;

using namespace Common;

std::atomic<int> Threadpool::activeCallbackCount_{0};

Global<Threadpool> Threadpool::CreateCustomPool(unsigned minThreads, unsigned maxThreads)
{
    auto pool = make_global<Threadpool>();
    pool->scheduler_ = make_global<opensf::worker_pool>(maxThreads, minThreads).get();
    return pool;
}

void Threadpool::Post(ThreadpoolCallback const & callback)
{
    Threadpool{}.Submit(callback);
}

void Threadpool::Post(ThreadpoolCallback const & callback, TimeSpan delay, bool allowSyncCall)
{
    Threadpool{}.Submit(callback, delay, allowSyncCall);
}

void Threadpool::Submit(ThreadpoolCallback const & callback) const
{
    auto & scheduler = scheduler_ ? *scheduler_ : opensf::common_worker_pool();
    scheduler.post([callback]
    {
        CallbackScope scope;
        callback();
    });
}

void Threadpool::Submit(ThreadpoolCallback const & callback, TimeSpan delay, bool allowSyncCall) const
{
    if (delay <= TimeSpan::Zero)
    {
        if (allowSyncCall) { callback(); }
        else { Submit(callback); }
        return;
    }

    // One-shot timers already dispatch on the shared pool.
    if (!scheduler_)
    {
        StartOneShotTimer(delay, callback);
        return;
    }

    StartOneShotTimer(delay, [pool = *this, callback] { pool.Submit(callback); });
}

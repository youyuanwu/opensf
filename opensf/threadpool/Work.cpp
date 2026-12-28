#include "WorkerPool.h"
#include <condition_variable>
#include <mutex>
#include "Common/Global.h"

// Common and KTL compile this file separately, with KTL-prefixed PAL symbols
// in the second copy. Each has its own default pool so blocked Common callbacks
// do not occupy KTL workers, or vice versa.
#ifdef KTL_BUILD
#include <ktl.h>
#include <kinternal.h>
#else
#include <winbase.h>
#include "Common/ThreadpoolWork.h"
#include "Common/ComponentConfig.h"
#include "Transport/TransportConfig.h"
#endif

struct _TP_POOL
{
    explicit _TP_POOL(unsigned limit) : workers(limit) {}
    opensf::worker_pool workers;
};

namespace
{
    PTP_POOL DefaultPool()
    {
        // Timers and shutdown callbacks can still post during static teardown.
#ifdef KTL_BUILD
        static auto pool = Common::make_global<TP_POOL>(400);
#else
        static auto pool = []
        {
            auto & config = Transport::TransportConfig::GetConfig();
            auto pool = Common::make_global<TP_POOL>(config.ThreadThrottle);
            config.ThreadThrottleEntry.AddHandler([p = pool.get()](Common::EventArgs const &)
            {
                p->workers.set_limit(Transport::TransportConfig::GetConfig().ThreadThrottle);
            });
            return pool;
        }();
#endif
        return pool.get();
    }
}

#ifndef KTL_BUILD
opensf::worker_pool & opensf::common_worker_pool()
{
    return DefaultPool()->workers;
}
#endif

void InitializeThreadpoolEnvironment(PTP_CALLBACK_ENVIRON environment)
{
    *environment = {};
}

void DestroyThreadpoolEnvironment(PTP_CALLBACK_ENVIRON)
{
}

void SetThreadpoolCallbackPool(PTP_CALLBACK_ENVIRON environment, PTP_POOL pool)
{
    environment->Pool = pool;
}

#ifndef KTL_BUILD
extern "C"
#endif
PTP_POOL CreateThreadpool(void *)
{
    return new TP_POOL(0);
}

void CloseThreadpool(PTP_POOL pool)
{
    delete pool;
}

BOOL SetThreadpoolThreadMinimum(PTP_POOL pool, DWORD minimum)
{
    return (pool ? pool : DefaultPool())->workers.set_minimum(minimum);
}

void SetThreadpoolThreadMaximum(PTP_POOL pool, DWORD maximum)
{
    (pool ? pool : DefaultPool())->workers.set_limit(maximum);
}

struct _TP_CALLBACK_INSTANCE
{
    PTP_WORK Work;
};

struct _TP_WORK
{
    PTP_WORK_CALLBACK callback;
    void * context;
    PTP_POOL pool;
    std::mutex mutex;
    std::condition_variable drained;
    unsigned outstanding = 0;
    bool closed = false;
    unsigned generation = 0;

    void complete()
    {
        std::unique_lock lock(mutex);
        if (--outstanding) { return; }
        drained.notify_all();
        if (closed)
        {
            lock.unlock();
            delete this;
        }
    }
};

PTP_WORK CreateThreadpoolWork(PTP_WORK_CALLBACK callback, void * context, PTP_CALLBACK_ENVIRON environment)
{
    auto pool = environment && environment->Pool ? environment->Pool : DefaultPool();
    return new TP_WORK{callback, context, pool};
}

void SubmitThreadpoolWork(PTP_WORK work)
{
    std::unique_lock lock(work->mutex);
    ++work->outstanding;
    auto generation = work->generation;
    lock.unlock();
    try
    {
        work->pool->workers.post([work, generation]
        {
            std::unique_lock lock(work->mutex);
            bool run = generation == work->generation;
            lock.unlock();
            if (run)
            {
#ifdef KTL_BUILD
                KtlAttachThreadpoolWorker();
#endif
                TP_CALLBACK_INSTANCE instance{work};
                work->callback(&instance, work->context, work);
            }
            work->complete();
        });
    }
    catch (...)
    {
        work->complete();
        throw;
    }
}

void WaitForThreadpoolWorkCallbacks(PTP_WORK work, BOOL cancelPending)
{
    std::unique_lock lock(work->mutex);
    // Cancellation invalidates submissions that have not passed the generation
    // check. They still call complete() when dequeued; running callbacks finish normally.
    if (cancelPending) { ++work->generation; }
    work->drained.wait(lock, [work] { return work->outstanding == 0; });
}

void CloseThreadpoolWork(PTP_WORK work)
{
    // WorkItem closes its own handle; KTL can resubmit before a prior callback returns.
    std::unique_lock lock(work->mutex);
    work->closed = true;
    if (!work->outstanding)
    {
        lock.unlock();
        delete work;
    }
}

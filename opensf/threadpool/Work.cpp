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
#include "Common/ThreadpoolWork.h"
#endif

namespace
{
    opensf::worker_pool & DefaultPool()
    {
#ifdef KTL_BUILD
        static auto pool = Common::make_global<opensf::worker_pool>(400);
        return *pool;
#else
        return opensf::common_worker_pool();
#endif
    }
}

struct _TP_CALLBACK_INSTANCE
{
    PTP_WORK Work;
};

struct _TP_WORK
{
    PTP_WORK_CALLBACK callback;
    void * context;
    opensf::worker_pool & pool;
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
    if (environment) { return nullptr; }
    return new TP_WORK{callback, context, DefaultPool()};
}

void SubmitThreadpoolWork(PTP_WORK work)
{
    std::unique_lock lock(work->mutex);
    ++work->outstanding;
    auto generation = work->generation;
    lock.unlock();
    try
    {
        work->pool.post([work, generation]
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
    // A callback may close its own handle or resubmit before a prior callback returns.
    std::unique_lock lock(work->mutex);
    work->closed = true;
    if (!work->outstanding)
    {
        lock.unlock();
        delete work;
    }
}

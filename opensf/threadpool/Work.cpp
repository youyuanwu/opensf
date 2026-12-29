#include "WorkerPool.h"
#include <condition_variable>
#include <mutex>
#include "Common/ThreadpoolWork.h"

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
    return new TP_WORK{callback, context, opensf::common_worker_pool()};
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
